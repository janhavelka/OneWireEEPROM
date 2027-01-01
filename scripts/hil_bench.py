"""Stage 55 offline worksheet, power arithmetic and private-owner checks."""

from collections import Counter
import re

from hil_io import digest
from hil_plan import admit, fixture, validate_plan
from hil_protocol import COPY_HOLD_US, check, decode, encode, uint


def line_rise(line, select=max):
    return select(line["master_rise_ns"], *(p["rise_ns"] for p in line["groups"]))


def presence(mixed):
    return dict(delay=(15000, 60000), width=(60000, 285000 if mixed else 240000), latest_end=300000)


def power_limits(profile, speed, circuit):
    """Adverse margins, uA * milliohms / 10^6 = mV. No speed authorization."""
    admit(uint(profile) and profile in (1, 2, 4) and uint(speed, 1), "unknown copy row")
    offset = 5000 if profile != 4 and speed == 0 else 0
    fields = """source_min_mv source_max_mv available_ua peer_ua charging_ua board_ua
        source_mohm switch_mohm loop_mohm pullup_min_mohm pullup_max_mohm fixed_mv
        droop_mv overshoot_mv recovery_ns release_ns rise_ns""".split()
    c = circuit
    admit(set(c) == {*fields, "switched", "autonomous"} and c["autonomous"] is True and
          type(c["switched"]) is bool and all(uint(c[k], 0xffffffff) for k in fields) and
          c["rise_ns"] and c["recovery_ns"] >= (2000 if speed else 5000) and
          300000 <= c["pullup_min_mohm"] <= c["pullup_max_mohm"] <= 2200000 and
          2800 <= c["source_min_mv"] <= c["source_max_mv"] <= 5250, "copy circuit")
    admit(offset or not c["switched"], "missing zero-offset handoff limit (Q023)")
    load = (2000 if profile == 4 else 800) + c["peer_ua"] + c["charging_ua"] + c["board_ua"]
    drive = c["switch_mohm"] if c["switched"] else c["pullup_max_mohm"]
    loss = (load * (c["source_mohm"] + drive + c["loop_mohm"]) + 999999) // 1000000
    floor = c["source_min_mv"] - loss - c["fixed_mv"] - c["droop_mv"]
    ceiling = c["source_max_mv"] + c["overshoot_mv"]
    hold = COPY_HOLD_US[profile] * 1000
    margins = dict(current_ua=c["available_ua"] - load, low_mv=floor - 2800,
                   high_mv=5250 - ceiling,
                   release_ns=c["release_ns"] - (c["rise_ns"] + offset + hold + c["recovery_ns"]))
    admit(min(margins.values()) >= 0, "copy margin")
    return dict(load_ua=load, offset_ns=offset, hold_ns=hold, margins=margins)


def check_power(limits, circuit, markers, error_ns, minimum_mv, maximum_mv, capacity_ua=None):
    """Evaluate absolute device timestamps in ns after expanding each edge."""
    names = ("low_release", "edge", "assist", "floor", "loss", "released", "next_slot")
    check(set(markers) == set(names) and all(uint(markers[k]) for k in names) and
          all(uint(n) for n in (error_ns, minimum_mv, maximum_mv)), "power evidence")
    release, edge, assist, floor, loss, off, slot = (markers[k] for k in names)
    offset = limits["offset_ns"]
    # For zero offset the observed threshold crossing IS the floor event.
    check(release + error_ns <= edge - error_ns and
          edge + error_ns - (release - error_ns) <= circuit["rise_ns"] and
          (release + error_ns <= assist - error_ns and assist + error_ns <= floor - error_ns
           if circuit["switched"] else assist == release) and
          (edge + error_ns <= floor - error_ns and floor + error_ns <= edge - error_ns + offset
           if offset and (circuit["switched"] or floor != edge) else floor == edge) and
          loss - error_ns >= edge + error_ns + offset + limits["hold_ns"] and
          loss <= off and off + error_ns + circuit["recovery_ns"] <= min(
              release - error_ns + circuit["release_ns"], slot - error_ns) and
          2800 + limits["margins"]["low_mv"] <= minimum_mv <= maximum_mv
          <= 5250 - limits["margins"]["high_mv"]
          and (capacity_ua is None or uint(capacity_ua) and capacity_ua >= limits["load_ua"]),
          "loaded power or timing", "failed")


def maintenance_rows(plan, jobs):
    attempts = Counter(str(j["risk"][0]) for j in jobs if j["command"] != "restore")
    wear = {base: dict(attempts=n, restoration=1, recovery=2 if plan["profile"] == 4 else 0,
                       budget=plan["maintenance"]["cycles"][base]) for base, n in attempts.items()}
    spans = [{k: j[k] for k in ("command", "request", "exposure", "caller", "risk")} for j in jobs]
    return spans, wear


