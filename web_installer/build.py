#!/usr/bin/env python3
# VentoSync HRV – https://github.com/thomasengeroff-dotcom/VentoSync
# Copyright (c) 2026 Thomas Engeroff
# SPDX-License-Identifier: GPL-3.0-or-later
#
# File:        web_installer/build.py
# Description: Builds the GitHub Pages site: start page (website/) and web installer with the binaries of a release.
# Created:     2026-12-26
# Modified:    2027-01-01
"""Builds the static site: the start page for new users and the web installer.

    python3 web_installer/build.py <firmware dir> <version> <ESP Web Tools dir> <output dir>

<firmware dir> holds the <variant>.factory.bin files of one release, <ESP Web Tools
dir> the dist/web folder of the npm package esp-web-tools. The variants and their
texts come from .github/variants.json (``installer``). The installer lives in
install/, the start page (website/) is the root. Its "../…" paths point to files of
the repository (screenshots, videos, PDFs): they are copied to media/ and rewritten,
so the page always shows the current ones and also works opened from the repository.

The binaries are copied into the site because browsers may not read the assets of a
GitHub release from another page (no CORS header).
"""

import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
VARIANTS_FILE = HERE.parent / ".github" / "variants.json"
WEBSITE = HERE.parent / "website"
REPO_FILE = re.compile(r"""(["'])\.\./([^"'#?]+)""")


def manifest(name: str, version: str) -> dict:
    """ESP Web Tools manifest: one merged image from address 0."""
    return {
        "name": "VentoSync",
        "version": version,
        "home_assistant_domain": "esphome",
        "new_install_prompt_erase": True,
        "builds": [{"chipFamily": "ESP32-C6", "parts": [{"path": f"{name}.factory.bin", "offset": 0}]}],
    }


def start_page(out: Path) -> list:
    """Copies website/ with the repository files it uses; returns the files that do not exist."""
    shutil.copytree(WEBSITE, out, dirs_exist_ok=True)
    missing = []
    for name in ("index.html", "app.js"):
        text = (WEBSITE / name).read_text(encoding="utf-8")
        for path in sorted({m[1] for m in REPO_FILE.findall(text)}):
            source, target = HERE.parent / path, out / "media" / path
            if not source.is_file():
                missing.append(path)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(source, target)
        (out / name).write_text(REPO_FILE.sub(r"\1media/\2", text), encoding="utf-8")
    return missing


def main(argv: list) -> int:
    if len(argv) != 4:
        print(__doc__)
        return 2
    firmware, version, tools, out = Path(argv[0]), argv[1].removeprefix("v"), Path(argv[2]), Path(argv[3])
    if not (tools / "install-button.js").is_file():
        print(f"::error::{tools}: install-button.js of ESP Web Tools not found")
        return 1

    offered = [v for v in json.loads(VARIANTS_FILE.read_text(encoding="utf-8"))["variants"] if v["installer"]]
    missing = [v["name"] for v in offered if not (firmware / f"{v['name']}.factory.bin").is_file()]
    if missing:
        print(f"::error::No factory.bin in release {version} for: {', '.join(missing)}")
        return 1

    site = out / "install"
    (site / "firmware").mkdir(parents=True)
    lost = start_page(out)
    if lost:
        print(f"::error::website/ uses files that do not exist: {', '.join(lost)}")
        return 1
    (out / ".nojekyll").touch()
    shutil.copy(HERE / "index.html", site)
    shutil.copytree(tools, site / "esp-web-tools")
    for v in offered:
        shutil.copy(firmware / f"{v['name']}.factory.bin", site / "firmware")
        (site / "firmware" / f"{v['name']}.json").write_text(json.dumps(manifest(v["name"], version), indent=2), encoding="utf-8")
    listing = {"version": version, "variants": [{"name": v["name"], **v["installer"]} for v in offered]}
    (site / "variants.json").write_text(json.dumps(listing, ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"Web installer for {version} with {len(offered)} variants: {site}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
