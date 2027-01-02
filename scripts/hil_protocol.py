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
COPY_HOLD_US = {1: 12500, 2: 10000, 3: None, 4: 5000, 6: 6000, 8: None, 9: None,
                10: 10000, 11: 10000, 12: 10000, 24: None, 25: None}


class Stop(ValueError):
    def __init__(self, reason, outcome="inconclusive"):
        super().__init__(reason)
        self.outcome = outcome if outcome in ("rejected", "failed", "inconclusive") else "inconclusive"


def failure(error, default=None):
    """Only internal, failure-only dispositions can reach a result."""
    if isinstance(error, Stop):
        return default or error.outcome, str(error)[:128]
    return ("inconclusive" if isinstance(error, KeyboardInterrupt) else default or "inconclusive",
            "adapter or storage failure")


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
              and type(status[1]) is int and -(1 << 31) <= status[1] < (1 << 31), "invalid " + field)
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


BASE_FIELDS = EMPTY.keys() | set(IDENTITY) | set(TARGET) | {
    "protocol", "sequence", "command", "request_accepted", "status"}
HEALTH = {"state", "last_status", "last_error", "health_success", "health_failures", "health_success_percent"}
DIAGNOSTICS = HEALTH | set("""
    bound initialized job progress deadline_us limit offline_threshold staged_deadline_us staged_limit
    staged_offline_threshold console rejected_lines counter_epoch counter_saturated telemetry connector
    observed_present""".split())
PROFILE_FIELDS = {"geometry", "family", "serial", "rom_crc_valid", "startup_us", "copy_hold_us"}


