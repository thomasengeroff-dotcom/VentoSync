// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        room_key.h
// Description: User-defined ESP-NOW room key ("Raumschlüssel"): passphrase
//              rules, key derivation and the NVS record (pure C++).
// Author:      Thomas Engeroff
// Created:     2026-12-26
// Modified:    2026-12-26
// ==========================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>

#include "espnow_auth.h"

/// @file room_key.h
/// @brief Replaces the ESP-NOW key compiled into the firmware at runtime.
///
/// Release binaries carry one key for everyone (repository secret ESPNOW_KEY),
/// so units of two households with the same floor / room IDs would control each
/// other. A passphrase entered in the setup wizard replaces that key; it must be
/// the same on every device of a room. Only the derived key is stored.
namespace ventosync {
namespace room_key {

/// Passphrase length in bytes. The maximum equals the longest value POST /set
/// accepts and the max_length of the YAML text entity `room_key_text`.
constexpr size_t MIN_LENGTH = 12;
constexpr size_t MAX_LENGTH = 32;

/// Same derivation as espnow_auth_key_hex() in ventilation_group/__init__.py: a
/// self-built device with this passphrase as `espnow_key` secret (16+
/// characters) joins the room without entering anything.
inline espnow_auth::Key derive(const std::string &passphrase) {
  static constexpr char DOMAIN_PREFIX[] = "VentoSync ESP-NOW auth v1:";
  espnow_auth::Sha256 sha;
  sha.update(reinterpret_cast<const uint8_t *>(DOMAIN_PREFIX), sizeof(DOMAIN_PREFIX) - 1);
  sha.update(reinterpret_cast<const uint8_t *>(passphrase.data()), passphrase.size());
  espnow_auth::Digest digest{};
  sha.finish(digest);
  return digest;
}

inline bool is_valid(const std::string &passphrase) {
  return passphrase.size() >= MIN_LENGTH && passphrase.size() <= MAX_LENGTH;
}

/// NVS record. `active` = 0: the firmware's key is used.
struct Stored {
  uint32_t active{0};
  espnow_auth::Key key{};
};
static_assert(std::is_trivially_copyable<Stored>::value, "Stored is written to NVS as raw bytes");
static_assert(sizeof(Stored) == 4 + espnow_auth::KEY_SIZE, "Stored must not contain padding");

}  // namespace room_key
}  // namespace ventosync
