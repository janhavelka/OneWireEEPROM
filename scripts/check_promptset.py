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
    "AUDIT", "CLI_CONTRACT", "DELEGATION", "PROGRESS", "HANDOFFS",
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
    expected = {}
    for row in rows(requirements, REQUIREMENT):
        require(len(row) == 3 and row[0] not in expected, f"invalid requirement {row[0]}")
        expected[row[0]] = " ".join(row[1:])
    seen = set()
    for row in rows(coverage, REQUIREMENT):
        key = row[0]
        require(key not in seen and len(row) == 3, f"duplicate or invalid row {key}")
        owners = [s.strip() for s in row[1].split(",")]
        require(owners == [n for n, items in claims.items() if key in items], f"{key}: invalid owners")
        require(row[2] == expected.get(key), f"{key}: obligation or evidence drift")
        seen.add(key)
    require(set().union(*claims.values()) == set(expected), "prompt requirement inventory differs")
    require(expected and seen == set(expected), "FULL_COVERAGE.md differs from the register")


def nonempty_sections(text, headings, name):
    parts = re.split(r"^## (.+)$", text, flags=re.M)
    sections = dict(zip(parts[1::2], parts[2::2]))
    for heading in headings:
        require(sections.get(heading, "").strip(), f"{name}: empty or missing {heading}")
    return sections


def check_report(docs, stage, cell, indexed):
    n = stage["id"]
    filename = f"prompt_{n}.md"
    path = docs / "reports" / filename
    if cell == "NOT_STARTED":
        require(not path.exists() and n not in indexed, f"{n}: unexpected report")
        return cell
    state = cell.split()[0]
    require(state in STATES - {"NOT_STARTED"} and
            cell == f"{state} [report](../reports/{filename})", f"{n}: invalid progress status or link")
    require(path.is_file(), f"{n}: missing stage report")
    text = path.read_text(encoding="utf-8")
    require(text.splitlines()[:1] == [f"# Prompt {n} — {stage['title']}"], f"{n}: report title")
    header = text.split("\n## ", 1)[0]
    pairs = list(rows(header, r"Stage|Status|Revision|Outputs|Checks"))
    require(len(pairs) == 5 and all(len(r) == 2 for r in pairs), f"{n}: report fields")
    fields = dict(pairs)
    revision = fields.get("Revision", "")
    require(fields.get("Stage") == str(n) and fields.get("Status") == state and
            fields.get("Outputs") == artifacts(stage["produces"]), f"{n}: report identity")
    require(re.fullmatch(r"[a-f0-9]{40}", revision), f"{n}: revision must be a full SHA")
    checks = fields.get("Checks")
    require(checks in {"PASS", "NOT RUN", "BLOCKED", "FAIL"} and
            (state != "COMPLETE" or checks == "PASS"), f"{n}: checks do not support status")
    sections = ["Evidence", "Review", "Next action"]
    if state == "CLOSED":
        sections.append("Owner decision")
    nonempty_sections(text, sections, filename)
    require(indexed.get(n) == [str(n), f"[report]({filename})", revision, state],
            f"{n}: report index mismatch")
    return state


def available(stage, status):
    alternatives = stage.get("requires_any", [])
    return (all(status[d] == "COMPLETE" for d in stage["depends_on"]) and
            (not alternatives or any(status[d] == "COMPLETE" for d in alternatives)))


