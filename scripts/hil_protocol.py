"""Independent protocol 1 checks shared by observation, process tests and replay."""

import json
import re
import zlib

MAX_ID = (1 << 64) - 1
FRAME = 16384
RECORD_CAPACITY = 6144  # Console.h Record::data, including LF and trailing NUL.
OK = ["Ok", 0]
CHANGES = ("update", "scratch", "fill", "typed_demo", "xfer_demo", "rw_suite",
           "stress_mix", "randbench", "restore")
JOBS = ("read", "text", "verify", "selftest", "stress", "watch")
IDENTITY = ("build", "source", "version", "boot", "session")
ROUTE = ("port", "backend", "speed", "connection", "configuration", "master")
TARGET = (*ROUTE, "epoch", "profile", "rom")
LIMITS = ("max_line", "max_job_bytes", "limit", "max_units", "ports", "profiles")
# Minimum uninterrupted holds in the standard-speed registry, by exact profile.
COPY_HOLD_US = {1: 12500, 2: 10000, 3: None, 4: 5000}


class Stop(ValueError):
    def __init__(self, reason, outcome="inconclusive"):
        super().__init__(reason)
        self.outcome = outcome


def check(condition, reason, outcome="inconclusive"):
    if not condition:
        raise Stop(reason, outcome)


def uint(value, maximum=MAX_ID - 1, minimum=0):
    return type(value) is int and minimum <= value <= maximum


def encode(obj):
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("ascii")


def decode(raw):
    def unique(pairs):
        values = dict(pairs)
        check(len(values) == len(pairs), "duplicate field")
        return values

    def invalid(_):
        raise Stop("non-integer number")

    try:
        return json.loads(raw.decode("ascii"), object_pairs_hook=unique, parse_float=invalid,
                          parse_constant=invalid)
    except (UnicodeError, json.JSONDecodeError, RecursionError, ValueError) as error:
        if isinstance(error, Stop):
            raise
        raise Stop("malformed JSON") from error


def exact(obj, **fields):
    for key, expected in fields.items():
        check(key in obj and encode(obj[key]) == encode(expected), "wrong or missing " + key)


COUNTS = """tx rx tx_overflow rx_overflow steps bytes acquisitions raw_bytes corroborated_bytes reads
edits restores elapsed_us accepted completed verified skipped confirmed possible backup_retained""".split()
EMPTY = dict.fromkeys(COUNTS, 0)
EMPTY.update(primary=OK, cleanup=None, release=None, phase="None", index=None,
             requested=None, exposed=None, failed=None, uncertain=None, mismatch=None, crc32=None,
             edit_status=None, restore_status=None, step_evidence=[], units=[], data=None)


def correlated(raw, identity, sequence):
    """Exactly one complete terminal, never a search for JSON in a noisy stream."""
    check(0 < len(raw) <= FRAME and raw.endswith(b"\n") and raw.count(b"\n") == 1, "framing")
    line = raw[:-1].removesuffix(b"\r")
    check(len(line) + 2 <= RECORD_CAPACITY, "record capacity")
    check(line.startswith(b"{") and line.endswith(b"}") and all(32 <= x <= 126 for x in line),
          "machine bytes")
    r = decode(line)
    check(isinstance(r, dict) and EMPTY.keys() <= r.keys() and "truncated" not in r, "incomplete terminal")
    check(all(uint(x, minimum=1) for x in (sequence, identity["session"], identity["boot"])), "invalid ID")
    exact(r, protocol=1, sequence=sequence, **{k: identity[k] for k in IDENTITY})
    check(uint(r.get("request_accepted"), 1) and "command" in r, "missing acceptance")
    check(all(uint(r.get(k)) for k in (*COUNTS, *TARGET[:-1])), "counter or generation")
    check("rom" in r and isinstance(r.get("status"), str) and isinstance(r["phase"], str)
          and (r["index"] is None or uint(r["index"])), "missing result")
    for field in ("primary", "cleanup", "release", "edit_status", "restore_status"):
        status = r[field]
        if field != "primary" and status is None:
            continue
        check(isinstance(status, list) and len(status) == 2 and isinstance(status[0], str)
              and type(status[1]) is int, "invalid " + field)
    check(not (r["tx_overflow"] or r["rx_overflow"]) and
          r["skipped"] <= r["completed"] and r["verified"] <= r["completed"] and
          r["completed"] <= r["accepted"] + r["skipped"] and
          r["confirmed"] + r["possible"] <= r["edits"] + r["restores"] and
          (not r["possible"] or r["uncertain"] is not None), "contradictory transfer")
    return r


def terminal(raw, identity, sequence, command):
    r = correlated(raw, identity, sequence)
    exact(r, command=command, request_accepted=1)
    return r


def negotiate(r, plan):
    exact(r, **{k: plan[k] for k in LIMITS})
    build = r["build"]
    framework = {"idf": "esp-idf", "basic": "arduino", "multi": "arduino",
                 "native": "native"}.get(build.partition("-")[0])
    check(framework == plan["framework"] and re.fullmatch("[0-9a-f]{40}", r["source"])
          and r["source"] != "0" * 40,
          "framework or source", "rejected")
    backend = 2 if framework == "arduino" else 1
    check(all(port <= 7 and provider == backend and speed == 0 and mask <= 15
              for port, provider, speed, mask in r["ports"]), "invalid port capability", "rejected")
    # Match the entire static selection, then intersect both masks for this route.
    ports = [row for row in r["ports"] if row[:3] == [plan[k] for k in ROUTE[:3]]]
    profiles = [row for row in r["profiles"] if row[:2] == [plan["profile"], plan["speed"]]]
    check(len(ports) == len(profiles) == 1 and
          profiles[0][3:] == [plan["capacity"], plan["unit"]] and
          (profiles[0][2] & ports[0][3] & plan["operations"]) == plan["operations"],
          "operation unavailable", "rejected")


