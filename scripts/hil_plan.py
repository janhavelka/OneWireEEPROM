"""Frozen input to a protocol 1 campaign. No device or transport imports."""

from collections import Counter
import re

from hil_protocol import (CHANGES, COPY_HOLD_US, FRAME, IDENTITY, TARGET, Stop, check, encode,
                          extent, negotiate, uint)

ROW = "2d01020304050657"
PAGE = "2301020304050628"
ORIGINALS = [[1, 0, 15, 128, 8], [2, 0, 15, 128, 8], [3, 0, 7, 128, 8], [4, 0, 11, 512, 32]]
PROFILES = ORIGINALS.copy()  # The checkout test appends its configured options.
FAMILY14_ROM = "140102030405068f"
OBSERVATION_FIXTURES = {6: "ds24b33a", 8: "ds28e07", 9: "ds2433", 10: "ds2430a",
                        11: "ds28ec20", 12: "ds28ec20a", 24: "gx2431", 25: "gxe00"}
MAX_STORAGE = 64 << 20
SWEEP_US = (100000000, 110000000, 120000000)


# Protocol 1 expectations in registry order, independent of the compiled library.
# DS2432 is ROM-only.
OPTIONAL_PROFILES = {
    "DS24B33A": [6, 0, 11, 512, 32],
    "DS28E07": [8, 0, 7, 128, 8],
    "DS2433": [9, 0, 3, 512, 32],
    "DS2430A": [10, 0, 2059, 32, 32],
    "DS28EC20": [11, 0, 15, 2560, 32],
    "DS28EC20A": [12, 0, 15, 2560, 32],
    "DS28E04": [13, 0, 15, 512, 32],
    "DS28E05": [14, 1, 15, 112, 2],
    "TMF0008": [16, 0, 7, 960, 32],
    "TMF0020": [17, 0, 7, 2560, 32],
    "TMF0064": [18, 0, 7, 8096, 32],
    "DS2502": [19, 0, 7, 128, 32],
    "DS2505": [20, 0, 7, 2048, 32],
    "DS2506": [21, 0, 7, 8192, 32],
    "DS28E54": [22, 0, 15, 128, 8],
    "DS2432": [23, 0, 0, 128, 8],
    "GX2431": [24, 0, 7, 128, 8],
    "GXE00": [25, 0, 3, 32, 32],
    "GX2505": [28, 0, 7, 2048, 32],
}


