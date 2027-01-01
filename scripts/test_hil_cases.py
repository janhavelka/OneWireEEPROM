"""End-to-end offline cases. The attended boundary uses only scripted fakes."""

from contextlib import redirect_stdout
from copy import deepcopy
from io import StringIO
import unittest
from unittest.mock import patch

from check_promptset import workspace
import hil
from hil_acquisition import VECTOR, conversion_fixture, evaluate, validate_schedule
from hil_bench import worksheet
from hil_campaign import execute
from hil_capture import image_digest
from hil_bench import actions
from hil_cases import Admission, reconcile, replay, run, scope_for, wear
from hil_io import Evidence, FakeClock, Live, Native, digest
from hil_matrix import STEPS, pin, read_json, save, scratch, validate
from hil_plan import fixture, validate_plan
from hil_protocol import Stop, decode, encode
from hil_reviews import synthetic_reviews
from test_hil_worksheet import fake_instrument, owner_example, private


class FakeOwner:
    """Synthetic grant snapshots and simulated operator, independent of the endpoint."""

    def __init__(self, case, frozen, scripts):
        self.case, self.rows = case, frozen["rows"][:-1]
        self.clock = FakeClock()
        self.scripts = scripts
        self.endpoints, self.released, self.records = [], [], []
        self.simulated = True
        self.outstanding = {}
        self.stop = self.revoked = None
        self.safe = self.approved = True
        self.authorization = dict(pin=digest(encode(frozen)), grants=[])
        for i, row in enumerate(self.rows):
            scope = scope_for(frozen, i)
            grants = {k: encode(dict(action=k, scope=scope, expires_us=2**63)) for k in actions(row["plan"], validate_plan(row["plan"])[1])}
            self.records.append(grants)
            self.authorization["grants"].append({k: digest(v) for k, v in grants.items()})

    def reconcile_wear(self, run_id, ledger):
        if self.outstanding:
            return None
        return dict(run_id=run_id, ledger=ledger, pending=[])

    def grant_snapshot(self, i, required):
        records = {a: self.read_grant(i, a) for a in required}
        if self.revoked in records:
            raw, _, scope = records[self.revoked]
            records[self.revoked] = raw, True, scope
        return records

    def read_grant(self, index, action):
        raw = self.records[index][action]
        return raw, action == self.revoked, decode(raw)["scope"]

    def checkpoint(self, index, step, scope):
        if self.stop == step:
            raise KeyboardInterrupt
        return True

    def transport(self, index):
        endpoint = self.case.endpoint(self.case, self.scripts[index], self.rows[index]["plan"])
        endpoint.clock = self.clock
        if self.endpoints and self.rows[index]["plan"]["maintenance"]:
            prior = self.endpoints[-1]
            endpoint.prior_rx = sum(len(frame) for frame, *_ in prior.sent)
            endpoint.tx, endpoint.peak = prior.tx, prior.peak
            def reserve(plan, sequence, step):
                self.outstanding[sequence] = step["risk"]
                return True
            endpoint.reserve = reserve
        self.endpoints.append(endpoint)
        return Live(endpoint, endpoint, self.clock)

    def instrument(self, index, kind, binding):
        if kind == "conversion":
            return conversion_fixture(binding)
        return fake_instrument(self.rows[index]["sheet"])(kind, binding)

    def safe_release(self, index, scope):
        self.released.append(index)
        return self.safe

    def review_read(self, index, result):
        return self.approved and result["samples"] == 3 and result["cleanup"] == "safe"


