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
from check_promptset import (ARCHIVE_STAGES, CI_JOBS, REVIEW_INPUTS, SCOPE_PRODUCERS,
                             CheckError, available, check_revision, decode_json, git_commits,
                             report_instructions)
from check_repository import REQUIRED, check_inventory, check_portable_includes, check_sources

ROOT = Path(__file__).resolve().parents[1]
REVISION = "0123456789abcdef0123456789abcdef01234567"


def report_text(stage, state, record, revision):
    outputs = ", ".join(f"`{item}`" for item in stage["produces"])
    checks = {"COMPLETE": "PASS", "BLOCKED": "BLOCKED", "CLOSED": "NOT RUN"}.get(state, "FAIL")
    owner = "\n## Owner decision\n\nSynthetic retirement decision for this test.\n" if state == "CLOSED" else ""
    return f"""# Prompt {stage['id']} — {stage['title']}

| Field | Value |
| --- | --- |
| Stage | {stage['id']} |
| Status | {state} |
| Revision | {revision} |
| Outputs | {outputs} |
| Checks | {checks} |

## Evidence

Synthetic fixture for {outputs} in a temporary directory.

## Review

Checked simulated stage {stage['id']} and its supplied inputs.

## Next action

Recheck the selected fixture before resuming the test.
{owner}
## Evidence record

~~~json
{json.dumps(record, indent=2)}
~~~
"""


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


def must_fail(code, function, *args, detail=None, **kwargs):
    try:
        function(*args, **kwargs)
    except CheckError as error:
        if error.code == code and (detail is None or detail in str(error)):
            return
        raise
    raise RuntimeError(f"expected rejection: {code} {detail or ''}")


def check_exports(base):
    package = decode_json((ROOT / "library.json").read_text(encoding="utf-8"))
    validate_exports(ROOT, package)
    paths = package["export"]["include"]
    for name in set(paths) | set(REQUIRED):
        (base / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, base / name)
    check_inventory(base)
    developer = "scripts/check_repository.py"
    for name in REQUIRED:
        (base / name).unlink()
        must_fail("CHECKOUT_FILE", check_inventory, base, detail=name)
        if name == developer:
            validate_exports(base, package)
        shutil.copyfile(ROOT / name, base / name)
    for name in paths:
        (base / name).unlink()
        must_fail("PACKAGE_FILE", validate_exports, base, package, detail=name)
        shutil.copyfile(ROOT / name, base / name)
    for name in ("include/OneWireEEPROM/New.hpp", "include/OneWireEEPROM/Extensionless", "src/New.c",
                 "backends/esp32/New.cpp"):
        extra = base / name
        extra.parent.mkdir(parents=True, exist_ok=True)
        extra.touch()
        must_fail("PACKAGE_UNLISTED", validate_exports, base, package, detail=name)
        extra.unlink()
    must_fail("JSON_DUPLICATE", decode_json, '{"export": {}, "export": {}}', detail="export")
    must_fail("PACKAGE_MANIFEST", validate_exports, base, [])
    for field in ("dependencies", "scripts"):
        must_fail("PACKAGE_DEPENDENCY", validate_exports,
                  base, {**package, field: {"unreviewed": "fixture"}})
    must_fail("PACKAGE_FILTER", validate_exports, base,
              {**package, "export": {"include": paths, "exclude": ["src/Crc.cpp"]}})
    must_fail("PACKAGE_DUPLICATE", validate_exports, base,
              {**package, "export": {"include": paths + [paths[0]]}})
    for name in paths:
        must_fail("PACKAGE_MEMBERS", validate_exports, base,
                  {**package, "export": {"include": [p for p in paths if p != name]}},
                  detail=f"missing ['{name}']")
    for name in ("docs/**", "../README.md", "docs/prompts/SEQUENCE.json",
                 "docs/reports/index.md", "AGENTS.md", "tests/test_crc_rom.cpp",
                 developer, "private.txt"):
        must_fail("PACKAGE_MEMBERS", validate_exports, base,
                  {**package, "export": {"include": paths + [name]}}, detail=f"unexpected ['{name}']")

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
        must_fail("PACKAGE_DEFAULT", validate_exports, base, package, detail=name)
        must_fail("PACKAGE_MEMBERS", verify_archive, ROOT, pack(paths + [name]), out,
                  detail=f"unexpected ['{name}']")
        (base / name).unlink()
    for name in ("private.txt", developer, "tests/test_crc_rom.cpp", "AGENTS.md",
                 "docs/prompts/SEQUENCE.json", "docs/reports/index.md"):
        must_fail("PACKAGE_MEMBERS", verify_archive, ROOT, pack(paths + [name]), out,
                  detail=f"unexpected ['{name}']")
    must_fail("PACKAGE_DUPLICATE", verify_archive, ROOT, pack(paths + [paths[0]]), out)
    for name in paths:
        must_fail("PACKAGE_MEMBERS", verify_archive, ROOT, pack([p for p in paths if p != name]), out,
                  detail=f"missing ['{name}']")
    archive = base / "link.tar.gz"
    with tarfile.open(archive, "w:gz") as packed:
        link = tarfile.TarInfo("src/Crc.cpp")
        link.type = tarfile.SYMTYPE
        link.linkname = "../private.txt"
        packed.addfile(link)
        for name in paths:
            if name != link.name:
                packed.add(base / name, arcname=name)
    must_fail("ARCHIVE_TYPE_SIZE", verify_archive, ROOT, archive, out, detail="src/Crc.cpp")
    identity = verify_archive(ROOT, pack(paths), out)
    if verify_archive(ROOT, pack(reversed(paths)), base / "repacked") != identity:
        raise RuntimeError("archive ordering changed content identity")
    validate_exports(out, package)
    source = base / "src/Crc.cpp"
    source.write_bytes(b"!" + source.read_bytes()[1:])
    must_fail("ARCHIVE_CONTENT", verify_archive, ROOT, pack(paths), base / "altered",
              detail="src/Crc.cpp")
    after = verify_archive(base, pack(paths), base / "changed")
    if after["members_sha256"] != identity["members_sha256"] or \
            after["contents_sha256"] == identity["contents_sha256"]:
        raise RuntimeError("archive did not isolate the file-content identity change")
    print("PASS: independent checkout, export and packed membership and content checks")


