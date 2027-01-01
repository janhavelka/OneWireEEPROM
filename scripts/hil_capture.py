"""Version 1 offline instrument intervals attached to checked protocol 1 operations."""

import hashlib

from hil_bench import check_power, line_rise, presence, worksheet
from hil_io import image_digest, Live, digest, frozen_call, sync
from hil_plan import admit
from hil_protocol import check, decode, edit_counts, encode, uint, wire_intervals
from hil_worksheet import passive_rise, validate_owner

MAX_OPERATIONS = 256
MAX_BYTES = 32768  # Per metadata or raw file. Numeric names come only from the runner.
SYNC_NS = 1
# Synthetic digitizer. One count of quantization + one of calibration error.
ERROR = 2


def read_record(path):
    with path.open("rb") as stream:
        raw = stream.read(MAX_BYTES + 1)
    check(0 < len(raw) <= MAX_BYTES, "capture size")
    return raw


def timing_limits(line):
    """Standard speed, originals only. See TestLine.h and LineTiming.h."""
    mixed = line["max_peers"] > 1
    rise = line_rise(line)
    margin = line["sample_margin_ns"] + line["propagation_ns"]
    pulse = presence(mixed)
    recovery = line["slot_idle_ns"] - rise - line["error_ns"]
    before = line["reset_idle_ns"] - rise - line["error_ns"]
    check(min(before, recovery) >= line["recovery_ns"],
          "recovery margin")
    long_reset = before >= 10000 and all(p["part"] == "original-DS24B33" for p in line["groups"])
    limits = dict(reset_low=(480000, 960000 if long_reset else 640000),
                reset_high=(max(480000 if mixed else 0, pulse["latest_end"] + rise + line["recovery_ns"]), None),
                presence_delay=pulse["delay"], presence_width=pulse["width"],
                presence_sample=(60000 + rise + margin, 75000 - margin),
                write_zero=(60000, 120000), write_one=(5000, 15000),
                read_low=(5000, 15000 - rise), read_sample=(None, 15000 - margin),
                slot=(65000, None), rise=(1, rise), fall=(1, line["fall_ns"]),
                recovery=(recovery, None), reset_recovery=(before, None))
    for key, predicted in line["waveform_ns"].items():
        low, high = limits[key]
        start, stop = predicted - line["error_ns"], predicted + line["error_ns"]
        check((low is None or start >= low) and (high is None or stop <= high), "predicted waveform")
        limits[key] = (start, stop)
    check(limits["read_low"][1] + rise + margin <= limits["read_sample"][0] and
          max(limits["write_zero"][1], limits["read_sample"][1]) + rise + recovery
          <= limits["slot"][0], "predicted sample or recovery margin")
    return limits


def channels(sheet, powered):
    # Mapping is closed. Time counters record intervals, analog probes record
    # gated extrema. The measuring ranges below are synthetic ADC/counter spans.
    limits = timing_limits(sheet["line"])
    line = sheet["line"]
    high = (2800, line["supply_mv"][1])
    if sheet["evidence"] == "owner":
        settings = sheet["settings"]
        edge = settings["edge_ns"]
        limits["fall"] = (edge, line["fall_ns"])
        curve = settings.get("curve", {})
        high = curve.get("high_mv", line["voltage_mv"])
        low, top = curve.get("rise_ns", limits["rise"])
        limits["rise"] = (max(edge, low), top)
    limits.update(high=high, low=(0, min(500, line["sink_mv"])))
    if powered:
        margins = sheet["power"]["limits"]["margins"]
        limits.update(loaded=(2800 + margins["low_mv"], 5250 - margins["high_mv"]),
                      current=(0, sheet["power"]["circuit"]["available_ua"]))
    return limits


