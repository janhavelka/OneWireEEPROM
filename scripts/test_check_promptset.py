#!/usr/bin/env python3
"""Exercise the prompt checker on disposable plans and synthetic progress records."""

import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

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


def check_exports():
    sys.path.insert(0, str(ROOT / "scripts"))
    from check_promptset import validate_exports

    package = json.loads((ROOT / "library.json").read_text(encoding="utf-8"))
    validate_exports(ROOT, package)
    paths = package["export"]["include"]
    for change in (paths + paths[:1], paths + ["docs/**"], paths + ["../README.md"],
                   [p for p in paths if p != "docs/prompts/SEQUENCE.json"]):
        try:
            validate_exports(ROOT, {"export": {"include": change}})
        except ValueError:
            continue
        raise RuntimeError("an invalid package inventory passed")
    print("PASS: explicit package inventory, duplicate, wildcard, outside and omission checks")


def main():
    check_exports()
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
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

        def run(label, expected=None):
            nonlocal count
            result = subprocess.run(command, capture_output=True, text=True, encoding="utf-8")
            output = result.stdout + result.stderr
            if expected is None:
                valid = result.returncode != 0 and "ERROR:" in output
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

        def scenario(before, blocked, expected):
            states = {s["id"]: "COMPLETE" for s in stages[:before] if s["id"] not in blocked}
            states.update({i: "BLOCKED" for i in blocked})
            history(states)
            run(f"skip {blocked}", candidate(next(s for s in stages if s["id"] == expected)))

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
        if any(s["file"] == "26_audit-core.md" for s in stages):
            scenario(32, [31, 32], 33)
            scenario(38, [31, 32, 36, 37, 38], 39)
            scenario(53, [40, 41, 42, 43, 44, 46, 47, 48, 49, 50, 51, 52, 53], 54)
            scenario(55, [36, 37, 38], 60)
            scenario(58, [56, 57], 59)
            scenario(61, [38, 61], 62)
        else:
            scenario(8, [9], 35)
            scenario(14, [15], 16)
            scenario(next(i for i, s in enumerate(stages) if s["id"] == 32), [15, 18, 30], 32)
            scenario(next(i for i, s in enumerate(stages) if s["id"] == 62), [58, 59, 61], 62)
            scenario(next(i for i, s in enumerate(stages) if s["id"] == 66), [62, 63, 65], 66)
            scenario(len(stages) - 1, [61], 67)
        history({s["id"]: "COMPLETE" for s in stages})
        run("all finished", "Next candidate: none. All stages complete")
        print(f"PASS: {count} prompt metadata, evidence and resume checks")


if __name__ == "__main__":
    main()
