"""Synthetic owner and instrument fixtures. No identity below is a real grant or rating."""

from copy import deepcopy
from pathlib import Path
import unittest

from check_promptset import workspace
from hil_bench import maintenance_rows, worksheet
from hil_capture import (capture_one, captures, channel_spec, channels, check_sheet, evaluate, load_test,
                         synthetic_samples, timing_limits)
from hil_io import digest
from hil_plan import fixture, validate_plan
from hil_protocol import Stop, encode
from hil_worksheet import CIRCUIT, LINE, UNITS, owner_route, validate_owner


def quantity(unit, low, high=None, tolerance=0, uncertainty=0):
    high = low if high is None else high
    return dict(unit=unit, min=low, max=high, floor=low-tolerance-uncertainty,
                ceiling=high+tolerance+uncertainty, tolerance=tolerance, uncertainty=uncertainty,
                approval="review-3", source="register-2", basis="budget-3")


def vector_quantities(keys, inputs):
    return {k: quantity(UNITS[k.rsplit("_", 1)[1]], *(
        inputs[k] if isinstance(inputs[k], list) else [inputs[k]])) for k in keys}


def owner_example(plan, image_sha256, powered=False):
    """Use only the existing stage 55 synthetic values for fake private entries."""
    _, jobs = validate_plan(plan)
    name = "page" if plan["port"] else "row" if plan["profile"] == 2 else "shared"
    version = fixture(name)
    if jobs:
        version = dict(plan, fixture=name, setup="synthetic", framework="native", build="native-fake",
                       source="1"*40, endpoint="fake", grant="synthetic-observe", pool="fixture")
        m = deepcopy(plan["maintenance"])
        m.update(ref="scratch-A", restore_ref="restore-B", ticket=19,
                 soak_ref="soak-C" if plan["mode"] == "program-soak" else None)
        m["binding"] = {k: version[k] for k in m["binding"]}
        version["maintenance"] = m
    base = worksheet(version, image_sha256)
    line = base["line"]
    groups = [dict(g, source="register-2", revision="original" if rom.startswith("23") else "A2+",
                   approval="review-1",
                   rise_ns=quantity("ns", 1000), roms=[rom])
              for g, rom in zip(line["groups"], plan["inventory"])]
    ident = dict(fixture=plan["fixture"], fixture_revision="R1", board="board-1",
                 board_revision="R1", gpio="map-1", power_route="supply-1", return_route="return-1",
                 manufacturer="ADI", part=groups[plan["inventory"].index(plan["rom"])]["part"],
                 ordering="DS2431+" if plan["profile"] == 2 else "DS24B33S+",
                 marking="A2+" if plan["profile"] == 2 else "DS24B33S+", provenance="owner-1",
                 unit="unit-1", unit_revision="A2+" if plan["profile"] == 2 else "original",
                 setup=plan["setup"], master=plan["master"], model="master-1", revision="R1",
                 backend=plan["backend"], channel=plan["port"], configuration=plan["configuration"],
                 connection=plan["connection"], epoch=plan["epoch"], envelope=7, mode="standard",
                 speed=0, switches="none", apu=False, active="off", insertion="fixed", isolation="none",
                 other_loads="ledger-2", topology="linear", pullup="resistor-1",
                 programming="stage-1" if powered or jobs else "none", source=plan["source"],
                 sdk="toolchain-1", sdk_sha256=digest(b"sdk"), config_sha256=digest(b"cfg"),
                 firmware_sha256=image_sha256)
    data = vector_quantities(LINE, line)
    data["voltage_mv"] = quantity("mV", 2800, line["supply_mv"][1])
    data["resistor_ohm"] = quantity("ohm", line["resistor_ohm"], tolerance=line["tolerance_ohm"],
                                    uncertainty=line["error_ohm"])
    power = None
    if jobs:
        circuit = base["power"]["circuit"]
        power = dict(switched=circuit["switched"], autonomous=True, source="load-1", approval="approval-2",
                     cutoff="circuit-3", limits=base["power"]["limits"],
                     bounds=vector_quantities(CIRCUIT, circuit))
    instrument = dict(model="scope-A", calibration="record-A", trigger="submitted",
                      correlation="clock-A", location="file-A", valid_from_us=0, expires_us=2**62,
                      settings=vector_quantities(
                          ("bandwidth_hz", "impedance_ohm", "loading_pf", "period_ns", "resolution_ns",
                           "sync_ns", "drift_ns", "threshold_mv"),
                          dict(bandwidth_hz=1000000000, impedance_ohm=1000000, loading_pf=10,
                               period_ns=1, resolution_ns=1, sync_ns=1, drift_ns=0, threshold_mv=2800)),
                      channels={k: dict(channel_spec(k), instrument="scope-A", source="probe-A",
                                        approval="review-3") for k in channels(base, bool(jobs))})
    spans, wear = maintenance_rows(plan, jobs)
    return dict(schema=1, evidence="owner", campaign="OneWireEEPROM", fixture=plan["fixture"],
                fixture_revision="R1", firmware_sha256=image_sha256, plan_sha256=digest(encode(plan)),
                identity=ident, approved=deepcopy(ident), profile=plan["profile"], line=data,
                groups=groups, max_peers=len(groups),
                branches=[dict(max_peers=len(groups), cable_mm=quantity("mm", 900),
                                             stub_mm=quantity("mm", 100))],
                load_reviews={k: dict(peers=len(groups), startup_ua=500, other_ua=line["other_ua"],
                                      loaded_pf=line["loaded_pf"], release_ns=100,
                                      current_limit_ua=line["current_limit_ua"],
                                      source="load-1", approval="approval-2")
                              for k in ("resistor", "recovery")},
                waveform={k: quantity("ns", v, uncertainty=1000) for k, v in line["waveform_ns"].items()},
                presence={k: quantity("ns", *(v if k != "latest_end" else [v]))
                          for k, v in line["presence_ns"].items()},
                power=power, instrument=instrument, instrument_model=instrument["model"],
                console_power=ident["programming"], spans=spans, wear=wear,
                backup_sha256=digest(bytes.fromhex(plan["maintenance"]["backup"])) if jobs else None)