def copy_traffic(profile, reset, slot, scan=0, gap=0):
    """Whole resets and slots outside the final authorization slot and powered interval."""
    width = 32 if profile == 4 else 8
    pairs, tx, rx = edit_counts(width, True)
    # Completion byte, then one bracketed F0 verification pair.
    tail = 1 + 28 + 2 * width

    resets, slots = wire_intervals(tx + rx + scan - tail, pairs - 1, scan, 1)
    before = reset * resets + gap * (resets - 1) + slot * (slots - 1)
    resets, slots = wire_intervals(tail, 1, 0, 0)
    after = (reset + gap) * resets + slot * slots
    return before, after


def synthetic_samples(sheet, duration_ns, powered):
    """Synthetic interval counters and analog extrema, never board measurements."""
    counts = dict(sheet["line"]["waveform_ns"], presence_delay=30000, presence_width=120000,
                  rise=900, fall=90, recovery=6000, reset_recovery=6000,
                  high=sheet["line"]["supply_mv"][0] - 2, low=198)
    markers = {}
    if powered:
        # Exercise the last authorization bit, handoff, hold and return to idle.
        # Work backwards from receipt, leaving a spare slot after verification.
        _, tail = copy_traffic(sheet["profile"], counts["reset_low"] + counts["reset_high"], counts["slot"])
        switched = sheet["power"]["circuit"]["switched"]
        next_slot = duration_ns - tail - counts["slot"]
        t = next_slot - (10014000 if switched else 5008000)
        if switched:
            markers = dict(low_release=t, edge=t + 900, assist=t + 100, floor=t + 1000,
                           loss=t + 10007000, released=t + 10008000, next_slot=next_slot)
            counts.update(loaded=3000, current=800)
        else:
            markers = dict(low_release=t, edge=t + 900, assist=t, floor=t + 900,
                           loss=t + 5001000, released=t + 5002000, next_slot=next_slot)
            counts.update(loaded=3100, current=2000)
    samples = {}
    for key, value in counts.items():
        start, end = ((markers["floor"], markers["loss"]) if key in ("loaded", "current")
                      else (-SYNC_NS, duration_ns + SYNC_NS))
        middle = (start + end) // 2
        samples[key] = [[start, middle, value, value], [middle, end, value, value]]
    return dict(evidence="synthetic", markers_ns=markers, samples=samples)


def unit_for(key):
    return "uA" if key == "current" else "mV" if key in ("high", "low", "loaded") else "ns"


def channel_spec(key, sheet=None):
    if sheet and sheet["evidence"] == "owner":
        return sheet["instrument"]["channels"][key]
    unit = unit_for(key)
    maximum = {"uA": 4095, "mV": 8191, "ns": 1048575}[unit]
    return dict(input=key, instrument="synthetic-" + ("counter" if unit == "ns" else "scope"),
                unit=unit, acquisition=[0, maximum], resolution=1, uncertainty=ERROR,
                basis="one-count-quantization-plus-one-calibration", count=2,
                dropped=0, clipped=False, overrange=False)


def timebase(sheet):
    if sheet["evidence"] == "owner":
        settings = sheet["settings"]
        return (settings["sync_ns"] + settings["drift_ns"], settings["resolution_ns"],
                sheet["instrument"]["correlation"])
    return SYNC_NS, 1, "synthetic-common-clock"


