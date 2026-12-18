#!/usr/bin/env python3
"""Exercise the prompt checker on disposable plans and synthetic progress records."""

from contextlib import contextmanager
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
from uuid import uuid4

from check_package import validate_exports, verify_archive
from check_promptset import unique_keys
from check_repository import REQUIRED, check_inventory

ROOT = Path(__file__).resolve().parents[1]
REVISION = "0123456789abcdef0123456789abcdef01234567"


def report_text(stage, state):
    outputs = ", ".join(f"`{item}`" for item in stage["produces"])
    checks = {"COMPLETE": "PASS", "BLOCKED": "BLOCKED", "CLOSED": "NOT RUN"}.get(state, "FAIL")
    owner = "\n## Owner decision\n\nSynthetic retirement decision for this test.\n" if state == "CLOSED" else ""
    return f"""# Prompt {stage['id']} — {stage['title']}

| Field | Value |
| --- | --- |
| Stage | {stage['id']} |
| Status | {state} |
| Revision | {REVISION} |
| Outputs | {outputs} |
| Checks | {checks} |

## Evidence

Synthetic fixture for {outputs} in a temporary directory.

## Review

Checked simulated stage {stage['id']} and its supplied inputs.

## Next action

Recheck the selected fixture before resuming the test.
{owner}"""


@contextmanager
def workspace():
    # Inherit the checkout's permissions, including in restricted Windows sessions.
    path = ROOT / f"build-promptset-{uuid4().hex}"
    path.mkdir()
    try:
        yield path
    finally:
        if path.resolve() != path or path.parent != ROOT:
            raise RuntimeError("unexpected test directory")
        shutil.rmtree(path)


def must_fail(reason, function, *args, **kwargs):
    try:
        function(*args, **kwargs)
    except ValueError as error:
        if reason in str(error):
            return
        raise
    raise RuntimeError(f"expected rejection: {reason}")


