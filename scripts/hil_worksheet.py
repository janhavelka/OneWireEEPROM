"""Private owner entries for the stage 55 electrical and capture calculations."""

from collections import Counter
from math import ceil, log
import re

from hil_bench import line_rise, maintenance_rows, power_limits, presence
from hil_io import digest
from hil_plan import admit, reference, validate_plan
from hil_protocol import encode, uint

# tests/support/{LineWorksheet,LineTiming,TestLine}.h, standard originals.
PART = {1: "DS2431-A1", 2: "DS2431-A2+", 4: "original-DS24B33"}
# ADI DS2431 Rev 16 and DS24B33 Rev 6, Ordering Information (p. 1).
REVISION = {PART[1]: "A1", PART[2]: "A2+", PART[4]: "original"}
ROW_PARTS = ("DS2431+", "DS2431+T&R", "DS2431P+", "DS2431P+T&R", "DS2431G+U", "DS2431G+T&R",
             "DS2431GA+U", "DS2431GA+T&R", "DS2431Q+T&R", "DS2431X-S+", "DS2431X+")
PAGE_PARTS = ("DS24B33+", "DS24B33+T&R", "DS24B33G+T&R", "DS24B33Q+T&R", "DS24B33S+", "DS24B33S+T&R")
IDENTITY = """fixture fixture_revision board board_revision gpio power_route return_route
    manufacturer part ordering marking provenance unit unit_revision setup master model revision backend
    channel configuration connection epoch envelope mode speed switches apu active insertion
    isolation other_loads topology pullup programming source sdk sdk_sha256 config_sha256
    firmware_sha256""".split()
WAVEFORM = """reset_low reset_high presence_sample write_zero write_one read_low
    read_sample slot""".split()
# current_limit_ua covers startup, other loads, copy source and dummy load.
# driver_limit_ua covers the weakest sink during ordinary low phases.
LINE = """clock_hz tick_us error_ns temperature_mK supply_mv voltage_mv startup_ua other_ua
    total_mm longest_mm pf_per_m cable_pf pins_pf fixture_pf probes_pf loaded_pf loop_mohm
    resistor_ohm sink_mv release_ns current_limit_ua driver_limit_ua master_rise_ns fall_ns sample_margin_ns
    propagation_ns slot_idle_ns reset_idle_ns recovery_ns startup_us""".split()
CIRCUIT = """available_ua peer_ua charging_ua board_ua source_mohm switch_mohm fixed_mv
    droop_mv overshoot_mv release_ns""".split()
INSTRUMENT = """bandwidth_hz impedance_ohm loading_pf period_ns resolution_ns
    sync_ns drift_ns threshold_mv""".split()
UNITS = dict(hz="Hz", us="us", ns="ns", mK="mK", mv="mV", ua="uA", mm="mm",
             ohm="ohm", mohm="mohm", pf="pF", m="pF/m")


def fields(record, names):
    admit(isinstance(record, dict) and record.keys() == set(names), "worksheet fields")


def label(value):
    return (reference(value) and not re.search(
        r"unknown|inherit|synthetic|simulat|unverified|unmeasured|TEDS|SensorCore|fake|"
        r"placeholder|^[-?]+$|^(?:none|null|absent|tbd|open|n/?a|pending|unset|default|unspecified)$",
        value, re.I))


def quantity(q, unit):
    fields(q, "unit min max tolerance uncertainty floor ceiling source approval basis".split())
    admit(q["unit"] == unit and all(label(q[k]) for k in ("source", "approval", "basis"))
          and all(uint(q[k], 0xffffffff) for k in
                  ("min", "max", "tolerance", "uncertainty", "floor", "ceiling")), "owner quantity")
    delta = q["tolerance"] + q["uncertainty"]
    low, high = q["min"] - delta, q["max"] + delta
    admit(q["floor"] <= low <= q["min"] <= q["max"] <= high <= q["ceiling"],
          "outside reviewed interval")
    return low, high


def quantities(record, names):
    fields(record, names)
    return {k: quantity(record[k], UNITS[k.rsplit("_", 1)[1]]) for k in names}