def evaluate(sheet, payload, duration_ns, powered, command=None, traffic=None, steps=()):
    """Validate all intervals and recording ranges before judging electrical limits."""
    expected = channels(sheet, powered)
    check(isinstance(payload, dict) and set(payload) == {"evidence", "samples", "markers_ns"}
          and payload["evidence"] == sheet["evidence"] and isinstance(payload["samples"], dict)
          and payload["samples"].keys() == expected.keys(), "missing or extra channel")
    sync_ns, _, _ = timebase(sheet)
    settings = sheet.get("settings", {})
    period = settings.get("period_ns", 1)
    measured = {}
    for key, rows in payload["samples"].items():
        spec = channel_spec(key, sheet)
        check(isinstance(rows, list) and len(rows) == spec["count"], "sample count")
        previous = None
        for row in rows:
            check(isinstance(row, list) and len(row) == 4 and all(type(v) is int for v in row),
                  "sample format")
            begin, end, low, high = row
            check((previous is None or previous == begin) and end - begin >= period
                  and spec["acquisition"][0] <= low <= high <= spec["acquisition"][1],
                  "gap or acquisition range")
            previous = end
        if key not in ("loaded", "current"):
            check(rows[0][0] == -sync_ns and previous == duration_ns + sync_ns, "incomplete coverage")
        error = spec["uncertainty"] + (sync_ns if spec["unit"] == "ns" else 0)
        if key == "high" and "rc" in settings:
            check(max(r[3] for r in rows) - error <= settings["high_mv"], "probe high", "failed")
        measured[key] = (min(r[2] for r in rows) - error, max(r[3] for r in rows) + error)
    for key, (floor, ceiling) in expected.items():
        low, high = measured[key]
        check((floor is None or low >= floor) and (ceiling is None or high <= ceiling),
              "channel limit " + key.replace("_", " "), "failed")
    line = sheet["line"]
    # Credit a full preceding slot. Only the first idle can predate dispatch.
    gap = max(0, measured["reset_recovery"][0] - measured["slot"][1])
    reset = measured["reset_low"][0] + measured["reset_high"][0]
    slot = measured["slot"][0]
    delay, width = (payload["samples"][key] for key in ("presence_delay", "presence_width"))
    # Within aligned bins only corresponding extrema can belong to one pulse.
    latest = measured["presence_delay"][1] + measured["presence_width"][1]
    if len(delay) == len(width) and all(a[:2] == b[:2] for a, b in zip(delay, width)):
        latest = max(a[3] + b[3] for a, b in zip(delay, width)) + sum(
            sync_ns + channel_spec(k, sheet)["uncertainty"] for k in ("presence_delay", "presence_width"))
    guard = line["sample_margin_ns"] + line["propagation_ns"]
    rise = line_rise(line)
    # The longest effective low and longest idle can come from different slots.
    longest = max(measured["write_zero"][1], measured["read_sample"][1])
    check(measured["read_sample"][0] >= measured["read_low"][1] + rise + guard
          and measured["slot"][1] >= max(measured["recovery"][1], longest + measured["recovery"][0])
          and latest <= presence(line["max_peers"] > 1)["latest_end"],
          "sample or recovery margin", "failed")
    special = 0
    markers = payload["markers_ns"]
    time_error = sync_ns + channel_spec("rise", sheet)["uncertainty"]
    ordinary_upper = measured["rise"][0] + 2 * time_error
    if powered:
        power = sheet["power"]
        check(isinstance(markers, dict) and {"edge", "next_slot"} <= markers.keys()
              and all(uint(t, duration_ns - time_error) for t in markers.values()),
              "power markers outside operation")
        before, after = copy_traffic(sheet["profile"], reset, slot,
                                     int(command == "stress_mix"), gap)
        check(markers["edge"] - time_error >= before + measured["write_zero"][0]
              and markers["next_slot"] + time_error + after <= duration_ns,
              "incomplete final or completion traffic", "failed")
        check_power(power["limits"], power["circuit"], markers, time_error, *measured["loaded"])
        # E/S ends in a zero. Compare the same release-to-threshold interval
        # to both the circuit limit above and the measured rise extrema.
        final_rise = markers["edge"] - markers["low_release"]
        check(measured["rise"][0] - 2 * time_error <= final_rise <= measured["rise"][1] + 2 * time_error,
              "inconsistent final rise", "failed")
        # A switched final edge can supply the minimum of a mixed rise range.
        if (power["circuit"]["switched"] and markers["assist"] < markers["edge"]
                and ordinary_upper >= final_rise - 2 * time_error):
            ordinary_upper = measured["rise"][1]
        for key in ("loaded", "current"):
            rows = payload["samples"][key]
            check(rows[0][0] == markers["floor"] and rows[-1][1] == markers["loss"], "power gate")
        # Replace one ordinary slot with the zero through the device edge and
        # the measured handoff, hold, release and recovery to the next slot.
        special = measured["write_zero"][0] + markers["next_slot"] - markers["edge"] - 2 * time_error
    else:
        check(markers == {}, "unexpected power markers")
    if "rc" in settings:
        minimum = passive_rise(settings["rc"], line["minimum_pf"], measured["low"][1])
        check(ordinary_upper >= minimum, "infeasible passive rise", "failed")
    operation = (*traffic, int(powered)) if traffic else (1, 0, duration_ns, 0)
    for resets, slots, budget, copies in (operation, *steps):
        required = reset * resets + gap * max(0, resets - 1) + slot * (slots - copies) + special * copies
        check(required <= min(duration_ns, budget), "measured traffic", "failed")
    return measured


