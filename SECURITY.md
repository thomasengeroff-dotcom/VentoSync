# Security Policy

## Supported versions

Only the **latest release** (see [Releases](https://github.com/thomasengeroff-dotcom/VentoSync/releases)) receives
fixes. Devices update over OTA, so please update before reporting an issue.

## Reporting a vulnerability

Please **do not open a public issue** for security problems. Report them privately via
[GitHub private vulnerability reporting](https://github.com/thomasengeroff-dotcom/VentoSync/security/advisories/new)
(*Security → Report a vulnerability*).

Please include the firmware version and variant, the affected component (e.g. ESP-NOW, web dashboard, OTA, API) and
steps to reproduce. You will get an answer within **7 days**. VentoSync is a hobby project maintained by one person,
so fixes are best effort; you will be credited in the CHANGELOG unless you prefer otherwise.

## Scope and known limitations

The following limitations are documented and by design; reports about them are welcome only if you see a practical
way to improve them:

- **The local network is trusted.** Release firmware has no API key of its own: the first Home Assistant that connects
  sets one per device. Firmware uploads from the local network (`ota: platform: esphome`) are accepted without a key.
  Your own build can use a fixed key instead ([OTA Security](documentation/en/en_installation-and-setup.md#-ota-security--api-key)).
- **The default ESP-NOW key is public.** It is compiled into the release firmware and can be extracted from it. Set
  your own room key on every device (setup wizard or web dashboard); it is sent to the device over plain HTTP.
- **ESP-NOW frames are authenticated, not encrypted** (HMAC-SHA256 with replay protection since protocol v13).
  Anyone within radio range can read the values, but cannot inject commands without the room key.
- **The local web dashboard has no login by default.** It accepts changes only via same-origin `POST` requests with
  a custom header (CSRF protection), but anyone in your local network can use it. Keep the devices in a trusted
  network or VLAN, or enable the `auth:` block under `web_server:` in your own build
  ([Web Dashboard Access](documentation/en/en_installation-and-setup.md#-web-dashboard-access-no-login-by-default)).

## Safety

The PCB is connected to **230 V mains**. Safety-relevant hardware issues (overheating, insulation, power supply)
can be reported publicly as a bug unless they reveal a way to attack other users' devices.
