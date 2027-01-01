"""Case 58 review fixtures exercise correlations only. No optional part is dispatched."""

import copy
from pathlib import Path
import re
import unittest
from unittest.mock import patch

import check_promptset as reports
from hil_io import digest
from hil_acquisition import VECTOR, conversion_fixture, evaluate
from hil_bench import worksheet
from hil_campaign import execute
import hil_matrix
from hil_matrix import scratch, select
from hil_plan import fixture, validate_plan
from hil_protocol import EMPTY, OK, Stop, encode, read_result
from hil_reviews import PROFILE_NAMES, _images, admission, extension_fixture, load_reviews, synthetic_reviews
from test_hil_worksheet import owner_example, private

IMAGE = digest(b"synthetic console image")


class ReviewTests(unittest.TestCase):
    def test_every_memory_part_has_a_report_name(self):
        root = Path(__file__).resolve().parents[1]
        header = (root / "include/OneWireEEPROM/Profile.h").read_text(encoding="utf-8")
        body = header.split("enum class ProfileId", 1)[1].split("};", 1)[0]
        ids = {int(value) for value in re.findall(r"^ +\w+ = (\d+)", body, re.MULTILINE)}
        # 0, 3, 5 and 7 are declarations without an exact part. 23 is ROM only.
        self.assertEqual(ids - {0, 3, 5, 7, 23}, set(PROFILE_NAMES))
        for number, name in PROFILE_NAMES.items():
            if number in (1, 2, 4):
                continue
            part = name.split(".")[0]
            stage = next(n for n, parts in reports.PROFILE_PARTS.items() if part in parts)
            report = (root / f"docs/reports/prompt_{stage}.md").read_text(encoding="utf-8")
            self.assertIn(f'"{stage}:{name}/read"', report)

    def test_candidate_target_and_ports(self):
        root = Path(__file__).resolve().parents[1]
        records = load_reviews(root)
        key = "31:idf611-s3-default/ds2431.a2plus/standard/read"
        pin = records["36"]["images"][key]
        other = records["36"]["images"][key.replace("-s3-", "-p4-")]
        plan = dict(private(), setup="idf611-s3-default", build=pin["build"], source=pin["source"])
        for port, mask in ((7, 7), (0, 15)):
            with self.subTest(port=port, mask=mask), self.assertRaises(Stop):
                admission(dict(plan, port=port, ports=[[port, 1, 0, mask]]),
                          records, pin["image_sha256"], 56, "read")
        for candidate in (other, dict(pin, source=IMAGE[:40], image_sha256=IMAGE),
                          dict(pin, image_sha256=other["image_sha256"])):
            with self.subTest(build=candidate["build"]), patch.object(
                    Path, "exists", return_value=True), patch.object(
                    Path, "read_bytes", return_value=encode({key: candidate})), self.assertRaises(Stop):
                _images(root / "docs" / "reports", copy.deepcopy(records))
        candidate = dict(pin, source=IMAGE[:40], image_sha256=IMAGE,
                         comparison=dict(source_header=pin["source"], rebuilt_sha256=pin["image_sha256"]))
        with patch.object(Path, "exists", return_value=True), patch.object(
                Path, "read_bytes", return_value=encode({key: candidate})):
            _images(root / "docs" / "reports", records)
        admission(dict(plan, source=candidate["source"], ports=pin["ports"]), records, IMAGE, 56, "read")

    def test_distinct_conversions(self):
        schedule = dict(VECTOR, jitter_us=1500, source="approval-1", workload="conversion-2")
        binding = dict(operation=None, schedule=schedule)
        for start in (50, 40):
            sample = conversion_fixture(binding)
            sample["samples"][1] = dict(sample["samples"][0], start_us=start, end_us=start + 200)
            with self.subTest(start=start), self.assertRaisesRegex(Stop, "conversion"):
                evaluate(schedule, binding, sample)

    def test_write_soak_preflight(self):
        p = scratch("row", soak=True)
        p["maintenance"]["steps"] = p["maintenance"]["steps"][:2]
        for bad in (p, dict(scratch("row", soak=True), timeout_us=2800000)):
            with self.subTest(timeout=bad["timeout_us"]):
                self.assertEqual(execute(bad)["outcome"], "rejected")
                with self.assertRaisesRegex(Stop, "write soak schedule"):
                    validate_plan(bad)

    def test_case57_coverage(self):
        plan = scratch("row")
        unit = plan["baseline"][:16]
        plan["maintenance"].update(
            cycles={"0": 2}, backup=unit, region=[0, 8],
            steps=[dict(command="update", offset=1, data="01", expected=unit),
                   dict(command="restore", offset=0, data=unit, expected=unit)])
        self.assertEqual(execute(plan)["outcome"], "complete")
        row = dict(case=57, plan=plan, operation="program", sheet=worksheet(plan, IMAGE),
                   expected="complete", image=IMAGE, schedule=VECTOR,
                   reviews=synthetic_reviews(plan, IMAGE, 57, "program"))
        with self.assertRaisesRegex(Stop, "coverage"):
            select(row, None, True)
        # Two separate cross-boundary requests, each changing only one
        # side, must not be joined into a cross-unit change.
        plan = scratch("row")
        steps = plan["maintenance"]["steps"]
        left, right = steps[3]["expected"], steps[4]["expected"]
        middle = right[:16] + left[16:]
        steps[3:4] = [dict(steps[3], data=middle[14:18]), dict(steps[3], expected=middle)]
        plan["maintenance"]["cycles"] = {"0": 6, "8": 3}
        with self.assertRaisesRegex(Stop, "coverage"):
            select(dict(row, plan=plan, sheet=worksheet(plan, IMAGE)), None, True)

    def test_case57_delivered(self):
        plan = scratch("row")
        jobs = validate_plan(plan)[1]
        row = dict(case=57, plan=plan)
        timing = [[i, j["command"], 0, 0] for i, j in enumerate(jobs)]
        result = dict(timing=timing, debits={"0": 4, "8": 2})
        hil_matrix.delivered(row, result)
        for bad in (dict(result, timing=timing[:2]+timing[3:]), dict(result, debits={"0": 4, "8": 1})):
            with self.assertRaisesRegex(Stop, "coverage"):
                hil_matrix.delivered(row, bad)

    def test_published_read_images(self):
        records = load_reviews(Path(__file__).resolve().parents[1])
        for setup, audit, stage, framework in (
                ("idf611-s3-default", "36", 31, "esp-idf"),
                ("arduino-s3-multi", "37", 32, "arduino")):
            row = f"{stage}:{setup}/ds2431.a2plus/standard/read"
            pin = records[audit]["images"][row]
            ports = [[0, 1, 0, 7]] if stage == 31 else [[0, 2, 0, 7], [1, 2, 0, 7]]
            plan = dict(fixture(), setup=setup, build=pin["build"], framework=framework,
                        backend=stage - 30, source=pin["source"], ports=ports)
            result = admission(plan, records, pin["image_sha256"], 56, "read")
            self.assertEqual(result["alternative"], int(audit))
            self.assertEqual(result["uses"], {row: records[audit]["scope"][row]})
            with self.assertRaisesRegex(Stop, "stale firmware"):
                admission(plan, records, IMAGE, 56, "read")
            owner_plan = dict(private(), setup=setup, build=pin["build"], framework=framework,
                              backend=stage-30, source=pin["source"], ports=ports)
            s = owner_example(owner_plan, pin["image_sha256"])
            candidate = dict(case=56, plan=owner_plan, operation="read", sheet=s, expected="complete",
                             image=pin["image_sha256"], schedule=dict(VECTOR, source="ref", workload="schedule"))
            for k in ("sdk", "config_sha256"):
                s["identity"][k] = s["approved"][k] = pin[k]
            select(candidate, records, False)
            for k, wrong in (("sdk", "IDF2"), ("config_sha256", digest(b"other"))):
                s["identity"][k] = s["approved"][k] = wrong
                with self.assertRaisesRegex(Stop, "unreviewed SDK"):
                    select(candidate, records, False)
                s["identity"][k] = s["approved"][k] = pin[k]

    def test_review_only_extended_rows(self):
        for profile, speed, sources in (
                (8, 0, {"31:synthetic-extension/ds28e07.rev7/standard/read", "64:ds28e07.rev7/read"}),
                (8, 1, {"31:synthetic-extension/ds28e07.rev7/overdrive/read", "64:ds28e07.rev7/read",
                        "65:synthetic-extension/ds28e07.rev7/overdrive/read"}),
                (14, 1, {"31:synthetic-extension/ds28e05.rev3/overdrive/read", "64:ds28e05.rev3/read",
                         "65:synthetic-extension/ds28e05.rev3/overdrive/read"}),
                (2, 1, {"31:synthetic-extension/ds2431.a2plus/overdrive/read",
                        "65:synthetic-extension/ds2431.a2plus/overdrive/read"})):
            plan = dict(extension_fixture(fixture(), profile), speed=speed)
            records = synthetic_reviews(plan, IMAGE, 58, "read")
            result = admission(plan, records, IMAGE, 58, "read", synthetic=True)
            self.assertEqual(set(result["uses"]), sources)
            self.assertEqual(set(result["inputs"]), {"36", "54"})
            with self.assertRaisesRegex(Stop, "substituted review"):
                admission(dict(plan, framework="esp-idf"), records, IMAGE, 58, "read")
            with self.assertRaises(Stop):
                admission(plan, records, IMAGE, 56, "read", synthetic=True)

    def test_candidate_image_table(self):
        plan = extension_fixture(fixture())
        records = synthetic_reviews(plan, IMAGE, 58, "read")
        # A reviewed candidate has its own source and image. No changes to
        # the historical producer files or concrete digest in the fixture.
        key = "31:synthetic-extension/ds28e07.rev7/overdrive/read"
        pin = records["36"]["images"][key]
        folder = Path(__file__).resolve().parents[1] / "docs" / "reports"
        with patch.object(Path, "exists", return_value=True), patch.object(
                Path, "read_bytes", return_value=encode({key: pin})):
            _images(folder, records)
        admission(plan, records, IMAGE, 58, "read", synthetic=True)
        for field in ("row_revision", "review_revision"):
            bad = copy.deepcopy(records)
            bad["36"]["images"][key][field] = digest(b"synthetic new candidate")[:40]
            with self.assertRaisesRegex(Stop, "stale firmware"):
                admission(plan, bad, IMAGE, 58, "read", synthetic=True)

    def test_program_needs_exact_alternative_and_integrations(self):
        plan = extension_fixture(fixture(), profile=6)
        records = synthetic_reviews(plan, IMAGE, 58, "program")
        observed = admission(plan, records, IMAGE, 58, "read", synthetic=True)
        written = admission(plan, records, IMAGE, 58, "program", synthetic=True)
        self.assertEqual(observed["row"], "58:synthetic-extension/ds24b33a.rev6/overdrive/read")
        self.assertEqual(written["row"], observed["row"].replace("/read", "/program"))
        self.assertEqual(written["assist"], "continuous")
        for key in ("31:synthetic-extension/ds24b33a.rev6/overdrive/program",
                    "41:ds24b33a.rev6/program", "64:ds24b33a.rev6/program",
                    "65:synthetic-extension/ds24b33a.rev6/overdrive/program", "45:dual-speed"):
            review = "36" if key.startswith("31:") else "54"
            for change in ("missing", "stale", "partial", "duplicate"):
                with self.subTest(key=key, change=change):
                    bad = copy.deepcopy(records)
                    if change == "missing":
                        bad[review]["accepted"].remove(key)
                    elif change == "duplicate":
                        bad[review]["accepted"].append(key)
                    elif change == "partial":
                        bad[key.partition(":")[0]]["status"] = "PARTIAL"
                    else:
                        bad[review]["scope"][key] = digest(b"stale revision")[:40]
                    with self.assertRaises(Stop):
                        admission(plan, bad, IMAGE, 58, "program", synthetic=True)
        for changed in (dict(backend=2), dict(speed=0), dict(setup="other"), dict(profile=4),
                        dict(build="old"), dict(source=digest(b"wrong source")[:40])):
            with self.assertRaises(Stop):
                admission(dict(plan, **changed), records, IMAGE, 58, "program", synthetic=True)

    def test_speed_integration_must_use_reviewed_backend(self):
        plan = extension_fixture(fixture())
        records = synthetic_reviews(plan, IMAGE, 58, "read")
        name = "synthetic-extension/ds28e07.rev7/overdrive/read"
        uses = records["65"]["uses"]["65:" + name]
        uses["32:" + name] = uses.pop("31:" + name)
        with self.assertRaisesRegex(Stop, "wrong backend integration"):
            admission(plan, records, IMAGE, 58, "read", synthetic=True)

    def test_integration_uses_exact_rows(self):
        plan = extension_fixture(fixture())
        records = synthetic_reviews(plan, IMAGE, 58, "read")
        for stage, source in (("64", "42:ds28e07.rev7/read"), ("65", "45:dual-speed"),
                              ("65", "64:ds28e07.rev7/read")):
            with self.subTest(stage=stage, source=source):
                bad = copy.deepcopy(records)
                uses = next(iter(bad[stage]["uses"].values()))
                uses[source] = digest(b"other revision")[:40]
                with self.assertRaisesRegex(Stop, "integration revision"):
                    admission(plan, bad, IMAGE, 58, "read", synthetic=True)
        uses = next(iter(records["65"]["uses"].values()))
        uses["45:overdrive-only"] = uses.pop("45:dual-speed")
        with self.assertRaises(Stop):
            admission(plan, records, IMAGE, 58, "read", synthetic=True)

    def test_unsupported_requests(self):
        plan = extension_fixture(fixture(), profile=6)
        records = synthetic_reviews(plan, IMAGE, 58, "program")
        for operation in ("authenticate", "pulse", "protect", "copy-and-lock", "eprom"):
            with self.assertRaisesRegex(Stop, "invalid case or operation"):
                admission(plan, records, IMAGE, 58, operation, synthetic=True)
        with self.assertRaisesRegex(Stop, "mixed 0Bh"):
            admission(dict(plan, inventory=["0b" + "00"*7, "0b" + "11"*7]), records,
                      IMAGE, 58, "program", synthetic=True)
        for profile in (9, 16, 17, 18):
            selection = dict(extension_fixture(fixture(), profile), speed=0)
            rows = synthetic_reviews(selection, IMAGE, 58, "program")
            with self.assertRaisesRegex(Stop, "missing maximum programming current"):
                admission(selection, rows, IMAGE, 58, "program", synthetic=True)
            with self.assertRaisesRegex(Stop, "invalid case or operation"):
                admission(selection, rows, IMAGE, 58, "hard-reset", synthetic=True)
        standard = dict(extension_fixture(fixture()), speed=0)
        rows = synthetic_reviews(standard, IMAGE, 58, "program")
        with self.assertRaisesRegex(Stop, "hold-off"):
            admission(standard, rows, IMAGE, 58, "program", synthetic=True)

    def test_independent_shutdown(self):
        plan = fixture()
        rows = synthetic_reviews(plan, IMAGE, 57, "program")
        key = "31:synthetic/ds2431.a2plus/standard/program"
        with self.assertRaisesRegex(Stop, "unaccepted"):
            read_only = copy.deepcopy(rows)
            read_only["36"]["accepted"].remove(key)
            admission(plan, read_only, IMAGE, 57, "program", synthetic=True)
        for flag in ("autonomous", "final_slot", "independent_clock", "conditional"):
            changed = copy.deepcopy(rows)
            changed["36"]["images"][key]["power"][flag] = False
            with self.assertRaisesRegex(Stop, "power verdict"):
                admission(plan, changed, IMAGE, 57, "program", synthetic=True)
        fast = extension_fixture(plan, profile=6)
        changed = synthetic_reviews(fast, IMAGE, 58, "program")
        key = "31:synthetic-extension/ds24b33a.rev6/overdrive/program"
        changed["36"]["images"][key]["power"]["assist"] = "switched"
        with self.assertRaisesRegex(Stop, "handoff"):
            admission(fast, changed, IMAGE, 58, "program", synthetic=True)

    def test_extended_integrity(self):
        # DS28E07 Rev 7 has the same two independent ordinary acquisitions
        # per 8-byte row. Check the existing paired-read result contract.
        plan = dict(extension_fixture(fixture()), speed=0)
        rows = synthetic_reviews(plan, IMAGE, 58, "read")
        admission(plan, rows, IMAGE, 58, "read", synthetic=True)
        data = bytes(range(8))
        observed = dict(EMPTY, requested=[0, 8], exposed=[0, 8], tx=28, rx=16,
                        acquisitions=2, reads=1, bytes=8, corroborated_bytes=8,
                        steps=1, rounds=1, release=OK, step_evidence=[[1, 100000, 28, 16, 2, 0]],
                        data=data.hex(), elapsed_us=100000)
        self.assertEqual(read_result(observed, "read", data, 8, 0, 8), [0])
        for bad in (dict(acquisitions=1), dict(data=(data[:-1] + b"\x00").hex()),
                    dict(step_evidence=[[1, 100000, 28, 16, 1, 0]])):
            with self.assertRaises(Stop):
                read_result(dict(observed, **bad), "read", data, 8, 0, 8)


if __name__ == "__main__":
    unittest.main()
