# VentoSync HRV – https://github.com/thomasengeroff-dotcom/VentoSync
# Copyright (c) 2026 Thomas Engeroff
# SPDX-License-Identifier: GPL-3.0-or-later
#
# File:        test_scripts.py
# Description: Tests of the CI scripts, version_bump.py and the dashboard's build step.
# Created:     2026-12-26
# Modified:    2027-01-01
"""Run from the repository root: python3 -m unittest discover tests/python

The git commands run against real throw-away repositories."""

import contextlib
import gzip
import importlib.util
import io
import json
import os
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
import textwrap
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
HAS_ESPHOME = importlib.util.find_spec("esphome") is not None


def load(path: str):
    spec = importlib.util.spec_from_file_location(Path(path).stem, ROOT / path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def git(cwd: Path, *args: str) -> str:
    config = ["-c", "user.name=t", "-c", "user.email=t@example.invalid", "-c", "commit.gpgsign=false"]
    return subprocess.run(["git", *config, *args], cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()


class InTempDir(unittest.TestCase):
    """Runs in an empty directory; self.run_main() captures output and exit code."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = Path(tmp.name)
        self.addCleanup(os.chdir, os.getcwd())
        os.chdir(self.dir)

    def write(self, name: str, text: str) -> None:
        path = Path(name)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def run_main(self, main, *argv: str, env: dict | None = None):
        out = io.StringIO()
        clean = {k: v for k, v in os.environ.items() if not k.startswith("GITHUB_")}
        with mock.patch.object(sys, "argv", ["script", *argv]), contextlib.redirect_stdout(out), \
                mock.patch.dict(os.environ, {**clean, **(env or {})}, clear=True):
            code = main()
        return code, out.getvalue()


class GitRepo(InTempDir):
    """A clone whose origin has version 1.2.3 (tag v1.2.3) on master."""

    def setUp(self):
        super().setUp()
        git(self.dir, "init", "-q", "--bare", "-b", "master", "origin.git")
        git(self.dir, "clone", "-q", "origin.git", "work")
        os.chdir("work")
        git(Path.cwd(), "checkout", "-q", "-b", "master")
        self.release("1.2.3")
        self.base = self.commit()
        git(Path.cwd(), "tag", "v1.2.3")
        git(Path.cwd(), "push", "-q", "origin", "master", "v1.2.3")

    def release(self, version: str, changelog: str | None = None) -> None:
        self.write("version.json", json.dumps({"project_version": version}))
        self.write("CHANGELOG.md", f"# Changelog\n\n## [{changelog or version}] - 2026-01-01\n\n## [1.0.0] - 2025-01-01\n")

    def commit(self, **files: str) -> str:
        for name, text in files.items():
            self.write(name, text)
        git(Path.cwd(), "add", "-A")
        git(Path.cwd(), "commit", "-q", "--allow-empty", "-m", "x")
        return git(Path.cwd(), "rev-parse", "HEAD")


class CheckVersion(GitRepo):
    main = staticmethod(load(".github/scripts/check_version.py").main)

    def check(self, *expected_errors: str) -> None:
        code, out = self.run_main(self.main)
        self.assertEqual(code, 1 if expected_errors else 0, out)
        self.assertEqual(out.count("::error"), len(expected_errors), out)
        for error in expected_errors:
            self.assertIn(error, out)

    def test_next_version_is_accepted(self):
        for version in ("1.2.4", "1.2.10", "1.10.0", "2.0.0"):
            self.release(version)
            self.check()

    def test_version_must_be_greater(self):
        self.check("must be bumped", "Tag v1.2.3 already exists")
        self.release("1.1.99")
        self.check("must be bumped")

    def test_changelog_must_match(self):
        self.release("1.2.4", changelog="1.2.5")
        self.check("Top CHANGELOG.md entry is [1.2.5], expected [1.2.4]")
        self.write("CHANGELOG.md", "# Changelog\n")
        self.check("Top CHANGELOG.md entry is [None]")

    def test_tag_of_a_parallel_pull_request(self):
        git(Path.cwd(), "tag", "v1.2.4")
        git(Path.cwd(), "push", "-q", "origin", "v1.2.4")
        self.release("1.2.4")
        self.check("Tag v1.2.4 already exists")

    def test_similar_tag_does_not_count(self):
        git(Path.cwd(), "tag", "v1.2.40")
        git(Path.cwd(), "push", "-q", "origin", "v1.2.40")
        self.release("1.2.4")
        self.check()

    def test_broken_version_file(self):
        for text in ('{"project_version": "1.2"}', '{"project_version": "1.2.4-beta"}', "{}", "{"):
            self.write("version.json", text)
            with self.assertRaises(ValueError):
                self.run_main(self.main)


class DetectChanges(GitRepo):
    main = staticmethod(load(".github/scripts/detect_changes.py").main)

    def detect(self, event: str, *argv: str, **env: str) -> bool:
        Path("../out").write_text("")
        code, _ = self.run_main(self.main, *argv, env={"EVENT_NAME": event, "GITHUB_OUTPUT": "../out", "GITHUB_STEP_SUMMARY": "../sum", **env})
        self.assertEqual(code, 0)
        self.assertRegex(Path("../sum").read_text(), "Firmware jobs")
        return {"firmware=true\n": True, "firmware=false\n": False}[Path("../out").read_text()]

    def pull_request(self, *files: str) -> bool:
        git(Path.cwd(), "checkout", "-q", "-B", "topic", self.base)
        head = self.commit(**{f: "changed" for f in files})
        return self.detect("pull_request", BASE_SHA=self.base, HEAD_SHA=head)

    def test_pull_request(self):
        for files, firmware in [(["Readme.md"], False), (["components/helpers/Readme.md", "images/a/b.svg", "LICENSE"], False),
                                (["documentation/en/a.md", "packages/base/x.yaml"], True), (["components/x.h"], True),
                                ([".github/workflows/build.yaml"], True), (["tests/a.cpp"], True), (["unknown.xyz"], True),
                                (["my_documentation/a.txt"], True)]:
            with self.subTest(files):
                self.assertEqual(self.pull_request(*files), firmware)

    def test_firmware_file_moved_to_a_docs_path(self):
        base = self.commit(**{"packages/a.yaml": "key: value\n" * 20})
        Path("documentation").mkdir()
        git(Path.cwd(), "mv", "packages/a.yaml", "documentation/a.yaml")
        head = self.commit()
        self.assertTrue(self.detect("pull_request", BASE_SHA=base, HEAD_SHA=head))
        self.assertTrue(self.detect("push", BEFORE_SHA=base, HEAD_SHA=head))

    def test_pull_request_ignores_changes_of_master(self):
        git(Path.cwd(), "checkout", "-q", "-b", "topic")
        head = self.commit(**{"Readme.md": "x"})
        git(Path.cwd(), "checkout", "-q", "master")
        master = self.commit(**{"components/x.h": "x"})
        self.assertFalse(self.detect("pull_request", BASE_SHA=master, HEAD_SHA=head))

    def test_push(self):
        docs = self.commit(**{"Readme.md": "x"})
        self.assertFalse(self.detect("push", BEFORE_SHA=self.base, HEAD_SHA=docs))
        code = self.commit(**{"components/x.h": "x"})
        self.assertTrue(self.detect("push", BEFORE_SHA=docs, HEAD_SHA=code))
        self.assertTrue(self.detect("push", BEFORE_SHA=self.base, HEAD_SHA=self.commit(**{"Readme.md": "y"})))

    def test_builds_when_the_changes_are_unknown(self):
        head = self.commit(**{"Readme.md": "x"})
        self.assertTrue(self.detect("push", BEFORE_SHA="0" * 40, HEAD_SHA=head))  # new branch
        self.assertTrue(self.detect("push", BEFORE_SHA="1" * 40, HEAD_SHA=head))  # rewritten history
        self.assertTrue(self.detect("pull_request", HEAD_SHA=head))
        for event in ("workflow_dispatch", "schedule", ""):
            self.assertTrue(self.detect(event, BEFORE_SHA=self.base, HEAD_SHA=head))

    def test_pending_release_is_built_with_a_docs_push(self):
        docs = self.commit(**{"Readme.md": "x"})
        self.assertFalse(self.detect("push", "--release", BEFORE_SHA=self.base, HEAD_SHA=docs))
        self.release("1.2.4")  # merged, but the release job failed
        pending = self.commit()
        docs = self.commit(**{"Readme.md": "y"})
        self.assertTrue(self.detect("push", "--release", BEFORE_SHA=pending, HEAD_SHA=docs))
        self.assertFalse(self.detect("push", BEFORE_SHA=pending, HEAD_SHA=docs))
        self.assertFalse(self.detect("pull_request", "--release", BASE_SHA=pending, HEAD_SHA=docs))
        git(Path.cwd(), "remote", "set-url", "origin", "/nowhere")
        self.assertTrue(self.detect("push", "--release", BEFORE_SHA=pending, HEAD_SHA=docs))


class CiConfig(InTempDir):
    """Works on a copy of the real files and breaks one thing at a time."""

    def setUp(self):
        super().setUp()
        for part in (".github", "packages", "components/ventilation_logic"):
            shutil.copytree(ROOT / part, self.dir / part)
        for file in [*ROOT.glob("ventosync*.yaml"), ROOT / "CLAUDE.md"]:
            shutil.copy(file, self.dir)
        Path("ventosync_nosensor_mqtt.yaml").unlink(missing_ok=True)
        spec = importlib.util.spec_from_file_location("ci_config", ".github/scripts/ci_config.py")
        self.module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.module)

    def call(self, *args: str, **env: str):
        return self.run_main(lambda: self.module.main(list(args)), env=env)

    def replace(self, path: str, old: str, new: str) -> None:
        text = Path(path).read_text(encoding="utf-8")
        self.assertRegex(text, old)
        self.write(path, re.sub(old, new, text, count=1))

    def assert_error(self, text: str) -> None:
        code, out = self.call("check")
        self.assertEqual(code, 1, out)
        self.assertIn(text, out)

    def test_the_repository_is_consistent(self):
        code, out = self.call("check")
        self.assertEqual(code, 0, out)

    def test_variant_list(self):
        self.write("ventosync_new.yaml", "")
        self.assert_error("ventosync_new.yaml exists but is missing")
        Path("ventosync_new.yaml").unlink()
        Path("ventosync_sgp41.yaml").rename("other.yaml")
        self.assert_error("lists ventosync_sgp41.yaml, which does not exist")

    def test_firmware_variant_must_match(self):
        self.replace("ventosync_sgp41.yaml", r"firmware_variant:.*", 'firmware_variant: "ventosync-x"')
        self.assert_error("firmware_variant 'ventosync-x' != variants.json name 'ventosync-sgp41'")

    def test_variant_needs_a_row_in_the_table(self):
        self.replace("CLAUDE.md", r"\n\| `ventosync_sgp41\.yaml`.*", "")
        self.assertIn("ventosync_sgp41.yaml", Path("CLAUDE.md").read_text(encoding="utf-8"))  # still in the prose
        self.assert_error("ventosync_sgp41.yaml is missing in the CLAUDE.md variant table")

    def test_on_boot_must_be_a_list(self):
        self.replace("packages/sensors/sensor_SGP41_SHT45.yaml", r"    - priority: 200\n      then:", "    priority: 200\n    then:")
        self.assert_error("packages/sensors/sensor_SGP41_SHT45.yaml: on_boot must be a list")

    def test_variants_json(self):
        data = json.loads(Path(".github/variants.json").read_text(encoding="utf-8"))
        for v in data["variants"]:
            v.pop("pr", None)
            if "generate" in v:
                v["generate"]["from"] = "gone.yaml"
        data["variants"].append(dict(data["variants"][0]))
        self.write(".github/variants.json", json.dumps(data))
        self.assert_error("no variant is built on pull requests")
        self.assert_error("generate.from gone.yaml does not exist")
        self.assert_error("duplicate name ventosync-full")

    def test_every_variant_states_its_installer_entry(self):
        data = json.loads(Path(".github/variants.json").read_text(encoding="utf-8"))
        del data["variants"][0]["installer"]
        data["variants"][1]["installer"]["board"] = "v3"
        self.write(".github/variants.json", json.dumps(data))
        self.assert_error("ventosync-full: installer needs board")
        self.assert_error("ventosync-nosensor: installer needs board")

    def test_every_default_is_compared(self):
        core = Path("packages/base/ventosync_core.yaml").read_text(encoding="utf-8")
        for key in self.module.DEFAULTS:
            with self.subTest(key):
                self.replace("packages/base/ventosync_core.yaml", rf'{key}:\s*"?[^"#\n]+"?', f'{key}: "77"')
                self.assert_error(f"default mismatch: {key} = 77")
                self.write("packages/base/ventosync_core.yaml", core)
        self.replace("packages/base/ventosync_core.yaml", "default_fan_type:", "default_fan_kind:")
        self.assert_error("substitution default_fan_type not found")
        self.replace("components/ventilation_logic/defaults.h", r"\bVACATION_LEVEL\b", "RENAMED")
        self.assert_error("constant VACATION_LEVEL not found")

    def test_every_slider_range_is_compared(self):
        header = "components/ventilation_logic/room_settings.h"
        original = Path(header).read_text(encoding="utf-8")
        numbers = [s for s in self.module.room_settings() if s[2] == "NUMBER"]
        self.assertGreaterEqual(len(numbers), 13)
        for key, _, _, low, high in numbers:
            with self.subTest(key):
                self.replace(header, rf'(\{{"{key}",.*\{{{low}, ){high}', rf"\g<1>{high + 1}")
                self.assert_error(f"range mismatch: {key} = {low}..{high + 1}")
                self.write(header, original)
        self.replace(header, '"smart_climate_control"', '"renamed_switch"')
        self.assert_error("YAML entity 'renamed_switch' not found")
        self.replace(header, r"(?s)(ROOM_SETTINGS\[\] = \{).*?(\n\};)", r"\1\2")
        self.assert_error("no ROOM_SETTINGS entries found")

    def test_matrix(self):
        code, out = self.call("matrix", "--pr", GITHUB_OUTPUT="out")
        self.assertEqual(code, 0)
        self.assertEqual({v["name"] for v in json.loads(out)}, {"ventosync-full", "ventosync-v2-sgp41"})
        self.assertEqual(Path("out").read_text(), "matrix=" + out)
        everything = json.loads(self.call("matrix")[1])
        self.assertEqual([v["yaml"] for v in everything], self.call("list")[1].split())
        self.assertEqual([v["name"] for v in everything if v.get("generated")], ["ventosync-nosensor-mqtt"])

    def test_generate(self):
        self.assertEqual(self.call("generate")[0], 0)
        text = Path("ventosync_nosensor_mqtt.yaml").read_text(encoding="utf-8")
        source = Path("ventosync_nosensor.yaml").read_text(encoding="utf-8")
        self.assertIn('firmware_variant: "ventosync-nosensor"', source)
        # Own OTA manifest, otherwise an update would install the variant without MQTT
        self.assertTrue(text.startswith(source.replace('"ventosync-nosensor"', '"ventosync-nosensor-mqtt"')))
        self.assertEqual(self.module.substitution(text, "firmware_variant"), "ventosync-nosensor-mqtt")
        self.assertTrue(text.endswith("\n  mqtt_integration: !include packages/integration/mqtt.yaml\n"))
        self.assertEqual(self.call("check")[0], 0)
        git(self.dir, "init", "-q")
        git(self.dir, "add", "ventosync_nosensor_mqtt.yaml")
        self.assert_error("tracked by git")

    def test_generate_needs_exactly_one_firmware_variant(self):
        source = Path("ventosync_nosensor.yaml").read_text(encoding="utf-8")
        line = '  firmware_variant: "ventosync-nosensor"\n'
        for text, found in ((source.replace(line, ""), 0), (source.replace(line, line * 2), 2)):
            with self.subTest(found):
                self.write("ventosync_nosensor.yaml", text)
                code, out = self.call("generate")
                self.assertEqual(code, 1, out)
                self.assertIn(f"found {found}", out)
                self.assertFalse(Path("ventosync_nosensor_mqtt.yaml").exists())
                self.assert_error(f"needs exactly one firmware_variant: \"...\" line, found {found}")

    def test_usage(self):
        self.assertEqual(self.call()[0], 2)
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(self.call("nonsense")[0], 2)


FAKE_GH = """#!/usr/bin/env python3
# Stand-in for `gh release`: the state is gh.json {"releases": [...], "log": [...], "fail": "..."}
import json, os, sys
path = os.environ["FAKE_GH"]
state = json.load(open(path))
args = sys.argv[2:]
command, tag = args[0], next((a for a in args[1:] if a.startswith("v")), None)
state["log"].append(" ".join(args))
releases = state["releases"]
release = next((r for r in releases if r["tag"] == tag), None)
option = lambda name: args[args.index(name) + 1] if name in args else None
failed = bool(state["fail"]) and state["fail"] in " ".join(args)
if failed:
    pass
elif command == "list":
    for r in releases:
        print(r["tag"], str(r["draft"]).lower(), str(r["latest"]).lower(), sep="\\t")
elif command == "create":
    assert release is None and "--draft" in args
    releases.append({"tag": tag, "draft": True, "latest": False, "target": option("--target"), "assets": []})
elif command == "upload":
    release["assets"] = sorted({*release["assets"], args[-1]})
elif command == "edit":
    release["target"] = option("--target") or release["target"]
    if "--draft=false" in args:
        release["draft"] = False
    if "--latest=true" in args:
        for r in releases:
            r["latest"] = r is release
json.dump(state, open(path, "w"))
sys.exit(failed)
"""


@unittest.skipUnless(shutil.which("bash") and shutil.which("awk"), "needs bash and awk")
class PublishRelease(InTempDir):
    """Runs the release step of build.yaml against a fake `gh`."""

    ASSETS = ["manifest-ventosync-full.json", "ventosync-full.factory.bin", "ventosync-full.ota.bin"]

    def setUp(self):
        super().setUp()
        workflow = (ROOT / ".github/workflows/build.yaml").read_text(encoding="utf-8")
        step = workflow.split("- name: Create GitHub Release and upload assets\n")[1]
        self.write("step.sh", textwrap.dedent(step.split("        run: |\n")[1]))
        self.write("bin/gh", FAKE_GH)
        Path("bin/gh").chmod(0o755)
        for name in self.ASSETS:
            self.write(f"firmware-artifacts/{name}", "x")

    @staticmethod
    def existing(tag: str, draft: bool = False, latest: bool = False, assets=()) -> dict:
        return {"tag": tag, "draft": draft, "latest": latest, "target": "old", "assets": list(assets)}

    def publish(self, *releases: dict, version: str = "1.7.2", force: bool = False, fail: str = ""):
        self.write("gh.json", json.dumps({"releases": releases, "log": [], "fail": fail}))
        env = {**os.environ, "PATH": f"{self.dir / 'bin'}:{os.environ['PATH']}", "FAKE_GH": str(self.dir / "gh.json"),
               "VERSION": version, "TAG": f"v{version}", "CHANGELOG": "- x", "GITHUB_SHA": "built", "FORCE": str(force).lower()}
        result = subprocess.run(["bash", "step.sh"], env=env, capture_output=True, text=True, check=False)
        state = json.loads(Path("gh.json").read_text(encoding="utf-8"))
        self.output = result.stdout + result.stderr
        return result.returncode, {r["tag"]: r for r in state["releases"]}, state["log"]

    def test_new_release_is_published_after_the_upload(self):
        code, releases, log = self.publish(self.existing("v1.7.1", latest=True))
        self.assertEqual(code, 0, self.output)
        self.assertEqual(releases["v1.7.2"], {"tag": "v1.7.2", "draft": False, "latest": True, "target": "built", "assets": self.ASSETS})
        self.assertEqual(log[-1], "edit v1.7.2 --draft=false --latest=true")

    def test_first_release(self):
        code, releases, _ = self.publish()
        self.assertEqual((code, releases["v1.7.2"]["latest"]), (0, True))

    def test_only_the_highest_version_becomes_latest(self):
        for version, latest in (("1.7.2", False), ("1.7.9", False), ("1.7.11", True), ("1.10.0", True)):
            with self.subTest(version):
                code, releases, _ = self.publish(self.existing("v1.7.10", latest=True), version=version)
                self.assertEqual(code, 0, self.output)
                self.assertFalse(releases[f"v{version}"]["draft"])
                self.assertEqual([t for t, r in releases.items() if r["latest"]], [f"v{version}" if latest else "v1.7.10"])

    def test_failed_upload_leaves_a_draft_that_the_next_run_completes(self):
        old = self.existing("v1.7.1", latest=True)
        code, releases, _ = self.publish(old, fail="ventosync-full.factory.bin")
        self.assertNotEqual(code, 0)
        self.assertTrue(releases["v1.7.2"]["draft"])
        self.assertTrue(releases["v1.7.1"]["latest"])
        releases["v1.7.2"]["target"] = "old"
        code, releases, log = self.publish(*releases.values())
        self.assertEqual(code, 0, self.output)
        self.assertEqual(releases["v1.7.2"], {"tag": "v1.7.2", "draft": False, "latest": True, "target": "built", "assets": self.ASSETS})
        self.assertFalse([line for line in log if line.startswith("create")])

    def test_forced_rebuild_keeps_the_release_published(self):
        releases = [self.existing("v1.7.3", latest=True), self.existing("v1.7.2")]
        code, after, log = self.publish(*releases, force=True)
        self.assertEqual(code, 0, self.output)
        self.assertEqual(after["v1.7.2"], {**releases[1], "assets": self.ASSETS})
        self.assertTrue(after["v1.7.3"]["latest"])
        self.assertFalse([line for line in log if "--draft" in line or "--latest" in line])

    def test_release_published_by_a_parallel_run_is_not_overwritten(self):
        release = self.existing("v1.7.2", latest=True, assets=["a"])
        self.assertEqual(self.publish(release)[:2], (0, {"v1.7.2": release}))

    def test_errors_publish_nothing(self):
        code, releases, _ = self.publish(fail="list")
        self.assertNotEqual(code, 0)
        self.assertEqual(releases, {})
        shutil.rmtree("firmware-artifacts")
        Path("firmware-artifacts").mkdir()
        code, releases, _ = self.publish()
        self.assertNotEqual(code, 0)
        self.assertTrue(releases["v1.7.2"]["draft"])


class VersionBump(InTempDir):
    def setUp(self):
        super().setUp()
        shutil.copy(ROOT / "version_bump.py", self.dir)
        self.write("version.json", '{"project_version": "1.2.9", "project_date": "2026-01-01"}')

    def bump(self, **env: str) -> str:
        self.run_main(lambda: runpy.run_path(str(self.dir / "version_bump.py"), run_name="__main__"), env=env)
        return json.loads(Path("version.json").read_text())["project_version"]

    def test_one_bump_per_session(self):
        self.assertEqual(self.bump(), "1.2.10")
        self.assertEqual(self.bump(), "1.2.10")  # next variant of the same session
        Path(".version_bump_lock").unlink()
        self.assertEqual(self.bump(), "1.2.11")
        self.assertEqual(json.loads(Path("version.json").read_text())["project_date"], "2026-01-01")

    def test_old_lock_file_does_not_block(self):
        self.write(".version_bump_lock", "1.2.8")
        self.assertEqual(self.bump(), "1.2.10")

    def test_never_in_ci(self):
        self.assertEqual(self.bump(GITHUB_ACTIONS="true"), "1.2.9")
        self.assertFalse(Path(".version_bump_lock").exists())

    def test_platformio_build(self):
        """PlatformIO runs the file with a global `env` and without __file__."""
        class Env(dict):
            defines, action = [], None

            def Append(self, CPPDEFINES):
                self.defines += CPPDEFINES

            def AddPostAction(self, _target, action):
                self.action = action

        env = Env(PROJECT_DIR=str(self.dir / "a/b/c"))  # .esphome/build/<name>
        self.write("manifest_example.json", '{"version": "", "builds": [{"ota": {"md5": ""}}]}')
        self.write("firmware.bin", "abc")
        code = compile(Path("version_bump.py").read_text(encoding="utf-8"), "version_bump.py", "exec")

        def build():
            exec(code, {"env": env, "Import": lambda _name: None, "__name__": "SCons"})
            env.action(None, ["firmware.bin"], env)
        self.run_main(build)
        self.assertEqual(env.defines, [("CUSTOM_PROJECT_VERSION", '\\"1.2.10\\"')])
        manifest = json.loads(Path("manifest_example.json").read_text())
        self.assertEqual(manifest["version"], "1.2.10")
        self.assertEqual(manifest["builds"][0]["ota"]["md5"], "900150983cd24fb0d6963f7d28e17f72")


class WebInstaller(InTempDir):
    main = staticmethod(load("web_installer/build.py").main)

    def setUp(self):
        super().setUp()
        self.variants = json.loads((ROOT / ".github/variants.json").read_text(encoding="utf-8"))["variants"]
        for v in self.variants:
            self.write(f"firmware/{v['name']}.factory.bin", v["name"])
        self.write("tools/install-button.js", "")

    def build(self):
        return self.run_main(lambda: self.main(["firmware", "v1.2.3", "tools", "site"]))

    def test_start_page(self):
        code, out = self.build()
        self.assertEqual(code, 0, out)
        page = Path("site/index.html").read_text(encoding="utf-8")
        script = Path("site/app.js").read_text(encoding="utf-8")
        self.assertNotIn("../", page.split("-->", 1)[1])
        # Every local file the page or its script uses is part of the site, every #step exists
        ids = set(re.findall(r'\bid="([^"]+)"', page))
        for ref in re.findall(r'(?:src|href|poster)="([^"]+)"', page) + re.findall(r"'((?:media|video)/[^']+)'", script):
            if ref.startswith("#"):
                self.assertIn(ref[1:], ids)
            elif not ref.startswith("https://"):
                path = Path("site") / ref
                self.assertTrue((path / "index.html" if ref.endswith("/") else path).is_file(), ref)

    def test_start_page_links_to_existing_guides(self):
        page = (ROOT / "website/index.html").read_text(encoding="utf-8")
        links = set(re.findall(r'https://github\.com/thomasengeroff-dotcom/VentoSync/blob/master/([^"#]+)(?:#([^"]+))?"', page))
        self.assertGreater(len(links), 30)
        for path, anchor in links:
            with self.subTest(path, anchor=anchor):
                self.assertTrue((ROOT / path).is_file())
                if anchor:  # GitHub: lower case, punctuation and emoji dropped, spaces to hyphens
                    heads = re.findall(r"^#+ (.+)$", (ROOT / path).read_text(encoding="utf-8"), re.M)
                    self.assertIn(anchor, [re.sub(r"[^\w\- \ufe0f]", "", h.lower()).replace(" ", "-") for h in heads])

    def test_start_page_names_every_german_guide(self):
        page = (ROOT / "website/index.html").read_text(encoding="utf-8")
        library = page[page.index('id="dokumente"'):page.index('id="fragen"')]
        for guide in sorted((ROOT / "documentation/de").glob("*.md")):
            self.assertIn(f"documentation/de/{guide.name}", library)

    def test_missing_file_of_the_start_page(self):
        module = load("web_installer/build.py")
        self.write("web/index.html", '<img src="../images/nowhere.png">')
        self.write("web/app.js", "")
        module.WEBSITE = Path("web")
        code, out = self.run_main(lambda: module.main(["firmware", "v1.2.3", "tools", "site"]))
        self.assertEqual(code, 1)
        self.assertIn("images/nowhere.png", out)

    def test_site(self):
        code, out = self.build()
        self.assertEqual(code, 0, out)
        site = Path("site/install")
        listing = json.loads((site / "variants.json").read_text(encoding="utf-8"))
        self.assertEqual(listing["version"], "1.2.3")
        # The MQTT variant carries a dummy broker, it only works self-built
        names = {v["name"] for v in self.variants} - {"ventosync-nosensor-mqtt"}
        self.assertEqual({v["name"] for v in listing["variants"]}, names)
        for name in names:
            manifest = json.loads((site / f"firmware/{name}.json").read_text(encoding="utf-8"))
            build, = manifest["builds"]
            self.assertEqual((manifest["version"], build["chipFamily"]), ("1.2.3", "ESP32-C6"))
            part, = build["parts"]
            self.assertEqual(part["offset"], 0)
            self.assertEqual((site / "firmware" / part["path"]).read_text(), name)
        self.assertTrue((site / "esp-web-tools/install-button.js").is_file())
        self.assertIn('src="esp-web-tools/install-button.js"', (site / "index.html").read_text(encoding="utf-8"))

    def test_incomplete_input_publishes_nothing(self):
        Path("firmware/ventosync-v2-sgp41.factory.bin").unlink()
        code, out = self.build()
        self.assertEqual(code, 1)
        self.assertIn("ventosync-v2-sgp41", out)
        Path("tools/install-button.js").unlink()
        self.assertEqual(self.build()[0], 1)
        self.assertFalse(Path("site").exists())
        self.assertEqual(self.run_main(lambda: self.main([]))[0], 2)


class RoomKey(unittest.TestCase):
    """The limits of room_key.h are repeated in the YAML entity and in the page."""

    def test_limits(self):
        header = (ROOT / "components/ventilation_logic/room_key.h").read_text(encoding="utf-8")
        low, high = (int(re.search(rf"{n} = (\d+)", header)[1]) for n in ("MIN_LENGTH", "MAX_LENGTH"))
        page = (ROOT / "components/wrg_dashboard/dashboard.html").read_text(encoding="utf-8")
        self.assertEqual(int(re.search(r"ROOM_KEY_MIN = (\d+)", page)[1]), low)
        text = (ROOT / "packages/base/device_config.yaml").read_text(encoding="utf-8").split("id: room_key_text")[1]
        self.assertEqual(int(re.search(r"max_length: (\d+)", text)[1]), high)
        server = (ROOT / "components/wrg_dashboard/wrg_dashboard.h").read_text(encoding="utf-8")
        self.assertGreaterEqual(int(re.search(r"MAX_VALUE_LEN = (\d+)", server)[1]), high)


@unittest.skipUnless(HAS_ESPHOME, "needs ESPHome")
class DashboardBuild(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.module = load("components/wrg_dashboard/__init__.py")
        cls.html = (ROOT / "components/wrg_dashboard/dashboard.html").read_text(encoding="utf-8")

    def test_page_is_self_contained(self):
        page = self.module.build_page().decode("utf-8")
        self.assertNotIn(self.module.CSS_LINK, page)
        self.assertIn("<style>", page)
        # Flash budget, 40 KB until 1.4, 50 KB until 1.8 (comfort wizard), 65 KB until 1.9 (transfer of the settings), 70 KB until 1.10 (transfer between devices): the tightest image (Bluetooth proxy) had
        # ~90 KB left with the 46 KB page of 1.5.0
        self.assertLess(len(gzip.compress(page.encode(), 9)), 75_000)
        external = set(re.findall(r'(?:src|href)="(https?://[^"$]+)"', page))
        self.assertTrue(all(url.startswith("https://cdn.jsdelivr.net/npm/chart.js@") for url in external), external)

    def test_page_without_the_stylesheet_link_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            broken = Path(tmp) / "dashboard.html"
            for text in ("<html></html>", self.module.CSS_LINK * 2):
                broken.write_text(text)
                with mock.patch.object(self.module, "HTML_FILE", broken), self.assertRaises(self.module.EsphomeError):
                    self.module.build_page()

    def test_every_setting_of_the_page_exists_in_the_component(self):
        writable = {key for table in (self.module.NUMBERS, self.module.SELECTS, self.module.SWITCHES, self.module.TEXTS)
                    for key in table.values()}
        rows = re.findall(r"\['[ntsx]', '(\w+)', '", self.html)
        self.assertGreater(len(rows), 35)
        self.assertEqual(set(rows) - writable, set())

    def test_defaults(self):
        validate = self.module._validate_defaults
        self.assertEqual(validate({"auto_co2_threshold": 1000, "vacation_mode": 3}), {"auto_co2_threshold": 1000, "vacation_mode": 3})
        for wrong in ({"nonsense": 1}, {"child_lock": 1}, {"vacation_mode": -1}, {"vacation_mode": 1.5}, {"auto_co2_threshold": "x"}):
            with self.subTest(wrong), self.assertRaises(self.module.cv.Invalid):
                validate(wrong)


if __name__ == "__main__":
    unittest.main()
