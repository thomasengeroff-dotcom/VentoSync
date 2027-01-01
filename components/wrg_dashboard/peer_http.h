// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        peer_http.h
// Description: Small HTTP client for the dashboard of another VentoSync device (plain sockets, short
//              deadlines, little stack: it runs in the httpd task). No ESPHome dependencies.
// Author:      Thomas Engeroff
// Created:     2027-01-01
// Modified:    2027-01-01
// ==========================================================================
#pragma once

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <strings.h>

namespace ventosync {
namespace peer_http {

/// Time to establish the connection: a device that is off must not hold up the web server.
constexpr int CONNECT_TIMEOUT_MS = 1500;
/// Time without any data until the answer counts as lost.
constexpr int READ_TIMEOUT_MS = 2500;
/// Largest accepted answer (/state and /meta are 2-6 KB).
constexpr size_t MAX_RESPONSE = 16 * 1024;

/// Percent-encodes a form value.
inline std::string url_encode(const std::string &text) {
  static const char HEX[] = "0123456789ABCDEF";
  std::string out;
  for (const char ch : text) {
    const auto c = static_cast<unsigned char>(ch);
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == '.') {
      out += ch;
    } else {
      out += '%';
      out += HEX[c >> 4];
      out += HEX[c & 15];
    }
  }
  return out;
}

/// The request as sent: GET without a form, otherwise POST (with the header /set requires).
inline std::string build_request(const std::string &ip, const char *path, const std::string &form) {
  std::string out = form.empty() ? "GET " : "POST ";
  out += path;
  out += " HTTP/1.1\r\nHost: " + ip + "\r\nConnection: close\r\n";
  if (!form.empty()) {
    out += "X-VentoSync: 1\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: " +
           std::to_string(form.size()) + "\r\n";
  }
  out += "\r\n";
  return out + form;
}

/**
 * @brief   Splits a received answer.
 * @param[in]  raw   Everything received so far.
 * @param[out] body  The body, once the answer is complete.
 * @return  HTTP status, 0 = not complete yet, -1 = not a usable answer.
 */
inline int parse_response(const std::string &raw, std::string &body) {
  const size_t head_end = raw.find("\r\n\r\n");
  if (head_end == std::string::npos) return 0;
  if (raw.compare(0, 7, "HTTP/1.") != 0) return -1;
  const int status = std::atoi(raw.c_str() + 9);
  if (status < 200 || status > 599) return -1;
  // The devices always send a length (httpd_resp_send)
  static const char LENGTH[] = "content-length:";
  for (size_t line = raw.find("\r\n"); line < head_end; line = raw.find("\r\n", line + 2)) {
    if (::strncasecmp(raw.c_str() + line + 2, LENGTH, sizeof(LENGTH) - 1) != 0) continue;
    const size_t length = std::strtoul(raw.c_str() + line + 2 + sizeof(LENGTH) - 1, nullptr, 10);
    if (length > MAX_RESPONSE) return -1;
    if (raw.size() - head_end - 4 < length) return 0;
    body = raw.substr(head_end + 4, length);
    return status;
  }
  return -1;
}

/// Waits until the socket can be read or written.
inline bool wait_ready(int fd, bool write, int timeout_ms) {
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(fd, &fds);
  timeval tv{};
  tv.tv_sec = timeout_ms / 1000;
  tv.tv_usec = (timeout_ms % 1000) * 1000;
  return ::select(fd + 1, write ? nullptr : &fds, write ? &fds : nullptr, nullptr, &tv) > 0;
}

/**
 * @brief   One request to another device. Blocks for at most a few seconds.
 * @param[in]  form  Form fields for a POST, empty for a GET.
 * @param[out] body  Body of the answer.
 * @return  HTTP status, 0 if the device did not answer.
 */
inline int request(const std::string &ip, uint16_t port, const char *path, const std::string &form, std::string &body) {
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) return 0;
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return 0;
  int status = 0;
  ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
  const bool started = ::connect(fd, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) == 0 || errno == EINPROGRESS;
  int error = 0;
  socklen_t len = sizeof(error);
  if (started && wait_ready(fd, true, CONNECT_TIMEOUT_MS) && ::getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &len) == 0 &&
      error == 0) {
    const std::string out = build_request(ip, path, form);  // < 400 bytes: fits into the empty send buffer
    if (::send(fd, out.data(), out.size(), 0) == static_cast<ssize_t>(out.size())) {
      std::string raw;
      char buf[256];
      while (status == 0 && raw.size() <= MAX_RESPONSE + 512 && wait_ready(fd, false, READ_TIMEOUT_MS)) {
        const ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) break;
        raw.append(buf, static_cast<size_t>(n));
        status = parse_response(raw, body);
      }
    }
  }
  ::close(fd);
  return status > 0 ? status : 0;
}

}  // namespace peer_http
}  // namespace ventosync