def worksheet(plan, image_sha256):
    """Closed synthetic reference rows. No caller-supplied board declarations."""
    _, jobs = validate_plan(plan)
    name = plan["fixture"]
    admit(name in ("page", "row", "shared") and isinstance(image_sha256, str) and
          re.fullmatch("[0-9a-f]{64}", image_sha256) and image_sha256 != "0" * 64, "fixture or image")
    expected = fixture(name)
    # A packed console embeds its producer commit instead of the native
    # fixture's placeholder. validate_plan and the handshake check its form
    # and value. The worksheet still binds all synthetic fixture fields.
    expected["source"] = plan["source"]
    if jobs:
        admit(plan["mode"] in ("program", "program-soak"), "unsupported power route")
        grant = plan["maintenance"]
        admit(grant["ref"] == "scratch-A" and grant["restore_ref"] == "restore-B"
              and grant["ticket"] == 19 and
              grant["soak_ref"] == ("soak-C" if plan["mode"] == "program-soak" else None) and
              set(grant["cycles"]) == {str(j["risk"][0]) for j in jobs}, "foreign maintenance")
        expected.update(operations=10, mode=plan["mode"], maintenance=grant)
        if plan["mode"] == "program-soak":
            expected.update(cadence_us=30000000, duration_us=150000000, samples=5, total_us=400000000)
    admit(encode(plan) == encode(expected), "unreviewed fixture or workload")
    mixed = name != "page"
    count = 2 if mixed else 1
    # tests/support/LineWorksheet.h syntheticWorksheet, TestLine.h nominal.
    participants = ["DS2431-A2+", "original-DS24B33"] if mixed else ["original-DS24B33"]
    line = dict(envelope=7, master=plan["master"], model="synthetic", revision=1,
                backend=plan["backend"], channel=plan["port"], configuration=plan["configuration"],
                mode="standard", speed=0, switches="none", apu=False, active="off",
                clock_hz=1000000, tick_us=1, error_ns=1000, temperature_mK=298150,
                supply_mv=[3300, 3300], voltage_mv=[3300, 3300], startup_ua=500,
                insertion="fixed", isolation="none", other_loads="synthetic", topology="linear",
                max_peers=count, branches=[dict(cable_mm=900, stub_mm=100, max_peers=count)],
                groups=[dict(part=part, source="ADI-original", count=1, branch=1,
                             power="parasitic", rise_ns=1000) for part in participants],
                total_mm=1000, longest_mm=1000, pf_per_m=50, cable_pf=50, pins_pf=count * 50,
                fixture_pf=20, probes_pf=10, loaded_pf=80 + count * 50, loop_mohm=200,
                pullup="synthetic-resistor", resistor_ohm=1000, tolerance_ohm=10, error_ohm=1,
                reviewed_ohm=[980, 1020], sink_mv=200, release_ns=100, master_rise_ns=1000,
                fall_ns=100, sample_margin_ns=500, propagation_ns=50, slot_idle_ns=7000,
                reset_idle_ns=7000, recovery_ns=5000, startup_us=2000,
                waveform_ns=dict(reset_low=520000, reset_high=481000 if mixed else 307000,
                                 presence_sample=70000, write_zero=62000, write_one=7000,
                                 read_low=6000, read_sample=12000, slot=75000),
                presence_ns=presence(mixed))
    # Synthetic switched input from test_copy_limits.cpp with the stage 9
    # loop, resistor and fixed supply. No power capability on the read row.
    power = None
    if name == "row":
        circuit = dict(source_min_mv=3300, source_max_mv=3300, available_ua=2500,
                       peer_ua=1400, charging_ua=200, board_ua=100, source_mohm=70000,
                       loop_mohm=line["loop_mohm"], switch_mohm=80000, fixed_mv=20,
                       droop_mv=30, overshoot_mv=50, pullup_min_mohm=989000,
                       pullup_max_mohm=1011000, recovery_ns=5000, rise_ns=1000,
                       switched=True, autonomous=True, release_ns=10017000)
        # Dummy load must prove 2500 uA even at -2 counts and stay in
        # range at +2 counts. This synthetic ceiling is not a board rating.
        line.update(programming="synthetic-switch", current_limit_ua=2500 + 2 * 2, other_ua=1700)
    else:
        # ConsoleFake's continuous path. Combine the dummy peer load from
        # test_copy_limits.cpp with the stage 9 loop and synthetic idle.
        peer = 200 if mixed else 0
        line.update(programming="synthetic-continuous", current_limit_ua=2500, other_ua=peer,
                    supply_mv=[3600, 5250], voltage_mv=[3600, 5250], resistor_ohm=300,
                    tolerance_ohm=0, error_ohm=0, reviewed_ohm=[300, 300])
        circuit = dict(source_min_mv=3600, source_max_mv=5250, available_ua=2500,
                       peer_ua=peer, charging_ua=0, board_ua=0, source_mohm=0,
                       loop_mohm=line["loop_mohm"], switch_mohm=0, fixed_mv=0, droop_mv=0,
                       overshoot_mv=0, pullup_min_mohm=300000, pullup_max_mohm=300000,
                       recovery_ns=5000, rise_ns=1000, switched=False, autonomous=True,
                       release_ns=5013000)
    # Simulated ordinary low, distinct from startup/programming source capacity.
    # ceil(Vmax / Rmin) at zero volts. No physical driver is rated here.
    line["driver_limit_ua"] = 3337 if name == "row" else 17500
    if jobs:
        power = dict(circuit=circuit, limits=power_limits(plan["profile"], plan["speed"], circuit),
                     source="test_copy_limits", load_test="before-scratch")
    for field in ("resistor_review", "recovery_review"):
        line[field] = dict(peers=count, startup_ua=line["startup_ua"], other_ua=line["other_ua"],
                           basis="syntheticWorksheet")
    spans, wear = maintenance_rows(plan, jobs)
    keys = """mode read duration_us cadence_us samples lateness_us timeout_us total_us byte_cap
        storage_cap free_min largest_min max_drop queue_max telemetry pool""".split()
    return dict(schema=1, evidence="synthetic", campaign="OneWireEEPROM", fixture=name,
                instrument_model="independent-vectors", console_power="continuous",
                fixture_revision=1, board="synthetic", board_revision=1, gpio="synthetic",
                firmware_sha256=image_sha256, plan_sha256=digest(encode(plan)),
                profile=plan["profile"], workload={k: plan[k] for k in keys},
                source="LineWorksheet/TestLine", qualification="simulation-only", line=line,
                spans=spans, wear=wear, power=power)


