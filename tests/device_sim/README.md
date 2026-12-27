# Device simulation

Runs one or several complete VentoSync devices in one process and lets them talk over a simulated
ESP-NOW radio. Everything in `components/` is the real firmware code; only ESPHome and ESP-IDF are replaced.

```bash
./tests/device_sim/run.sh                 # build (ASan/UBSan) and run all tests
./tests/device_sim/run.sh mode_           # only tests whose name contains "mode_"
./tests/device_sim/run.sh auto_           # Smart-Automatik; web_ = dashboard server
./tests/coverage.sh                       # coverage of unit tests + simulation (needs gcovr), fails below 90 % of the lines
```

| File | Content |
|---|---|
| `espnow_tests.cpp` | Several devices: pairing, mode switching, direction, timers, level, settings, loss, outages, window, vacation, forged frames |
| `auto_tests.cpp` | Smart-Automatik: CO2 / humidity control, limits, room fusion, summer cooling, air conditioning, NOx, CO2 intensive ventilation, level override, windows, status text |
| `unit_tests.cpp` | One device: fan PWM, NTC filter, heat recovery, LEDs, buttons, setup, storage, health |
| `dashboard_tests.cpp` | Web dashboard server: pages, access rules, settings, `/state`, `/history`, `/log`, `/stream`; writes the JSON answers the page tests use |
| `room.h` | `Room`: master and slaves, booted and paired |
| `main.cpp` | Test runner (one process per test) |
| `sim.h` | `World` (clock, radio, packet loss, cut links), `Node` (NVS, MAC, power, clock error), test macros |
| `device.cpp` | Stands in for the generated `main.cpp`: entities, codegen setters, boot sequence, intervals, set actions |
| `fakes/fake_esphome.h` | Minimal ESPHome / ESP-IDF classes |
| `fakes/fake_web.h` | Web server, httpd and ArduinoJson |
| `device_api.h` | Interface between a test and a device |

**How it works:** the device is a shared library. Every power-on loads a fresh copy, so each device
has its own `inline` globals and function-local `static`s, and a reboot really clears the RAM while the
NVS of the `Node` survives.

**Limits:** `device.cpp` repeats the wiring of `packages/` by hand; when a lambda, interval or codegen
setter changes there, change it here too. The radio latency is one step (50 ms); Wi-Fi channels and threads are
not modelled (the web server's requests run between two loop passes). The simulation does not replace a test on hardware
(`tests/hardware_test_guide.md`).

## Known bugs

`SIM_KNOWN_BUG(name, "text")` describes the wanted behaviour of something the firmware does not do yet.
It is reported as `[BUG ]` and does not fail the run. Once the firmware is fixed the test passes, the run
fails, and the macro has to be changed to `SIM_TEST`.
