#!/usr/bin/env python3
# ==========================================================================
# VentoSync HRV – CI configuration helper
# https://github.com/thomasengeroff-dotcom/VentoSync
#
# Copyright (c) 2026 Thomas Engeroff
# SPDX-License-Identifier: GPL-3.0-or-later
#
# File:        .github/scripts/ci_config.py
# Description: Single source for the firmware variant list (.github/variants.json)
#              and consistency checks between YAML and C++ defaults.
# Created:     2026-10-18
# Modified:    2026-12-31
# ==========================================================================
"""CI configuration helper (dependency-free, Python >= 3.8).

Subcommands (run from the repository root):

  matrix [--pr]   Print the build matrix as JSON (``include`` list). ``--pr``
                  limits it to the variants with ``"pr": true``. With
                  ``GITHUB_OUTPUT`` set, also writes ``matrix=<json>`` there.
  list            Print the YAML file of every variant (one per line).
  generate        Create the generated variant files (e.g. the MQTT variant), with
                  their own name as firmware_variant (own OTA manifest).
  check           Consistency checks, exit code 1 on any error:
                    - every ventosync*.yaml in the root is listed (and vice versa),
                    - name == firmware_variant substitution of the variant
                      (generated variants: of the file `generate` creates),
                    - every variant has a row in the CLAUDE.md variant table,
                    - generated variant files are not tracked by git,
                    - every variant states its entry in the web installer
                      (``installer``: board and texts, or false),
                    - default_* / hvac_default_* substitutions in
                      packages/base/ventosync_core.yaml equal the C++
                      constants (defaults.h, hvac_coordinator.h, fan_profile.h, ...),
                    - every room-wide setting of room_settings.h names an
                      existing YAML entity, and the range of every NUMBER entry
                      equals that entity's min_value / max_value,
                    - every on_boot in packages/ is a list (a mapping would
                      replace the on_boot blocks of all other packages).

``upload_all.sh`` is intentionally not generated: it only lists the devices
the maintainer updates manually.
"""

from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
VARIANTS_FILE = ROOT / ".github" / "variants.json"
CORE_YAML = ROOT / "packages" / "base" / "ventosync_core.yaml"
COMMON_YAML = ROOT / "packages" / "base" / "esp32c6_common.yaml"
CLAUDE_MD = ROOT / "CLAUDE.md"

# YAML substitution -> (C++ header, constant name)
DEFAULTS = {
    "default_auto_min_fan_level": ("components/ventilation_logic/defaults.h", "AUTO_MIN_FAN_LEVEL"),
    "default_auto_max_fan_level": ("components/ventilation_logic/defaults.h", "AUTO_MAX_FAN_LEVEL"),
    "default_auto_co2_threshold": ("components/ventilation_logic/defaults.h", "AUTO_CO2_THRESHOLD_PPM"),
    "default_auto_humidity_threshold": ("components/ventilation_logic/defaults.h", "AUTO_HUMIDITY_THRESHOLD_PCT"),
    "default_led_max_brightness": ("components/ventilation_logic/defaults.h", "LED_MAX_BRIGHTNESS_PCT"),
    "default_vacation_mode_index": ("components/ventilation_logic/defaults.h", "VACATION_MODE_INDEX"),
    "default_vacation_level": ("components/ventilation_logic/defaults.h", "VACATION_LEVEL"),
    "default_summer_cooling_threshold": ("components/ventilation_logic/summer_bypass.h", "DEFAULT_THRESHOLD_C"),
    "default_auto_override_duration": ("components/ventilation_logic/level_override.h", "DEFAULT_DURATION_MIN"),
    "default_humidity_alarm": ("components/ventilation_logic/humidity_alarm.h", "DEFAULT_THRESHOLD_PCT"),
    "default_co2_boost_start": ("components/ventilation_logic/co2_boost.h", "DEFAULT_START_PPM"),
    "default_co2_boost_target": ("components/ventilation_logic/co2_boost.h", "DEFAULT_TARGET_PPM"),
    "default_co2_boost_duration": ("components/ventilation_logic/co2_boost.h", "DEFAULT_MAX_DURATION_MIN"),
    "default_night_level": ("components/ventilation_logic/night_mode.h", "DEFAULT_MAX_LEVEL"),
    "default_night_start": ("components/ventilation_logic/night_mode.h", "DEFAULT_START_MIN"),
    "default_night_end": ("components/ventilation_logic/night_mode.h", "DEFAULT_END_MIN"),
    "default_fan_type": ("components/ventilation_logic/fan_profile.h", "DEFAULT_FAN_TYPE_INDEX"),
    "hvac_default_co2_threshold": ("components/ventilation_logic/hvac_coordinator.h", "DEFAULT_CO2_THRESHOLD_PPM"),
    "hvac_default_emergency_co2": ("components/ventilation_logic/hvac_coordinator.h", "DEFAULT_EMERGENCY_CO2_PPM"),
    "hvac_default_max_fan_level": ("components/ventilation_logic/hvac_coordinator.h", "DEFAULT_MAX_FAN_LEVEL"),
}