def actions(plan, jobs):
    required = ["observe", "discover"]
    if jobs:
        if any(j["command"] == "restore" for j in jobs):
            required.append("restore")
        if plan["mode"] == "program-soak":
            required.append("soak")
        required.append("scratch")
    return required


class GrantCheck:
    """One owner snapshot and one decision time for the complete grant set."""

    def __init__(self, pins, read_owner, clock, snapshot=None):
        self.pins = dict(pins)
        self.read_owner, self.clock, self.snapshot = read_owner, clock, snapshot
        self.last = 0

    def require(self, action, scope):
        return self.decide([action], scope)

    def decide(self, required, scope, verify=None):
        if self.snapshot:
            records = self.snapshot(tuple(required))
        else:
            records = {a: self.read_owner(a) for a in required}
        admit(set(records) == set(required), "grant snapshot")
        expiry = []
        for action in required:
            raw, revoked, current = records[action]
            admit(action in ("discover", "observe", "scratch", "restore", "soak", "flash")
                  and revoked is False and isinstance(raw, bytes) and 0 < len(raw) <= 65536
                  and digest(raw) == self.pins.get(action), "grant unavailable")
            record = decode(raw)
            admit(isinstance(record, dict) and set(record) == {"action", "scope", "expires_us"} and
                  record["action"] == action and uint(record["expires_us"]) and
                  encode(record["scope"]) == encode(scope) == encode(current), "expired or replaced")
            expiry.append(record["expires_us"])
        # No adapter work or file I/O after the final clock sample.
        if verify:
            verify()
        now = self.clock.now()
        admit(uint(now, minimum=self.last) and now < min(expiry), "expired or replaced")
        self.last = now
        return now


def synthetic_grants(sheet, clock, scope, required):
    """Only for the compiled fake."""
    records = {a: encode(dict(action=a, scope=scope,
                              expires_us=clock.now() + sheet["workload"]["total_us"] + 1))
               for a in required}
    return GrantCheck({k: digest(v) for k, v in records.items()},
                      lambda action: (records.get(action), False, scope), clock)


def flash_plan(request, image):
    """Freeze a dry plan without authorizing or installing it."""
    admit(isinstance(request, dict) and set(request) == {
        "campaign", "port", "target", "image_sha256", "reset", "sdk", "tool",
        "fixture", "fixture_revision", "board", "board_revision"
    } and request["campaign"] == "OneWireEEPROM" and request["port"] == "synthetic-port" and
          request["fixture"] == request["board"] == "synthetic" and uint(request["board_revision"], minimum=1)
          and request["target"] in ("esp32s2", "esp32s3") and request["reset"] in ("no-reset", "hard-reset")
          and request["sdk"] == "pioarduino-55.03.311" and request["tool"] == "esptool-5.3.0"
          and uint(request["fixture_revision"], minimum=1) and isinstance(image, bytes) and image and
          digest(image) == request["image_sha256"], "invalid flash plan")
    return encode(request)


def rehearse_flash(request, image, grants, fake_executor):
    """Standalone simulated installation. Never constructs or spawns a shell command."""
    frozen = flash_plan(request, image)
    grants.require("flash", decode(frozen))
    status = fake_executor(decode(frozen), image)
    check(type(status) is int and status == 0, "simulated tool failure", "failed")
    grants.require("flash", decode(frozen))
    return dict(evidence="synthetic", live_pass=False, exit_code=status)
