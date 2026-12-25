# ESP-NOW device simulation

Runs several complete VentoSync devices in one process and lets them talk over a simulated
ESP-NOW radio. Everything in `components/helpers/`, `components/ventilation_group/` and
`components/ventilation_logic/` is the real firmware code; only ESPHome and ESP-IDF are replaced.

```bash
./tests/device_sim/run.sh                 # build (ASan/UBSan) and run all tests, ~30 s
./tests/device_sim/run.sh mode_           # only tests whose name contains "mode_"
./tests/coverage.sh                       # coverage of unit tests + simulation (needs gcovr)
```

| File | Content |
|---|---|
| `espnow_tests.cpp` | The tests: pairing, mode switching, direction, timers, level, settings, loss, outages, window, vacation, forged frames |
| `sim.h` | `World` (clock, radio, packet loss, cut links), `Node` (NVS, MAC, power, clock error), test macros |
| `device.cpp` | Stands in for the generated `main.cpp`: entities, codegen setters, boot sequence, intervals, set actions |
| `fakes/fake_esphome.h` | Minimal ESPHome / ESP-IDF classes |
| `device_api.h` | Interface between a test and a device |

**How it works:** the device is a shared library. Every power-on loads a fresh copy, so each device
has its own `inline` globals and function-local `static`s, and a reboot really clears the RAM while the
NVS of the `Node` survives.

**Limits:** `device.cpp` repeats the wiring of `packages/` by hand; when a lambda, interval or codegen
setter changes there, change it here too. The PID is only its proportional part, the radio latency is
one step (50 ms), and Wi-Fi channels are not modelled. The simulation does not replace a test on hardware
(`tests/hardware_test_guide.md`).

## Known bugs

`SIM_KNOWN_BUG(name, "text")` describes the wanted behaviour of something the firmware does not do yet.
It is reported as `[BUG ]` and does not fail the run. Once the firmware is fixed the test passes, the run
fails, and the macro has to be changed to `SIM_TEST`.
