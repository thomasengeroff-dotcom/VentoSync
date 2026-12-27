# Contributing to VentoSync

Thanks for your interest in VentoSync! Bug reports, measurements from real devices, documentation fixes and code
contributions are all welcome. This guide explains how to get a change merged quickly.

> 🇩🇪 Issues und Diskussionen dürfen gerne auf Deutsch sein. Code-Kommentare und Entwickler-Doku sind Englisch,
> Home-Assistant-Entitäten und UI-Texte bleiben Deutsch (siehe [Language policy](#language-policy)).

## Ways to contribute

- **Report a bug** — use the [bug report form](https://github.com/thomasengeroff-dotcom/VentoSync/issues/new/choose).
  Always state the firmware version, the firmware variant and the PCB revision, and attach a log excerpt.
- **Suggest a feature** — use the feature request form and describe the problem first, then your idea.
- **Hardware questions** (PCB, wiring, sensor boards, fan types) — use the hardware question form.
- **Interest in the PCB** — it is currently not for sale; use the [interest form](https://github.com/thomasengeroff-dotcom/VentoSync/issues/new?template=pcb_interest.yml) to tell us about your interest.
- **Security issues** — do **not** open a public issue, see [SECURITY.md](SECURITY.md).
- **Pull requests** — for anything larger than a small fix, please open an issue first so we can agree on the approach.

> [!CAUTION]
> The PCB is connected to **230 V mains**. Installation must only be done by a qualified electrician. Never test
> changes on an open, mains-powered unit.

## Development setup

```bash
# Python 3.12–3.15, ESPHome pinned to the CI version (ESPHOME_VERSION in .github/workflows/build.yaml)
python3 -m venv venv
source venv/bin/activate
pip install esphome==2026.12.2

# Secrets: copy the template and fill in your own values (secrets.yaml is gitignored)
cp secrets_example.yaml secrets.yaml
```

Details: [Building the Firmware & Development](documentation/en/en_build-from-source.md#-development-environment-linux-venv--esphome-cli).

## Before you open a pull request

1. **Unit tests pass** — run from the repository root (identical to CI):

   ```bash
   g++ -std=c++17 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer \
       -o simple_test tests/simple_test_runner.cpp \
       components/ventilation_logic/ventilation_logic.cpp \
       components/ventilation_group/ventilation_state_machine.cpp \
       -Icomponents && ./simple_test && rm -f simple_test
   ```

   Changes to `components/helpers/`, `components/ventilation_group/`, `components/wrg_dashboard/` or the YAML wiring also
   need the device simulation (`./tests/device_sim/run.sh`), and changes to the dashboard page
   `node --test tests/dashboard/page.test.mjs` afterwards. CI fails below 90 % coverage. Details: [tests/README.md](tests/README.md).

2. **YAML validates** for the variants you touched, e.g. `esphome config ventosync.yaml`.
3. **Consistency check passes**: `python3 .github/scripts/ci_config.py check`.
4. **Dashboard classes changed** → run `components/wrg_dashboard/tailwind/build_css.sh` and commit `dashboard.css`.
5. **Behaviour, entities or configuration changed** → update `CHANGELOG.md`, both READMEs (`Readme.md`,
   `Readme_de.md`) and the matching guides in `documentation/en/` **and** `documentation/de/`.
6. **Never commit** `secrets.yaml`, build artifacts (`.esphome/`, `simple_test`, `build.log`), backups or a local
   `version.json` bump created by `esphome compile` / `upload_all.sh`.

The full rule set for the code base (architecture, ESP-NOW protocol rules, pitfalls) is in [CLAUDE.md](CLAUDE.md).

## Versioning and releases

Every merge into `master` publishes a firmware release, so the version is managed per pull request:

- **Firmware or behaviour change** → bump `version.json` once per PR and add the matching top entry
  `## [x.y.z] - YYYY-MM-DD` to `CHANGELOG.md` ([Keep a Changelog](https://keepachangelog.com/en/1.0.0/) format).
- **Docs, CI or tooling only** → the maintainer labels the PR `no-release`; leave `version.json` and the CHANGELOG
  headings untouched.
- The required *Version Guard* check enforces this (`python3 .github/scripts/check_version.py` runs it locally).

## ESP-NOW protocol changes

Changing `VentilationPacket` (`components/ventilation_group/ventilation_packet.h`) breaks compatibility between
devices: bump `PROTOCOL_VERSION`, keep the size `static_assert`, extend `ventosync::packet::parse()` and its unit
tests, and note in the CHANGELOG that **all devices of a room must be flashed**. Details in
[CLAUDE.md](CLAUDE.md#esp-now-protocol--cluster-synchronization).

## Coding guidelines (short version)

- Pure, hardware-independent logic goes to `components/ventilation_logic/` and gets a unit test in
  `tests/simple_test_runner.cpp`; `components/helpers/` is tested by the device simulation in
  `tests/device_sim/`, whose `device.cpp` repeats the YAML wiring: change it together with `packages/`.
- C++17, `static_cast<>` instead of C-style casts, `constexpr` for constants, `std::clamp` for bounds,
  wrap-safe `millis()` comparisons (`now - last < interval`).
- Never add a real sensor package without the matching `mock_*.yaml` for the variants without that sensor.
- A new firmware variant must be added to `.github/variants.json` and to the variant table in `CLAUDE.md`.
- Update the `Modified:` date in the header of every source file you touch.

## Language policy

- Code comments, commit messages and developer documentation: **English**.
- Home Assistant entity names, UI labels and user-facing strings: **German**.
- User documentation exists in both languages (`documentation/en/`, `documentation/de/`) — keep them in sync.

## Commit messages and pull requests

- Use [Conventional Commits](https://www.conventionalcommits.org/) style: `feat(dashboard): …`, `fix(espnow): …`,
  `docs: …`, `chore: …`; a version bump is a separate commit `chore: bump version to x.y.z`.
- Fill in the pull request template; keep one topic per pull request.

## License

By contributing you agree that your contribution is licensed under the [GNU General Public License v3.0](LICENSE).