def owner_route(sheet):
    """Match the entire installed route independently of operation or grant."""
    route = {k: sheet[k] for k in (
        "identity", "line", "groups", "branches", "max_peers", "load_reviews", "waveform", "presence")}
    return digest(encode(dict(route, load_curve=sheet.get("load_curve"))))


def identity(plan, sheet):
    actual = sheet["identity"]
    fields(actual, IDENTITY)
    admit(encode(actual) == encode(sheet["approved"]), "unreviewed choice")
    expected = {k: plan[k] for k in ("fixture", "setup", "source", "master", "backend",
                                    "configuration", "connection", "epoch")}
    expected.update(channel=plan["port"], mode="standard", speed=0, part=PART.get(plan["profile"]),
                    firmware_sha256=sheet["firmware_sha256"], fixture_revision=sheet["fixture_revision"])
    admit(expected["part"] and plan["framework"] in ("esp-idf", "arduino") and
          all(label(plan[k]) for k in ("endpoint", "build", "grant", "pool", "setup", "fixture")) and
          all(encode(actual[k]) == encode(v) for k, v in expected.items()), "owner plan identity")
    for k in actual.keys() - expected.keys() - {"apu", "envelope"}:
        absent = k in ("switches", "isolation", "other_loads", "programming", "active")
        admit(label(actual[k]) or absent and actual[k] == "none", "missing owner choice")
    row = plan["profile"] in (1, 2)
    admit(actual["ordering"] in (ROW_PARTS if row else PAGE_PARTS)
          and actual["unit_revision"] == REVISION[actual["part"]], "ordering or revision")
    admit(actual["marking"] == (actual["unit_revision"] if row else actual["ordering"]),
          "inconsistent DS2431 marking" if row else "inconsistent DS24B33 marking")
    admit(type(actual["apu"]) is bool and uint(actual["envelope"], minimum=1)
          and label(actual["fixture_revision"]) and
          all(label(actual[k]) and re.fullmatch("[0-9a-f]{64}", actual[k]) and actual[k] != "0" * 64
              for k in ("sdk_sha256", "config_sha256", "firmware_sha256")), "owner image or setup")
    return actual


def population(plan, sheet, line):
    branches, groups = sheet["branches"], sheet["groups"]
    admit(all(isinstance(rows, list) and 1 <= len(rows) <= 8 for rows in (branches, groups)),
          "population")
    counts = Counter()
    inventory = {}
    line["groups"] = []
    for group in groups:
        fields(group, "part revision branch count power source approval rise_ns roms".split())
        part, branch, count = group["part"], group["branch"], group["count"]
        rise = quantity(group["rise_ns"], "ns")[1]
        admit(part in PART.values() and uint(branch, len(branches), 1) and uint(count, minimum=1)
              and group["revision"] == REVISION[part]
              and rise and all(label(group[k]) for k in ("power", "source", "approval"))
              and isinstance(group["roms"], list) and len(group["roms"]) <= count, "peer")
        counts[branch] += count
        line["groups"].append(dict(part=part, rise_ns=rise))
        for rom in group["roms"]:
            admit(rom in plan["inventory"] and rom not in inventory and
                  rom.startswith("23" if part == PART[4] else "2d"), "peer ROM")
            inventory[rom] = part
            if rom == plan["rom"]:
                line["target_rise_ns"] = rise
    admit(inventory.keys() == set(plan["inventory"]) and inventory[plan["rom"]] == PART[plan["profile"]],
          "target provenance")
    # Every permitted position must be declared in a group, including
    # silent loads. Unassigned capacity has no assured timing or load.
    maximum = sheet["max_peers"]
    admit(uint(maximum, 0xffffffff, 1) and counts.total() == maximum, "population bound")
    paths = []
    for index, b in enumerate(branches, 1):
        fields(b, ["max_peers", "cable_mm", "stub_mm"])
        admit(uint(b["max_peers"], maximum, counts[index]), "branch capacity")
        paths.append(sum(quantity(b[k], "mm")[1] for k in ("cable_mm", "stub_mm")))
    line["max_peers"] = maximum
    reviews = sheet["load_reviews"]
    fields(reviews, ["resistor", "recovery"])
    for review in reviews.values():
        fields(review, ["peers", "startup_ua", "other_ua", "loaded_pf", "release_ns",
                        "current_limit_ua", "source", "approval"])
        admit(label(review["source"]) and label(review["approval"]) and
              uint(review["peers"], minimum=maximum) and
              uint(review["current_limit_ua"], minimum=1) and
              all(uint(review[k], minimum=line[k]) for k in
                  ("startup_ua", "other_ua", "loaded_pf", "release_ns")) and
              max(review["startup_ua"], review["other_ua"]) <= review["current_limit_ua"],
              "population-specific load review")
        line["current_limit_ua"] = min(line["current_limit_ua"], review["current_limit_ua"])
    admit(max(line["startup_ua"], line["other_ua"]) <= line["current_limit_ua"], "source current")
    admit(sum(paths) <= line["total_mm"] and max(paths) <= line["longest_mm"] <= line["total_mm"]
          and line["total_mm"] * line["pf_per_m"] <= 1000 * line["cable_pf"] and
          sum(line[k] for k in ("cable_pf", "pins_pf", "fixture_pf", "probes_pf")) <= line["loaded_pf"],
          "path length or capacitance")


