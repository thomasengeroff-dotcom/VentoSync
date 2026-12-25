// ==========================================================================
// VentoSync HRV – ESPHome Custom Component
// https://github.com/thomasengeroff-dotcom/VentoSync
//
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        sim.h
// Description: Simulated radio room: several devices, clock, packet loss, NVS, reboots.
// Author:      Thomas Engeroff
// Created:     2026-12-25
// Modified:    2026-12-25
// ==========================================================================
#pragma once

#include <dlfcn.h>
#include <unistd.h>

#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>

#include "device_api.h"

namespace sim {

/// Build directory with device.so and tmp/, fixed by run.sh at compile time: a library
/// path from the command line would let the caller load any code.
constexpr const char *OUT_DIR = SIM_OUT_DIR;

constexpr uint64_t SECOND = 1000, MINUTE = 60 * SECOND, HOUR = 60 * MINUTE;
constexpr Mac BROADCAST = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

struct Frame {
  uint64_t at;
  Mac src, dest;
  Bytes data;
  std::function<void(int)> ack;
  uint64_t sender_boot;
};

class World;

/// One unit on the wall: keeps its NVS and MAC, loses everything else on a reboot.
class Node final : public Host {
 public:
  Node(World &world, uint8_t number, std::string key) : key_(std::move(key)), world_(world), number_(number) {}

  void power_on(uint32_t uptime = 0, int reset_reason = 1 /* ESP_RST_POWERON */);
  void power_off() { device_ = nullptr; }
  void reboot() { power_off(); power_on(); }
  bool powered() const { return device_ != nullptr; }
  Device *operator->() { return device_; }
  Snapshot state() { return device_->snapshot(); }
  bool logged(const std::string &text) const {
    return std::any_of(log_.begin(), log_.end(), [&](const auto &l) { return l.find(text) != std::string::npos; });
  }
  void clear_log() { log_.clear(); }
  const std::vector<std::string> &log_lines() const { return log_; }

  // Host
  uint32_t millis() override;
  uint32_t random() override;
  Mac mac() override { return {0x40, 0x4C, 0xCA, 0x00, 0x00, number_}; }
  int reset_reason() override { return reset_reason_; }
  void restart() override { restart_requested = true; }
  void radio_send(const Mac &dest, const Bytes &frame, std::function<void(int)> ack) override;
  bool nvs_load(const std::string &key, Bytes &value) override {
    const auto it = nvs.find(key);
    if (it == nvs.end()) return false;
    value = it->second;
    return true;
  }
  void nvs_save(const std::string &key, const Bytes &value) override { nvs[key] = value; }
  void log(char level, const char *tag, const std::string &text) override {
    if (level != 'D' && level != 'V') log_.push_back(std::string(1, level) + " [" + tag + "] " + text);
  }

  std::map<std::string, Bytes> nvs;
  double clock_error_ppm = 0;  ///< Crystal deviation
  bool restart_requested = false;
  Sensors sensors;
  uint64_t booted_at = 0;

 private:
  Device *device_ = nullptr;
  std::string key_;
  World &world_;
  uint8_t number_;
  uint32_t uptime_offset_ = 0;
  int reset_reason_ = 1;
  std::vector<std::string> log_;
};

class World {
 public:
  explicit World(uint32_t seed = 1) : rng(seed) {}

  /// Adds a configured unit (as after the setup wizard); it is still switched off.
  Node &add(int device_id, bool phase_a, int room = 1, int floor = 1, const std::string &key = ROOM_KEY_HEX) {
    nodes.push_back(std::make_unique<Node>(*this, static_cast<uint8_t>(nodes.size() + 1), key));
    Node &n = *nodes.back();
    auto number = [&n](const char *id, float v) {
      const auto *p = reinterpret_cast<const uint8_t *>(&v);
      n.nvs[std::string("number.") + id] = Bytes(p, p + sizeof(v));
    };
    number("config_device_id", static_cast<float>(device_id));
    number("config_room_id", static_cast<float>(room));
    number("config_floor_id", static_cast<float>(floor));
    const int phase_b = phase_a ? 0 : 1;
    const auto *p = reinterpret_cast<const uint8_t *>(&phase_b);
    n.nvs["config_phase"] = Bytes(p, p + sizeof(phase_b));
    return n;
  }

  void run(uint64_t ms) {
    const uint64_t end = now + ms;
    while (now < end) step();
  }
  /// Runs until the condition holds; false after the time limit.
  bool run_until(uint64_t limit, const std::function<bool()> &condition) {
    const uint64_t end = now + limit;
    while (now < end) {
      if (condition()) return true;
      step();
    }
    return condition();
  }

  void step() {
    now += step_ms;
    std::vector<Frame> due;
    std::swap(due, air);
    for (auto &f : due) deliver(f);
    for (auto &n : nodes) {
      if (n->powered()) (*n)->tick();
    }
  }

