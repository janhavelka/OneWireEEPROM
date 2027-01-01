#!/usr/bin/env python3
"""Check prompt metadata and suggest the next stage. No stage is executed."""

import argparse
from contextlib import contextmanager
from datetime import date
from functools import lru_cache
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
from uuid import uuid4

SHARED = (
    "START_HERE", "README", "COMMON", "REUSE", "SOURCE_MAP", "SILICON", "EVIDENCE",
    "CONVENTIONS", "ENGINEERING", "FULL_COVERAGE", "COVERAGE", "VERIFICATION", "PARITY",
    "AUDIT", "ASSURANCE", "CLI_CONTRACT", "DELEGATION", "PROGRESS", "HANDOFFS",
)
SECTIONS = (
    "Objective and boundaries", "Source audit", "Complete implementation work",
    "Verification and exit criteria", "Documentation and delegation", "Checkpoint and report",
)
REQUIREMENT = r"(?:OWE|TEDS)-R[0-9]{3}"
STATES = {"NOT_STARTED", "PARTIAL", "BLOCKED", "COMPLETE", "CLOSED"}
RESULTS = {"PASS", "NOT RUN", "BLOCKED", "FAIL"}
# Report identifiers describe the plan, never the set of supported devices.
BASELINE = {"ds2431", "ds24b33"}
# The transition cases in SILICON.md and stage 45. An additional speed
# mapping belongs with the corresponding exact-profile review.
TRANSITIONS = {
    **dict.fromkeys(BASELINE | {"ds24b33a", "ds28e07", "ds28ec20", "ds28ec20a",
                               "ds28e04-100", "ds28e54"}, "45:dual-speed"),
    "ds28e05": "45:overdrive-only",
}
EPROM = {"ds2502", "ds2505", "ds2506"}
PROFILE_PARTS = {
    40: {"ds2430a"}, 41: {"ds2433", "ds24b33a"}, 42: {"ds28e07"},
    43: {"ds28ec20", "ds28ec20a"}, 46: {"ds28e05"}, 47: {"ds28e04-100"},
    48: {"tmf0008", "tmf0020", "tmf0064"}, 49: EPROM, 50: EPROM,
    51: {"ds2432", "ds28e54"}, 52: {"gx2431", "gx2431d"},
    53: {"gxe00", "gx28e07", "gx28ec20", "gx2505"},
}
EXTENSIONS = set(PROFILE_PARTS) | {45, 64, 65}
CAMPAIGNS = {56, 57, 58}
HIL_CASES = (56, 57, 58, 59)
HIL = 67
BACKENDS = {31, 32}
SCOPE_PRODUCERS = EXTENSIONS | CAMPAIGNS | BACKENDS
REVIEW_INPUTS = {36: {31}, 37: {32}, 38: BACKENDS, 39: BACKENDS, 44: {40, 41, 42, 43},
                 54: EXTENSIONS, 59: CAMPAIGNS, 62: SCOPE_PRODUCERS}
CLAIM_AUDIT = {31: 36, 32: 37, **dict.fromkeys(EXTENSIONS, 54),
               **dict.fromkeys(CAMPAIGNS, 59)}
SCOPED_DECISIONS = set(CLAIM_AUDIT.values()) | {44}
SCOPE_KEY = re.compile(r"[1-9][0-9]*:[a-z0-9][a-z0-9._-]*(?:/[a-z0-9][a-z0-9._-]*)*")
ARCHIVE_STAGES = {29, 34, 35, 61, 62}
CI_STAGES = {38, 61}
CI_JOBS = {"native", "native-debug", "sanitizer", "package", "package-windows", "runner", "doxygen"}
PARITY_REVIEWS = {4, 26, 39, 62}


@contextmanager
def workspace(parent):
    # Inherit the build directory's permissions. On Windows, a private
    # tempfile directory can exclude the restricted token running CTest.
    parent = parent.resolve()
    path = parent / f"build-promptset-{uuid4().hex}"
    path.mkdir()
    try:
        yield path
    finally:
        if path.resolve() != path or path.parent != parent:
            raise RuntimeError("unexpected test directory")
        shutil.rmtree(path)


def require(code, condition, message):
    if not condition:
        raise CheckError(code, message)


class CheckError(ValueError):
    def __init__(self, code, message):
        self.code = code
        super().__init__(f"[{code}] {message}")


def decode_json(text):
    try:
        return json.loads(text, object_pairs_hook=unique_keys)
    except json.JSONDecodeError as error:
        raise CheckError("JSON_SYNTAX", str(error)) from error


def git_commits(root):
    git = shutil.which("git")
    if git is None:
        return None

    def run(*args):
        return subprocess.run([git, "--no-replace-objects", "-C", str(root), *args],
                              capture_output=True, text=True, encoding="utf-8")

    result = run("rev-parse", "--show-toplevel")
    if result.returncode or Path(result.stdout.strip()).resolve() != root.resolve():
        require("GIT_CONTEXT", not (root / ".git").exists(), result.stderr.strip())
        return None

    @lru_cache(maxsize=None)
    def is_commit(revision, within=None):
        if within is not None:
            return run("merge-base", "--is-ancestor", revision, within).returncode == 0
        result = run("cat-file", "-t", revision)
        return result.returncode == 0 and result.stdout.strip() == "commit"

    return is_commit


def check_revision(revision, context, is_commit, within=None):
    require("REVISION_FORMAT", isinstance(revision, str) and
            re.fullmatch(r"[a-f0-9]{40}", revision), f"{context}: revision must be a full SHA")
    require("REVISION_OBJECT", is_commit is None or is_commit(revision),
            f"{context}: {revision} is not a local Git commit")
    require("REVISION_HISTORY", is_commit is None or within is None or is_commit(revision, within),
            f"{context}: {revision} is not in the history of {within}")


