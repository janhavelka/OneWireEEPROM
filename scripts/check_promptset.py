#!/usr/bin/env python3
"""Check prompt metadata and suggest the next stage. No stage is executed."""

import argparse
import json
from pathlib import Path
import re
import sys

SHARED = (
    "START_HERE", "README", "COMMON", "SOURCE_MAP", "SILICON", "EVIDENCE",
    "CONVENTIONS", "ENGINEERING", "FULL_COVERAGE", "COVERAGE", "VERIFICATION",
    "CLI_CONTRACT", "DELEGATION", "PROGRESS", "HANDOFFS",
)
SECTIONS = (
    "Objective and boundaries", "Source audit", "Complete implementation work",
    "Verification and exit criteria", "Documentation and delegation", "Checkpoint and report",
)
REQUIREMENT = r"(?:OWE|TEDS)-R[0-9]{3}"
STATES = {"NOT_STARTED", "PARTIAL", "BLOCKED", "COMPLETE", "CLOSED"}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def unique_keys(pairs):
    result = {}
    for key, value in pairs:
        require(key not in result, f"duplicate JSON key {key}")
        result[key] = value
    return result


def rows(text, first_cell):
    for line in text.splitlines():
        if line.startswith("|") and line.endswith("|"):
            cells = [v.strip() for v in line[1:-1].split("|")]
            if re.fullmatch(first_cell, cells[0]):
                yield cells


def check_coverage(docs, coverage, claims):
    requirements = (docs / "requirements.md").read_text(encoding="utf-8")
    expected = {r[0] for r in rows(requirements, REQUIREMENT)}
    seen = set()
    for row in rows(coverage, REQUIREMENT):
        key = row[0]
        require(key not in seen and len(row) >= 3 and row[2], f"duplicate or invalid row {key}")
        owners = [s.strip() for s in row[1].split(",")]
        require(owners == [n for n, items in claims.items() if key in items], f"{key}: invalid owners")
        seen.add(key)
    require(set().union(*claims.values()) == expected, "prompt requirement inventory differs")
    require(expected and seen == expected, f"FULL_COVERAGE.md differs: {sorted(seen ^ expected)}")


def artifacts(names):
    return ", ".join(f"`{name}`" for name in names) or "None"


def check_stage(folder, stage, links):
    name = stage["file"]
    text = (folder / name).read_text(encoding="utf-8")
    lines = text.splitlines()
    require(lines and lines[0] == f"# {stage['id']} — {stage['title']}", f"{name}: title")
    require(f"Phase: **{stage['phase']}**. Type: **{stage['kind']}**." in text, f"{name}: phase/type")
    require(tuple(s[3:] for s in lines if s.startswith("## ")) == SECTIONS, f"{name}: sections")
    require(f"docs/reports/prompt_{stage['id']}.md" in text, f"{name}: missing report path")
    fields = {
        "Prerequisites": ", ".join(links[d] for d in stage["depends_on"]) or "None",
        "Produces": artifacts(stage["produces"]),
        "Consumes": artifacts(stage["consumes"]),
    }
    for label, value in fields.items():
        declarations = [s for s in lines if s.startswith(label + ":")]
        require(declarations == [f"{label}: {value}."], f"{name}: {label} differs from manifest")

    references = [s for s in lines if s.startswith("[Requirements](FULL_COVERAGE.md)")]
    require(len(references) == 1, f"{name}: requirement declaration")
    keys = re.findall(REQUIREMENT, references[0])
    require(keys and len(keys) == len(set(keys)), f"{name}: missing or duplicate requirements")
    return set(keys)