def fake_instrument(sheet):
    """Return owner-shaped records for the fake adapter only."""
    specs = sheet["instrument"]["channels"]

    def read(kind, binding):
        if kind == "load":
            return dict(binding, evidence="owner", simulated=True, method="dummy-load", clipped=False, dropped=0,
                        overrange=False, channels={k: specs[k] for k in ("current", "loaded")},
                        capacity_ua=sheet["power"]["limits"]["load_ua"] + 2, minimum_mv=3002, maximum_mv=3348)
        duration = (binding["received_us"] - binding["submitted_us"]) * 1000
        powered = bool(binding["confirmed"])
        model = dict(profile=sheet["profile"],
                     line=dict(waveform_ns={k: q["min"] for k, q in sheet["waveform"].items()},
                               supply_mv=[sheet["line"]["supply_mv"]["min"]]),
                     power=dict(circuit=sheet["power"]))
        payload = synthetic_samples(model, duration, powered)
        return dict(payload, operation_sha256=digest(encode(binding)), evidence="owner", simulated=True,
                    channels={k: specs[k] for k in payload["samples"]})

    return read


def private(name="row"):
    return dict(fixture(name), endpoint="private", setup="private-route", framework="esp-idf",
                build="idf-private", grant="observation", fixture="board-unit", pool="internal",
                source=digest(b"owner")[:40])