def electrical(plan, sheet):
    q = quantities(sheet["line"], LINE)
    line = {k: pair[1] for k, pair in q.items()}
    for k in ("slot_idle_ns", "reset_idle_ns", "startup_us", "current_limit_ua", "driver_limit_ua"):
        line[k] = q[k][0]
    for k in ("supply_mv", "voltage_mv"):
        line[k] = q[k]
        admit(2800 <= q[k][0] <= q[k][1] <= 5250, "source bounds")
    admit(q["voltage_mv"][1] <= q["supply_mv"][1] and
          233150 <= q["temperature_mK"][0] <= q["temperature_mK"][1] <= 358150
          and 300 <= q["resistor_ohm"][0] <= q["resistor_ohm"][1] <= 2200
          and 0 < line["sink_mv"] <= 500 and line["recovery_ns"] >= 5000 and line["startup_us"] >= 2000
          and q["clock_hz"][0] and q["tick_us"][0] == line["tick_us"] and line["tick_us"]
          and q["sample_margin_ns"][0] and (not line["total_mm"] or q["pf_per_m"][0])
          and all(line[k] for k in ("fall_ns", "master_rise_ns", "release_ns", "loaded_pf")),
          "original electrical limits")
    # sink_mv is an upper bound. An ordinary low can reach zero volts.
    admit(line["driver_limit_ua"] * q["resistor_ohm"][0] >= q["supply_mv"][1] * 1000, "driver current")
    population(plan, sheet, line)
    expected = presence(line["max_peers"] > 1)
    fields(sheet["presence"], expected)
    line["presence_ns"] = {k: quantity(v, "ns") for k, v in sheet["presence"].items()}
    expected["latest_end"] = (expected["latest_end"],) * 2
    admit(line["presence_ns"] == expected, "presence limits")
    fields(sheet["waveform"], WAVEFORM)
    line["waveform_ns"] = {}
    for key, entry in sheet["waveform"].items():
        low, high = quantity(entry, "ns")
        admit(entry["min"] == entry["max"] and entry["min"] % (line["tick_us"] * 1000) == 0
              and entry["min"] - low == line["error_ns"] == high - entry["max"], "clock error or tick")
        line["waveform_ns"][key] = entry["min"]
    line["resistor_range"] = q["resistor_ohm"]
    line["minimum_pf"] = q["loaded_pf"][0]
    return line


