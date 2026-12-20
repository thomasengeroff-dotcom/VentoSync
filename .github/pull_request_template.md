## Summary

<!-- What does this PR change and why? Link the issue: "Fixes #123". -->

## Type

- [ ] Firmware / behaviour change (release: `version.json` bumped + top `CHANGELOG.md` entry)
- [ ] Docs, CI or tooling only (label `no-release`, no version bump)

## Tested on

<!-- Variant(s), PCB revision, fan type, number of devices in the room — or "unit tests only". -->

## Checklist

- [ ] Unit tests pass (command in [CONTRIBUTING.md](../CONTRIBUTING.md#before-you-open-a-pull-request))
- [ ] `esphome config <variant>.yaml` validates for the affected variants (YAML changed)
- [ ] `python3 .github/scripts/ci_config.py check` passes
- [ ] Behaviour / entities / configuration changed → `CHANGELOG.md`, `Readme.md`, `Readme_de.md`, `documentation/en/` **and** `documentation/de/` updated
- [ ] `VentilationPacket` changed → `PROTOCOL_VERSION` bumped, size assert kept, CHANGELOG says all devices of a room must be flashed
- [ ] Dashboard classes changed → `dashboard.css` rebuilt and committed
- [ ] `Modified:` date updated in the header of every touched source file
- [ ] No secrets, build artifacts, backups or local `version.json` bumps committed