class CaseTests(unittest.TestCase):
    def setUp(self):
        temp = workspace(self.exe.parent)
        self.root = temp.__enter__()
        self.addCleanup(temp.__exit__, None, None, None)

    def invoke(self, *args, owner=None, expected=0):
        with redirect_stdout(StringIO()) as output:
            code = hil.main(list(map(str, args)), owner=owner)
        self.assertEqual(code, expected, output.getvalue())
        return decode(output.getvalue().encode())

    def test_complete_matrix(self):
        path, out = self.root / "pin", self.root / "export"
        self.invoke("--pin", path, "--console", self.exe, "--program")
        self.invoke("--rehearse", path, "--console", self.exe, "--evidence", out, expected=2)
        self.assertFalse(out.exists())
        public = self.invoke("--rehearse", path, "--console", self.exe, "--program", "--evidence", out)
        self.assertFalse(public["live_pass"])
        self.assertEqual([(r["case"], r["outcome"]) for r in public["cases"]],
                         [(56, "complete"), (57, "complete")] * 2 +
                         [(58, "excluded"), (58, "excluded"), (59, "complete")])
        results = read_json(out / "results.json")
        self.assertEqual(results[-1]["qualified"], [])
        self.assertEqual(results[-1]["reviewed"], [0, 1, 2, 3])
        self.assertEqual(results[1]["debits"], {"0": 4, "8": 2})
        self.assertEqual(results[3]["debits"], {"0": 4, "32": 2})
        for i in (0, 2):
            self.assertEqual(results[i]["samples"], 3)
            self.assertEqual(results[i]["captures"], 11)
            self.assertEqual(results[i+1]["captures"], 26)
            self.assertFalse(any(any(event["trace"][4:8]) for event in self.script(out / str(i)).replies))
        with patch("subprocess.Popen", side_effect=AssertionError), patch.object(
                Live, "open", side_effect=AssertionError):
            self.assertEqual(self.invoke("--audit", path, "--evidence", out), public)
            for changed in (results[:-1], results + [results[-1]], [results[1], *results[1:]]):
                (out / "results.json").write_bytes(encode(changed))
                self.invoke("--audit", path, "--evidence", out, expected=4)
            (out / "results.json").write_bytes(encode(results))
            for name in ("0.steps", "0/private.jsonl", "0/captures/7.raw",
                         "0/conversion/7.json", "1/backup.bin", "1/load.json"):
                with self.subTest(file=name):
                    file = out / name
                    original = file.read_bytes()
                    file.write_bytes(original[:len(original)//2])
                    self.invoke("--audit", path, "--evidence", out, expected=4)
                    file.write_bytes(original)
            for key, value in (("boot", 9), ("profile", 4), ("campaign", "TEDS"),
                               ("channels", {}), ("workload", "SensorCore")):
                file = out / "0/captures/7.json"
                original = file.read_bytes()
                file.write_bytes(encode(dict(decode(original), **{key: value})))
                self.invoke("--audit", path, "--evidence", out, expected=4)
                file.write_bytes(original)
            self.invoke("--rehearse", path, "--console", self.exe, "--program", "--evidence", out, expected=2)
        self.assertEqual(replay(read_json(path), out), results)

    def test_local_read_gate(self):
        f = pin(self.exe, True)
        for index in (0, 2, 4):
            bad = deepcopy(f)
            del bad["rows"][index]
            with self.assertRaisesRegex(Stop, "missing local read"):
                validate(bad)
        bad = deepcopy(f)
        bad["rows"].insert(-1, f["rows"][-2])
        with self.assertRaisesRegex(Stop, "duplicate case"):
            validate(bad)
        self.assertEqual(validate(f)[5]["observation"], 4)

    def test_frozen_refusals(self):
        f = pin(self.exe)
        self.assertFalse(f["program"])
        for section, key, value in (("plan", "duration_us", 30000000), ("plan", "queue_max", 8193),
                                    ("plan", "profile", 3), ("sheet", "campaign", "SensorCore"),
                                    ("sheet", "evidence", "owner"), ("schedule", "jitter_us", 12)):
            bad = deepcopy(f)
            bad["rows"][0][section][key] = value
            with self.assertRaises(Stop):
                validate(bad)
        stale = self.root / "different"
        stale.write_bytes(b"synthetic new binary")
        with self.assertRaises(Stop):
            run(f, self.root / "unused", console=stale)

    def test_full_risk(self):
        page = pin(self.exe, True)["rows"][3]
        ledger = wear([page])[page["plan"]["rom"]]
        self.assertEqual({k: v["reserved"] for k, v in ledger.items()}, {"0": 7, "32": 4})
        for name in ("row", "page"):
            p = scratch(name)
            width = p["unit"]
            jobs = validate_plan(p)[1]
            self.assertEqual(jobs[3]["request"], [width - 1, 2])
            self.assertEqual(jobs[3]["exposure"], [0, width*2])
            for size, index in ((1, 0), (2*width - 1, 3)):
                bad = deepcopy(p)
                g = bad["maintenance"]
                g.update(region=[0, size], backup=g["backup"][:size*2])
                if index == 0:
                    g["steps"] = [dict(command="update", offset=0, data="ab",
                                       expected=p["baseline"][:width*2])]
                with self.assertRaisesRegex(Stop, "outside ordinary grant") as caught:
                    validate_plan(bad)
                self.assertEqual(caught.exception.ranges["exposure"], [0, width if not index else 2*width])
            for field, value in (("restore_ref", None), ("cycles", {"0": 8, str(width): 3 if width == 32 else 1})):
                bad = deepcopy(p)
                bad["maintenance"][field] = value
                with self.assertRaises(Stop):
                    validate_plan(bad)

    def test_write_soak(self):
        p = scratch("row", soak=True)
        for key, value in (("soak_ref", None), ("soak_ref", "scratch-A"), ("cycles", {"0": 3})):
            bad = deepcopy(p)
            bad["maintenance"][key] = value
            with self.assertRaises(Stop):
                validate_plan(bad)
        frozen = pin(self.exe, True)
        row = frozen["rows"][1]
        row.update(plan=p, sheet=worksheet(p, row["image"]))
        frozen["rows"] = frozen["rows"][:2] + frozen["rows"][-1:]
        out = self.root / "soak"
        results = run(frozen, out, console=self.exe, program=True)
        self.assertEqual(results[1]["outcome"], "complete", results[1])
        self.assertEqual((results[1]["samples"], results[1]["debits"]), (5, {"0": 4, "8": 2}))
        files = Evidence(out, read_json(out / "run.json"))
        final = self.script(out / "1").events[-1]["final"]
        for fault, reason in ((dict(pending={"sequence": 1}), "incomplete replay"),
                              (dict(samples=4), "short soak"),
                              (dict(debits={"0": 4}), "incomplete delivered coverage")):
            with self.subTest(fault=fault), patch("hil_cases.execute", return_value=dict(final, **fault)):
                with self.assertRaisesRegex(Stop, reason):
                    reconcile(row, out / "1", files, {})
        # A self-consistent inventory still has to describe the right order.
        steps = out / "0.steps"
        steps.write_bytes(encode(read_json(steps)[::-1]))
        audit = results[-1]
        audit["files"][steps.name] = digest(steps.read_bytes())
        audit["evidence_sha256"] = digest(encode(audit["files"]))
        (out / "2.result").write_bytes(encode(audit))
        (out / "results.json").write_bytes(encode(results))
        with self.assertRaisesRegex(Stop, "stale checkpoint"):
            replay(frozen, out)

    def test_conversion_feasibility(self):
        s = dict(VECTOR, source="approval-1", workload="conversion-2", jitter_us=4,
                 noise_uv=2, deviation_uv=2, latency_us=29, deadline_us=29)
        validate_schedule(s, False)
        # With one microsecond error, exactly one microsecond of wire time
        # survives the quiet window and uncertainty at both interval ends.
        binding = dict(operation=dict(submitted_us=10, received_us=3010), schedule=s)
        data = conversion_fixture(binding)
        for sample in data["samples"]:
            begin = sample["start_us"]
            sample.update(end_us=begin+27, wire=[[begin+22, begin+25]], mask=[])
        evaluate(s, binding, data, [104]*3)
        for field in ("jitter_us", "noise_uv", "deviation_uv", "latency_us"):
            with self.subTest(field=field), self.assertRaisesRegex(Stop, "conversion schedule"):
                validate_schedule(dict(s, **{field: s[field]-1}), False)

    def test_conversion_trigger(self):
        s = dict(VECTOR, source="approval-1", workload="conversion-2", jitter_us=100)
        validate_schedule(s, False)
        binding = dict(operation=None, schedule=s)
        data = conversion_fixture(binding)
        data["samples"][0].update(start_us=1, end_us=201)
        evaluate(s, binding, data)
        data["samples"][0].update(start_us=0, end_us=200)
        with self.assertRaisesRegex(Stop, "conversion timing"):
            evaluate(s, binding, data)

    def test_conversion_timeout(self):
        f, _ = self.owner_fixture()
        timeout = f["rows"][0]["plan"]["timeout_us"]
        # Last due + 22 us quiet and 1 us end error, less 9 us early start.
        for row in f["rows"][:-1]:
            row["schedule"].update(samples=2, period_us=timeout-64)
        validate(f)
        for row in f["rows"][:-1]:
            row["schedule"]["period_us"] += 1
        with self.assertRaisesRegex(Stop, "conversion timeout"):
            validate(f)

    def test_conversions(self):
        for missing in ("N/A", "inherit", "none", "simulated", "unset", "TBD"):
            for key in ("source", "workload"):
                schedule = dict(VECTOR, source="approval-1", workload="conversion-2")
                schedule[key] = missing
                with self.assertRaisesRegex(Stop, "conversion basis"):
                    validate_schedule(schedule, False)
        binding = dict(operation=dict(submitted_us=10, received_us=3010))
        data = conversion_fixture(binding)
        base = [100]*3
        data["samples"][1]["value_uv"] = 108
        evaluate(VECTOR, binding, data, base)
        for field, value in (("value_uv", 109), ("start_us", 1060), ("end_us", 1350),
                             ("mask", [[1051, 1090]]), ("bridge", [[1000, 1100]]),
                             ("wire", [[1080, 1082]])):
            bad = deepcopy(data)
            bad["samples"][1][field] = value
            with self.assertRaises(Stop):
                evaluate(VECTOR, binding, bad, base)
        for key, value in (("missed", 1), ("samples", data["samples"][1:]), ("binding", "old")):
            with self.assertRaises(Stop):
                evaluate(VECTOR, binding, dict(data, **{key: value}), base)

    def test_capture_before_next_dispatch(self):
        import hil_capture
        original = hil_capture.synthetic_samples
        for name in ("row", "page"):
            def fail(sheet, duration, powered):
                sample = original(sheet, duration, powered)
                if powered:
                    sample["samples"]["loaded"][0][2] = 2800
                return sample

            p = scratch(name)
            io = self.fault()
            with patch("hil_capture.synthetic_samples", fail):
                r = execute(p, self.root / name, io, worksheet=worksheet(p, image_digest(self.exe)))
            self.assertEqual(r["outcome"], "inconclusive")
            self.assertEqual(r["debits"], {"0": 1})
            self.assertEqual(r["pending"]["step"]["risk"], [0, p["unit"]])
            self.assertTrue(io.frames[-1].startswith("job step "))
            self.assertEqual(sum(t[5] for t in io.traces), 1)
            self.assertEqual((self.root / name / "backup.bin").read_bytes().hex(), p["baseline"])

    def test_quarantine_before_restore(self):
        frozen = pin(self.exe, True)
        frozen["rows"] = frozen["rows"][:2] + frozen["rows"][-1:]
        # Five ordinary jobs (one equal), then the first conditional restore.
        for fault, when in (("change 2", 6), ("lost", 1)):
            path = self.root / fault
            io = self.fault(fault, when)
            with patch("hil_cases.Native", return_value=io):
                results = run(frozen, path, console=self.exe, program=True)
            self.assertTrue(results[1]["quarantine"])
            self.assertEqual(results[-1]["outcome"], "inconclusive")
            self.assertEqual((path / "1/backup.bin").read_bytes().hex(), fixture()["baseline"])
            self.assertTrue(io.frames[-1].startswith("job step "))
            self.assertEqual(io.steps, when)
            last = io.rows[-1]
            if when == 6:
                self.assertEqual((last["status"], last["skipped"]), ("StalePreimage", 0))
                self.assertEqual(io.traces[-1][-1][-2:], [0, 0])
                self.assertFalse(any(io.traces[-1][4:7]))
                self.assertEqual(results[1]["debits"], {"0": 3, "8": 1})
            else:
                self.assertEqual((last["confirmed"], last["verified"]), (1, 8))
                self.assertEqual(results[1]["outcome"], "inconclusive")
                self.assertEqual(results[1]["debits"], {"0": 1})

    def owner_fixture(self):
        frozen = pin(self.exe, True)
        frozen["rows"] = frozen["rows"][:2] + frozen["rows"][-1:]
        scripts = []
        console = Native(self.exe)
        for i, row in enumerate(frozen["rows"][:-1]):
            directory = self.root / str(i)
            p = row["plan"]
            console.hold = i == 0
            result = execute(p, directory, console)
            self.assertEqual(result["outcome"], "complete", result)
            scripts.append(self.script(directory))
            new = private()
            if p["maintenance"]:
                g = p["maintenance"]
                g["binding"] = {k: new[k] for k in g["binding"]}
                new.update(mode="program", operations=10, maintenance=g)
            row.update(plan=new, sheet=owner_example(new, row["image"], powered=True),
                       schedule=dict(VECTOR, source="approval-1", workload="conversion-2"))
            del row["reviews"]
        # Replace the entire report provider with an in-memory synthetic double.
        records = synthetic_reviews(new, row["image"], 57, "program")
        for record in records.values():
            record["evidence_kind"] = "report"
            for image in record["images"].values():
                image.update(sdk="toolchain-1", config_sha256=digest(b"cfg"))
        frozen.update(evidence="owner", reviews=records)
        validate(frozen)
        owner = FakeOwner(self, frozen, scripts)
        return frozen, owner

    def test_attended_entry(self):
        f, owner = self.owner_fixture()
        path, auth, out = self.root / "pin", self.root / "grants", self.root / "export"
        save(path, f)
        save(auth, owner.authorization)
        args = ["--attended", path, "--image", self.exe, "--program", "--evidence", out]
        self.invoke(*args, owner=owner, expected=2)
        args.extend(["--grant", auth])
        self.invoke(*args, expected=2)
        with patch("hil_cases.load_reviews", return_value=f["reviews"]), patch(
                "hil_cases.software_ready", return_value=True):
            self.invoke(*args, owner=owner, expected=0)
        self.assertEqual(owner.released, [0, 1])
        for i in ("0", "1"):
            self.assertIn("synthetic", (out / i / "summary.md").read_text(encoding="utf8"))
            self.assertTrue(read_json(out / (i + ".result"))["simulated"])
        self.assertEqual(len(owner.endpoints), 2)
        self.assertFalse(self.invoke("--audit", path, "--evidence", out)["live_pass"])

    def test_interrupt_and_cleanup(self):
        frozen, owner = self.owner_fixture()
        with patch("hil_cases.load_reviews", return_value=frozen["reviews"]), patch(
                "hil_cases.software_ready", return_value=True):
            def attempt(label):
                return run(frozen, self.root / label, program=True, attended=True, images=[self.exe],
                           authorization=owner.authorization, owner=owner)

            owner.revoked = "restore"
            self.assertEqual([r["outcome"] for r in attempt("revoked")],
                             ["rejected", "rejected", "inconclusive"])
            self.assertFalse(owner.endpoints)
            owner.revoked = None
            def expired(index, step, scope):
                if step == "baseline":
                    owner.clock.us = frozen["rows"][index]["sheet"]["instrument"]["expires_us"]
                return True

            with patch.object(owner, "checkpoint", expired), patch.object(owner, "instrument") as probe:
                # Grant expiry and calibration expiry are independent.
                owner.clock.us = 0
                self.assertEqual(attempt("expired")[0]["reason"], "stale calibration")
                probe.assert_not_called()
                owner.clock.us = 0
            for state in STEPS:
                owner.stop = state
                result = attempt(state)
                self.assertEqual([x["outcome"] for x in result], ["inconclusive", "blocked", "inconclusive"])
                if state in ("armed", "dispatch", "release", "replay"):
                    self.assertEqual(owner.released[-1], 0)
            owner.stop = None
            owner.safe = False
            result = attempt("failed-cleanup")
            self.assertTrue(result[0]["quarantine"])
            self.assertEqual(result[0]["cleanup"], "unconfirmed")
            owner.safe, owner.approved = True, False
            result = attempt("review-refused")
            self.assertEqual(result[1]["outcome"], "rejected")
            self.assertEqual(result[2]["outcome"], "inconclusive")

    def attend(self, frozen, owner, label, image=None):
        with patch("hil_cases.load_reviews", return_value=frozen["reviews"]), patch(
                "hil_cases.software_ready", return_value=True):
            return run(frozen, self.root / label, program=True, attended=True,
                       images=[image or self.exe], owner=owner, authorization=owner.authorization)

    def test_closed_entry(self):
        f, owner = self.owner_fixture()
        io = owner.transport(1)
        result = execute(f["rows"][1]["plan"], self.root / "direct", io)
        self.assertEqual((result["outcome"], result["live_pass"], io.endpoint.sent),
                         ("rejected", False, []))
        session = Admission(f, owner, owner.authorization, {image_digest(self.exe): self.exe})
        session.select(1)
        result = session.dispatch(io, None, self.root / "inactive", {})
        self.assertFalse((self.root / "inactive").exists())
        self.assertEqual(result["reason"], "admitted campaign required")

    def test_callback_stop(self):
        f, fixture_owner = self.owner_fixture()
        for code in ("complete", "UNIT-Z9"):
            owner = FakeOwner(self, f, fixture_owner.scripts)
            def stop(*args):
                raise Stop("private", code)
            owner.checkpoint = stop
            owner.review_read = lambda *a: True
            results = self.attend(f, owner, code)
            self.assertEqual([x["outcome"] for x in results], ["inconclusive", "blocked", "inconclusive"])
            self.assertFalse(owner.endpoints)
            self.assertNotIn(b"UNIT-Z9", encode(results))

    def test_permissions_and_originals(self):
        f, template = self.owner_fixture()
        for fault in ("configure", "current", "reserve", "clean", "read", "terminal", "expiry",
                      "image", "late-file", "journal"):
            with self.subTest(fault=fault):
                owner = FakeOwner(self, f, template.scripts)
                create, read = owner.transport, owner.read_grant
                path = self.root / fault
                image = self.root / "image.exe"
                image.write_bytes(self.exe.read_bytes())
                opened, reserved = [], []
                def transport(i):
                    io = create(i)
                    ep = io.endpoint
                    ep.open = lambda: opened.append(i)
                    if fault == "configure":
                        ep.configure = lambda *a: setattr(owner, "revoked", "observe")
                    def current(p, c, step):
                        if step and fault == "current":
                            owner.revoked = "scratch"
                        return True
                    ep.current = current
                    def reserve(*args):
                        reserved.append(i)
                        if fault == "reserve":
                            (path / "1/load.json").write_bytes(b"edited")
                        return True
                    ep.reserve = reserve
                    clean = ep.clean
                    def change():
                        if reserved and fault == "clean":
                            (path / "1/backup.bin").write_bytes(b"changed")
                        return clean()
                    ep.clean = change
                    return io
                owner.transport = transport
                def approval(*args):
                    if fault in ("read", "terminal"):
                        (path / ("0.result" if fault == "terminal" else "0/private.jsonl")).unlink()
                    if fault == "image":
                        image.write_bytes(b"other")
                    return True
                owner.review_read = approval
                if fault in ("expiry", "late-file"):
                    raw = encode(dict(action="observe", scope=scope_for(f, 1), expires_us=105000001))
                    owner.records[1]["observe"] = raw
                    owner.authorization["grants"][1]["observe"] = digest(raw)
                    def delay(i, action):
                        if fault == "expiry" and reserved and action == "scratch":
                            owner.clock.us = 105000001
                        return read(i, action)
                    owner.read_grant = delay
                def delayed(file):
                    sha = image_digest(file)
                    if fault == "late-file" and reserved and file.name == "backup.bin":
                        owner.clock.us = 105000001
                    return sha
                snapshot = owner.grant_snapshot
                def grant_snapshot(i, keys):
                    if reserved and fault == "journal":
                        (path / "1/private.jsonl").write_bytes(b"edited")
                    return snapshot(i, keys)
                owner.grant_snapshot = grant_snapshot
                with patch("hil_io.image_digest", delayed):
                    r = self.attend(f, owner, fault, image)
                self.assertFalse(any(b" scratch " in data for e in owner.endpoints for data, *_ in e.sent))
                self.assertNotEqual(r[-1]["outcome"], "complete")
                if fault == "configure":
                    self.assertFalse(opened)
                if fault == "current":
                    self.assertFalse(reserved)
                if fault in ("read", "terminal"):
                    self.assertEqual(len(owner.endpoints), 1)

    def test_adapter_cleanup_and_restart(self):
        f, template = self.owner_fixture()
        for fault in ("partial", "close", "read"):
            with self.subTest(fault=fault):
                owner = FakeOwner(self, f, template.scripts)
                create = owner.transport
                active = []
                def transport(i):
                    io = create(i)
                    def enter():
                        active.append(i)
                        if fault == "partial":
                            raise KeyboardInterrupt
                    def close():
                        if fault == "close":
                            raise ArithmeticError
                        active.remove(i)
                    ep = io.endpoint
                    ep.open, ep.close = enter, close
                    old = ep.readline
                    def receipt(*args):
                        if b" scratch " in ep.sent[-1][0]:
                            raise ArithmeticError
                        return old(*args)
                    ep.readline = receipt
                    return io
                owner.transport = transport
                r = self.attend(f, owner, fault)
                if fault == "close":
                    self.assertTrue(r[0]["quarantine"])
                else:
                    self.assertFalse(active)
                if fault == "read":
                    self.assertEqual(r[1]["debits"], {"0": 1})
                    self.assertTrue(r[1]["pending"])
                    owner.transport = create
                    again = self.attend(f, owner, "restart")
                    self.assertEqual(again[0]["outcome"], "rejected")

    def test_corner_budget(self):
        from test_hil_worksheet import quantity
        f, template = self.owner_fixture()
        extra = deepcopy(f["rows"][:2])
        for row in extra:
            row["sheet"]["line"]["temperature_mK"] = quantity("mK", 300150)
        f["rows"][-1:-1] = extra
        owner = FakeOwner(self, f, template.scripts * 2)
        with self.assertRaisesRegex(Stop, "wear"):
            self.attend(f, owner, "corners")
        self.assertFalse(owner.endpoints)

    def test_original_inventory(self):
        f, template = self.owner_fixture()
        originals = {}
        for label in ("first", "load", "capture", "conversion", "edited"):
            with self.subTest(label=label):
                owner = FakeOwner(self, f, template.scripts)
                get = owner.instrument
                def instrument(i, kind, binding):
                    value = get(i, kind, binding)
                    if label == "first":
                        originals.setdefault(kind, value)
                    return originals[kind] if label == kind else value
                owner.instrument = instrument
                out = self.root / label
                if label == "edited":
                    create = owner.transport
                    def transport(i):
                        io = create(i)
                        def edit():
                            file = out / "0/captures/7.raw"
                            data = read_json(file)
                            for pair in data["samples"]["high"]:
                                pair[2:] = [2900, 2900]
                            file.write_bytes(encode(data))
                            meta = file.with_suffix(".json")
                            record = read_json(meta)
                            record["bounds"]["high"] = [2898, 2902]
                            record["payload_sha256"] = digest(file.read_bytes())
                            meta.write_bytes(encode(record))
                        io.endpoint.close = edit
                        return io
                    owner.transport = transport
                results = self.attend(f, owner, label)
                self.assertEqual(results[-1]["outcome"] == "complete", label == "first")
                if label == "first":
                    self.assertTrue(results[-1]["simulated"])
                    file = self.root / "frozen"
                    save(file, f)
                    public = self.invoke("--audit", file, "--evidence", out)
                    self.assertEqual(public["verification"], "consistent-unverified")
                    self.assertEqual(public["evidence"], "synthetic")

    def test_cli_privacy(self):
        from contextlib import redirect_stderr
        with redirect_stderr(StringIO()) as err, self.assertRaises(SystemExit):
            hil.main(["--attended", "file", "--grants", "UNIT-Z9"])
        self.assertNotIn("UNIT-Z9", err.getvalue())
        p = fixture()
        file, sheet = self.root / "plan", self.root / "sheet"
        save(file, p)
        save(sheet, worksheet(p, image_digest(self.exe)))
        self.assertEqual(self.invoke("--dry-run", file, "--worksheet", sheet)["evidence"], "synthetic")

    def test_persistent_session(self):
        f = pin(self.exe, True)
        out = self.root / "cases"
        with patch("subprocess.Popen", wraps=__import__("subprocess").Popen) as launch:
            r = run(f, out, program=True, console=self.exe)
        self.assertEqual(r[-1]["outcome"], "complete", r)
        self.assertEqual(launch.call_count, 2)
        self.assertTrue(all(call.args[0][0] != str(self.exe.resolve()) for call in launch.call_args_list))
        for i in (0, 2):
            last = self.script(out / str(i)).replies[-1]
            seq = decode(last["raw"][0].encode())["sequence"]
            first = self.script(out / str(i+1)).replies[0]
            self.assertEqual(decode(first["raw"][0].encode())["sequence"], seq+1)
        (out / "4").mkdir()
        (out / "4/private.jsonl").write_bytes((out / "1/private.jsonl").read_bytes())
        with self.assertRaises(Stop):
            replay(f, out)

    def test_aggregate_traffic(self):
        from test_hil_worksheet import quantity
        f, template = self.owner_fixture()
        for row in f["rows"][:-1]:
            row["sheet"]["waveform"]["slot"] = quantity("ns", 400000, uncertainty=1000)
        owner = FakeOwner(self, f, template.scripts)
        results = self.attend(f, owner, "wide")
        self.assertEqual(results[0]["reason"], "measured traffic")
        self.assertEqual(results[1]["outcome"], "blocked")
        self.assertFalse(owner.outstanding)
