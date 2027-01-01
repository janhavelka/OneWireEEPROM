"""Freeze a reproducible case matrix. No endpoints, tools or owner callbacks run here."""

from collections import Counter
from pathlib import Path
import sys

from hil_acquisition import VECTOR, validate_schedule
from hil_bench import worksheet
from hil_capture import MAX_OPERATIONS, check_sheet, image_digest
from hil_io import digest, read_json, revision, save
from hil_plan import admit, fixture, validate_plan
from hil_protocol import CHANGES, IDENTITY, TARGET, decode, encode, extent
from hil_reviews import admission, extension_fixture, load_reviews, synthetic_reviews
from hil_worksheet import owner_route

ROOT = Path(__file__).resolve().parents[1]
STEPS = ["identity", "wiring", "baseline", "armed", "dispatch", "release", "replay"]
CASES = {56: ("read",), 57: ("program",), 58: ("read", "program"), 59: ("audit",)}


def scratch(name, soak=False):
    """Literal test vectors for the two native fixtures. Expand via hil_plan.changes."""
    p = fixture(name)
    width = p["unit"]
    size = 2 * width
    before = bytes.fromhex(p["baseline"])[:size]
    image = bytearray(before)
    steps = []

    def edit(offset, data, command="update"):
        start, length = extent(offset, len(data), width)
        steps.append(dict(command=command, offset=offset, data=data.hex(),
                          expected=image[start:start + length].hex()))
        image[offset:offset + len(data)] = data

    edit(0, b"\x80" * width, "scratch")
    edit(1, b"\x81")
    edit(1, b"\x81")
    edit(width - 1, b"\xa5\x5a")
    edit(0, before, "restore")
    cycles = {"0": 7 if width == 32 else 5, str(width): 4 if width == 32 else 2}
    p.update(mode="program", operations=10)
    if soak:
        p.update(mode="program-soak", duration_us=150000000, cadence_us=30000000,
                 samples=5, total_us=400000000)
    p["maintenance"] = dict(ref="scratch-A", ticket=19, restore_ref="restore-B",
                            soak_ref="soak-C" if soak else None, region=[0, size],
                            binding={k: p[k] for k in (*IDENTITY, *TARGET, "endpoint", "setup")},
                            backup=before.hex(), steps=steps, cycles=cycles)
    return p


def fixtures(image, program, source=None):
    rows = []
    for name in ("row", "page"):
        plans = [fixture(name)]
        if program:
            plans.append(scratch(name))
        for p in plans:
            if source is not None:
                p["source"] = source
                if p["maintenance"]:
                    p["maintenance"]["binding"]["source"] = source
            case, op = (57, "program") if p["maintenance"] else (56, "read")
            rows.append(dict(case=case, operation=op, plan=p, sheet=worksheet(p, image),
                             schedule=VECTOR, expected="complete"))
    # Accepted hypothetical software scope has no linked optional device route.
    for action in (("read", "program") if program else ("read",)):
        rows.append(dict(case=58, operation=action, plan=extension_fixture(rows[0]["plan"], 6),
                         sheet=None, schedule=None, expected="excluded"))
    return rows


def toolchain():
    return dict(python=sys.version, executable_sha256=image_digest(sys.executable),
                runner=revision(), procedure=image_digest(ROOT / "docs/bench-protocol.md"),
                handoff=image_digest(ROOT / "docs/hil-rehearsal.md"),
                commands=["--pin PIN --console CONSOLE [--source SHA] [--program]",
                          "--rehearse PIN --console CONSOLE --evidence NEW [--program]",
                          "--pin PIN --matrix MATRIX --image IMAGE... [--program]",
                          "--attended PIN --grant AUTH --image IMAGE... --evidence NEW [--program]",
                          "--audit PIN --evidence RUN"], steps=STEPS)


def pin(console, program=False, matrix=None, images=(), source=None):
    synthetic = matrix is None
    admit(bool(console) == synthetic and bool(images) != synthetic, "select native or owner images")
    binaries = sorted(image_digest(path) for path in ([console] if synthetic else images))
    admit(synthetic or source is None, "source belongs to packed console only")
    rows = fixtures(binaries[0], program, source) if synthetic else read_json(matrix)
    admit(isinstance(rows, list) and 1 <= len(rows) <= 32, "case count")
    records = None if synthetic else load_reviews(ROOT)
    for row in rows:
        admit(set(row) == {"case", "operation", "plan", "sheet", "schedule", "expected"}, "case fields")
        row["image"] = row["sheet"]["firmware_sha256"] if row["sheet"] else binaries[0]
        if synthetic:
            row["reviews"] = synthetic_reviews(row["plan"], row["image"], row["case"], row["operation"])
    result = dict(schema=1, campaign="OneWireEEPROM", evidence="synthetic" if synthetic else "owner",
                  tools=toolchain(), images=binaries, program=program, reviews=records,
                  rows=rows + [dict(case=59, operation="audit", expected="complete")])
    validate(result)
    return result