  Node *find(const Mac &mac) {
    for (auto &n : nodes) if (n->mac() == mac) return n.get();
    return nullptr;
  }
  /// Cuts or restores the radio link between two units (both directions).
  void link(Node &a, Node &b, bool up) {
    const std::pair<Mac, Mac> key = std::minmax({a.mac(), b.mac()});
    if (up) cut_.erase(key); else cut_.insert(key);
  }

  uint64_t now = 0;
  uint64_t step_ms = 50;       ///< Main loop period and radio latency; larger for runs over days
  bool record = true;          ///< Keep every frame in `sniffed`
  std::vector<std::unique_ptr<Node>> nodes;
  std::vector<Frame> air;
  std::vector<Frame> sniffed;  ///< Every frame sent (an attacker's recording)
  double loss = 0.0;           ///< Probability per frame and receiver
  std::mt19937 rng;

 private:
  void deliver(Frame &f) {
    Node *sender = find(f.src);
    const bool broadcast = f.dest == BROADCAST;
    bool received = false;
    for (auto &n : nodes) {
      if (n.get() == sender || !n->powered() || (!broadcast && n->mac() != f.dest)) continue;
      if (sender != nullptr && cut_.count(std::minmax({sender->mac(), n->mac()}))) continue;
      if (std::uniform_real_distribution<>(0, 1)(rng) < loss) continue;
      received = true;
      (*n)->receive(f.src, f.data, broadcast);
    }
    // The callback belongs to the boot that sent the frame. Broadcasts have no ACK.
    if (f.ack && sender != nullptr && sender->powered() && sender->booted_at == f.sender_boot)
      f.ack(broadcast || received ? 0 : -1);
  }

  std::set<std::pair<Mac, Mac>> cut_;
};

inline void Node::power_on(uint32_t uptime, int reset_reason) {
  static int copies = 0;
  uptime_offset_ = uptime;
  reset_reason_ = reset_reason;
  booted_at = world_.now;
  restart_requested = false;
  // A private copy of the library = fresh RAM. It stays loaded until the process ends.
  const std::string path = std::string(OUT_DIR) + "/tmp/device" + std::to_string(getpid()) + "_" + std::to_string(++copies) + ".so";
  std::filesystem::copy_file(std::string(OUT_DIR) + "/device.so", path, std::filesystem::copy_options::overwrite_existing);
  void *lib = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (lib == nullptr) throw std::runtime_error(dlerror());
  std::filesystem::remove(path);
  device_ = reinterpret_cast<CreateFn>(dlsym(lib, "create_device"))(this, key_.c_str());
  device_->set_sensors(sensors);
  device_->set_wifi(true);
  device_->set_api(true);
  device_->boot();
}

inline uint32_t Node::millis() {
  const double up = static_cast<double>(world_.now - booted_at) * (1.0 + clock_error_ppm / 1e6);
  return static_cast<uint32_t>(static_cast<uint64_t>(up) + uptime_offset_);
}
inline uint32_t Node::random() { return static_cast<uint32_t>(world_.rng()); }
inline void Node::radio_send(const Mac &dest, const Bytes &frame, std::function<void(int)> ack) {
  Frame f{world_.now, mac(), dest, frame, std::move(ack), booted_at};
  if (world_.record) {
    world_.sniffed.push_back(f);
    world_.sniffed.back().ack = nullptr;
  }
  world_.air.push_back(std::move(f));
}

// --- Test framework ----------------------------------------------------------
struct Test {
  const char *name;
  void (*fn)();
  const char *known_bug;  ///< Set: the test describes the wanted behaviour and still fails.
};
inline std::vector<Test> tests;
struct Register {
  Register(const char *name, void (*fn)(), const char *known_bug = nullptr) { tests.push_back({name, fn, known_bug}); }
};
struct Failure : std::runtime_error {
  using std::runtime_error::runtime_error;
};
template<typename T> std::string show(const T &v) {
  std::ostringstream o;
  o << v;
  return o.str();
}

}  // namespace sim

#define SIM_TEST(name)                               \
  void name();                                       \
  static ::sim::Register register_##name(#name, name); \
  void name()

/// Wanted behaviour the firmware does not have yet. The run reports it as [BUG ] and
/// fails as soon as the test passes, so a fix has to turn it into a SIM_TEST.
#define SIM_KNOWN_BUG(name, text)                          \
  void name();                                             \
  static ::sim::Register register_##name(#name, name, text); \
  void name()

#define CHECK_MSG(cond, msg)                                                                        \
  do {                                                                                              \
    if (!(cond)) throw ::sim::Failure("line " + std::to_string(__LINE__) + ": " #cond " " + (msg)); \
  } while (0)
#define CHECK(cond) CHECK_MSG(cond, std::string())
#define CHECK_EQ(a, b)                                                                            \
  do {                                                                                            \
    const auto va = (a);                                                                          \
    const auto vb = (b);                                                                          \
    if (!(va == vb))                                                                              \
      throw ::sim::Failure("line " + std::to_string(__LINE__) + ": " #a " == " #b " (" +         \
                           ::sim::show(va) + " vs " + ::sim::show(vb) + ")");                     \
  } while (0)