def unique_keys(pairs):
    result = {}
    for key, value in pairs:
        require("JSON_DUPLICATE", key not in result, f"duplicate JSON key {key}")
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
        require("REQUIREMENT_ROW", len(row) == 3 and row[0] not in expected, f"invalid requirement {row[0]}")
        expected[row[0]] = " ".join(row[1:])
    seen = set()
    for row in rows(coverage, REQUIREMENT):
        key = row[0]
        require("COVERAGE_ROW", key not in seen and len(row) == 3, f"duplicate or invalid row {key}")
        owners = [s.strip() for s in row[1].split(",")]
        require("COVERAGE_OWNERS", owners == [n for n, items in claims.items() if key in items], f"{key}: invalid owners")
        require("COVERAGE_DRIFT", row[2] == expected.get(key), f"{key}: obligation or evidence drift")
        seen.add(key)
    require("REQUIREMENT_INVENTORY", set().union(*claims.values()) == set(expected), "prompt requirement inventory differs")
    require("COVERAGE_INVENTORY", expected and seen == set(expected), "FULL_COVERAGE.md differs from the register")


def check_parity(matrix, claims):
    """Check plan ownership. Independent reviews assess feature equivalence."""
    areas = {"API", "Helpers", "CLI", "Examples", "Tests", "Documentation",
             "Tooling", "CI", "Packaging", "Release", "Review"}
    expected = {n for n, items in claims.items() if "OWE-R014" in items}
    # These peer entry points need individual dispositions even if all are
    # omitted. Coverage by area or by stage alone cannot detect their loss.
    comparisons = {"readCurrentAddress", "enterSleep", "wp", "waitUntilReady"}
    # Mandatory features must retain their own producer, even if another
    # row still lists that stage. Reviews check the behavior of each route.
    required = (
        ("API", {"35"}, {"resumeVerifiedWrite"}),
        ("Helpers", {"27"}, {"fill", "fillVerify", "writeVerify", "update", "updateByte",
                             "crc32Update", "crc32"}),
        ("Helpers", {"27", "28"}, {"TypedMemory.h"}),
        ("CLI", {"30"}, {"xfer_stats", "xfer_assert", "xfer_reset", "console", "heap",
                         "stress", "watch", "selftest", "crc", "protection", "lock"}),
        ("Tests", {"33", "55", "56", "59"}, {"soak"}),
        ("Documentation", {"2", "38"}, {"Doxyfile"}),
        ("Documentation", {"2", "60"}, {"SECURITY.md"}),
        ("Documentation", {"31", "60"}, {"ESP_IDF.md"}),
        ("Documentation", {"20", "40", "50", "51", "60"}, {"IRREVERSIBLE_OPERATIONS.md"}),
        ("Tooling", {"29", "34"}, {"generate_version.py"}),
        ("Release", {"60", "61", "62"}, {"RELEASE_CHECKLIST.md"}),
    )
    compared, assigned = set(), set()
    seen, owners, covered, reviews = set(), set(), set(), set()
    require("PARITY_ROW", all(line.startswith("|") and line.endswith("|")
                              for line in matrix.splitlines() if "|" in line),
            "PARITY.md: incomplete table row")
    table = list(rows(matrix, r".*"))
    header = ["Area", "Peer features", "Decision", "Stages", "Adaptation, test or reason"]
    require("PARITY_ROW", table[:2] == [header, ["---"] * len(header)],
            "PARITY.md: missing or invalid table header")
    for row in table[2:]:
        require("PARITY_ROW", len(row) == len(header) and all(row) and row[0] in areas
                and not placeholder(row[1]) and not placeholder(row[4])
                and row[2] in {"adopt", "adapt", "omit"} and row[1] not in seen,
                f"PARITY.md: invalid or duplicate feature row {row}")
        symbols = set(re.findall(r"`([\w.]+)`", row[1]))
        entries = comparisons & symbols
        require("PARITY_COMPARISON", len(entries) <= 1 and entries.isdisjoint(compared),
                f"PARITY.md: give each of {sorted(entries)} one separate disposition")
        compared.update(entries)
        stages = [n.strip() for n in row[3].split(",")]
        require("PARITY_OWNER", set(stages) <= expected and len(stages) == len(set(stages)),
                f"PARITY.md: invalid OWE-R014 owners for {row[1]}")
        for area, producers, features in required:
            if row[0] != area:
                continue
            matched = features & symbols
            if matched:
                require("PARITY_FEATURE", matched.isdisjoint(assigned) and row[2] != "omit"
                        and producers.issubset(stages),
                        f"PARITY.md: {sorted(matched)} need one assignment to {sorted(producers)}")
                assigned.update(matched)
        seen.add(row[1])
        owners.update(stages)
        covered.add(row[0])
        if row[0] == "Review":
            reviews.update(stages)
    require("PARITY_AREAS", covered == areas, "PARITY.md: incomplete feature areas")
    require("PARITY_COMPARISON", comparisons == compared, f"PARITY.md: missing {sorted(comparisons - compared)}")
    for area, producers, features in required:
        require("PARITY_FEATURE", features <= assigned,
                f"PARITY.md: {area} missing {sorted(features - assigned)} at stages {sorted(producers)}")
    require("PARITY_COVERAGE", owners == expected and set(map(str, PARITY_REVIEWS | {1})) <= reviews,
            "PARITY.md: OWE-R014 producers or reviews missing")


def stage_range(label, ids, code, context):
    match = re.fullmatch(r"([1-9]\d*)(?:\s*(?:[–-]|to|through)\s*([1-9]\d*))?", label, re.I)
    require(code, match, f"{context}: invalid stage range {label}")
    start = int(match[1])
    end = int(match[2] or match[1])
    require(code, start <= end <= max(ids) and all(n in ids for n in range(start, end + 1)),
            f"{context}: unknown or reversed stage range {label}")
    return list(range(start, end + 1))