def check_exports(base):
    package = json.loads((ROOT / "library.json").read_text(encoding="utf-8"),
                         object_pairs_hook=unique_keys)
    validate_exports(ROOT, package)
    paths = package["export"]["include"]
    for name in set(paths) | set(REQUIRED):
        (base / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, base / name)
    check_inventory(base)
    developer = "scripts/check_repository.py"
    (base / developer).unlink()
    must_fail(f"missing required file: {developer}", check_inventory, base)
    validate_exports(base, package)
    shutil.copyfile(ROOT / developer, base / developer)
    for name in ("src/Crc.cpp", "include/OneWireEEPROM/RomId.h"):
        (base / name).unlink()
        must_fail(f"unsafe or missing export: {name}", validate_exports, base, package)
        shutil.copyfile(ROOT / name, base / name)
    extra = base / "include" / "New.h"
    extra.touch()
    must_fail("unlisted portable file: include/New.h", validate_exports, base, package)
    extra.unlink()
    must_fail("duplicate JSON key export", json.loads, '{"export": {}, "export": {}}',
              object_pairs_hook=unique_keys)
    must_fail("expected a manifest object", validate_exports, base, [])
    for field in ("dependencies", "scripts"):
        must_fail("unexpected core dependencies or install scripts", validate_exports,
                  base, {**package, field: {"unreviewed": "fixture"}})
    must_fail("exact include list", validate_exports, base,
              {"export": {"include": paths, "exclude": ["src/**"]}})
    must_fail("duplicate member", validate_exports, base, {"export": {"include": paths * 2}})
    for name in paths:
        must_fail(f"missing ['{name}']", validate_exports, base,
                  {"export": {"include": [p for p in paths if p != name]}})
    for name in ("docs/**", "../README.md", "docs/prompts/SEQUENCE.json",
                 "docs/reports/index.md", "AGENTS.md", "tests/test_crc_rom.cpp",
                 developer, "private.txt"):
        must_fail(f"unexpected ['{name}']", validate_exports, base,
                  {"export": {"include": paths + [name]}})

    def pack(names):
        archive = base / "fixture.tar.gz"
        with tarfile.open(archive, "w:gz") as packed:
            for name in names:
                packed.add(base / name, arcname=name)
        return archive

    (base / "private.txt").write_bytes(b"synthetic sentinel")
    out = base / "unpacked"
    # These bypass the include list in PlatformIO. A filtered copy alone
    # could pass while a direct pack of the same checkout leaks the file.
    for name in ("README", "README.rst", "library.properties", "module.json",
                 "package.json", "platform.json"):
        (base / name).write_bytes(b"synthetic sentinel")
        must_fail(f"unlisted PlatformIO default export: {name}", validate_exports, base, package)
        must_fail(f"unexpected ['{name}']", verify_archive, ROOT, pack(paths + [name]), out)
        (base / name).unlink()
    for name in ("private.txt", developer, "tests/test_crc_rom.cpp"):
        must_fail(f"unexpected ['{name}']", verify_archive, ROOT, pack(paths + [name]), out)
    must_fail("archive: duplicate member", verify_archive, ROOT, pack(paths * 2), out)
    must_fail("archive: missing ['src/Crc.cpp']", verify_archive, ROOT,
              pack([p for p in paths if p != "src/Crc.cpp"]), out)
    archive = base / "link.tar.gz"
    with tarfile.open(archive, "w:gz") as packed:
        link = tarfile.TarInfo("src/Crc.cpp")
        link.type = tarfile.SYMTYPE
        link.linkname = "../private.txt"
        packed.addfile(link)
        for name in paths:
            if name != link.name:
                packed.add(base / name, arcname=name)
    must_fail("archive: invalid type or size: src/Crc.cpp", verify_archive, ROOT, archive, out)
    verify_archive(ROOT, pack(paths), out)
    validate_exports(out, package)
    source = base / "src/Crc.cpp"
    source.write_bytes(b"!" + source.read_bytes()[1:])
    must_fail("archive: content mismatch: src/Crc.cpp", verify_archive,
              ROOT, pack(paths), base / "altered")
    print("PASS: independent checkout, export and packed membership and content checks")