def copy_circuit(plan, sheet, line):
    power = sheet["power"]
    fields(power, ["switched", "autonomous", "bounds", "limits", "source", "approval", "cutoff"])
    admit(all(label(power[k]) for k in ("source", "approval", "cutoff")) and
          not re.search("host|manual", power["cutoff"], re.I) and
          sheet["identity"]["programming"] != "none", "copy authority")
    q = quantities(power["bounds"], CIRCUIT)
    c = {k: pair[1] for k, pair in q.items()}
    c.update(switched=power["switched"], autonomous=power["autonomous"], available_ua=q["available_ua"][0],
             release_ns=q["release_ns"][0], recovery_ns=line["recovery_ns"], loop_mohm=line["loop_mohm"],
             pullup_min_mohm=line["resistor_range"][0] * 1000,
             pullup_max_mohm=line["resistor_range"][1] * 1000,
             source_min_mv=line["supply_mv"][0], source_max_mv=line["supply_mv"][1],
             rise_ns=line_rise(line))
    admit(c["available_ua"] <= line["current_limit_ua"] and
          c["peer_ua"] + c["charging_ua"] + c["board_ua"] == line["other_ua"], "circuit load")
    limits = power_limits(plan["profile"], plan["speed"], c)
    admit(encode(power["limits"]) == encode(limits), "stale circuit calculation")
    # Reserve time for the slowest path, judge the edge at the addressed receiver.
    return dict(circuit=dict(c, rise_ns=line["target_rise_ns"]), limits=limits)


def passive_rise(rc, cap, low):
    resistance, high, threshold = rc
    return ceil(resistance * cap / 1000 * log((high - low) / (high - threshold)))


def check_loading(sheet, line, bounds):
    supply, resistor = line["supply_mv"][1], line["resistor_range"][0]
    high, cap = line["voltage_mv"][0], line["loaded_pf"]
    probe, threshold = bounds["impedance_ohm"][0], bounds["threshold_mv"][1]
    if sheet["identity"]["apu"]:
        curve = quantities(sheet["load_curve"], ("loaded_pf", "impedance_ohm", "rise_ns", "high_mv"))
        admit(sheet["identity"]["active"] not in ("none", "off") and curve["loaded_pf"][0] >= cap
              and 0 < curve["impedance_ohm"][1] <= probe and high <= curve["high_mv"][0]
              and curve["high_mv"][1] <= line["voltage_mv"][1] and curve["rise_ns"][0], "assist curve")
        admit(curve["rise_ns"][1] <= line_rise(line, min), "infeasible rise")
        return dict(curve=curve, rise_ns=curve["rise_ns"][0])

    ceiling = supply * probe / (resistor + probe)
    admit(ceiling > max(high, threshold), "unreachable high with probe")
    rc = (resistor * probe / (resistor + probe), ceiling, threshold)
    admit(passive_rise(rc, cap, line["sink_mv"]) <= line_rise(line, min), "infeasible rise")
    return dict(rc=rc, high_mv=int(ceiling), rise_ns=passive_rise(rc, line["minimum_pf"], line["sink_mv"]))


def equipment(sheet, line):
    spec = sheet["instrument"]
    refs = "model calibration trigger correlation location".split()
    fields(spec, [*refs, "valid_from_us", "expires_us", "settings", "channels"])
    admit(all(label(spec[k]) for k in refs) and spec["model"] == sheet["instrument_model"] and
          uint(spec["valid_from_us"]) and uint(spec["expires_us"], minimum=spec["valid_from_us"] + 1),
          "instrument identity")
    bounds = quantities(spec["settings"], INSTRUMENT)
    admit(all(bounds[k][0] for k in ("bandwidth_hz", "impedance_ohm", "period_ns", "resolution_ns"))
          and bounds["loading_pf"][1] <= line["probes_pf"] and
          line["sink_mv"] < bounds["threshold_mv"][0] <= bounds["threshold_mv"][1] <= 2800 and
          bounds["resolution_ns"][0] >= bounds["period_ns"][1], "instrument limits")
    settings = {k: v[1] for k, v in bounds.items()}
    settings["edge_ns"] = max(settings["period_ns"], ceil(350000000 / bounds["bandwidth_hz"][0]))
    settings.update(check_loading(sheet, line, bounds))
    return settings


