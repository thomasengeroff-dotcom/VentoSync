// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        main.cpp
// Description: Runs the simulation tests, one process per test, on all CPU cores.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2026-12-25
// ==========================================================================

#include <sys/wait.h>

#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>

#include "sim.h"

using namespace sim;

namespace {

struct Run {
  const Test *test;
  pid_t pid = -1;
  int pipe = -1;
  std::chrono::steady_clock::time_point start;
  double seconds = 0;
  std::string error;
};

/// A process per test: a crash or a hanging test cannot take the others with it.
void launch(Run &r) {
  int fd[2];
  if (pipe(fd) != 0) throw std::runtime_error("pipe");
  std::fflush(nullptr);
  r.start = std::chrono::steady_clock::now();
  r.pid = fork();
  if (r.pid < 0) throw std::runtime_error("fork");
  if (r.pid == 0) {
    close(fd[0]);
    std::string error;
    try {
      r.test->fn();
    } catch (const std::exception &e) {
      error = e.what();
      if (error.empty()) error = "exception";
    }
    if (write(fd[1], error.data(), error.size()) < 0) std::exit(2);
    close(fd[1]);
    std::exit(error.empty() ? 0 : 1);
  }
  close(fd[1]);
  r.pipe = fd[0];
}

void collect(Run &r, int status) {
  char buf[512];
  for (ssize_t n; (n = read(r.pipe, buf, sizeof(buf))) > 0;) r.error.append(buf, static_cast<size_t>(n));
  close(r.pipe);
  r.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - r.start).count();
  if (r.error.empty() && status != 0) r.error = "crashed (wait status " + std::to_string(status) + ")";
}

}  // namespace

int main(int argc, char **argv) {
  const std::string filter = argc > 1 ? argv[1] : "";
  std::vector<Run> runs;
  for (const Test &t : tests) {
    if (std::string(t.name).find(filter) != std::string::npos) runs.push_back({&t, -1, -1, {}, 0, ""});
  }
  const size_t jobs = std::max(1u, std::thread::hardware_concurrency());
  size_t next = 0, active = 0;
  while (next < runs.size() || active > 0) {
    while (next < runs.size() && active < jobs) {
      launch(runs[next++]);
      active++;
    }
    int status = 0;
    const pid_t pid = wait(&status);
    for (Run &r : runs) {
      if (r.pid == pid) collect(r, status);
    }
    active--;
  }

  int failed = 0, bugs = 0;
  for (Run &r : runs) {
    const char *result = r.error.empty() ? "[PASS]" : "[FAIL]";
    const bool crashed = r.error.rfind("crashed", 0) == 0;
    if (r.test->known_bug != nullptr && !crashed) {
      if (r.error.empty()) {
        result = "[FAIL]";
        r.error = "known bug no longer reproduces: turn it into a SIM_TEST";
      } else {
        result = "[BUG ]";
        r.error = std::string(r.test->known_bug) + "\n       " + r.error;
        bugs++;
      }
    }
    if (std::strcmp(result, "[FAIL]") == 0) failed++;
    std::printf("%s %-66s %5.1f s\n", result, r.test->name, r.seconds);
    if (!r.error.empty()) std::printf("       %s\n", r.error.c_str());
  }
  const int count = static_cast<int>(runs.size());
  std::printf("\n%d simulation tests: %d passed, %d known bugs, %d failed\n", count, count - failed - bugs, bugs, failed);
  return failed == 0 && count > 0 ? 0 : 1;
}