def check_stage_references(folder, shared, stages, report_index):
    names = {stage["id"]: stage["file"] for stage in stages}
    covered = []
    for row in rows(shared["COVERAGE"], r"(?!Stages$|---$).*"):
        require("PATH_ROW", len(row) == 2 and row[1], f"COVERAGE.md: invalid row {row[0]}")
        covered.extend(stage_range(row[0], names, "PATH_RANGE", "COVERAGE.md"))
    require("PATH_ORDER", covered == list(names), "COVERAGE.md: ranges must cover the sequence once in order")
    documents = {f"{key}.md": value for key, value in shared.items()}
    documents["reports/index.md"] = report_index
    documents.update({name: (folder / name).read_text(encoding="utf-8") for name in names.values()})
    documents.update({path.name: path.read_text(encoding="utf-8")
                      for path in (folder.parent / "reports").glob("prompt_*.md")})
    item = r"\d+(?:\s*(?:[–-]|to|through)\s*\d+)?(?![\w–-]|\.\d)"
    separator = r"(?:,\s*(?:(?:and|or)\s+)?|\s+(?:and|or)\s+|\s*/\s*)"
    noun = r"(?:stage|prompt|review|audit|campaign|backend)s?"
    external = r"(?:TEDS|SensorCore|FieldCore|MachineCore)"
    references = re.compile(rf"\b({external}\s+)?{noun}\s+#?({item}(?:{separator}{item})*)", re.I)
    for name, body in documents.items():
        for label, target in re.findall(
                r"\[([^\]]+)\]\((?:\./|\.\./prompts/)?(\d+_[\w-]+\.md)(?:#[^)]*)?\)", body):
            number = int(target.split("_", 1)[0])
            stated = re.match(rf"^(?:{noun}\s+)?#?(\d+)\b", label, re.I)
            require("STAGE_REFERENCE", names.get(number) == target and
                    (not stated or int(stated[1]) == number),
                    f"{name}: invalid stage link [{label}]({target})")
        for project, group in references.findall(body):
            if project:
                # Consumer stages have their own manifests. A subsequent
                # unqualified reference in the same report is still local.
                continue
            for label in re.findall(item, group, re.I):
                stage_range(label, names, "STAGE_REFERENCE", name)
        for number in re.findall(r"\bprompt_(\d+)\.md\b", body):
            stage_range(number, names, "STAGE_REFERENCE", name)
    for name in ("VERIFICATION.md", "reports/index.md"):
        for row in rows(documents[name], r"\d.*"):
            for label in re.split(separator, row[0]):
                stage_range(label, names, "STAGE_REFERENCE", name)


def nonempty_sections(text, headings, name):
    parts = re.split(r"^## (.+)$", text, flags=re.M)
    sections = dict(zip(parts[1::2], parts[2::2]))
    require("SECTION_DUPLICATE", len(sections) == len(parts[1::2]), f"{name}: repeated section")
    for heading in headings:
        require("SECTION_EMPTY", sections.get(heading, "").strip(), f"{name}: empty or missing {heading}")
    return sections


def placeholder(text):
    return text.strip().lower().strip(".") in {"", "todo", "tbd", "pending", "n/a", "placeholder"}


def check_report(docs, stage, cell, indexed, is_commit, template):
    n = stage["id"]
    filename = f"prompt_{n}.md"
    path = docs / "reports" / filename
    if cell == "NOT_STARTED":
        require("REPORT_UNEXPECTED", not path.exists() and n not in indexed, f"{n}: unexpected report")
        return cell, None
    state = cell.split()[0]
    require("PROGRESS_STATUS", state in STATES - {"NOT_STARTED"} and
            cell == f"{state} [report](../reports/{filename})", f"{n}: invalid progress status or link")
    require("REPORT_MISSING", path.is_file(), f"{n}: missing stage report")
    text = path.read_text(encoding="utf-8")
    require("REPORT_TITLE", text.splitlines()[:1] == [f"# Prompt {n} — {stage['title']}"], f"{n}: report title")
    header = text.split("\n## ", 1)[0]
    pairs = list(rows(header, r"Stage|Status|Revision|Outputs|Checks"))
    require("REPORT_FIELDS", len(pairs) == 5 and all(len(r) == 2 for r in pairs), f"{n}: report fields")
    fields = dict(pairs)
    revision = fields.get("Revision", "")
    require("REPORT_IDENTITY", fields.get("Stage") == str(n) and fields.get("Status") == state and
            fields.get("Outputs") == artifacts(stage["produces"]), f"{n}: report identity")
    check_revision(revision, filename, is_commit)
    checks = fields.get("Checks")
    require("REPORT_CHECKS", checks in RESULTS and
            (state != "COMPLETE" or checks == "PASS"), f"{n}: checks do not support status")
    sections = ["Evidence", "Review", "Next action", "Evidence record"]
    if state == "CLOSED":
        sections.append("Owner decision")
    parts = nonempty_sections(text, sections, filename)
    for heading in sections:
        body = " ".join(parts[heading].split())
        require("REPORT_TEMPLATE", not placeholder(body) and
                not any(instruction in body for instruction in template.get(heading, ())),
                f"{filename}: unreplaced {heading} instructions")
    require("REPORT_INDEX", indexed.get(n) == [str(n), f"[report]({filename})", revision, state],
            f"{n}: report index mismatch")
    fenced = re.fullmatch(r"\s*~~~json\n(.*?)\n~~~\s*", parts["Evidence record"], re.S)
    require("EVIDENCE_RECORD", fenced, f"{filename}: expected one fenced JSON evidence record")
    record = decode_json(fenced[1])
    fields = {"alternative", "inputs", "reopened", "evidence", "scope", "archive", "ci", "verdict"}
    if n in SCOPED_DECISIONS:
        fields.add("accepted")
    if n in CAMPAIGNS | {64, 65}:
        fields.add("uses")
    require("EVIDENCE_RECORD", isinstance(record, dict) and set(record) == fields,
            f"{filename}: invalid evidence record fields")
    require("EVIDENCE_ITEMS", isinstance(record["evidence"], list) and record["evidence"] and
            all(isinstance(item, dict) and set(item) == {"reference", "result"} and
                isinstance(item["reference"], str) and not placeholder(item["reference"]) and
                isinstance(item["result"], str) and item["result"] in RESULTS
                for item in record["evidence"]) and
            (state != "COMPLETE" or any(item["result"] == "PASS" for item in record["evidence"])),
            f"{filename}: evidence needs concrete references and results")
    archive = record["archive"]
    if archive is not None or (n in ARCHIVE_STAGES and state == "COMPLETE"):
        require("ARCHIVE_IDENTITY", n in ARCHIVE_STAGES and isinstance(archive, dict) and
                set(archive) == {"candidate", "members_sha256", "contents_sha256"} and
                archive["candidate"] == revision and all(
                    isinstance(archive[key], str) and re.fullmatch(r"[a-f0-9]{64}", archive[key])
                    for key in ("members_sha256", "contents_sha256")),
                f"{filename}: archive identity must describe the report candidate")
    verdict = record["verdict"]
    require("PRODUCT_VERDICT", (verdict is None and (state != "COMPLETE" or n != 62)) or
            (verdict == "partial" and stage["kind"] == "audit" and state == "COMPLETE") or
            (n == 62 and state == "COMPLETE" and verdict == "release-ready"),
            f"{filename}: final review must give a partial or release-ready product verdict")
    ci = record["ci"]
    require("CI_RECORD", isinstance(ci, dict) and (not ci or n in CI_STAGES) and
            all(isinstance(job, dict) and set(job) == {"revision", "result", "url"} and
                job["revision"] == revision and
                job["result"] in ("success", "failure", "cancelled", "pending", "skipped", "unavailable") and
                isinstance(job["url"], str) and (re.fullmatch(r"https://[^\s/]+/\S+", job["url"]) or
                                                 job["result"] == "unavailable" and not job["url"])
                for job in ci.values()),
            f"{filename}: record exact candidate job results and links")
    if n in CI_STAGES and state == "COMPLETE":
        require("CI_TERMINAL", CI_JOBS <= ci.keys() and all(job["result"] == "success" for job in ci.values()),
                f"{filename}: required CI jobs must report terminal success")
    return state, {**record, "revision": revision}