def load_variants() -> list[dict]:
    return json.loads(VARIANTS_FILE.read_text(encoding="utf-8"))["variants"]


def substitution(text: str, key: str) -> str | None:
    """Value of a top-level-ish ``key: "value"`` line (plain regex — the YAML
    uses ESPHome tags a plain YAML parser would reject)."""
    m = re.search(rf'^\s*{re.escape(key)}:\s*"?([^"#\n]+?)"?\s*(?:#.*)?$', text, re.MULTILINE)
    return m.group(1).strip() if m else None


def cpp_constant(path: Path, name: str) -> str | None:
    m = re.search(rf"constexpr\s+\w+\s+{re.escape(name)}\s*=\s*([-0-9.]+)f?\s*;", path.read_text(encoding="utf-8"))
    return m.group(1) if m else None


ROOM_SETTINGS_H = ROOT / "components" / "ventilation_logic" / "room_settings.h"
ROOM_SETTING_RE = re.compile(
    r'\{"(\w+)",\s*"(\w+)",\s*Kind::(NUMBER|SWITCH|SELECT|TIME),\s*\{(-?\d+),\s*(-?\d+)\}\}')


def room_settings() -> list[tuple[str, str, str, int, int]]:
    """Entries of ROOM_SETTINGS in room_settings.h: (key, yaml_id, kind, min, max)."""
    text = ROOM_SETTINGS_H.read_text(encoding="utf-8")
    body = text[text.index("ROOM_SETTINGS[] = {"):]
    body = body[:body.index("};")]
    return [(k, y, kind, int(lo), int(hi)) for k, y, kind, lo, hi in ROOM_SETTING_RE.findall(body)]


def yaml_entity_blocks() -> dict[str, str]:
    """YAML entity id -> text of its list item (``- platform: ...`` block),
    over all packages/**/*.yaml. Plain text scan, like substitution()."""
    blocks: dict[str, str] = {}
    for path in sorted((ROOT / "packages").rglob("*.yaml")):
        lines = path.read_text(encoding="utf-8").splitlines()
        for i, line in enumerate(lines):
            m = re.match(r"^(\s*)- platform:", line)
            if not m:
                continue
            indent = len(m.group(1))
            block = [line]
            for nxt in lines[i + 1:]:
                if nxt.strip() and len(nxt) - len(nxt.lstrip()) <= indent:
                    break
                block.append(nxt)
            text = "\n".join(block)
            ident = re.search(rf"^\s{{{indent + 2}}}id:\s*(\w+)", text, re.MULTILINE)
            if ident:
                blocks.setdefault(ident.group(1), text)
    return blocks