def route(row):
    p, s = row["plan"], row["sheet"]
    key = {k: p[k] for k in (*IDENTITY, *TARGET, "inventory", "setup", "endpoint", "baseline",
                              "profiles", "ports", "fixture", "framework")}
    physical = s["line"] if s["evidence"] == "synthetic" else owner_route(s)
    return digest(encode([key, physical, row["schedule"], row["image"]]))


def coverage(jobs):
    """57 requires separate full, partial, equal and cross-unit vectors."""
    vectors = set()
    for i, job in enumerate(jobs):
        start, size = job["exposure"]
        base, width = job["risk"]
        if start != base:
            continue  # count each original request once
        changed = sum(j["before"] != j["after"] for j in jobs[i:i + size // width])
        if job["command"] == "restore":
            if changed:
                vectors.add("restore")
        elif not changed:
            vectors.add("equal")
        elif size == width:
            vectors.add("full" if job["request"] == job["risk"] else "partial")
        elif changed > 1:
            vectors.add("crossing")
    admit(vectors == {"full", "partial", "crossing", "equal", "restore"}, "incomplete planned coverage")


def delivered(row, result):
    """Replay checks each conditional reply. Require all terminals and charged copies too."""
    if row["case"] == 57:
        _, jobs = validate_plan(row["plan"])
        commands = [command for _, command, *_ in result["timing"] if command in CHANGES]
        copies = Counter(str(j["risk"][0]) for j in jobs if j["before"] != j["after"])
        admit(commands == [j["command"] for j in jobs] and copies == Counter(result["debits"]),
              "incomplete delivered coverage")


def select(row, records, synthetic):
    p, s = row["plan"], row["sheet"]
    case, op = row["case"], row["operation"]
    review = admission(p, row["reviews"] if synthetic else records, row["image"], case, op, synthetic)
    if s is None:
        admit(synthetic and case == 58 and row["expected"] == "excluded"
              and p.get("evidence") == "synthetic" and row["schedule"] is None, "missing worksheet")
        return review
    admit(row["expected"] == "complete" and s["firmware_sha256"] == row["image"]
          and s["evidence"] == ("synthetic" if synthetic else "owner"), "worksheet origin")
    _, jobs = validate_plan(p)
    admit(validate_schedule(row["schedule"], synthetic) <= p["timeout_us"], "conversion timeout")
    check_sheet(p, s, None, False)
    if not synthetic:
        audit = records[str(review["alternative"])]
        backend = next(k for k in review["uses"] if k.startswith(("31:", "32:")))
        image = audit["images"][backend]
        admit(all(image.get(k) == s["identity"][k] for k in ("sdk", "config_sha256")),
              "unreviewed SDK or configuration")
    if op == "read":
        admit(p["mode"] == "soak" and p["operations"] == 2 and not jobs
              and 5 + 2 * p["samples"] <= MAX_OPERATIONS, "read-only soak required")
    else:
        admit(p["mode"] in ("program", "program-soak") and jobs and p["operations"] == 10,
              "conditional edit required")
        g = p["maintenance"]
        circuit = s["power"]["circuit"] if synthetic else s["power"]
        admit(review["assist"] == ("switched" if circuit["switched"] else "continuous"),
              "different power path")
        if case == 57:
            coverage(jobs)
        if g["restore_ref"] is not None:
            admit({j["risk"][0] for j in jobs if j["command"] == "restore"} ==
                  {j["risk"][0] for j in jobs}, "incomplete planned restoration")
    return review


def validate(frozen):
    admit(isinstance(frozen, dict) and set(frozen) == {
        "schema", "campaign", "evidence", "tools", "images", "program", "reviews", "rows"
    } and encode(frozen["schema"]) == b"1" and frozen["campaign"] == "OneWireEEPROM"
          and frozen["evidence"] in ("synthetic", "owner") and type(frozen["program"]) is bool
          and encode(frozen["tools"]) == encode(toolchain()), "stale campaign or tool")
    synthetic = frozen["evidence"] == "synthetic"
    rows = frozen["rows"]
    admit(isinstance(rows, list) and 2 <= len(rows) <= 33 and
          rows[-1] == dict(case=59, operation="audit", expected="complete")
          and (frozen["reviews"] is None) == synthetic, "missing audit or reviews")
    reads, seen, selections = {}, set(), []
    for index, row in enumerate(rows[:-1]):
        fields = {"case", "operation", "plan", "sheet", "schedule", "image", "expected"}
        if synthetic:
            fields.add("reviews")
        admit(set(row) == fields and row["operation"] in CASES[row["case"]]
              and row["image"] in frozen["images"], "case selection")
        review = select(row, frozen["reviews"], synthetic)
        dependency = None
        key = route(row) if row["sheet"] else digest(encode([row["plan"], row["image"]]))
        target = (row["case"], key, row["operation"])
        admit(target not in seen, "duplicate case")
        seen.add(target)
        if row["operation"] == "program":
            dependency = reads.get((56 if row["case"] == 57 else 58, key))
            admit(frozen["program"] and dependency is not None, "missing local read")
        else:
            reads[row["case"], key] = index
        selections.append(dict(review=review, observation=dependency))
    admit(any(r.get("sheet") for r in rows) and
          sorted({r["image"] for r in rows[:-1]}) == frozen["images"], "unused image")
    return selections