def report_instructions(index):
    instructions = {}
    for sample in re.findall(r"^~~~markdown\n(.*?)^~~~$", index, re.M | re.S):
        parts = re.split(r"^## (.+)$", sample, flags=re.M)
        for heading, body in zip(parts[1::2], parts[2::2]):
            instructions[heading] = [" ".join(p.split()) for p in body.strip().split("\n\n") if p.strip()]
    return instructions


def was_complete(n, statuses, reports):
    """Reopened work may keep citing a producer that finished before."""
    return statuses[n] in {"COMPLETE", "CLOSED"} or (
        statuses[n] in {"PARTIAL", "BLOCKED"} and reports[n]["reopened"] is not None)


def check_report_inputs(stage, state, report, statuses, reports, is_commit):
    n = stage["id"]
    choices = stage.get("requires_any", [])
    selected = report["alternative"]
    require("REPORT_ALTERNATIVE", (selected is None and (not choices or state == "CLOSED")) or
            (type(selected) is int and selected in choices and state != "CLOSED"),
            f"{n}: record one declared alternative for started work")

    reopened = report["reopened"]
    if reopened is not None:
        require("REPORT_REOPENED", state in {"PARTIAL", "BLOCKED"} and
                isinstance(reopened, str) and re.fullmatch(r"\d{4}-\d{2}-\d{2}", reopened),
                f"{n}: reopened work must be PARTIAL or BLOCKED and carry a date")
        try:
            date.fromisoformat(reopened)
        except ValueError as error:
            raise CheckError("REPORT_REOPENED", f"{n}: invalid reopening date") from error

    inputs = report["inputs"]
    retired = stage.get("requires_resolved", [])
    required = stage["depends_on"] + retired + ([selected] if selected is not None else [])
    if state == "CLOSED":
        required = []
    elif "uses" in report and isinstance(inputs, dict):
        # Multiple delivered rows can have different alternative producers.
        required += [d for d in choices if d != selected and str(d) in inputs]
    require("REPORT_INPUTS", isinstance(inputs, dict) and set(inputs) == {str(d) for d in required},
            f"{n}: input revisions must identify the required and selected producers")
    for d in required:
        accepted = {"COMPLETE", "CLOSED"} if d in retired else {"COMPLETE"}
        history = reopened is not None and was_complete(d, statuses, reports)
        require("PREREQUISITE", statuses[d] in accepted or history, f"{n}: incomplete prerequisite {d}")
        check_revision(inputs[str(d)], f"{n}: input {d}", is_commit)
        require("INPUT_STALE", reopened is not None or inputs[str(d)] == reports[d]["revision"],
                f"{n}: input {d} revision differs from the current producer")


def scope_producer(key):
    return int(key.split(":", 1)[0])


def scope_id(key):
    return key.split(":", 1)[1]


def part_name(profile, key):
    parts = profile.split(".")
    require("PROFILE_ID", all(parts), f"{key}: empty profile qualifier")
    return parts[0]


def route(key):
    """Return the scalar fields shared by a backend, integration and campaign."""
    fields = scope_id(key).split("/")
    require("BACKEND_OPERATION", len(fields) == 4 and fields[2] in {"standard", "overdrive"}
            and fields[3] in {"read", "program"}, f"{key}: expected setup/profile/speed/operation")
    _, profile, speed, operation = fields
    part = part_name(profile, key)
    require("BACKEND_PROFILE", part in BASELINE or any(part in parts for parts in PROFILE_PARTS.values()),
            f"{key}: unknown profile")
    require("ROW_SIMULATOR", operation != "program" or part not in EPROM | {"gx2505"},
            f"{key}: no physical EPROM programming path")
    require("ROW_SPEED", TRANSITIONS.get(part) != "45:overdrive-only" or speed == "overdrive",
            f"{key}: {part} requires overdrive")
    return profile, speed, operation, part not in BASELINE


def check_profile_row(key):
    producer = scope_producer(key)
    fields = scope_id(key).split("/")
    part = part_name(fields[0], key)
    require("PROFILE_ROW", len(fields) == 2 and part in PROFILE_PARTS[producer],
            f"{key}: expected an exact profile/operation from stage {producer}")
    if producer in {49, 50} or part == "gx2505":
        require("PROFILE_ROW", fields[1] == ("program" if producer == 50 else "read"),
                f"{key}: keep EPROM reads and simulated programming separate")