def check_room_settings(errors: list[str]) -> int:
    """room_settings.h <-> YAML sliders. Returns the number of entries."""
    entries = room_settings()
    if not entries:
        errors.append(f"{ROOM_SETTINGS_H.relative_to(ROOT)}: no ROOM_SETTINGS entries found")
        return 0
    blocks = yaml_entity_blocks()
    for key, yaml_id, kind, lo, hi in entries:
        block = blocks.get(yaml_id)
        if block is None:
            errors.append(f"room_settings.h: {key}: YAML entity '{yaml_id}' not found in packages/")
            continue
        if kind != "NUMBER":
            continue
        mn = re.search(r"^\s+min_value:\s*(-?[\d.]+)", block, re.MULTILINE)
        mx = re.search(r"^\s+max_value:\s*(-?[\d.]+)", block, re.MULTILINE)
        if not mn or not mx:
            errors.append(f"room_settings.h: {key}: '{yaml_id}' has no literal min_value / max_value")
        elif not (same_number(mn.group(1), str(lo)) and same_number(mx.group(1), str(hi))):
            errors.append(f"range mismatch: {key} = {lo}..{hi} (room_settings.h) vs "
                          f"{mn.group(1)}..{mx.group(1)} (YAML '{yaml_id}')")
    return len(entries)


def check_on_boot_lists(errors: list[str]) -> None:
    """ESPHome appends lists when merging packages, but a mapping replaces what
    the other packages defined: the SGP41 variants booted without
    init_core_system() until 1.7.1."""
    for path in sorted((ROOT / "packages").rglob("*.yaml")):
        text = path.read_text(encoding="utf-8")
        for m in re.finditer(r"^\s+on_boot:[^\S\n]*(?:#.*)?\n(?:\s*(?:#.*)?\n)*\s*(\S)", text, re.MULTILINE):
            if m.group(1) != "-":
                errors.append(f"{path.relative_to(ROOT)}: on_boot must be a list ('- priority: ...')")


def variant_table_files(markdown: str) -> set[str]:
    """YAML files in the first column of the CLAUDE.md variant table (the
    table whose header starts with ``| Variant YAML``) — prose mentions of a
    file elsewhere in CLAUDE.md do not count."""
    files: set[str] = set()
    in_table = False
    for line in markdown.splitlines():
        if line.startswith("| Variant YAML"):
            in_table = True
            continue
        if in_table:
            if not line.startswith("|"):
                break
            m = re.match(r"\|\s*`([^`]+\.yaml)`", line)
            if m:
                files.add(m.group(1))
    return files


def git_tracked(path: str) -> bool:
    """True if git tracks `path` (False when git is unavailable)."""
    try:
        res = subprocess.run(["git", "ls-files", "--error-unmatch", path], cwd=ROOT,
                             capture_output=True, check=False)
    except OSError:
        return False
    return res.returncode == 0


def same_number(a: str, b: str) -> bool:
    try:
        return float(a) == float(b)
    except ValueError:
        return False


def cmd_matrix(pr_only: bool) -> int:
    include = []
    for v in load_variants():
        if pr_only and not v.get("pr", False):
            continue
        entry = {"yaml": v["yaml"], "name": v["name"]}
        if "generate" in v:
            entry["generated"] = True
        include.append(entry)
    data = json.dumps(include, separators=(",", ":"))
    print(data)
    out = os.environ.get("GITHUB_OUTPUT")
    if out:
        with open(out, "a", encoding="utf-8") as f:
            f.write(f"matrix={data}\n")
    return 0


def cmd_list() -> int:
    for v in load_variants():
        print(v["yaml"])
    return 0


def generated_text(v: dict) -> str:
    """Content of a generated variant file. Raises ValueError unless the source
    has exactly one firmware_variant line to replace."""
    source = v["generate"]["from"]
    src = (ROOT / source).read_text(encoding="utf-8")
    src, count = re.subn(r'^([ \t]*firmware_variant:[ \t]*)"[^"\n]*"', lambda m: f'{m.group(1)}"{v["name"]}"',
                         src, flags=re.MULTILINE)
    if count != 1:
        raise ValueError(f'{v["yaml"]}: {source} needs exactly one firmware_variant: "..." line, found {count}')
    if not src.endswith("\n"):
        src += "\n"
    return src + v["generate"]["append"] + "\n"