def main():
    with workspace() as base:
        check_exports(base / "package")
        folder = base / "docs" / "prompts"
        shutil.copytree(ROOT / "docs" / "prompts", folder)
        shutil.copyfile(ROOT / "docs" / "requirements.md", base / "docs" / "requirements.md")
        reports = base / "docs" / "reports"
        reports.mkdir()
        index = reports / "index.md"
        progress = folder / "PROGRESS.md"
        manifest = folder / "SEQUENCE.json"
        original = manifest.read_text(encoding="utf-8")
        stages = json.loads(original)["prompts"]
        first, second, third = stages[:3]
        command = [sys.executable, str(ROOT / "scripts" / "check_promptset.py"),
                   "--root", str(base), "--next"]
        count = 0

        def run(label, expected=None, error="ERROR:"):
            nonlocal count
            result = subprocess.run(command, capture_output=True, text=True, encoding="utf-8")
            output = result.stdout + result.stderr
            if expected is None:
                valid = result.returncode != 0 and error in output
            else:
                valid = result.returncode == 0 and expected in result.stdout
            if not valid:
                raise RuntimeError(f"{label} expected {expected or 'a rejection'}, got {output}")
            count += 1

        def reject(path, old, new, label):
            before = path.read_text(encoding="utf-8")
            after = before.replace(old, new, 1)
            if not old or after == before:
                raise RuntimeError(f"{label} has no matching fixture in {path}")
            path.write_text(after, encoding="utf-8")
            try:
                run(label)
            finally:
                path.write_text(before, encoding="utf-8")

        def history(states):
            for path in reports.glob("prompt_*.md"):
                path.unlink()
            ledger = ["| Stage | Objective | Current state and evidence |", "| --- | --- | --- |"]
            table = ["| Stage | Report | Tested revision | Outcome and open work |", "| --- | --- | --- |"]
            for stage in stages:
                n = stage["id"]
                state = states.get(n, "NOT_STARTED")
                cell = state
                if state != "NOT_STARTED":
                    name = f"prompt_{n}.md"
                    cell += f" [report](../reports/{name})"
                    table.append(f"| {n} | [report]({name}) | {REVISION} | {state} |")
                    (reports / name).write_text(report_text(stage, state), encoding="utf-8")
                ledger.append(f"| [{n}]({stage['file']}) | {stage['title']} | {cell} |")
            progress.write_text("\n".join(ledger) + "\n", encoding="utf-8")
            index.write_text("\n".join(table) + "\n", encoding="utf-8")

        def candidate(stage):
            return "Next candidate: docs/prompts/" + stage["file"]

        history({})
        run("initial state", candidate(first))
        reject(manifest, '"version":', '"version": 2, "version":', "duplicate JSON key")
        for field, value in (("id", first["id"]), ("id", True), ("kind", "invalid"),
                             ("depends_on", [second["id"]]), ("depends_on", [first["id"]] * 2),
                             ("consumes", ["undeclared"]), ("produces", first["produces"]),
                             ("produces", []), ("file", "../outside.md")):
            data = json.loads(original)
            data["prompts"][1][field] = value
            reject(manifest, original, json.dumps(data), f"invalid {field} = {value!r}")

        prompt = folder / first["file"]
        reject(prompt, first["title"], "Wrong task", "prompt title")
        reject(prompt, "## Source audit", "## Wrong", "section title")
        work = prompt.read_text(encoding="utf-8").split("## Complete implementation work\n", 1)[1]
        reject(prompt, work.split("\n## Verification and exit criteria", 1)[0], "\n", "empty work")
        reject(prompt, "R001", "R0010", "malformed requirement token")
        reject(folder / "README.md", first["title"], "Wrong task", "index title")
        handoffs = folder / "HANDOFFS.md"
        reject(handoffs, f"`{first['produces'][0]}`", "`wrong-handoff`", "handoff ID")
        coverage = folder / "FULL_COVERAGE.md"
        reject(coverage, "R001 | ", "R001 | 999, ", "invalid owners")
        for path, key in ((handoffs, str(first["id"])), (coverage, r"[A-Z]+-R001")):
            line = next(s for s in path.read_text(encoding="utf-8").splitlines()
                        if re.match(rf"^\| {key} \|", s))
            reject(path, line, line.rsplit("|", 2)[0] + "| Unrelated text |", f"{path.name} body")

        n = first["id"]
        history({n: "COMPLETE"})
        run("completed first stage", candidate(second))
        report = reports / f"prompt_{n}.md"
        link = f"[report](../reports/{report.name})"
        reject(progress, f"COMPLETE {link}", "COMPLETE", "missing report link")
        reject(progress, "COMPLETE ", "COMPLETE BLOCKED ", "conflicting states")
        reject(index, index.read_text(encoding="utf-8"), "# Empty index\n", "missing index row")
        reject(index, REVISION, "f" * 40, "index revision")
        reject(index, "| COMPLETE |", "| BLOCKED |", "index status")
        reject(report, first["title"], "Wrong task", "report title")
        reject(report, f"| Stage | {n} |", "| Stage | 999 |", "report stage")
        reject(report, "| Status | COMPLETE |", "| Status | PARTIAL |", "report status")
        reject(report, REVISION, "invalid", "invalid report revision")
        reject(report, f"`{first['produces'][0]}`", "`unrelated`", "report outputs")
        reject(report, "| Checks | PASS |", "| Checks | FAIL |", "failed checks")
        reject(report, "## Evidence", "## Notes", "missing evidence")
        reject(report, report.read_text(encoding="utf-8"), "FAILED, no evidence\n", "placeholder report")
        report.unlink()
        run("missing report")

        history({n: "PARTIAL"})
        run("resume partial", candidate(first))
        history({n: "BLOCKED"})
        run("blocked root", "Next candidate: none. Unresolved")
        reject(report, "Recheck the selected fixture before resuming the test.", "", "empty next action")
        history({n: "CLOSED"})
        run("closed root", "Next candidate: none. Unresolved")
        reject(report, "## Owner decision", "## Notes", "missing retirement decision")
        history({n: "BLOCKED", second["id"]: "COMPLETE"})
        run("completed stage with missing prerequisite")
        history({n: "COMPLETE", second["id"]: "BLOCKED"})
        run("independent branch", candidate(third))
        alternative = next(s for s in stages if s.get("requires_any"))
        pos = stages.index(alternative)
        for choices in ([], [first["id"], first["id"]], [alternative["id"]], [False],
                        [alternative["depends_on"][0]]):
            data = json.loads(original)
            data["prompts"][pos]["requires_any"] = choices
            reject(manifest, original, json.dumps(data), "malformed alternatives")
        reject(folder / alternative["file"], "One of: ", "Unavailable: ", "missing alternative links")

        by_id = {s["id"]: s for s in stages}

        def through(last, blocked):
            # IDs are stable even when array positions change.
            stop = stages.index(by_id[last]) + 1
            return {s["id"]: "BLOCKED" if s["id"] in blocked else "COMPLETE"
                    for s in stages[:stop]}

        def scenario(last, blocked, expected):
            history(through(last, blocked))
            run(f"skip {blocked}", candidate(by_id[expected]))

        def incomplete(last, blocked):
            history(through(last, blocked))
            run(f"{last} without {blocked}", error=f"ERROR: {last}: incomplete prerequisite")

        # Test both sides of the first alternative gate in isolation.
        inputs = {s["id"]: "COMPLETE" for s in stages[:pos]}
        inputs.update({d: "BLOCKED" for d in alternative["requires_any"]})
        # Other completed entries may themselves need one of the removed producers.
        for item in stages[:pos]:
            if any(inputs[d] != "COMPLETE" for d in item["depends_on"]):
                inputs[item["id"]] = "BLOCKED"
        history({**inputs, alternative["id"]: "COMPLETE"})
        run("completion with no qualified alternative")
        inputs[alternative["requires_any"][0]] = "COMPLETE"
        history(inputs)
        run("one alternative suffices", candidate(alternative))
        scenario(25, [], 63)
        incomplete(63, [25])
        incomplete(26, [63])
        scenario(63, [], 26)
        scenario(32, [31, 32], 33)
        scenario(38, [31, 32, 36, 37, 38], 39)
        profiles = [40, 41, 42, 43, 44, 46, 47, 48, 49, 50, 51, 52, 53]
        scenario(53, [], 64)
        incomplete(64, profiles)
        scenario(53, [n for n in profiles if n != 40] + [45], 64)
        scenario(53, profiles, 65)
        scenario(65, profiles + [64], 54)
        scenario(65, profiles + [64, 65], 54)
        incomplete(54, profiles + [45, 64, 65])
        incomplete(65, [45, 46])
        incomplete(65, [31, 32, 36, 37])
        scenario(64, [31, 32, 36, 37], 54)
        scenario(64, [31, 36], 65)
        scenario(64, [32, 37], 65)
        scenario(55, [36, 37, 38], 60)
        incomplete(56, [36, 37])
        scenario(55, [36], 56)
        scenario(56, [37], 57)
        incomplete(57, [56])
        incomplete(58, [54])
        incomplete(58, [36, 37, 56, 57])
        scenario(57, profiles + [64], 58)
        scenario(57, [45, 46, 65], 58)
        scenario(58, [56, 57], 59)
        scenario(61, [38, 61], 62)
        history({s["id"]: "COMPLETE" for s in stages})
        run("all finished", "Next candidate: none. All stages complete")
        print(f"PASS: {count} prompt metadata, evidence and resume checks")


if __name__ == "__main__":
    main()