def check_row_producers(stage, row, sources):
    n = stage["id"]
    by_id = {scope_producer(k): k for k in sources}
    require("ROW_MULTIPLE", len(by_id) == len(sources),
            f"{n}: multiple rows from one producer for {row}")
    if n == 64:
        require("ROW_INPUTS", len(sources) == 1 and by_id.keys() <= set(stage["requires_any"]),
                f"{n}: expected one profile producer for {row}")
        source = next(iter(sources))
        require("ROW_PROFILE", scope_id(row) == scope_id(source),
                f"{n}: {row} does not match {source}")
        return None

    backends = [k for k in sources if scope_producer(k) in BACKENDS]
    require("ROW_INPUTS", len(backends) == 1, f"{n}: expected one backend for {row}")
    backend = backends[0]
    require("ROW_BACKEND", scope_id(backend) == scope_id(row),
            f"{n}: {row} does not match {backend}")
    profile, speed, operation, optional = route(row)
    fast = speed == "overdrive"
    if n in {56, 57}:
        require("ROW_BASELINE", not optional and not fast and operation == ("read" if n == 56 else "program"),
                f"{n}: wrong baseline campaign for {row}")
        required = {56} if n == 57 else set()
    elif n == 65:
        require("ROW_SPEED", fast, f"{n}: expected overdrive for {row}")
        required = {45}
    else:
        require("ROW_INPUTS", optional or fast, f"{n}: use 56 or 57 for standard baseline work")
        required = {65} if fast else set()
    if optional:
        required.add(64)
    require("ROW_INPUTS", by_id.keys() - BACKENDS == required,
            f"{n}: wrong producer combination for {row}")
    if n == 65:
        transition = TRANSITIONS.get(part_name(profile, row))
        require("ROW_TRANSITION", transition == by_id[45],
                f"65: {row} requires {transition or 'a reviewed transition mapping'}")
    if optional:
        require("ROW_PROFILE", by_id[64] == f"64:{profile}/{operation}",
                f"{n}: {row} does not match {by_id[64]}")
    return backend


def check_row_inputs(stage, state, report, statuses, reports, is_commit):
    """Keep integrations and campaigns tied to their specific conditional handoffs."""
    n = stage["id"]
    uses = report["uses"]
    require("ROW_INPUTS", isinstance(uses, dict) and uses.keys() == report["scope"].keys(),
            f"{n}: each delivered row needs its own inputs")
    alternatives = set()
    for row, sources in uses.items():
        require("ROW_INPUTS", isinstance(sources, dict) and all(SCOPE_KEY.fullmatch(k) for k in sources),
                f"{n}: invalid inputs for {row}")
        backend = check_row_producers(stage, row, sources)
        if n == 58 and row.endswith("/program"):
            observation = row.removesuffix("/program") + "/read"
            read_sources = uses.get(observation)
            require("ROW_OBSERVATION", isinstance(read_sources, dict) and
                    backend.removesuffix("/program") + "/read" in read_sources,
                    f"58: {row} requires a local observation on the same backend")
        for key, revision in sources.items():
            producer = scope_producer(key)
            check_revision(revision, f"{row}: {key}", is_commit)
            if producer in BACKENDS and n in CAMPAIGNS:
                alternatives.add(CLAIM_AUDIT[producer])
            elif producer in stage["requires_any"]:
                alternatives.add(producer)
            if report["reopened"] is not None:
                require("ROW_STALE", was_complete(producer, statuses, reports),
                        f"{n}: {row} cites a row that {producer} never delivered")
                continue
            require("ROW_STALE", statuses[producer] == "COMPLETE" and
                    reports[producer]["scope"].get(key) == revision,
                    f"{n}: {row} requires current producer row {key}")
            if n in CAMPAIGNS and producer != 56:
                audit = CLAIM_AUDIT[producer]
                require("ROW_REVIEW", statuses[audit] == "COMPLETE" and key in reports[audit]["accepted"],
                        f"{n}: {row} requires acceptance of {key} in {audit}")
            if producer in {56, 65}:
                previous = reports[producer]["uses"][key]
                expected = backend
                if producer == 56:
                    expected = expected.rsplit("/", 1)[0] + "/read"
                require("ROW_BACKEND", expected in previous,
                        f"{n}: {row} changed backend from {key}")
    recorded = {d for d in stage["requires_any"] if str(d) in report["inputs"]}
    require("ROW_ALTERNATIVE", alternatives <= recorded and (state != "COMPLETE" or alternatives == recorded),
            f"{n}: alternatives must match delivered rows")


def supporting_rows(reports, key):
    sources = set(reports[scope_producer(key)].get("uses", {}).get(key, {}))
    if key.startswith("58:") and key.endswith("/program"):
        sources.add(key.removesuffix("/program") + "/read")
    return sources


def check_claims(n, advertised, statuses, reports):
    # Check forward dependencies first, then ensure no bare producer was
    # advertised without the corresponding consumer integration.
    integrated = set()
    for key, revision in advertised.items():
        producer = scope_producer(key)
        audit = CLAIM_AUDIT[producer]
        require("CLAIM_AUDIT", statuses[audit] == "COMPLETE" and
                reports[audit]["scope"].get(key) == revision and key in reports[audit]["accepted"],
                f"{n}: {key} at {revision} requires acceptance in completed review {audit}")
        require("CLAIM_SIMULATOR", producer != 50, f"{n}: simulator-only row {key}")
        sources = supporting_rows(reports, key)
        require("CLAIM_INPUT", sources <= advertised.keys(),
                f"{n}: include the exact inputs of advertised row {key}")
        if producer in {64, 65}:
            integrated.update(sources)

    for key in advertised:
        producer = scope_producer(key)
        fast_only = producer == 64 and TRANSITIONS.get(
            part_name(scope_id(key).split("/")[0], key)) == "45:overdrive-only"
        if producer in PROFILE_PARTS or producer == 45 or fast_only:
            require("CLAIM_INTEGRATION", key in integrated,
                    f"{n}: {key} needs its advertised integration")
        if producer in BACKENDS:
            profile, speed, operation, optional = route(key)
            require("CLAIM_INTEGRATION", not optional or f"64:{profile}/{operation}" in advertised,
                    f"{n}: {key} needs its profile integration")
            require("CLAIM_INTEGRATION", speed != "overdrive" or key in integrated,
                    f"{n}: {key} needs its overdrive integration")
            require("CLAIM_MEASURED", operation == "read" or any(
                scope_producer(k) in {57, 58} and key in supporting_rows(reports, k) for k in advertised),
                f"{n}: {key} needs its advertised programming measurement")