def validate_owner(plan, sheet):
    """Return a checked numerical view. Retain the original for grants and replay."""
    from hil_capture import MAX_BYTES, channels, timebase, unit_for

    _, jobs = validate_plan(plan)
    keys = """schema evidence campaign fixture fixture_revision firmware_sha256 plan_sha256
        identity approved line groups branches max_peers load_reviews waveform presence power profile
        instrument instrument_model console_power spans wear backup_sha256""".split()
    if isinstance(sheet, dict) and isinstance(sheet.get("identity"), dict) and sheet["identity"].get("apu"):
        keys.append("load_curve")
    fields(sheet, keys)
    admit(len(encode(sheet)) <= MAX_BYTES and encode(sheet["schema"]) == b"1" and
          sheet["campaign"] == "OneWireEEPROM" and
          sheet["evidence"] == "owner" and sheet["fixture"] == plan["fixture"] and
          sheet["plan_sha256"] == digest(encode(plan)) and encode(sheet["profile"]) == encode(plan["profile"])
          and plan["mode"] in ("soak", "program", "program-soak"), "worksheet binding")
    actual = identity(plan, sheet)
    line = electrical(plan, sheet)
    spans, wear = maintenance_rows(plan, jobs)
    if jobs:
        grant = plan["maintenance"]
        admit(all(label(grant[k]) for k in ("ref", "restore_ref", "soak_ref") if grant[k] is not None)
              and set(grant["cycles"]) == wear.keys(), "maintenance authority")
    backup = digest(bytes.fromhex(plan["maintenance"]["backup"])) if jobs else None
    admit(encode(sheet["spans"]) == encode(spans) and encode(sheet["wear"]) == encode(wear)
          and sheet["backup_sha256"] == backup and sheet["console_power"] == actual["programming"]
          and (jobs or sheet["power"] is None), "maintenance binding")
    power = copy_circuit(plan, sheet, line) if jobs else None
    settings = equipment(sheet, line)
    result = dict(sheet, line=line, power=power, settings=settings)
    specs = sheet["instrument"]["channels"]
    limits = channels(result, bool(jobs))
    fields(specs, limits)
    sync_ns, _, _ = timebase(result)
    # Bound even the longest timestamp and sample at this plan's limits.
    last = plan["timeout_us"] * 1000 + sync_ns
    markers = {k: last for k in ("low_release", "edge", "assist", "floor", "loss",
                                "released", "next_slot")} if jobs else {}
    raw_size = len(encode(dict(evidence="owner", operation_sha256="0" * 64, channels=specs,
                               samples={k: [] for k in specs}, markers_ns=markers)))
    for k, spec in specs.items():
        fields(spec, """input instrument unit acquisition resolution uncertainty basis count
            dropped clipped overrange source approval""".split())
        admit(all(label(spec[key]) for key in ("input", "instrument", "basis", "source", "approval"))
              and spec["unit"] == unit_for(k) and uint(spec["count"], 256, 1)
              and uint(spec["resolution"], minimum=1)
              and uint(spec["uncertainty"], minimum=spec["resolution"])
              and (spec["unit"] != "ns" or spec["resolution"] >= settings["resolution_ns"])
              and isinstance(spec["acquisition"], list) and len(spec["acquisition"]) == 2
              and all(uint(v) for v in spec["acquisition"]) and spec["acquisition"][0] < spec["acquisition"][1]
              and uint(spec["dropped"], 0) and spec["clipped"] is spec["overrange"] is False,
              "instrument channel")
        minimum, maximum = spec["acquisition"]
        error = spec["uncertainty"] + (sync_ns if spec["unit"] == "ns" else 0)
        floor, ceiling = limits[k]
        low = max(minimum, floor + error) if floor is not None else minimum
        if k == "rise" and "rc" in settings:
            low = max(low, settings["rise_ns"] - error)
        high = min(maximum, ceiling - error) if ceiling is not None else maximum
        admit(low <= high, "insufficient channel precision or range")
        if k == "current":
            admit(max(minimum, power["limits"]["load_ua"] + error)
                  <= min(maximum, line["current_limit_ua"] - error), "dummy load current range")
        raw_size += spec["count"] * (len(encode([-last, last, maximum, maximum])) + 1)
    admit(len({(v["instrument"], v["input"]) for v in specs.values()}) == len(specs), "duplicate channel")
    admit(raw_size <= MAX_BYTES, "instrument record capacity")
    return result
