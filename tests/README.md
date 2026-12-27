# VentoSync Logic Test Suite

This directory contains the automated testing environment for the VentoSync firmware. Since the ventilation control logic is complex (PID control, boost ventilation cycles, phase synchronization), we use a native C++ simulation environment to validate the core logic independently of the ESP32 hardware and the ESPHome framework.

| Tests | What | Command (from the repository root) |
|---|---|---|
| `simple_test_runner.cpp` | Pure logic, this page | see `CLAUDE.md`, *Commands* |
| [`device_sim/`](device_sim/README.md) | Complete devices: ESP-NOW, mode switching, Smart-Automatik, reboots, packet loss, LEDs, dashboard server | `./tests/device_sim/run.sh [name filter]` |
| `dashboard/` | The dashboard page in a real browser; run the simulation first, it writes the JSON answers | `node --test tests/dashboard/page.test.mjs` (needs Playwright) |
| `python/` | CI scripts, `version_bump.py`, build step of the dashboard page | `python3 -m unittest discover tests/python` (needs ESPHome for the last part) |

`./tests/coverage.sh` reports the coverage of the first two and fails below 90 % of the lines; the page tests fail below
90 % of the page's script. A high percentage alone proves little: expected values come from the guides in
`documentation/`, not from the code under test.

## Architecture

The logic under test is free of ESPHome dependencies, so no ESPHome mocks are needed:
- **`simple_test_runner.cpp`**: The central test runner with all test functions and a small assertion macro (`TEST_ASSERT`).
- **Logic Integration**: The actual C++ sources of `components/ventilation_logic/` and the pure parts of `components/ventilation_group/` are compiled directly into the test runner. `components/helpers/` is only compiled by ESPHome and not covered. This ensures we are testing the exact code that runs on the microcontroller.
- **State Simulation**: The tests pass simulated timestamps and sensor values to the functions to verify the behavior of the state machines.

## Running Tests

### Prerequisites
- An installed C++ compiler (GCC/g++).
- For Windows, MinGW is recommended.

### Windows (Quick Start)
Simply run the batch file:
```cmd
run_tests.bat
```
This file compiles the runner and executes it. The path to `g++` is hard-coded at the top of the file (`GPP`) — adapt it to your installation.

### Linux / macOS
Use the following command in the `tests/` directory:
```bash
g++ -std=c++17 -static -I../components/helpers -I../components/ventilation_logic -I../components/ventilation_group -o test_runner.exe simple_test_runner.cpp ../components/ventilation_logic/ventilation_logic.cpp ../components/ventilation_group/ventilation_state_machine.cpp && ./test_runner.exe
```

## Test Coverage

Currently, the following scenarios are automatically verified:

1.  **IAQ Classification**: Validation of CO2 classification (ppm -> text status).
2.  **WRG Efficiency**: Verification of efficiency calculation based on room, intake, and exhaust temperatures.
3.  **Fan Logic**: Testing the PWM mapping function (level 1-10) and bidirectional motor control (50% stop threshold).
4.  **Mode OFF**: Ensuring the fan safely remains at 50% PWM (hardware stop) in the OFF state.
5.  **Ventilation Timer**: Validation of the cross-ventilation (`Durchlüften`) timer: continuous operation for 0, fallback to heat recovery on expiry.
6.  **Sync Time (ESP-NOW)**: Verification of cycle synchronization between Master and Slaves.
7.  **Boost Ventilation Cycle**: 15 min burst / 105 min pause and the direction inversion of the second burst (one-way bursts and Master schedule sync: T-7t).
8.  **Phase Logic**: Correct calculation of rotation direction based on Phase A/B assignment.
9.  **Smart Climate Control (HVAC Coordinator)**: T-7a–T-7j — disabled transparency, standby, throttled profile (CO2-only, level cap, ECO lock), CO2 emergency hysteresis, emergency margin guard, AC release debounce, fail-safe unknown AC state, suspension without CO2, mold guard, latch reset.
10. **Room-wide fusion & Smart Climate Control inputs**: T-7k–T-7t — room CO2 / demand / humidity fusion (freshness, no feedback loop), AC state sources (HA push expiry, API link, peer flag), configuration ranges and fusion window, Smart-Automatik level mapping that always enforces the level window (HVAC cap regression), window state (T-7q) and room-wide radar presence hold (T-7r), held readings for unmeasurable NTCs in continuous ventilation (T-7s), Stoßlüftung one-way bursts and schedule alignment incl. rebooted slave and `millis()` wrap (T-7t).
11. **Frost protection**: T-8n — temperature stages with hysteresis and hold time, direction swap in `Durchlüften` and its synchronization, shortened Stoßlüftung burst, Automatik-Status text.
12. **CO2 intensive ventilation**: T-8o — start delay and level condition, target, maximum duration, pause, manual abort, air conditioner, sensor loss, window, second sensor in the room, `millis()` wrap, packet fields and Automatik-Status text.
13. **Fan speed monitoring**: T-8r — standstill, too slow, failure in one direction, settling and ramps, all-clear, unusable readings, `millis()` overflow.
14. **Humidity warning**: T-8s — two-hour delay, noise and gaps, release, earlier threshold in the cold, one message per day, advice texts, `millis()` overflow.

## Adding New Tests

To add a new test case:
1.  Create a new function `bool test_feature()` in `simple_test_runner.cpp`.
2.  Build the input values (structs, timestamps) that describe the state.
3.  Call the logic function to be tested.
4.  Verify the result with `TEST_ASSERT(result == expected);` and end with `return true;`.
5.  Register the function in the `main()` block of the runner.

---
> [!TIP]
> Tests should be run before every major release or refactoring of `ventilation_logic` or `ventilation_group` to prevent regression errors.