def check_scopes(stage, state, report, statuses, reports, is_commit):
    n = stage["id"]
    scope = report["scope"]
    require("SCOPE_FORMAT", isinstance(scope, dict) and all(SCOPE_KEY.fullmatch(key) for key in scope),
        f"{n}: scope keys must identify a producer and exact configuration")
    for key, revision in scope.items():
        check_revision(revision, f"{n}: scope {key}", is_commit, report["revision"])
    accepted = report.get("accepted", [])
    require("REVIEW_ACCEPTED", isinstance(accepted, list) and
            all(isinstance(k, str) and k in scope for k in accepted) and
            len(accepted) == len(set(accepted)) and (not accepted or state == "COMPLETE"),
            f"{n}: accept only reviewed rows in a complete audit")
    if "uses" in report:
        check_row_inputs(stage, state, report, statuses, reports, is_commit)
    if state == "CLOSED":
        require("SCOPE_MEMBERS", not scope, f"{n}: a retired stage supplies no scope")
        return
    if n in SCOPE_PRODUCERS:
        # An unchanged row keeps the revision its reviews and measurements used.
        require("SCOPE_MEMBERS", (scope or state != "COMPLETE") and all(
            key.startswith(f"{n}:") for key in scope), f"{n}: record each delivered scope")
        require("ROW_TRANSITION", n != 45 or state != "COMPLETE" or len(scope) == 2,
                "45: record both transitions")
        for key in scope:
            if n in BACKENDS:
                route(key)
            if n in PROFILE_PARTS:
                check_profile_row(key)
            if n == 45:
                require("ROW_TRANSITION", key in {"45:dual-speed", "45:overdrive-only"},
                        f"45: unknown transition {key}")
        return
    if n in REVIEW_INPUTS or n in {60, 61}:
        allowed = REVIEW_INPUTS.get(n, SCOPE_PRODUCERS)
        require("SCOPE_MEMBERS", all(scope_producer(key) in allowed for key in scope),
                f"{n}: unrelated producer in scope")
        current = {key: revision for d in allowed if statuses.get(d) == "COMPLETE"
                   for key, revision in reports[d]["scope"].items()}
        if report["reopened"] is None:
            require("SCOPE_STALE", all(key in current and current[key] == revision
                                      for key, revision in scope.items()),
                    f"{n}: scope must match current completed producer revisions")
        if state == "COMPLETE" and n in REVIEW_INPUTS:
            require("SCOPE_INCOMPLETE", scope == current,
                    f"{n}: review must cover every completed input scope")
            for key in accepted:
                # An integration cannot pass if this audit rejected its underlying work.
                sources = supporting_rows(reports, key)
                require("REVIEW_INPUT", all(s in accepted for s in sources if scope_producer(s) in allowed),
                        f"{n}: unaccepted input of {key}")
        if state == "COMPLETE" and n in {60, 61, 62}:
            advertised = reports[60]["scope"]
            require("CLAIM_SCOPE", advertised.items() <= scope.items() if n == 62 else scope == advertised,
                    f"{n}: check the full advertised scope from stage 60")
            check_claims(n, advertised, statuses, reports)
        if n == 62 and report["verdict"] == "release-ready":
            for audit in (54, 59):
                require("RELEASE_REVIEW", statuses[audit] == "COMPLETE" or
                        not any(statuses[d] == "COMPLETE" for d in REVIEW_INPUTS[audit]),
                        f"62: delivered work needs completed review {audit} for release readiness")
            require("RELEASE_CI", statuses[38] == statuses[61] == "COMPLETE" and
                    reports[61]["revision"] == report["revision"],
                    "62: release readiness requires passing CI on the exact candidate")
            require("RELEASE_ARCHIVE", report["archive"] == reports[61]["archive"],
                    "62: the regenerated archive must match the CI candidate")
    else:
        require("SCOPE_MEMBERS", not scope, f"{n}: this stage has no conditional scope")


def check_target_jobs(n, statuses, reports):
    """Every delivered backend row needs its job, advertised or not."""
    jobs = {f"{prefix}/{scope_id(key)}" for producer, prefix in ((31, "idf"), (32, "arduino"))
            if statuses[producer] == "COMPLETE" for key in reports[producer]["scope"]}
    missing = jobs - reports[n]["ci"].keys()
    require("CI_TARGET_SCOPE", not missing, f"{n}: required backend jobs missing: {sorted(missing)}")


def available(stage, status):
    alternatives = stage.get("requires_any", [])
    return (all(status[d] == "COMPLETE" for d in stage["depends_on"]) and
            all(status[d] in {"COMPLETE", "CLOSED"} for d in stage.get("requires_resolved", [])) and
            (not alternatives or any(status[d] == "COMPLETE" for d in alternatives)))


def deferred_ci(stages):
    return {stage["id"] for stage in stages if stage["kind"] == "ci" and stage.get("archived")}


def pending_software(stages, status):
    """Include blocked and downstream work even when no prompt can run now."""
    return [s["id"] for s in stages
            if not s.get("archived") and s["id"] not in HIL_CASES
            and s["kind"] in {"software", "audit"}
            and status[s["id"]] not in {"COMPLETE", "CLOSED"}]


def requirement_label(stage):
    required = ", ".join(map(str, stage["depends_on"])) or "—"
    if "requires_any" in stage:
        required += " + one of " + ", ".join(map(str, stage["requires_any"]))
    if "requires_resolved" in stage:
        required += " + resolved " + ", ".join(map(str, stage["requires_resolved"]))
    return required


def artifacts(names):
    return ", ".join(f"`{name}`" for name in names) or "None"