def requirement_label(stage):
    required = ", ".join(map(str, stage["depends_on"])) or "—"
    if "requires_any" in stage:
        required += " + one of " + ", ".join(map(str, stage["requires_any"]))
    return required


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

    choices = [s for s in lines if s.startswith("One of:")]
    alternatives = stage.get("requires_any", [])
    expected = "One of: " + ", ".join(links[d] for d in alternatives) + "."
    require(choices == ([expected] if alternatives else []), f"{name}: alternative prerequisites")
    parts = nonempty_sections(text, SECTIONS, name)
    objective = parts[SECTIONS[0]].strip()
    description, sep, tokens = objective.partition("[Requirements](FULL_COVERAGE.md) · ")
    keys = tokens.strip().split(", ")
    require(description.strip() and sep and len(keys) == len(set(keys)) and
            all(re.fullmatch(REQUIREMENT, key) for key in keys), f"{name}: invalid requirements")
    return set(keys), " ".join(description.split())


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

    reports = (docs / "reports" / "index.md").read_text(encoding="utf-8")
    indexed = {}
    for row in rows(reports, r"[0-9]+"):
        number = int(row[0])
        require(number not in indexed, f"{number}: duplicate report index row")
        indexed[number] = row
    links, ancestors, producers, status, claims = {}, {}, {}, {}, {}
    stages_by_id = {}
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
        if "requires_any" in stage:
            choices = stage["requires_any"]
            require(isinstance(choices, list) and choices and
                    all(type(d) is int and d in links and d not in deps for d in choices)
                    and len(choices) == len(set(choices)), f"{n}: invalid alternatives")
        # Only unconditional predecessors may supply unconditional artifacts.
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
        require(all(set(stages_by_id[d]["produces"]) & set(stage["consumes"]) for d in deps),
                f"{n}: required handoff missing from inputs")
        stages_by_id[n] = stage
        claims[str(n)], objective = check_stage(folder, stage, links)
        links[n] = f"[{n}]({name})"
        expected = [str(n), f"[{title}]({name})", requirement_label(stage), kind]
        require(index[i] == expected, f"{n}: README.md index mismatch")
        handoff = handoffs[i]
        require(len(handoff) == 3 and handoff[:2] == [str(n), artifacts(stage["produces"])]
                and " ".join(handoff[2].split()) == objective, f"{n}: HANDOFFS.md mismatch")
        row = progress[i]
        require(len(row) == 3 and row[:2] == [links[n], title] and row[2], f"{n}: PROGRESS.md mismatch")
        status[n] = check_report(docs, stage, row[2], indexed)
        if status[n] == "COMPLETE":
            require(available(stage, status), f"{n}: incomplete prerequisite")

    require(list(indexed) == [n for n in links if status[n] != "NOT_STARTED"],
            "report index must follow sequence order")
    actual_reports = {p.name for p in (docs / "reports").glob("prompt_*.md")}
    require(actual_reports == {f"prompt_{n}.md" for n in indexed}, "unexpected stage report")
    disk = {p.name for p in folder.glob("[0-9]*.md")}
    expected_files = {s["file"] for s in stages}
    require(disk == expected_files, f"stage file inventory differs: {sorted(disk ^ expected_files)}")
    check_coverage(docs, shared["FULL_COVERAGE"], claims)
    return stages, status


def validate_exports(root, package):
    """Check exact paths without Git in a source distribution."""
    names = package.get("export", {}).get("include", [])
    require(isinstance(names, list) and all(isinstance(p, str) for p in names),
            "invalid export inventory")
    require(len(names) == len(set(names)), "duplicate export")
    for name in names:
        path = root / name
        require(name and not name.startswith(".") and not Path(name).is_absolute()
                and ".." not in Path(name).parts and Path(name).as_posix() == name
                and not any(ch in name for ch in "*?[]\\:")
                and not path.is_symlink() and path.resolve().is_relative_to(root.resolve())
                and path.is_file(), f"unsafe or missing export: {name}")
    required = {"library.json", "scripts/check_repository.py", "scripts/check_promptset.py",
                "scripts/test_check_promptset.py", "AGENTS.md", "START_HERE.md", "CLAUDE.md"}
    required.update(f"docs/prompts/{key}.md" for key in SHARED)
    required.update({"docs/prompts/SEQUENCE.json", "docs/prompts/AUDIT.md", "docs/reports/index.md"})
    required.update(p.relative_to(root).as_posix()
                    for pattern in ("prompts/[0-9]*.md", "reports/prompt_*.md")
                    for p in (root / "docs").glob(pattern))
    missing = required.difference(names)
    require(not missing, f"missing from package: {sorted(missing)}")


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
            if status[stage["id"]] in {"NOT_STARTED", "PARTIAL"} and available(stage, status):
                print("Next candidate: docs/prompts/" + stage["file"])
                break
        else:
            waiting = [str(n) for n, value in status.items() if value != "COMPLETE"]
            if waiting:
                print("Next candidate: none. Unresolved stages: " + ", ".join(waiting))
            else:
                print("Next candidate: none. All stages complete.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