def check_repository_rules(base):
    base.mkdir()
    fixtures = {"src/Portable.c": "<driver/rmt_tx.h>",
                "include/Portable.hpp": '"sdkconfig.h"',
                "src/Portable.cpp": "<FreeRTOS/FreeRTOS.h>",
                "include/Arduino.hpp": "<Arduino.h>",
                "src/Idf.c": "<esp_timer.h>"}
    for name, header in fixtures.items():
        path = base / name
        path.parent.mkdir(exist_ok=True)
        path.write_text(f"/* harmless #include {header} */\n#include <stdint.h>\n", encoding="utf-8")
        before = path.read_text(encoding="utf-8")
        check_portable_includes(base)
        path.write_text(before + f"# /* directive */ include \\\n {header}\n", encoding="utf-8")
        must_fail("FRAMEWORK_INCLUDE", check_portable_includes, base, detail=name)
        path.unlink()
    backend = base / "backends" / "Private.c"
    backend.parent.mkdir()
    backend.write_text("#include <driver/gpio.h>\n", encoding="utf-8")
    check_portable_includes(base)

    register = decode_json((ROOT / "docs/references/sources.json").read_text(encoding="utf-8"))
    identity = register["sources"][0]["id"]
    check_sources(register, [("fixture.md", identity)])
    must_fail("SOURCE_EMPTY", check_sources, {**register, "sources": []}, [])
    must_fail("SOURCE_REFERENCE", check_sources, register, [("fixture.md", "MISSING-ID")])


def check_git_revisions():
    is_commit = git_commits(ROOT)
    if is_commit is None:
        print("SKIP: Git object fixture requires a local checkout and Git")
        return
    revision, tree = subprocess.check_output(
        ["git", "-C", str(ROOT), "log", "-1", "--format=%H %T"], text=True).split()
    check_revision(revision, "commit fixture", is_commit)
    must_fail("REVISION_OBJECT", check_revision, tree, "tree fixture", is_commit)
    must_fail("REVISION_OBJECT", check_revision, "f" * 40, "unknown fixture", is_commit)