def check_stage(folder, stage, links):
    name = stage["file"]
    text = (folder / name).read_text(encoding="utf-8")
    lines = text.splitlines()
    require("PROMPT_TITLE", lines and lines[0] == f"# {stage['id']} — {stage['title']}", f"{name}: title")
    require("PROMPT_PHASE", f"Phase: **{stage['phase']}**. Type: **{stage['kind']}**." in text, f"{name}: phase/type")
    sections = SECTIONS
    if stage["id"] in HIL_CASES or stage["id"] == HIL:
        sections = (*SECTIONS[:2], "Run the frozen procedure", *SECTIONS[3:])
    require("PROMPT_SECTIONS", tuple(s[3:] for s in lines if s.startswith("## ")) == sections, f"{name}: sections")
    require("PROMPT_REPORT_PATH", f"docs/reports/prompt_{stage['id']}.md" in text, f"{name}: missing report path")
    fields = {
        "Prerequisites": ", ".join(links[d] for d in stage["depends_on"]) or "None",
        "Produces": artifacts(stage["produces"]),
        "Consumes": artifacts(stage["consumes"]),
    }
    for label, value in fields.items():
        declarations = [s for s in lines if s.startswith(label + ":")]
        require("PROMPT_DECLARATION", declarations == [f"{label}: {value}."], f"{name}: {label} differs from manifest")

    choices = [s for s in lines if s.startswith("One of:")]
    alternatives = stage.get("requires_any", [])
    expected = "One of: " + ", ".join(links[d] for d in alternatives) + "."
    require("PROMPT_ALTERNATIVES", choices == ([expected] if alternatives else []), f"{name}: alternative prerequisites")
    resolved = stage.get("requires_resolved", [])
    expected = "Resolved: " + ", ".join(links[d] for d in resolved) + "."
    require("PROMPT_RESOLVED", [s for s in lines if s.startswith("Resolved:")] ==
            ([expected] if resolved else []), f"{name}: resolved prerequisites")
    parts = nonempty_sections(text, sections, name)
    require("PROMPT_REPORT_OUTPUTS", fields["Produces"] in parts["Checkpoint and report"],
            f"{name}: checkpoint must list all declared outputs")
    objective = parts[SECTIONS[0]].strip()
    description, sep, tokens = objective.partition("[Requirements](FULL_COVERAGE.md) · ")
    keys = tokens.strip().split(", ")
    require("PROMPT_REQUIREMENTS", description.strip() and sep and len(keys) == len(set(keys)) and
            all(re.fullmatch(REQUIREMENT, key) for key in keys), f"{name}: invalid requirements")
    return set(keys), " ".join(description.split())


def evidence_order(manifest):
    """Keep 56–59 before downstream claim reviews without dispatching them."""
    prompts, cases = manifest.get("prompts"), manifest.get("hil_cases")
    require("MANIFEST_STAGES", isinstance(prompts, list) and prompts, "missing or empty prompts array")
    require("STAGE_OBJECT", all(isinstance(s, dict) for s in prompts), "invalid prompt")
    require("HIL_CASES", isinstance(cases, list) and all(isinstance(s, dict) for s in cases)
            and tuple(s.get("id") for s in cases) == HIL_CASES
            and [s.get("kind") for s in cases] == ["physical"] * 3 + ["audit"]
            and not any(s.get("id") in HIL_CASES for s in prompts),
            "56–59 must occur exactly once inside the campaign")
    ids = [s.get("id") for s in prompts]
    require("HIL_ORDER", ids[-1] == HIL and [s.get("id") for s in prompts if s.get("kind") == "physical"] == [HIL]
            and 66 in ids and prompts[ids.index(66)].get("kind") == "software"
            and [s.get("depends_on") for s in cases] == [[63, 55, 66], [56], [54, 55, 66], [55, 66]]
            and prompts[-1].get("depends_on") == [66] and prompts[-1].get("requires_any") == [36, 37],
            "require software rehearsal 66 and a single final campaign 67")
    split = ids.index(66) + 1
    return prompts[:split] + cases + prompts[split:]