def campaign_terminal(raw, plan, sequence, command):
    """Only accept fields emitted for this command by the protocol 1 console."""
    r = terminal(raw, plan, sequence, command)
    allowed = BASE_FIELDS.copy()
    if command == "stress_mix":
        allowed.add("probes")
    elif command == "version":
        allowed.update(LIMITS)
    elif command == "discover":
        allowed.update(("observations", "complete", "resumable"))
    elif command == "diag":
        allowed.update(DIAGNOSTICS)
        if r["profile"]:
            allowed.update(PROFILE_FIELDS)
    elif command == "heap":
        allowed.add("heap")
    elif command == "lock" and plan["profile"] == 10:
        allowed.add("application_locked")
    elif command in ("protection", "lock") and plan["profile"] in (8, 24):
        allowed.update(("copy_locked", "protection"))
    elif command in ("protection", "lock") and plan["profile"] in (11, 12):
        allowed.update(("block_locked", "register_locked", "protection"))
    elif command in JOBS:
        allowed.add("rounds")
        if command == "selftest":
            allowed.update(HEALTH)
        if command == "text":
            allowed.add("text")
    if plan["profile"] in (11, 12) and command in (*JOBS, "crc") and r["bytes"]:
        allowed.add("page_crc_bytes")
        exact(r, page_crc_bytes=r["bytes"], raw_bytes=0, corroborated_bytes=0)
    check(r.keys() <= allowed, "unexpected terminal field")
    if plan["framework"] != "native":
        # ESP32 size_t covers the transfer position and all byte counts.
        check((r["index"] is None or r["index"] < 1 << 32) and
              all(r[key] < 1 << 32 for key in COUNTS), "firmware count overflow")
    if r["status"] != "Ok":
        # A failed comparison may refer to the control row or register page.
        end = plan["capacity"] + (32 if plan["profile"] in (11, 12) else 8 if plan["unit"] == 8 else 0)
        for key in ("requested", "exposed", "failed", "uncertain"):
            span = r[key]
            check(span is None or (isinstance(span, list) and len(span) == 2 and
                  uint(span[0], end) and uint(span[1], end - span[0])), "invalid " + key)
        mismatch = r["mismatch"]
        check(mismatch is None or (isinstance(mismatch, list) and len(mismatch) == 3 and
              uint(mismatch[0], end - 1) and all(uint(n, 255) for n in mismatch[1:])), "invalid mismatch")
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
    check(all(port <= 7 and provider == backend and speed == 0 and
              (mask <= 15 or (framework == "native" and plan["profile"] == 10 and port == 1 and mask == 2051))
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


def read_counts(profile, width):
    """TX, RX and complete acquisitions per checked ordinary unit."""
    if profile in (11, 12):
        return 14, 34, 1  # A5, TA1, TA2, 32 data bytes and inverted CRC16.
    return (26 if profile in (10, 25) else 28), 2 * width, 2


def read_result(r, command, image, width, offset, length, rounds=1, *, profile=None):
    """One fresh A5 frame or two bracketed F0 reads per exposed unit."""
    expected = EMPTY.copy()
    start, size = extent(offset, length, width)
    pairs = size // width * rounds
    wanted = image[offset:offset + length]
    crc = command == "crc"
    tx, rx, frames = read_counts(profile, width)
    expected.update(requested=[offset, length], exposed=[start, size], tx=tx * pairs,
                    rx=rx * pairs, acquisitions=frames * pairs, reads=1 if crc else pairs,
                    bytes=length * rounds, elapsed_us=r["elapsed_us"])
    expected["page_crc_bytes" if frames == 1 else "corroborated_bytes"] = length * rounds
    if command in ("crc", "selftest"):
        expected["crc32"] = f"{zlib.crc32(wanted):08x}"
    if crc:
        expected.update(cleanup=OK)
    else:
        expected.update(steps=pairs, release=OK, rounds=rounds)
        steps = r["step_evidence"]
        check(isinstance(steps, list) and len(steps) == pairs, "missing steps")
        action = 2 if command == "verify" else 1
        expected["step_evidence"] = [[action, step[1], tx, rx, frames, 0] for step in steps]
        if command == "read":
            expected["data"] = wanted.hex()
        if command == "text":
            expected["text"] = wanted.decode("latin1")
    exact(r, **expected)
    return list(range(start, start + size, width)) * rounds


def edit_counts(width, changed):
    pairs = 1 + int(width == 8) + int(changed)
    if changed:
        return (pairs, 128, 64) if width == 8 else (pairs, 124, 166)
    return pairs, 28 * pairs, 2 * width * pairs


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
    _, tx, rx = edit_counts(width, changed)
    expected = EMPTY.copy()
    expected.update(edits=int(not restoring), restores=int(restoring), steps=1,
                    requested=[offset, size], exposed=[unit, width], tx=tx, rx=rx,
                    accepted=size if changed else 0, completed=size, verified=size,
                    skipped=0 if changed else size, confirmed=int(changed), backup_retained=1,
                    release=OK, cleanup=OK if changed else None, elapsed_us=r["elapsed_us"],
                    units=[[unit, width, "Confirmed" if changed else "Unsent", action,
                            width if changed else 0, int(not changed)]],
                    step_evidence=[[action, r["step_evidence"][-1][1], tx, rx, 0, 0]])
    if step["command"] == "stress_mix":
        expected.update(steps=2, probes=1, tx=tx + 1)
        expected["step_evidence"].insert(0, [5, r["step_evidence"][0][1], 1, 0, 0, 0])
    if stale:
        # A debit may be returned only with conclusive, unstaged refusal.
        expected.update(primary=["StalePreimage", 0], phase="Compare", failed=[unit, width],
                        completed=0, verified=0, skipped=0)
        expected["units"][0][-1] = 0
        expected["step_evidence"][-1][-1] = 17  # protocol 1 Err::StalePreimage
    expected["restore_status" if restoring else "edit_status"] = expected["primary"]
    exact(r, **expected)
    return offsets


def wire_counts(units, scans, changed, frames=2):
    # Each acquisition needs two searches and one Match ROM. A changed
    # unit adds a target check and three matches for stage, inspect and copy.
    reads = frames * units
    return scans + 2 * reads + changed, reads + 3 * changed


def wire_intervals(octets, pairs, scans, changed, frames=2):
    # tx includes Search ROM opcodes, but not the 64 read/read/write triplets.
    searches, matches = wire_counts(pairs, scans, changed, frames)
    return searches + matches, 8 * octets + 64 * 3 * searches


def minimum_wire_us(plan, tx, rx, pairs, scans=0, changed=0, *, callbacks=False, frames=2):
    """Standard speed, DS2431 Rev 16 pp. 2, 16 and DS24B33 Rev 6 pp. 2-3, 18."""
    resets, slots = wire_intervals(tx + rx, pairs, scans, changed, frames)
    mixed = len({rom[:2] for rom in plan["inventory"]}) > 1
    reset = 480 + (480 if mixed else 60 + 240 + 5)
    # GXE00 V2.0 pp. 22-23, 15.3 kbit/s. Round down only after summing slots.
    slot_ns = 65360 if plan["profile"] == 25 else 65000
    if callbacks:
        # TransportCall::command covers each reset and ordinary slot. The
        # powered callback can return before the rising edge, and complete
        # can run after the hold. Exclude that slot and all autonomous time.
        # Whole-us counters can lose <1 us per interval. Budget the worst
        # case of bit callbacks, including software search triplets.
        return (reset - 1) * resets + (slot_ns - 1000) * (slots - changed) // 1000
    duration = reset * resets + slot_ns * slots // 1000
    if changed:
        # The hold can overlap the tail of the final E/S slot (MSB zero).
        # Count only minimum low (rounded down) and programming offset there.
        row = plan["profile"] != 4
        edge = (52 if row and not mixed else 60) + (5 if row else 0)
        duration += COPY_HOLD_US[plan["profile"]] + edge - 65
    return duration


def check_trace(trace, plan, pairs=(), scans=0, edit=None, recovery=0):
    """Match native callback counts, targeted ROM and acquisition order independently."""
    frames = read_counts(plan["profile"], plan["unit"])[2]
    reads = [address for address in pairs for _ in range(frames)]
    changed = int(edit is not None)
    effects = []
    if edit:
        base = edit["risk"][0]
        # Two preimages, plus two control reads on DS2431. The entire
        # scratchpad sequence must precede both verification reads.
        prior = 4 if plan["unit"] == 8 else 2
        effects = [[name, prior, base if name in ("stage", "copy") else 0]
                   for name in ("stage", "inspect", "copy", "arm", "trigger", "complete")]
    searches, matches = wire_counts(len(pairs), scans, changed, frames)
    # The A5 CRC follows the page in a separate two-byte receive callback.
    per_read = 137 if frames == 1 else 136
    calls = (3 if searches or recovery else 0) + 66 * scans + per_read * len(reads) + recovery
    calls += (91 if plan["unit"] == 8 else 90) * changed
    expected = [calls, searches, 64 * searches, searches + matches, changed, changed, changed,
                recovery, matches, plan["rom"] if matches else "", 0,
                1 << plan["port"] if calls else 0, effects, edit["after"] if edit else "", reads]
    check(encode(trace) == encode(expected), "physical trace")
    return searches, len(reads)