def main():
    check_git_revisions()
    with workspace() as base:
        check_exports(base / "package")
        check_repository_rules(base / "repository")
        folder = base / "docs" / "prompts"
        shutil.copytree(ROOT / "docs" / "prompts", folder)
        shutil.copyfile(ROOT / "docs" / "requirements.md", base / "docs" / "requirements.md")
        reports = base / "docs" / "reports"
        reports.mkdir()
        index = reports / "index.md"
        index_template = (ROOT / "docs" / "reports" / "index.md").read_text(encoding="utf-8")
        progress = folder / "PROGRESS.md"
        manifest = folder / "SEQUENCE.json"
        original = manifest.read_text(encoding="utf-8")
        stages = json.loads(original)["prompts"]
        first, second, third = stages[:3]
        command = [sys.executable, "-X", "utf8", str(ROOT / "scripts" / "check_promptset.py"),
                   "--root", str(base), "--next"]
        count = 0

        def run(label, expected=None, *, code=None, detail=None):
            nonlocal count
            result = subprocess.run(command, capture_output=True, text=True, encoding="utf-8")
            output = result.stdout + result.stderr
            if code is not None:
                valid = (result.returncode == 1 and result.stderr.startswith(f"ERROR: [{code}] ") and
                         (detail is None or detail in result.stderr))
            else:
                valid = result.returncode == 0 and expected in result.stdout
            if not valid:
                raise RuntimeError(f"{label} expected {expected or code}, got {output}")
            count += 1

        def reject(path, old, new, code, *, detail=None):
            before = path.read_text(encoding="utf-8")
            after = before.replace(old, new, 1)
            if not old or after == before:
                raise RuntimeError(f"{code} has no matching fixture in {path}")
            path.write_text(after, encoding="utf-8")
            try:
                run(path.name, code=code, detail=detail)
            finally:
                path.write_text(before, encoding="utf-8")

        def history(states, edits=None):
            edits = edits or {}
            for path in reports.glob("prompt_*.md"):
                path.unlink()
            ledger = ["| Stage | Objective | Current state and evidence |", "| --- | --- | --- |"]
            table = []
            shipped = {n: {f"{n}:fixture": REVISION} for n in SCOPE_PRODUCERS if states.get(n) == "COMPLETE"}
            for stage in stages:
                n = stage["id"]
                state = states.get(n, "NOT_STARTED")
                cell = state
                if state != "NOT_STARTED":
                    name = f"prompt_{n}.md"
                    cell += f" [report](../reports/{name})"
                    table.append(f"| {n} | [report]({name}) | {REVISION} | {state} |")
                    choices = stage.get("requires_any", [])
                    alternative = next((d for d in choices if states.get(d) == "COMPLETE"),
                                       choices[0] if choices else None)
                    required = stage["depends_on"] + stage.get("requires_resolved", [])
                    if alternative is not None:
                        required = required + [alternative]
                    scope = shipped.get(n, {}) if n not in REVIEW_INPUTS else {
                        key: value for d in REVIEW_INPUTS[n] for key, value in shipped.get(d, {}).items()}
                    jobs = CI_JOBS | {job for d, job in ((31, "idf/fixture"), (32, "arduino/fixture"))
                                      if n == 38 and d in shipped}
                    record = {
                        "alternative": alternative if state != "CLOSED" else None,
                        "inputs": {str(d): REVISION for d in required} if state != "CLOSED" else {},
                        "reopened": None,
                        "evidence": [{"reference": "fixture.log with named results",
                                      "result": "PASS" if state == "COMPLETE" else "NOT RUN"}],
                        "scope": scope if state != "CLOSED" else {},
                        "archive": {"candidate": REVISION, "members_sha256": "a" * 64,
                                    "contents_sha256": "b" * 64} if n in ARCHIVE_STAGES and state == "COMPLETE" else None,
                        "ci": {job: {"revision": REVISION, "result": "success",
                                     "url": "https://example.invalid/job"} for job in sorted(jobs)}
                        if n in {38, 61} and state == "COMPLETE" else {},
                        "verdict": "partial" if n == 62 and state == "COMPLETE" else None,
                    }
                    record.update(edits.get(n, {}))
                    (reports / name).write_text(report_text(stage, state, record, REVISION), encoding="utf-8")
                ledger.append(f"| [{n}]({stage['file']}) | {stage['title']} | {cell} |")
            progress.write_text("\n".join(ledger) + "\n", encoding="utf-8")
            index.write_text(index_template.replace("| --- | --- | --- | --- |\n",
                             "\n".join(["| --- | --- | --- | --- |", *table]) + "\n", 1), encoding="utf-8")

        def candidate(stage):
            return "Next candidate: docs/prompts/" + stage["file"]

        history({})
        run("initial state", candidate(first))
        reject(manifest, '"version":', '"version": 2, "version":', "JSON_DUPLICATE")
        for field, value, code in (
                ("id", first["id"], "STAGE_ID"), ("id", True, "STAGE_ID"),
                ("kind", "invalid", "STAGE_KIND"), ("depends_on", [second["id"]], "DEPENDENCIES"),
                ("depends_on", [first["id"]] * 2, "DEPENDENCIES"),
                ("consumes", second["consumes"] + ["undeclared"], "ARTIFACT_UNREACHABLE"),
                ("produces", second["produces"] + first["produces"], "ARTIFACT_DUPLICATE"),
                ("produces", [], "OUTPUTS_EMPTY"), ("file", "../outside.md", "STAGE_FILENAME")):
            data = json.loads(original)
            data["prompts"][1][field] = value
            reject(manifest, original, json.dumps(data), code)

        prompt = folder / first["file"]
        reject(prompt, first["title"], "Wrong task", "PROMPT_TITLE")
        reject(prompt, "## Source audit", "## Wrong", "PROMPT_SECTIONS")
        work = prompt.read_text(encoding="utf-8").split("## Complete implementation work\n", 1)[1]
        reject(prompt, work.split("\n## Verification and exit criteria", 1)[0], "\n", "SECTION_EMPTY")
        reject(prompt, "R001", "R0010", "PROMPT_REQUIREMENTS")
        reject(folder / "README.md", first["title"], "Wrong task", "INDEX_ROW")
        handoffs = folder / "HANDOFFS.md"
        reject(handoffs, f"`{first['produces'][0]}`", "`wrong-handoff`", "HANDOFF_ROW")
        coverage = folder / "FULL_COVERAGE.md"
        reject(coverage, "R001 | ", "R001 | 999, ", "COVERAGE_OWNERS")
        paths = folder / "COVERAGE.md"
        reject(paths, "| 1–4 |", "| 4–1 |", "PATH_RANGE")
        reject(paths, "| 1–4 |", "| 1–3 |", "PATH_ORDER")
        reject(paths, "| 60–62 |", "| 60–999 |", "PATH_RANGE")
        reject(prompt, "## Source audit", "## Source audit\n\nInspect stage 999.", "STAGE_REFERENCE")
        reject(prompt, "## Source audit", "## Source audit\n\nInspect [1](2_tooling-peer-audit.md).",
               "STAGE_REFERENCE")
        for path, key, code in ((handoffs, str(first["id"]), "HANDOFF_ROW"),
                                (coverage, r"[A-Z]+-R001", "COVERAGE_DRIFT")):
            line = next(s for s in path.read_text(encoding="utf-8").splitlines()
                        if re.match(rf"^\| {key} \|", s))
            reject(path, line, line.rsplit("|", 2)[0] + "| Unrelated text |", code)

        n = first["id"]
        history({n: "COMPLETE"})
        run("completed first stage", candidate(second))
        report = reports / f"prompt_{n}.md"
        link = f"[report](../reports/{report.name})"
        reject(progress, f"COMPLETE {link}", "COMPLETE", "PROGRESS_STATUS")
        reject(progress, "COMPLETE ", "COMPLETE BLOCKED ", "PROGRESS_STATUS")
        reject(index, f"| {n} | [report]({report.name}) | {REVISION} | COMPLETE |\n", "", "REPORT_INDEX")
        reject(index, REVISION, "f" * 40, "REPORT_INDEX")
        reject(index, "| COMPLETE |", "| BLOCKED |", "REPORT_INDEX")
        reject(report, first["title"], "Wrong task", "REPORT_TITLE")
        reject(report, f"| Stage | {n} |", "| Stage | 999 |", "REPORT_IDENTITY")
        reject(report, "| Status | COMPLETE |", "| Status | PARTIAL |", "REPORT_IDENTITY")
        reject(report, REVISION, "invalid", "REVISION_FORMAT")
        reject(report, f"`{first['produces'][0]}`", "`unrelated`", "REPORT_IDENTITY")
        reject(report, "| Checks | PASS |", "| Checks | FAIL |", "REPORT_CHECKS")
        reject(report, "## Evidence\n", "## Notes\n", "SECTION_EMPTY")
        reject(report, "## Review\n", "## Review\n\nPrior review details.\n\n## Review\n",
               "SECTION_DUPLICATE")
        template = report_instructions(index_template)["Evidence"][0]
        reject(report, f"Synthetic fixture for \x60{first['produces'][0]}\x60 in a temporary directory.",
               template, "REPORT_TEMPLATE")
        reject(report, '"result": "PASS"', '"result": "NOT RUN"', "EVIDENCE_ITEMS")
        report.unlink()
        run("missing report", code="REPORT_MISSING")

        history({n: "PARTIAL"})
        run("resume partial", candidate(first))
        history({n: "BLOCKED"})
        run("blocked root", "Next candidate: none. Unresolved")
        reject(report, "Recheck the selected fixture before resuming the test.", "", "SECTION_EMPTY")
        history({n: "CLOSED"})
        run("closed root", "Next candidate: none. Unresolved")
        reject(report, "## Owner decision", "## Notes", "SECTION_EMPTY")
        for state in ("PARTIAL", "BLOCKED", "COMPLETE"):
            history({second["id"]: state})
            run(f"{state} stage whose prerequisite never started", code="PREREQUISITE",
                detail=f"{second['id']}: incomplete prerequisite {n}")
        history({n: "PARTIAL", second["id"]: "PARTIAL"},
                {n: {"reopened": "2026-12-18"}, second["id"]: {"reopened": "2026-12-18"}})
        run("reopened dependents retain prior revisions", candidate(first))
        history({n: "COMPLETE", second["id"]: "COMPLETE"},
                {second["id"]: {"inputs": {str(n): "f" * 40}}})
        run("stale completed input", code="INPUT_STALE")
        history({n: "COMPLETE", second["id"]: "BLOCKED"})
        run("independent branch", candidate(third))
        alternative = next(s for s in stages if s.get("requires_any"))
        pos = stages.index(alternative)
        for choices in ([], [first["id"], first["id"]], [alternative["id"]], [False],
                        [alternative["depends_on"][0]]):
            data = json.loads(original)
            data["prompts"][pos]["requires_any"] = choices
            reject(manifest, original, json.dumps(data), "ALTERNATIVES")
        reject(folder / alternative["file"], "One of: ", "Unavailable: ", "PROMPT_ALTERNATIVES")

        by_id = {s["id"]: s for s in stages}

        def through(last, blocked=(), invalid=None, retired=()):
            # IDs are stable even when array positions change.
            result = dict.fromkeys(by_id, "NOT_STARTED")
            for item in stages[:stages.index(by_id[last]) + 1]:
                number = item["id"]
                if number in retired:
                    result[number] = "CLOSED"
                elif number == invalid or available(item, result):
                    result[number] = "BLOCKED" if number in blocked else "COMPLETE"
            return result

        def scenario(last, blocked, expected):
            history(through(last, blocked))
            run(f"skip {blocked}", candidate(by_id[expected]))

        def incomplete(last, blocked):
            history(through(last, blocked, invalid=last))
            run(f"{last} without {blocked}", code="PREREQUISITE", detail=f"{last}: incomplete prerequisite")

        # Test both sides of the first alternative gate in isolation.
        alt_id = alternative["id"]
        incomplete(alt_id, alternative["requires_any"])
        inputs = through(stages[pos - 1]["id"], alternative["requires_any"][1:])
        history(inputs)
        run("one alternative suffices", candidate(alternative))
        history({**inputs, alt_id: "COMPLETE"}, {alt_id: {"alternative": None}})
        run("completed alternative stage without a selection", code="REPORT_ALTERNATIVE")
        selected = alternative["requires_any"][1]
        stale = {str(d): REVISION for d in alternative["depends_on"] + [selected]}
        history({**inputs, alt_id: "COMPLETE"}, {alt_id: {"alternative": selected, "inputs": stale}})
        run("selected alternative is blocked despite another completion", code="PREREQUISITE",
            detail=f"{alt_id}: incomplete prerequisite {selected}")
        history(through(44, retired=[40]))
        run("retired extension is resolved for audit 44", candidate(by_id[45]))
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
        complete = through(62)
        history(complete)
        run("all finished with a partial product verdict", "Next candidate: none. All stages complete")
        history(complete, {29: {"archive": None}})
        run("archive-producing checkpoint without identity", code="ARCHIVE_IDENTITY")
        for stage in (36, 37, 54, 59):
            history(complete, {stage: {"scope": {}}})
            run(f"missing reviewed scope at {stage}", code="SCOPE_INCOMPLETE", detail=f"{stage}:")
        history(complete, {36: {"scope": {"31:fixture": "f" * 40}}})
        run("stale backend review", code="SCOPE_STALE", detail="36:")
        history(complete, {31: {"scope": {"31:fixture": REVISION, "31:new-configuration": REVISION}}})
        run("new backend configuration requires reopening its review", code="SCOPE_INCOMPLETE", detail="36:")
        advertised = {"31:fixture": REVISION, "32:fixture": REVISION}
        ci = {job: {"revision": REVISION, "result": "success", "url": "https://example.invalid/job"}
              for job in sorted(CI_JOBS | {"idf/fixture", "arduino/fixture"})}
        claims = {60: {"scope": advertised}, 61: {"scope": advertised, "ci": ci}, 62: {"scope": advertised}}
        history(complete, claims)
        run("both advertised backends covered", "Next candidate: none. All stages complete")
        for missing in (36, 37):
            for final in (61, 62):
                states = through(62, [missing, *([61] if final == 62 else [])])
                fields = {stage: value for stage, value in claims.items() if stage in (60, final)}
                history(states, fields)
                run(f"advertised backend lacks review {missing} at {final}", code="CLAIM_AUDIT",
                    detail=f"{final}:")
        history(complete, {**claims, 61: {"scope": advertised}})
        run("advertised backend lacks a target CI record", code="CI_TARGET_SCOPE")
        history(complete, {38: {"ci": {job: ci[job] for job in sorted(CI_JOBS | {"idf/fixture"})}}})
        run("foundation matrix omits a completed backend", code="CI_TARGET_SCOPE", detail="38:")
        for result in ("pending", "cancelled"):
            jobs = {**ci, "native": {**ci["native"], "result": result}}
            history(complete, {**claims, 61: {"scope": advertised, "ci": jobs}})
            run(f"{result} CI run treated as incomplete", code="CI_TERMINAL")
        history(through(62, [61]), {62: {"verdict": "release-ready"}})
        run("release verdict without CI", code="RELEASE_CI")
        history(complete, {62: {"verdict": "release-ready",
                                "archive": {"candidate": REVISION, "members_sha256": "a" * 64,
                                            "contents_sha256": "c" * 64}}})
        run("release verdict with different archive bytes", code="RELEASE_ARCHIVE")
        print(f"PASS: {count} prompt metadata, evidence and resume checks")


if __name__ == "__main__":
    main()