def validate(root):
    docs = root / "docs"
    folder = docs / "prompts"
    shared = {key: (folder / f"{key}.md").read_text(encoding="utf-8") for key in SHARED}
    for key, text in shared.items():
        require("SHARED_EMPTY", text.strip(), f"{key}.md is empty")
    manifest = decode_json((folder / "SEQUENCE.json").read_text(encoding="utf-8"))
    require("MANIFEST_VERSION", isinstance(manifest, dict) and type(manifest.get("version")) is int
            and manifest["version"] == 2, "expected SEQUENCE.json version 2")
    for key in ("scope", "execution_order", "state"):
        require("MANIFEST_FIELD", isinstance(manifest.get(key), str) and manifest[key].strip(), f"missing {key}")
    stages = evidence_order(manifest)
    index = list(rows(shared["README"], r"[0-9]+"))
    handoffs = list(rows(shared["HANDOFFS"], r"[0-9]+"))
    progress = list(rows(shared["PROGRESS"], r"\[[0-9]+\]\(.+\)"))
    for name, table in (("README", index), ("HANDOFFS", handoffs), ("PROGRESS", progress)):
        require("TABLE_COUNT", len(table) == len(stages), f"{name}.md: expected {len(stages)} stage rows")

    reports = (docs / "reports" / "index.md").read_text(encoding="utf-8")
    indexed = {}
    for row in rows(reports.split("\n## ", 1)[0], r"[0-9]+"):
        number = int(row[0])
        require("REPORT_INDEX_DUPLICATE", number not in indexed, f"{number}: duplicate report index row")
        indexed[number] = row
    links, ancestors, producers, status, claims, records = {}, {}, {}, {}, {}, {}
    stages_by_id = {}
    is_commit = git_commits(root)
    template = report_instructions(reports)
    for i, stage in enumerate(stages):
        require("STAGE_OBJECT", isinstance(stage, dict), f"invalid stage at position {i + 1}")
        n = stage.get("id")
        require("STAGE_ID", type(n) is int and n > 0 and n not in links, f"invalid or duplicate stage ID {n}")
        for field in ("file", "title", "phase", "kind"):
            require("STAGE_FIELD", isinstance(stage.get(field), str) and stage[field].strip(), f"{n}: invalid {field}")
        name, title, kind = stage["file"], stage["title"], stage["kind"]
        require("STAGE_FILENAME", re.fullmatch(rf"{n}_[a-z0-9-]+\.md", name), f"{n}: invalid filename")
        require("STAGE_KIND", kind in {"software", "physical", "ci", "audit"}, f"{n}: invalid kind")
        require("STAGE_ARCHIVED", type(stage.get("archived", False)) is bool,
                f"{n}: archived must be boolean")
        deps = stage.get("depends_on")
        require("DEPENDENCIES", isinstance(deps, list) and all(type(d) is int and d in links for d in deps)
                and len(set(deps)) == len(deps), f"{n}: dependencies must be unique earlier IDs")
        if "requires_any" in stage:
            choices = stage["requires_any"]
            require("ALTERNATIVES", isinstance(choices, list) and choices and
                    all(type(d) is int and d in links and d not in deps for d in choices)
                    and len(choices) == len(set(choices)), f"{n}: invalid alternatives")
        if "requires_resolved" in stage:
            resolved = stage["requires_resolved"]
            require("RESOLVED_DEPENDENCIES", n == 44 and isinstance(resolved, list) and
                    resolved == [40, 41, 42, 43] and all(type(d) is int and d in links and d not in deps for d in resolved)
                    and not stage.get("requires_any"),
                    f"{n}: only the conventional EEPROM audit accepts owner retirements")
        require("RESOLVED_DEPENDENCIES", n != 44 or "requires_resolved" in stage,
                "44: missing resolved extension prerequisites")
        # Only unconditional predecessors may supply unconditional artifacts.
        ancestors[n] = set(deps).union(*(ancestors[d] for d in deps))
        for field in ("produces", "consumes"):
            names = stage.get(field)
            require("ARTIFACT_FIELD", isinstance(names, list) and all(isinstance(v, str) and
                    re.fullmatch(r"[a-z][a-z0-9-]*", v) for v in names)
                    and len(names) == len(set(names)), f"{n}: invalid {field}")
        require("OUTPUTS_EMPTY", stage["produces"], f"{n}: missing outputs")
        for item in stage["consumes"]:
            require("ARTIFACT_UNREACHABLE", producers.get(item) in ancestors[n], f"{n}: no reachable producer of {item}")
        for item in stage["produces"]:
            require("ARTIFACT_DUPLICATE", item not in producers, f"{n}: duplicate producer of {item}")
            producers[item] = n
        require("HANDOFF_INPUT", all(set(stages_by_id[d]["produces"]) & set(stage["consumes"]) for d in deps),
                f"{n}: required handoff missing from inputs")
        if n in PARITY_REVIEWS | {2, 27, 34}:
            require("PARITY_HANDOFF", producers.get("sibling-parity") == 1 and
                    "sibling-parity" in stage["consumes"], f"{n}: missing stage 1 parity matrix")
        stages_by_id[n] = stage
        claims[str(n)], objective = check_stage(folder, stage, links)
        links[n] = f"[{n}]({name})"
        expected = [str(n), f"[{title}]({name})", requirement_label(stage), kind]
        require("INDEX_ROW", index[i] == expected, f"{n}: README.md index mismatch")
        handoff = handoffs[i]
        require("HANDOFF_ROW", len(handoff) == 3 and handoff[:2] == [str(n), artifacts(stage["produces"])]
                and " ".join(handoff[2].split()) == objective, f"{n}: HANDOFFS.md mismatch")
        row = progress[i]
        require("PROGRESS_ROW", len(row) == 3 and row[:2] == [links[n], title] and row[2], f"{n}: PROGRESS.md mismatch")
        status[n], records[n] = check_report(docs, stage, row[2], indexed, is_commit, template)
        if records[n] is not None:
            check_report_inputs(stage, status[n], records[n], status, records, is_commit)
        if stage.get("archived") and not (kind == "ci" and n in CI_STAGES):
            # The standalone runner finished the interrupted AgentCore audit.
            # Keep its evidence and all dependencies subject to normal checks.
            require("STAGE_ARCHIVED", n == 4 and kind == "audit" and status[n] == "COMPLETE",
                    f"{n}: only the COMPLETE stage 4 audit may be archived outside CI")

    deferred = deferred_ci(stages)
    if status[HIL] == "COMPLETE":
        require("HIL_REVIEW", status[59] == "COMPLETE" and records[59]["accepted"],
                "67: require independent review of accepted measurements")
    require("CI_SELECTION", not deferred or deferred == CI_STAGES,
            "defer or restore CI stages 38 and 61 together")
    require("REPORT_INDEX_ORDER", list(indexed) == [n for n in links if status[n] != "NOT_STARTED"],
            "report index must follow sequence order")
    actual_reports = {p.name for p in (docs / "reports").glob("prompt_*.md")}
    require("REPORT_FILE_INVENTORY", actual_reports == {f"prompt_{n}.md" for n in indexed}, "unexpected stage report")
    disk = {p.name for p in folder.glob("[0-9]*.md")}
    expected_files = {s["file"] for s in stages}
    require("STAGE_FILE_INVENTORY", disk == expected_files, f"stage file inventory differs: {sorted(disk ^ expected_files)}")
    check_coverage(docs, shared["FULL_COVERAGE"], claims)
    check_parity(shared["PARITY"], claims)
    check_stage_references(folder, shared, stages, reports)
    for stage in stages:
        n = stage["id"]
        if records[n] is not None:
            check_scopes(stage, status[n], records[n], status, records, is_commit)
            if status[n] == "COMPLETE" and n in CI_STAGES:
                check_target_jobs(n, status, records)
    return stages, status


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--next", action="store_true", help="suggest the first eligible offline stage")
    parser.add_argument("--attended", action="store_true",
                        help="include the attended campaign in --next without granting hardware access")
    args = parser.parse_args()
    try:
        stages, status = validate(args.root)
    except CheckError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1
    except (OSError, UnicodeError) as error:
        print(f"ERROR: [PLAN_FILE] {error}", file=sys.stderr)
        return 1
    print(f"PASS: {len(stages)} stages, dependencies, handoffs, progress and requirement coverage")
    if deferred_ci(stages):
        print("Remote CI deferred for development. Skipping archived stages 38 and 61.")
    if args.next:
        for stage in stages:
            if stage.get("archived") or stage["id"] in HIL_CASES:
                continue
            # The offline verdict must precede dispatch. Measurements can
            # subsequently reopen 62 without invalidating the observations.
            if stage["id"] == HIL and (not args.attended or pending_software(stages, status)):
                continue
            if status[stage["id"]] in {"NOT_STARTED", "PARTIAL"} and available(stage, status):
                print("Next candidate: docs/prompts/" + stage["file"])
                break
        else:
            waiting = [str(n) for n, value in status.items() if value not in {"COMPLETE", "CLOSED"}]
            if waiting:
                print("Next candidate: none. Unresolved stages: " + ", ".join(waiting))
            elif "CLOSED" in status.values():
                print("Next candidate: none. All stages complete or owner-retired.")
            else:
                print("Next candidate: none. All stages complete.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