def record(path, value, replay, files=None):
    if replay:
        raw = read_record(path)
    else:
        raw = encode(value)
        check(len(raw) <= MAX_BYTES, "capture size")
        with path.open("xb") as stream:
            sync(stream, raw)
    if files:
        files.keep(path, digest(raw))
    return raw


def capture_one(directory, plan, sheet, op, replay, instrument=None, files=None):
    """Check a wire operation before the next dispatch. Return its canonical metadata."""
    path = directory / "captures"
    if not replay:
        path.mkdir(exist_ok=True)
    identity = dict(schema=1, campaign="OneWireEEPROM", evidence=sheet["evidence"],
                    instrument_model=sheet["instrument_model"], console_power=sheet["console_power"],
                    worksheet_sha256=digest(encode(sheet)), firmware_sha256=sheet["firmware_sha256"],
                    fixture=sheet["fixture"], fixture_revision=sheet["fixture_revision"],
                    workload=plan["mode"], session=plan["session"], boot=plan["boot"],
                    profile=plan["profile"], speed=plan["speed"], configuration=plan["configuration"],
                    connection=plan["connection"], master=plan["master"], channel=plan["port"])
    owner = sheet["evidence"] == "owner"
    if owner:
        sheet = validate_owner(plan, sheet)
    name = str(op["sequence"])
    duration = (op["received_us"] - op["submitted_us"]) * 1000
    powered = bool(op["confirmed"])
    binding = dict(**identity, **op)
    specs = {k: channel_spec(k, sheet) for k in channels(sheet, powered)}
    sync_ns, resolution, basis = timebase(sheet)
    data = None
    if not replay:
        if owner or instrument is not None:
            check(callable(instrument), "instrument unavailable")
            data = frozen_call(instrument, "capture", binding)
        else:
            data = dict(synthetic_samples(sheet, duration, powered), operation_sha256=digest(encode(binding)))
    raw = record(path / (name + ".raw"), data, replay, files)
    expected = dict(**binding, payload_sha256=digest(raw), channels=specs,
                    trigger=sheet["instrument"]["trigger"] if owner else "submitted",
                    stop="received-after-recovery", sync_ns=sync_ns,
                    time_resolution_ns=resolution, basis=basis, span_ns=[-sync_ns, duration + sync_ns])
    metadata_path = path / (name + ".json")
    if replay:
        meta = decode(record(metadata_path, None, True, files))
        check(isinstance(meta, dict) and "bounds" in meta, "missing measured bounds")
        bounds = meta.pop("bounds")
        check(encode(meta) == encode(expected), "capture binding or instrumentation")
    payload = decode(raw)
    check(isinstance(payload, dict) and payload.pop("operation_sha256", None) == digest(encode(binding)),
          "stale instrument payload")
    if owner:
        if files:
            check(payload.get("simulated", False) is files.simulated, "instrument origin")
        payload.pop("simulated", None)
        check(encode(payload.pop("channels", None)) == encode(specs), "instrument settings or losses")
    measured = evaluate(sheet, payload, duration, powered, op.get("command"), op.get("traffic"), op.get("steps", ()))
    if replay:
        check(encode(bounds) == encode(measured), "stale measurement")
    expected["bounds"] = measured
    if not replay:
        record(metadata_path, expected, False, files)
    return expected