def extent(offset, size, width):
    start = offset - offset % width
    end = ((offset + size + width - 1) // width) * width
    return [start, end - start]


def read_result(r, command, image, width, offset, length, rounds=1):
    """Both original profiles require two bracketed F0 reads per exposed unit."""
    expected = EMPTY.copy()
    start, size = extent(offset, length, width)
    pairs = size // width * rounds
    wanted = image[offset:offset + length]
    crc = command == "crc"
    expected.update(requested=[offset, length], exposed=[start, size], tx=28 * pairs,
                    rx=2 * width * pairs, acquisitions=2 * pairs, reads=1 if crc else pairs,
                    bytes=length * rounds, corroborated_bytes=length * rounds,
                    elapsed_us=r["elapsed_us"])
    if command in ("crc", "selftest"):
        expected["crc32"] = f"{zlib.crc32(wanted):08x}"
    if crc:
        expected.update(cleanup=OK)
    else:
        expected.update(steps=pairs, release=OK, rounds=rounds)
        steps = r["step_evidence"]
        check(isinstance(steps, list) and len(steps) == pairs, "missing steps")
        action = 2 if command == "verify" else 1
        expected["step_evidence"] = [[action, step[1], 28, 2 * width, 2, 0] for step in steps]
        if command == "read":
            expected["data"] = wanted.hex()
        if command == "text":
            expected["text"] = wanted.decode("latin1")
    exact(r, **expected)
    return list(range(start, start + size, width)) * rounds


def edit_result(r, step, width):
    restoring = step["command"] == "restore"
    action = 4 if restoring else 3
    offset, size = step["caller"]
    unit = step["risk"][0]
    stale = r["status"] == "StalePreimage"
    changed = not stale and step["before"] != step["after"]
    row = width == 8
    offsets = ([128] if row else []) + [unit]
    if changed:
        offsets.append(unit)
        tx, rx = (128, 64) if row else (124, 166)
    else:
        tx, rx = 28 * len(offsets), 2 * width * len(offsets)
    expected = EMPTY.copy()
    expected.update(edits=int(not restoring), restores=int(restoring), steps=1,
                    requested=[offset, size], exposed=[unit, width], tx=tx, rx=rx,
                    accepted=size if changed else 0, completed=size, verified=size,
                    skipped=0 if changed else size, confirmed=int(changed), backup_retained=1,
                    release=OK, cleanup=OK if changed else None, elapsed_us=r["elapsed_us"],
                    units=[[unit, width, "Confirmed" if changed else "Unsent", action,
                            width if changed else 0, int(not changed)]],
                    step_evidence=[[action, r["step_evidence"][0][1], tx, rx, 0, 0]])
    if stale:
        # A debit may be returned only with conclusive, unstaged refusal.
        expected.update(primary=["StalePreimage", 0], phase="Compare", failed=[unit, width],
                        completed=0, verified=0, skipped=0)
        expected["units"][0][-1] = 0
        expected["step_evidence"][0][-1] = 17  # protocol 1 Err::StalePreimage
    expected["restore_status" if restoring else "edit_status"] = expected["primary"]
    exact(r, **expected)
    return offsets


def wire_counts(pairs, scans, changed):
    # Each F0 pair has two bracketed reads. A changed unit also needs a
    # target check and three Match ROM frames for stage, inspect and copy.
    return scans + 4 * pairs + changed, 2 * pairs + 3 * changed


def minimum_wire_us(plan, tx, rx, pairs, scans=0, changed=0):
    """Standard speed, DS2431 Rev 16 pp. 2, 16 and DS24B33 Rev 6 pp. 2-3, 18."""
    searches, matches = wire_counts(pairs, scans, changed)
    mixed = len({rom[:2] for rom in plan["inventory"]}) > 1
    reset = 480 + (480 if mixed else 60 + 240 + 5)
    # tx includes Search ROM opcodes, but not the 64 read/read/write triplets.
    # Both admitted full-range profiles exclude accelerated slots (Q022).
    slots = 8 * (tx + rx) + 64 * 3 * searches
    duration = reset * (searches + matches) + 65 * slots
    if changed:
        # The hold can overlap the tail of the final E/S slot (MSB zero).
        # Count only minimum low (rounded down) and programming offset there.
        edge = 60 if plan["profile"] == 4 else 52 + 5
        duration += COPY_HOLD_US[plan["profile"]] + edge - 65
    return duration


def check_trace(trace, plan, pairs=(), scans=0, edit=None, recovery=0):
    """Match native callback counts, targeted ROM and acquisition order independently."""
    reads = [address for address in pairs for _ in range(2)]
    changed = int(edit is not None)
    effects = []
    if edit:
        base = edit["risk"][0]
        # Two preimages, plus two control reads on DS2431. The entire
        # scratchpad sequence must precede both verification reads.
        prior = 4 if plan["unit"] == 8 else 2
        effects = [[name, prior, base if name in ("stage", "copy") else 0]
                   for name in ("stage", "inspect", "copy", "arm", "trigger", "complete")]
    searches, matches = wire_counts(len(pairs), scans, changed)
    calls = (3 if searches or recovery else 0) + 66 * scans + 136 * len(reads) + recovery
    calls += (91 if plan["unit"] == 8 else 90) * changed
    expected = [calls, searches, 64 * searches, searches + matches, changed, changed, changed,
                recovery, matches, plan["rom"] if matches else "", 0,
                1 << plan["port"] if calls else 0, effects, edit["after"] if edit else "", reads]
    check(encode(trace) == encode(expected), "physical trace")
    return searches, len(reads)