class OwnerWorksheet(unittest.TestCase):
    def setUp(self):
        self.plan = private()
        self.image = digest(b"private console")
        self.sheet = owner_example(self.plan, self.image)
        validate_owner(self.plan, self.sheet)

    def test_owner_schema(self):
        check_sheet(self.plan, self.sheet, None, False)
        for section in (None, "line", "instrument", "waveform", "presence", "identity",
                        "load_reviews", "approved"):
            for key in (self.sheet[section] if section else self.sheet):
                with self.subTest(section=section, key=key), self.assertRaises(Stop):
                    s = deepcopy(self.sheet)
                    del (s[section] if section else s)[key]
                    validate_owner(self.plan, s)
        for key in self.sheet["line"]["cable_pf"]:
            with self.subTest(quantity=key), self.assertRaises(Stop):
                s = deepcopy(self.sheet)
                del s["line"]["cable_pf"][key]
                validate_owner(self.plan, s)
        for bad in ("", "none", "unknown", "Inherited from previous line", "synthetic-1", "TEDS", "SensorCore"):
            with self.subTest(bad=bad), self.assertRaises(Stop):
                s = deepcopy(self.sheet)
                s["identity"]["gpio"] = s["approved"]["gpio"] = bad
                validate_owner(self.plan, s)
        s = deepcopy(self.sheet)
        s["identity"]["marking"] = s["approved"]["marking"] = "A1"
        with self.assertRaisesRegex(Stop, "inconsistent DS2431 marking"):
            validate_owner(self.plan, s)

    def test_owner_bounds(self):
        for section, key, bad in (
                ("line", "resistor_ohm", quantity("ohm", 299)),
                ("line", "recovery_ns", quantity("ns", 4999)),
                ("line", "reset_idle_ns", quantity("ns", 6999)),
                ("line", "startup_us", quantity("us", 1999)),
                ("line", "supply_mv", quantity("mV", 2800, 3300, uncertainty=1)),
                ("line", "sink_mv", quantity("mV", 501)),
                ("line", "loaded_pf", quantity("pF", 179)),
                ("line", "loaded_pf", quantity("pF", 181)),
                ("line", "current_limit_ua", quantity("uA", 0)),
                ("line", "release_ns", quantity("ns", 101)),
                ("line", "cable_pf", quantity("pF", 49)),
                ("line", "total_mm", quantity("mm", 999)),
                ("line", "loop_mohm", quantity("ohm", 200)),
                ("line", "temperature_mK", quantity("mK", 358151)),
                ("line", "clock_hz", quantity("Hz", True)),
                ("waveform", "reset_low", quantity("ns", 640000, uncertainty=1000)),
                ("waveform", "reset_high", quantity("ns", 480000, uncertainty=1000)),
                ("waveform", "read_sample", quantity("ns", 9000, uncertainty=1000)),
                ("waveform", "slot", quantity("ns", 69000, uncertainty=1000))):
            with self.subTest(field=key), self.assertRaises(Stop):
                s = deepcopy(self.sheet)
                s[section][key] = bad
                validate_owner(self.plan, s)
        for section, key, bad in (
                (self.sheet, "max_peers", 3),
                (self.sheet["branches"][0], "max_peers", 3),
                (self.sheet["groups"][1], "roms", []),
                (self.sheet["groups"][0], "part", "original-DS24B33"),
                (self.sheet["groups"][0], "branch", 2),
                (self.sheet["groups"][0], "count", 2),
                (self.sheet["groups"][1], "rise_ns", quantity("ns", 1001)),
                (self.sheet["load_reviews"]["resistor"], "peers", 1),
                (self.sheet["load_reviews"]["recovery"], "startup_ua", 499),
                (self.sheet["line"]["cable_pf"], "source", "inherited"),
                (self.sheet["line"]["loaded_pf"], "uncertainty", 1),
                (self.sheet["instrument"]["channels"]["rise"], "resolution", 3),
                (self.sheet["instrument"]["channels"]["rise"], "uncertainty", 500),
                (self.sheet["instrument"]["channels"]["low"], "acquisition", [200, 300])):
            previous = section[key]
            with self.subTest(field=key), self.assertRaises(Stop):
                section[key] = bad
                validate_owner(self.plan, self.sheet)
            section[key] = previous
        s = deepcopy(self.sheet)
        for channel in s["instrument"]["channels"].values():
            channel["count"] = 256
        with self.assertRaisesRegex(Stop, "record capacity"):
            validate_owner(self.plan, s)

    def test_driver_current(self):
        for name, needed in (("row", 3337), ("page", 17500), ("shared", 17500)):
            with self.subTest(name=name):
                p = private(name)
                s = owner_example(p, self.image)
                s["line"]["driver_limit_ua"] = quantity("uA", needed, uncertainty=1)
                with self.assertRaisesRegex(Stop, "driver current"):
                    validate_owner(p, s)
                s = owner_example(p, self.image)
                self.assertGreaterEqual(validate_owner(p, s)["line"]["driver_limit_ua"], needed)

    def test_review_ceilings(self):
        reviews = self.sheet["load_reviews"]
        for resistor, recovery in ((2505, 2506), (2100, 2506), (2505, 2000)):
            reviews["resistor"]["current_limit_ua"] = resistor
            reviews["recovery"]["current_limit_ua"] = recovery
            view = validate_owner(self.plan, self.sheet)
            self.assertEqual(view["line"]["current_limit_ua"], min(2504, resistor, recovery))
        self.sheet["line"]["current_limit_ua"] = quantity("uA", 1699)
        with self.assertRaises(Stop):
            validate_owner(self.plan, self.sheet)

    def test_slot_recovery_range(self):
        view = validate_owner(self.plan, self.sheet)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        for row in data["samples"]["recovery"]:
            row[2:] = [13000, 68000]  # 75 us slots with 62 and 7 us lows.
        evaluate(view, data, 100000000, False)
        data["samples"]["recovery"][0][3] = 100000
        with self.assertRaisesRegex(Stop, "recovery"):
            evaluate(view, data, 100000000, False)

    def test_capacitance_corners(self):
        s = self.sheet
        s["line"].update(loaded_pf=quantity("pF", 480, 580), fixture_pf=quantity("pF", 320, 420),
                         master_rise_ns=quantity("ns", 1200), slot_idle_ns=quantity("ns", 7200),
                         reset_idle_ns=quantity("ns", 7200))
        for review in s["load_reviews"].values():
            review["loaded_pf"] = 580
        for group in s["groups"]:
            group["rise_ns"] = quantity("ns", 1200)
        view = validate_owner(self.plan, s)
        # 868 ns at the light corner, 1049 ns at the design corner.
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        evaluate(view, data, 100000000, False)  # 900 ns
        # A reading spanning the physical minimum remains plausible.
        for row in data["samples"]["rise"]:
            row[2:] = [868, 868]
        evaluate(view, data, 100000000, False)
        s["groups"][0]["rise_ns"] = quantity("ns", 1000)
        with self.assertRaisesRegex(Stop, "rise"):
            validate_owner(self.plan, s)

    def test_measured_low(self):
        self.sheet["line"]["sink_mv"] = quantity("mV", 500)
        view = validate_owner(self.plan, self.sheet)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        for row in data["samples"]["low"]:
            row[2:] = [100, 100]
        for row in data["samples"]["rise"]:
            row[2:] = [315, 315]  # Enough from 500 mV, impossible from 102 mV.
        with self.assertRaisesRegex(Stop, "rise"):
            evaluate(view, data, 100000000, False)
        for row in data["samples"]["rise"]:
            row[2:] = [340, 340]
        evaluate(view, data, 100000000, False)

    def test_curve_channels(self):
        s = self.sheet
        for ident in (s["identity"], s["approved"]):
            ident.update(apu=True, active="assist-1")
        s["load_curve"] = dict(loaded_pf=quantity("pF", 180), impedance_ohm=quantity("ohm", 1000000),
                               high_mv=quantity("mV", 3200, 3230), rise_ns=quantity("ns", 200, 500))
        view = validate_owner(self.plan, s)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        for key, low, high in (("high", 3202, 3228), ("rise", 203, 497)):
            for row in data["samples"][key]:
                row[2:] = [low, high]
        evaluate(view, data, 100000000, False)
        for key in ("high", "rise"):
            for index, delta in ((2, -1), (3, 1)):
                bad = deepcopy(data)
                bad["samples"][key][0][index] += delta
                with self.subTest(key=key, index=index), self.assertRaises(Stop):
                    evaluate(view, bad, 100000000, False)

    def test_programming_rise(self):
        from hil_matrix import scratch

        p = scratch("row")
        p.update({k: self.plan[k] for k in ("endpoint", "setup", "framework", "build",
                                           "grant", "fixture", "pool", "source")})
        m = p["maintenance"]
        m["binding"] = {k: p[k] for k in m["binding"]}
        s = owner_example(p, self.image)
        for group in s["groups"]:
            if p["rom"] in group["roms"]:
                group["rise_ns"] = quantity("ns", 500)
        view = validate_owner(p, s)
        data = dict(synthetic_samples(view, 341083000, True), evidence="owner")
        with self.subTest(edge=900), self.assertRaises(Stop):
            evaluate(view, data, 341083000, True)
        markers = data["markers_ns"]
        markers["edge"] = markers["low_release"] + 200
        for row in data["samples"]["rise"]:
            row[2:] = [200, 900]  # Switch engaged at 100 ns.
        evaluate(view, data, 341083000, True)
        markers["assist"] = markers["low_release"] + 300
        with self.assertRaisesRegex(Stop, "rise"):
            evaluate(view, data, 341083000, True)

    def test_reset_gap(self):
        view = validate_owner(self.plan, self.sheet)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        for row in data["samples"]["reset_recovery"]:
            row[2:] = [1000000, 1000000]
        # The first idle may predate dispatch. Each later one overlaps at
        # most a complete slot. Exercise both clocks and an individual step.
        needed = 6 * 1000994 + 1120 * 74997 + 5 * (999997 - 75003)
        evaluate(view, data, 100000000, False, traffic=[6, 1120, needed])
        with self.subTest(device=True), self.assertRaisesRegex(Stop, "traffic"):
            evaluate(view, data, 100000000, False, traffic=[6, 1120, needed - 1])
        with self.subTest(step=True), self.assertRaisesRegex(Stop, "traffic"):
            evaluate(view, data, 100000000, False, traffic=[6, 1120, needed],
                     steps=[[6, 1120, needed - 1, 0]])
        for rows in data["samples"].values():
            rows[-1][1] = needed
        with self.subTest(host=True), self.assertRaisesRegex(Stop, "traffic"):
            evaluate(view, data, needed - 1, False, traffic=[6, 1120, needed])

    def test_passive_loading(self):
        s = self.sheet
        # 1 Mohm probe, 989 ohm pull-up, 180 pF. Threshold in 325.462 ns.
        for target in [s["line"], *s["groups"]]:
            key = "master_rise_ns" if target is s["line"] else "rise_ns"
            target[key] = quantity("ns", 326)
            validate_owner(self.plan, s)
            target[key] = quantity("ns", 325)
            with self.subTest(key=key), self.assertRaisesRegex(Stop, "rise"):
                validate_owner(self.plan, s)
            target[key] = quantity("ns", 1000)
        s["instrument"]["settings"]["impedance_ohm"] = quantity("ohm", 50)
        with self.assertRaisesRegex(Stop, "probe"):
            validate_owner(self.plan, s)

    def test_probe_rise(self):
        s = self.sheet
        s["instrument"]["settings"]["impedance_ohm"] = quantity("ohm", 5600)
        s["line"]["master_rise_ns"] = quantity("ns", 900)
        with self.assertRaisesRegex(Stop, "rise"):
            validate_owner(self.plan, s)

        # Exactly 2800 mV at infinity cannot cross 2800 mV in finite time.
        s["line"]["resistor_ohm"] = quantity("ohm", 1000)
        with self.assertRaisesRegex(Stop, "probe"):
            validate_owner(self.plan, s)

    def test_probe_high(self):
        s = self.sheet
        s["instrument"]["settings"]["impedance_ohm"] = quantity("ohm", 5600)
        view = validate_owner(self.plan, s)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        # A 3298 mV measurement cannot come from the 2804.67 mV divider.
        with self.assertRaisesRegex(Stop, "probe"):
            evaluate(view, data, 100000000, False)

    def test_probe_minimum(self):
        view = validate_owner(self.plan, self.sheet)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        for row in data["samples"]["rise"]:
            row[2:] = [90, 90]
        with self.subTest(case="measured"), self.assertRaisesRegex(Stop, "rise"):
            evaluate(view, data, 100000000, False)
        self.sheet["instrument"]["channels"]["rise"]["acquisition"] = [0, 100]
        with self.subTest(case="range"), self.assertRaises(Stop):
            validate_owner(self.plan, self.sheet)

    def test_assisted_loading(self):
        s = self.sheet
        for ident in (s["identity"], s["approved"]):
            ident.update(apu=True, active="assist-1")
        with self.assertRaises(Stop):
            validate_owner(self.plan, s)
        s["line"]["master_rise_ns"] = quantity("ns", 300)
        s["load_curve"] = dict(loaded_pf=quantity("pF", 180), impedance_ohm=quantity("ohm", 1000000),
                               high_mv=quantity("mV", 3200), rise_ns=quantity("ns", 300))
        with self.assertRaisesRegex(Stop, "precision"):
            validate_owner(self.plan, s)  # No room for instrument error.
        s["load_curve"].update(high_mv=quantity("mV", 3200, 3204), rise_ns=quantity("ns", 294, 300))
        validate_owner(self.plan, s)
        for key, bad in (("loaded_pf", 179), ("impedance_ohm", 1000001),
                         ("high_mv", 2799), ("rise_ns", 301)):
            t = deepcopy(s)
            t["load_curve"][key] = quantity(t["load_curve"][key]["unit"], bad)
            with self.subTest(key=key), self.assertRaises(Stop):
                validate_owner(self.plan, t)

    def test_scope_mapping(self):
        for key, value in (("bandwidth_hz", quantity("Hz", 1)), ("period_ns", quantity("ns", 1, 2))):
            s = deepcopy(self.sheet)
            s["instrument"]["settings"][key] = value
            if key == "period_ns":
                s["instrument"]["settings"]["resolution_ns"] = quantity("ns", 1, 2)
                for spec in s["instrument"]["channels"].values():
                    if spec["unit"] == "ns":
                        spec["resolution"] = 2
            with self.subTest(key=key), self.assertRaises(Stop):
                validate_owner(self.plan, s)
        specs = self.sheet["instrument"]["channels"]
        specs["low"]["input"] = specs["high"]["input"]
        with self.assertRaisesRegex(Stop, "channel"):
            validate_owner(self.plan, self.sheet)

    def test_scope_edges(self):
        s = self.sheet
        s["instrument"]["settings"]["bandwidth_hz"] = quantity("Hz", 4000000)
        view = validate_owner(self.plan, s)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        # 87 ns after uncertainty < 87.5 ns response, 88 ns is measurable.
        with self.assertRaisesRegex(Stop, "fall"):
            evaluate(view, data, 100000000, False)
        for row in data["samples"]["fall"]:
            row[2:] = [91, 91]
        evaluate(view, data, 100000000, False)
        data["samples"]["rise"][0][2] = 90
        with self.assertRaisesRegex(Stop, "rise"):
            evaluate(view, data, 100000000, False)

    def test_scope_period(self):
        s = self.sheet
        for k in ("period_ns", "resolution_ns"):
            s["instrument"]["settings"][k] = quantity("ns", 20)
        for spec in s["instrument"]["channels"].values():
            if spec["unit"] == "ns":
                spec.update(resolution=20, uncertainty=20)
        view = validate_owner(self.plan, s)
        data = dict(synthetic_samples(view, 100000000, False), evidence="owner")
        for row in data["samples"]["fall"]:
            row[2:] = [60, 60]
        evaluate(view, data, 100000000, False)
        data["samples"]["fall"][0][2] = 40
        with self.subTest("edge"), self.assertRaisesRegex(Stop, "fall"):
            evaluate(view, data, 100000000, False)
        data["samples"]["fall"][0][2] = 60
        bins = data["samples"]["high"]
        bins[0][1] = bins[1][0] = 0
        with self.assertRaises(Stop):
            evaluate(view, data, 100000000, False)

    def test_owner_voltage_intersection(self):
        # Isolate count precision from the passive divider limit.
        self.sheet["instrument"]["settings"]["impedance_ohm"] = quantity("ohm", 2000000)
        self.sheet["line"]["voltage_mv"] = quantity("mV", 3297, 3300)
        with self.assertRaisesRegex(Stop, "insufficient channel precision"):
            validate_owner(self.plan, self.sheet)
        self.sheet["line"]["voltage_mv"] = quantity("mV", 3296, 3300)
        view = validate_owner(self.plan, self.sheet)
        self.assertEqual(channels(view, False)["high"], (3296, 3300))

    def test_single_ds2431_reset(self):
        # A long preceding idle cannot authorize the DS24B33-only 960 us
        # exception when the only participant is a DS2431.
        line = worksheet(fixture("page"), self.image)["line"]
        line["reset_idle_ns"] = 12000
        line["waveform_ns"]["reset_low"] = 959000
        self.assertEqual(timing_limits(line)["reset_low"][1], 960000)
        line["groups"][0]["part"] = "DS2431-A2+"
        with self.assertRaisesRegex(Stop, "predicted waveform"):
            timing_limits(line)

    def test_reset_recovery(self):
        plan = private("page")
        sheet = owner_example(plan, self.image)
        sheet["line"]["reset_idle_ns"] = quantity("ns", 12000)
        sheet["waveform"]["reset_low"] = quantity("ns", 959000, uncertainty=1000)
        view = validate_owner(plan, sheet)
        data = synthetic_samples(view, 100000000, False)
        data["evidence"] = "owner"
        with self.assertRaisesRegex(Stop, "reset recovery"):
            evaluate(view, data, 100000000, False)
        for row in data["samples"]["reset_recovery"]:
            row[2:] = [10003, 10003]
        evaluate(view, data, 100000000, False)
        data["samples"]["reset_recovery"][0][2] -= 1
        with self.assertRaisesRegex(Stop, "reset recovery"):
            evaluate(view, data, 100000000, False)

    def test_ordering(self):
        p = private("page")
        for key, bad in (("marking", "DS24B33AS+"), ("unit_revision", "A"),
                         ("ordering", "DS24B33AS+"), ("ordering", "DS2431P+")):
            s = owner_example(p, self.image)
            s["identity"][key] = s["approved"][key] = bad
            with self.subTest(key=key), self.assertRaises(Stop):
                validate_owner(p, s)
        s = owner_example(p, self.image)
        s["groups"][0]["revision"] = "A"
        with self.assertRaises(Stop):
            validate_owner(p, s)

    def test_phase_current(self):
        from hil_matrix import scratch

        p = private("page")  # No simultaneous copy loads to mask a startup failure.
        s = owner_example(p, self.image)
        s["line"]["current_limit_ua"] = quantity("uA", 499)
        for r in s["load_reviews"].values():
            r["current_limit_ua"] = 499
        with self.assertRaises(Stop):
            validate_owner(p, s)
        p = scratch("row")
        p.update({k: self.plan[k] for k in ("endpoint", "setup", "framework", "build",
                                           "grant", "fixture", "pool", "source")})
        m = p["maintenance"]
        m["binding"] = {k: p[k] for k in m["binding"]}
        s = owner_example(p, self.image)
        def excessive(*args):
            return dict(fake_instrument(s)(*args), capacity_ua=4000)

        with workspace(Path.cwd()) as root, self.assertRaisesRegex(Stop, "dummy load margin"):
            load_test(root, s, False, excessive, p)
        s["line"]["current_limit_ua"] = quantity("uA", 2503)
        for r in s["load_reviews"].values():
            r["current_limit_ua"] = 2503
        with self.assertRaisesRegex(Stop, "dummy"):
            validate_owner(p, s)

    def test_copy_traffic(self):
        from hil_matrix import scratch

        # Reset and complete-slot minima independent of the fake counters.
        for name, prefix, suffix in (("row", 233732195, 90602580), ("page", 198387335, 118357428)):
            sheet = worksheet(scratch(name), self.image)
            duration = 341083000 if name == "row" else 330167000
            data = synthetic_samples(sheet, duration, True)
            m = data["markers_ns"]
            with self.subTest(name=name):
                self.assertGreater(m["low_release"], prefix)
                self.assertGreater(duration - m["next_slot"], suffix)
                evaluate(sheet, data, duration, True)
            for shift in (prefix - m["low_release"], duration - suffix - m["next_slot"]):
                moved = {k: v + shift for k, v in m.items()}
                with self.subTest(shift=shift), self.assertRaisesRegex(Stop, "traffic"):
                    evaluate(sheet, dict(data, markers_ns=moved), duration, True)
        data = synthetic_samples(sheet, 1000, False)
        with self.assertRaisesRegex(Stop, "traffic"):
            evaluate(sheet, data, 1000, False)

    def test_final_rise(self):
        from hil_matrix import scratch

        sheet = worksheet(scratch("row"), self.image)
        data = synthetic_samples(sheet, 1000000000, True)
        markers = data["markers_ns"]
        markers["edge"] = markers["low_release"] + 200
        with self.assertRaisesRegex(Stop, "rise"):
            evaluate(sheet, data, 1000000000, True)

    def test_owner_capture_and_load(self):
        from hil_matrix import scratch

        for name in ("row", "page"):
            read = private(name)
            observed = owner_example(read, self.image, powered=True)
            program = scratch(name)
            program.update({k: read[k] for k in ("endpoint", "setup", "framework", "build",
                                                "grant", "fixture", "pool", "source")})
            grant = program["maintenance"]
            grant["binding"] = {k: program[k] for k in grant["binding"]}
            sheet = owner_example(program, self.image)
            self.assertEqual(owner_route(observed), owner_route(sheet))
            validate_owner(program, sheet)
            for key in CIRCUIT:
                with self.subTest(missing=key), self.assertRaises(Stop):
                    stale = deepcopy(sheet)
                    del stale["power"]["bounds"][key]
                    validate_owner(program, stale)
            for section, key, value in (("limits", "hold_ns", 1), ("bounds", "available_ua", quantity("uA", 0))):
                with self.subTest(field=key), self.assertRaises(Stop):
                    stale = deepcopy(sheet)
                    stale["power"][section][key] = value
                    validate_owner(program, stale)
            op = dict(sequence=7, submitted_us=100, received_us=1000100, confirmed=1)
            reader = fake_instrument(sheet)
            with workspace(Path.cwd()) as root:
                signature = load_test(root, sheet, False, reader, program)
                self.assertEqual(signature, load_test(root, sheet, True, None, program))
                meta = capture_one(root, program, sheet, op, False, reader)
                self.assertEqual(meta, capture_one(root, program, sheet, op, True))
                self.assertEqual(captures(root, program, sheet, [op], True)["captures"], 1)

            def clipped(kind, binding):
                raw = deepcopy(reader(kind, binding))
                raw["channels"]["loaded"]["clipped"] = True
                return raw

            with workspace(Path.cwd()) as root:
                with self.assertRaises(Stop):
                    load_test(root, sheet, False, clipped, program)
                with self.assertRaises(Stop):
                    capture_one(root, program, sheet, op, False, clipped)


if __name__ == "__main__":
    unittest.main()