def cmd_generate() -> int:
    for v in load_variants():
        gen = v.get("generate")
        if not gen:
            continue
        try:
            text = generated_text(v)
        except ValueError as err:
            print(f"::error::{err}")
            return 1
        (ROOT / v["yaml"]).write_text(text, encoding="utf-8")
        print(f"generated {v['yaml']} from {gen['from']}")
    return 0


def cmd_check() -> int:
    errors: list[str] = []
    variants = load_variants()

    names = [v["name"] for v in variants]
    files = [v["yaml"] for v in variants]
    for dup in {n for n in names if names.count(n) > 1}:
        errors.append(f"variants.json: duplicate name {dup}")
    if not any(v.get("pr") for v in variants):
        errors.append("variants.json: no variant is built on pull requests")

    generated = {v["yaml"] for v in variants if "generate" in v}
    in_repo = {p.name for p in ROOT.glob("ventosync*.yaml")} - generated
    for f in sorted(in_repo - set(files)):
        errors.append(f"{f} exists but is missing in .github/variants.json")
    for f in sorted(set(files) - in_repo - generated):
        errors.append(f"variants.json lists {f}, which does not exist")

    default_variant = substitution(COMMON_YAML.read_text(encoding="utf-8"), "firmware_variant")
    table = variant_table_files(CLAUDE_MD.read_text(encoding="utf-8"))
    if not table:
        errors.append("CLAUDE.md: variant table ('| Variant YAML ...') not found")
    for v in variants:
        installer = v.get("installer")
        if installer is not False and not (isinstance(installer, dict) and installer.get("board") in ("v1", "v2")
                                           and installer.get("de") and installer.get("en")):
            errors.append(f"variants.json: {v['name']}: installer needs board (v1 / v2), de and en, or false")
        if "generate" in v:
            if not (ROOT / v["generate"]["from"]).exists():
                errors.append(f"{v['yaml']}: generate.from {v['generate']['from']} does not exist")
            else:
                try:
                    fw = substitution(generated_text(v), "firmware_variant")
                    if fw != v["name"]:
                        errors.append(f"{v['yaml']}: firmware_variant '{fw}' != variants.json name '{v['name']}'")
                except ValueError as err:
                    errors.append(str(err))
            if git_tracked(v["yaml"]):
                errors.append(f"{v['yaml']} is generated by ci_config.py but tracked by git — remove it")
            continue
        path = ROOT / v["yaml"]
        if not path.exists():
            continue
        fw = substitution(path.read_text(encoding="utf-8"), "firmware_variant") or default_variant
        if fw != v["name"]:
            errors.append(f"{v['yaml']}: firmware_variant '{fw}' != variants.json name '{v['name']}'")
        if v["yaml"] not in table:
            errors.append(f"{v['yaml']} is missing in the CLAUDE.md variant table")

    core = CORE_YAML.read_text(encoding="utf-8")
    for key, (header, const) in DEFAULTS.items():
        yaml_val = substitution(core, key)
        cpp_val = cpp_constant(ROOT / header, const)
        if yaml_val is None:
            errors.append(f"{CORE_YAML.relative_to(ROOT)}: substitution {key} not found")
        elif cpp_val is None:
            errors.append(f"{header}: constant {const} not found")
        elif not same_number(yaml_val, cpp_val):
            errors.append(f"default mismatch: {key} = {yaml_val} (YAML) vs {const} = {cpp_val} ({header})")

    n_room = check_room_settings(errors)
    check_on_boot_lists(errors)

    for e in errors:
        print(f"::error::{e}")
    if not errors:
        print(f"OK: {len(variants)} variants, {len(DEFAULTS)} defaults, {n_room} room-wide settings consistent")
    return 1 if errors else 0


def main(argv: list[str]) -> int:
    if not argv:
        print(__doc__)
        return 2
    cmd, args = argv[0], argv[1:]
    if cmd == "matrix":
        return cmd_matrix("--pr" in args)
    if cmd == "list":
        return cmd_list()
    if cmd == "generate":
        return cmd_generate()
    if cmd == "check":
        return cmd_check()
    print(f"unknown command: {cmd}", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