def captures(directory, plan, sheet, operations, replay, instrument=None):
    """One exact metadata/raw pair per validated wire operation in runner order."""
    check(0 < len(operations) <= MAX_OPERATIONS, "capture count")
    path = directory / "captures"
    files = set()
    manifest = hashlib.sha256()
    for op in operations:
        name = str(op["sequence"])
        check(name + ".json" not in files, "duplicate operation")
        files.update((name + ".json", name + ".raw"))
        meta = capture_one(directory, plan, sheet, op, replay, instrument)
        manifest.update(encode(meta) + b"\n")
    for child in path.iterdir():
        check(child.name in files, "extra capture")
        files.remove(child.name)
    check(not files, "missing capture")
    return dict(captures=len(operations), capture_sha256=manifest.hexdigest())


def check_sheet(plan, sheet, transport, replay):
    admit(isinstance(sheet, dict), "worksheet required")
    if sheet.get("evidence") == "owner":
        admit(transport is None or replay or isinstance(transport, Live), "owner transport")
        validate_owner(plan, sheet)
        return
    admit(not isinstance(transport, Live), "owner worksheet required")
    image = sheet.get("firmware_sha256")
    if not replay and transport is not None:
        transport.expected_image = image
    admit(encode(sheet) == encode(worksheet(plan, image)), "unreviewed worksheet")


def load_test(directory, sheet, replay, instrument=None, plan=None, files=None, scope=None):
    """Separate nonprogramming load before dispatch, never infer capacity from a specimen."""
    binding = dict(worksheet_sha256=digest(encode(sheet)))
    if scope:
        binding["scope"] = scope
    owner = sheet["evidence"] == "owner"
    if owner:
        sheet = validate_owner(plan, sheet)
    required = sheet["power"]["limits"]["load_ua"]
    expected = dict(evidence=sheet["evidence"], method="dummy-load", **binding,
                    clipped=False, dropped=0, overrange=False)
    if owner:
        expected.update(channels={k: channel_spec(k, sheet) for k in ("current", "loaded")})
    else:
        expected.update(capacity_ua=required + ERROR, minimum_mv=3002 if sheet["profile"] == 4 else 2876,
                        maximum_mv=3348, error_counts=ERROR)
    data = expected
    if not replay and (owner or instrument is not None):
        check(callable(instrument), "load instrument unavailable")
        data = frozen_call(instrument, "load", binding)
    raw = record(directory / "load.json", data, replay, files)
    sample = decode(raw)
    if owner:
        if files:
            check(sample.get("simulated", False) is files.simulated, "instrument origin")
        sample.pop("simulated", None)
        check(isinstance(sample, dict), "dummy load")
        for key in ("capacity_ua", "minimum_mv", "maximum_mv"):
            spec = expected["channels"]["current" if key == "capacity_ua" else "loaded"]
            check(uint(sample.get(key), spec["acquisition"][1], spec["acquisition"][0]),
                  "load sample range")
            expected[key] = sample[key]
    check(encode(sample) == encode(expected), "unverified dummy load")
    current = channel_spec("current", sheet)["uncertainty"]
    voltage = channel_spec("loaded", sheet)["uncertainty"]
    margins = sheet["power"]["limits"]["margins"]
    check(sample["capacity_ua"] - current >= required and
          sample["capacity_ua"] + current <= sheet["line"]["current_limit_ua"] and
          2800 + margins["low_mv"] <= sample["minimum_mv"] - voltage and
          sample["minimum_mv"] <= sample["maximum_mv"] and
          sample["maximum_mv"] + voltage <= 5250 - margins["high_mv"], "dummy load margin", "failed")
    return digest(raw)