def validate(root):
    docs = root / "docs"
    folder = docs / "prompts"
    shared = {key: (folder / f"{key}.md").read_text(encoding="utf-8") for key in SHARED}
    for key, text in shared.items():
        require(text.strip(), f"{key}.md is empty")
    manifest = json.loads((folder / "SEQUENCE.json").read_text(encoding="utf-8"),
                          object_pairs_hook=unique_keys)
    require(isinstance(manifest, dict) and type(manifest.get("version")) is int
            and manifest["version"] == 2, "expected SEQUENCE.json version 2")
    for key in ("scope", "execution_order", "state"):
        require(isinstance(manifest.get(key), str) and manifest[key].strip(), f"missing {key}")
    stages = manifest.get("prompts")
    require(isinstance(stages, list) and stages, "missing or empty prompts array")
    index = list(rows(shared["README"], r"[0-9]+"))
    handoffs = list(rows(shared["HANDOFFS"], r"[0-9]+"))
    progress = list(rows(shared["PROGRESS"], r"\[[0-9]+\]\(.+\)"))
    for name, table in (("README", index), ("HANDOFFS", handoffs), ("PROGRESS", progress)):
        require(len(table) == len(stages), f"{name}.md: expected {len(stages)} stage rows")

    links, ancestors, producers, status, claims = {}, {}, {}, {}, {}
    for i, stage in enumerate(stages):
        require(isinstance(stage, dict), f"invalid stage at position {i + 1}")
        n = stage.get("id")
        require(type(n) is int and n > 0 and n not in links, f"invalid or duplicate stage ID {n}")
        for field in ("file", "title", "phase", "kind"):
            require(isinstance(stage.get(field), str) and stage[field].strip(), f"{n}: invalid {field}")
        name, title, kind = stage["file"], stage["title"], stage["kind"]
        require(re.fullmatch(rf"{n}_[a-z0-9-]+\.md", name), f"{n}: invalid filename")
        require(kind in {"software", "physical", "ci", "audit"}, f"{n}: invalid kind")
        deps = stage.get("depends_on")
        require(isinstance(deps, list) and all(type(d) is int and d in links for d in deps)
                and len(set(deps)) == len(deps), f"{n}: dependencies must be unique earlier IDs")
        ancestors[n] = set(deps).union(*(ancestors[d] for d in deps))
        for field in ("produces", "consumes"):
            names = stage.get(field)
            require(isinstance(names, list) and all(isinstance(v, str) and
                    re.fullmatch(r"[a-z][a-z0-9-]*", v) for v in names)
                    and len(names) == len(set(names)), f"{n}: invalid {field}")
        require(stage["produces"], f"{n}: missing outputs")
        for item in stage["consumes"]:
            require(producers.get(item) in ancestors[n], f"{n}: no reachable producer of {item}")
        for item in stage["produces"]:
            require(item not in producers, f"{n}: duplicate producer of {item}")
            producers[item] = n
        claims[str(n)] = check_stage(folder, stage, links)
        links[n] = f"[{n}]({name})"
        expected = [str(n), f"[{title}]({name})", ", ".join(map(str, deps)) or "—", kind]
        require(index[i] == expected, f"{n}: README.md index mismatch")
        handoff = handoffs[i]
        require(len(handoff) == 3 and handoff[:2] == [str(n), artifacts(stage["produces"])]
                and handoff[2], f"{n}: HANDOFFS.md mismatch")
        row = progress[i]
        require(len(row) == 3 and row[:2] == [links[n], title] and row[2], f"{n}: PROGRESS.md mismatch")
        status[n] = row[2].split()[0]
        require(status[n] in STATES, f"{n}: invalid progress status")
        if status[n] in {"COMPLETE", "BLOCKED", "PARTIAL"}:
            report = docs / "reports" / f"prompt_{n}.md"
            require(report.is_file() and report.read_text(encoding="utf-8").strip(),
                    f"{n}: missing stage report")
        if status[n] == "COMPLETE":
            require(all(status[d] == "COMPLETE" for d in deps), f"{n}: incomplete prerequisite")

    disk = {p.name for p in folder.glob("[0-9]*.md")}
    expected_files = {s["file"] for s in stages}
    require(disk == expected_files, f"stage file inventory differs: {sorted(disk ^ expected_files)}")
    check_coverage(docs, shared["FULL_COVERAGE"], claims)
    return stages, status


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--next", action="store_true", help="suggest the first eligible stage")
    args = parser.parse_args()
    try:
        stages, status = validate(args.root)
    except (OSError, ValueError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print(f"PASS: {len(stages)} stages, dependencies, handoffs, progress and requirement coverage")
    if args.next:
        for stage in stages:
            if status[stage["id"]] in {"NOT_STARTED", "PARTIAL"} and all(
                    status[d] == "COMPLETE" for d in stage["depends_on"]):
                print("Next candidate: docs/prompts/" + stage["file"])
                break
        else:
            print("Next candidate: none. Recheck outstanding gates and evidence.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