def fixture(name="row"):
    """Public synthetic identities only. Nothing here grants physical permission."""
    if name in OBSERVATION_FIXTURES.values():
        plan = fixture("page")
        profile = OPTIONAL_PROFILES[name.upper()]
        plan.update(fixture=name, profile=profile[0], mode="observe")
        plan["ports"][1][3] = 3
        if name in ("ds28e07", "gx2431"):
            mask = 0xa5 if name == "ds28e07" else 0x5a
            plan.update(rom=ROW, inventory=[ROW], capacity=128, unit=8, read=[0, 128], operations=6,
                        baseline=bytes(i ^ mask for i in range(128)).hex())
            plan["ports"][1][3] = 7
        elif name in ("ds28ec20", "ds28ec20a"):
            rom = "4301020304050600"
            mask = 0x11 if name == "ds28ec20" else 0x22
            plan.update(rom=rom, inventory=[rom], capacity=2560, read=[0, 2560], operations=6, stress=0,
                        baseline=bytes((i % 32) ^ (i // 32) ^ mask for i in range(2560)).hex())
            plan["ports"][1][3] = 7
        elif name in ("ds2433", "ds24b33a"):
            # Distinct page data expose an omitted high address byte.
            plan.update(inventory=[ROW, PAGE],
                        baseline=bytes((i % 32) ^ (i // 32) ^ 1 for i in range(512)).hex())
        else:
            gx = name == "gxe00"
            plan.update(rom=FAMILY14_ROM, capacity=32, read=[0, 32],
                        inventory=[FAMILY14_ROM, ROW] if gx else [FAMILY14_ROM],
                        baseline=bytes(range(0xa0, 0xc0) if gx else range(32)).hex())
            if not gx:
                plan["operations"] = 2050
                plan["ports"][1][3] = 2051
        if profile not in plan["profiles"]:
            plan["profiles"].append(profile[:])
            plan["profiles"].sort()
        return plan
    page = name in ("page", "shared")
    capacity = 512 if page else 128
    return dict(schema=1, fixture=name, endpoint="fake", setup="synthetic", framework="native",
                build="native-fake", version="0.1.0-dev.1", source="1" * 40, boot=21, session=1,
                port=int(name == "page"), backend=1, speed=0, profile=4 if page else 2,
                master=1, connection=1, configuration=1, epoch=1, rom=PAGE if page else ROW,
                inventory=[PAGE] if name == "page" else [ROW, PAGE], operations=2,
                profiles=[row[:] for row in PROFILES], ports=[[0, 1, 0, 15], [1, 1, 0, 15]],
                max_line=192, max_job_bytes=512, max_units=64, limit=512, capacity=capacity,
                unit=32 if page else 8, baseline=(bytes(range(256)) * 2)[:capacity].hex(),
                read=[0, capacity], grant="synthetic-observe", telemetry=1, pool="fixture",
                free_min=900, largest_min=512, max_drop=124, queue_max=8192,
                duration_us=45000000, cadence_us=15000000, samples=3, lateness_us=10000,
                timeout_us=2500000, total_us=300000000, byte_cap=65536, storage_cap=8 << 20,
                mode="soak", benchmark_rounds=1, stress=1, maintenance=None)


def admit(condition, reason, spans=None):
    if not condition and spans:
        error = Stop(reason, "rejected")
        error.ranges = spans
        raise error
    check(condition, reason, "rejected")


def binary(value, maximum):
    admit(isinstance(value, str) and 0 < len(value) <= maximum * 2 and
          re.fullmatch(r"(?:[a-f0-9]{2})+", value), "invalid image")
    return bytes.fromhex(value)


def reference(value):
    return (isinstance(value, str) and 0 < len(value) <= 128 and value.isprintable()
            and value == value.strip())


def changes(p, baseline):
    """Expand a caller edit into bounded, independently conditional unit jobs."""
    grant = p["maintenance"]
    if p["mode"] not in ("program", "program-soak", "program-timeouts"):
        admit(grant is None, "observation forbids maintenance")
        return []
    admit(isinstance(grant, dict) and set(grant) == {
        "ref", "binding", "region", "backup", "cycles", "steps", "ticket", "restore_ref", "soak_ref"
    }, "missing maintenance grant")
    admit(reference(grant["ref"]) and grant["ref"] != p["grant"] and
          encode(grant["binding"]) == encode({k: p[k] for k in (*IDENTITY, *TARGET, "endpoint", "setup")}),
          "stale maintenance grant")
    admit(uint(grant["ticket"], minimum=1) and p["operations"] & 8, "missing edit authority")
    hold = COPY_HOLD_US[p["profile"]]
    if p["mode"] == "program-soak":
        admit(reference(grant["soak_ref"]) and grant["soak_ref"] not in (grant["ref"], p["grant"]),
              "separate programming soak authority")
    steps = grant["steps"]
    admit(isinstance(steps, list) and 1 <= len(steps) <= 32, "workload")
    width, capacity = p["unit"], p["capacity"]
    low, length = grant["region"]
    admit(uint(low) and uint(length, minimum=1) and length <= 512 and
          isinstance(grant["cycles"], dict), "grant bounds")
    image = bytearray(baseline)
    attempts, restores = Counter(), Counter()
    jobs = []
    sweep = p["mode"] == "program-timeouts"
    if sweep:
        admit(p["framework"] == "native" and p["endpoint"] == "fake" and len(steps) == len(SWEEP_US),
              "simulation only, one fill per setting")
        binding = grant["binding"].copy()
        refs = {p["grant"], grant["ref"]}
    for index, step in enumerate(steps):
        admit(isinstance(step, dict) and {"command", "offset", "data"} <= set(step) and
              step["command"] in CHANGES, "unrecognized maintenance step")
        command, offset = step["command"], step["offset"]
        data = binary(step["data"], capacity)
        admit(uint(offset), "edit offset")
        start, size = extent(offset, len(data), width)
        spans = dict(request=[offset, len(data)], exposure=[start, size])
        admit(low <= start and start + size <= low + length and low + length <= capacity,
              "outside ordinary grant", spans)
        admit(hold is not None and p["timeout_us"] >= hold, "insufficient hold time", spans)
        admit(grant["backup"] == baseline[low:low + length].hex(), "invalid backup", spans)
        before = image[start:start + size]
        fields = {"command", "offset", "data", "expected"}
        approval = {}
        if sweep:
            fields.update(("ref", "deadline_us", "binding"))
            for key in ("connection", "configuration", "epoch"):
                binding[key] += 1
            admit(command == "fill" and offset == start and len(data) == width and len(set(data)) == 1
                  and step.get("deadline_us") == SWEEP_US[index] and SWEEP_US[index] >= hold
                  and reference(step.get("ref")) and step["ref"] not in refs
                  and step["ref"] not in (grant["restore_ref"], grant["soak_ref"])
                  and encode(step.get("binding")) == encode(binding), "invalid timeout fill grant", spans)
            refs.add(step["ref"])
            approval = dict(ref=step["ref"], deadline_us=step["deadline_us"], binding=binding.copy())
        admit(set(step) == fields and step["expected"] == before.hex(),
              "stale or missing full unit", spans)
        if command == "restore":
            admit(reference(grant["restore_ref"]) and
                  grant["restore_ref"] not in (grant["ref"], p["grant"], grant["soak_ref"]) and
                  offset == start and len(data) == size and data == baseline[start:start + size],
                  "restoration authority or contents", spans)
        else:
            # A second ordinary command must not bypass a revoked restore
            # by changing the spelling or writing the backup piecemeal.
            admit(not any(old != new == original for old, new, original in
                          zip(image[offset:], data, baseline[offset:])), "disguised restoration", spans)
        image[offset:offset + len(data)] = data
        for base in range(start, start + size, width):
            left, right = max(offset, base), min(offset + len(data), base + width)
            restoring = command == "restore"
            admit(not restores[base] and (not restoring or attempts[base]), "invalid restore order", spans)
            (restores if restoring else attempts)[base] += 1
            # Include possible no-ops, one restoration and two recovery
            # attempts for an interrupted original DS24B33 page.
            reserve = attempts[base] + 1 + (2 if width == 32 else 0)
            admit(uint(grant["cycles"].get(str(base)), minimum=reserve), "insufficient per-unit reserve", spans)
            admit(len(jobs) < 64, "job bound", spans)
            jobs.append(dict(command=command, **spans, **approval,
                             caller=[left, right - left], risk=[base, width],
                             before=before[base - start:base - start + width].hex(),
                             after=image[base:base + width].hex(), data=image[left:right].hex()))
    return jobs


def validate_plan(p):
    admit(isinstance(p, dict) and p.keys() == fixture().keys() and len(encode(p)) <= 65536, "plan fields")
    admit(p["schema"] == 1 and p["mode"] in ("observe", "soak", "procedures", "program", "program-soak", "program-timeouts"),
          "unknown plan")
    for k in ("fixture", "endpoint", "setup", "grant", "pool", "framework", "build", "source", "version"):
        admit(reference(p[k]), "missing identity")
    for k in ("schema", "session", "boot", "master", "connection", "configuration", "epoch", "backend",
              "profile", "capacity", "unit", "limit", "operations", "telemetry", "free_min", "largest_min",
              "queue_max", "duration_us", "cadence_us", "samples", "timeout_us", "total_us", "byte_cap",
              "storage_cap", "benchmark_rounds"):
        admit(uint(p[k], minimum=1), "invalid " + k)
    admit(uint(p["port"], 7) and uint(p["speed"], 0) and uint(p["stress"], 1) and
          uint(p["lateness_us"]) and uint(p["max_drop"]) and p["telemetry"] == 1, "invalid options")
    for values, width in ((p["profiles"], 5), (p["ports"], 4)):
        admit(isinstance(values, list) and 1 <= len(values) <= 64 and
              all(isinstance(row, list) and len(row) == width and all(uint(n) for n in row) for row in values)
              and len({row[0] for row in values}) == len(values), "selection")
    capacity, width = p["capacity"], p["unit"]
    if p["profile"] in OBSERVATION_FIXTURES or p["fixture"] in OBSERVATION_FIXTURES.values():
        # A separate synthetic owner replaces port 1. Never admit a live
        # endpoint, same-family substitute or programming plan here.
        admit(OBSERVATION_FIXTURES.get(p["profile"]) == p["fixture"], "wrong observation fixture")
        expected = fixture(p["fixture"])
        frozen = (*TARGET, "fixture", "inventory", "ports", "framework", "endpoint", "setup",
                  "grant", "mode", "operations", "baseline")
        admit(all(p[k] == expected[k] for k in frozen), "native observation only")
        admit(not p["stress"] or expected["stress"], "stress requires paired reads")
        selected = ORIGINALS + [row for row in OPTIONAL_PROFILES.values() if row in p["profiles"]]
    else:
        admit(p["profile"] in (1, 2, 3, 4), "unsupported campaign target")
        selected = PROFILES
    admit(p["profiles"] == selected and p["operations"] & 2 and
          p["max_line"] == 192 and p["max_job_bytes"] == 512 and p["max_units"] == 64 and
          min(capacity, 512) <= p["limit"] <= 512 and
          encode(p["read"]) == encode([0, capacity]), "incomplete read selection")
    negotiate(p, p)
    inventory = p["inventory"]
    admit(isinstance(inventory, list) and 1 <= len(inventory) <= 8 and
          len(set(inventory)) == len(inventory) and p["rom"] in inventory, "inventory")
    for rom in inventory:
        value = binary(rom, 8)
        crc = 0
        for byte in value:
            crc ^= byte
            for _ in range(8):
                crc = (crc >> 1) ^ (0x8c if crc & 1 else 0)
        admit(len(value) == 8 and not crc and value[0], "ROM CRC")
    # Family can rule out a selection. It cannot establish the exact part.
    family = {4: "23", 6: "23", 9: "23", 10: "14", 11: "43", 12: "43", 25: "14"}.get(p["profile"], "2d")
    admit(p["rom"][:2] == family, "profile family mismatch")
    baseline = binary(p["baseline"], capacity)
    admit(len(baseline) == capacity, "incomplete reference")
    jobs = changes(p, baseline)
    duration, cadence, samples = p["duration_us"], p["cadence_us"], p["samples"]
    timeout, late = p["timeout_us"], p["lateness_us"]
    admit(samples == (duration - 1) // cadence + 1 and samples <= 256 and
          p["benchmark_rounds"] <= 8 and timeout <= 0x7fffffff and
          p["total_us"] <= 86400000000, "duration or sample count")
    # Each mixed job also needs a separately acknowledged probe step. Bound
    # the last, possibly shorter slot before starting even an observation row.
    mixed = sum(job["command"] == "stress_mix" for job in jobs)
    bound = 20 + 11 * len(jobs) + mixed + (2 if p["profile"] in (8, 11, 12, 24) else 0)
    slot = min(cadence, duration - (samples - 1) * cadence)
    soak = p["mode"] == "soak"
    if soak:
        admit(5 * timeout + late <= slot, "infeasible cadence")
    elif p["mode"] == "program-soak":
        commands = 12 if mixed else 11
        admit(sum(j["command"] != "restore" for j in jobs) == samples
              and all(j["command"] != "restore" for j in jobs[:samples])
              and commands * timeout + late <= slot
              and (20 + commands * len(jobs)) * timeout + duration <= p["total_us"],
              "write soak schedule")
    if p["mode"] == "program-timeouts":
        bound += 11 * len(SWEEP_US)  # set, select, init, selftest, stress, diagnostics and verify
    if p["mode"] in ("observe", "procedures"):
        bound += 16 * p["benchmark_rounds"] + (36 if p["mode"] == "procedures" else 0)
    # Initial and final read, then one read and one CRC per benchmark round.
    extra_windows = (capacity - 1) // p["limit"]
    bound += extra_windows * (4 + 3 * p["benchmark_rounds"])  # Each read also needs job take.
    admit(timeout * bound + (duration + late if soak else 0) <= p["total_us"], "infeasible deadline")
    bound += 5 * samples if soak else 0
    admit(min(capacity, p["limit"]) * bound <= p["byte_cap"] <= MAX_STORAGE and
          131072 + bound * (2 * FRAME + 4096) <= p["storage_cap"] <= MAX_STORAGE, "resource limits")
    return baseline, jobs
