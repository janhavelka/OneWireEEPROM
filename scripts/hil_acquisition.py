"""Private conversion records, aligned with the stage 33 submission clock."""

from hil_capture import record
from hil_io import digest, frozen_call
from hil_plan import admit
from hil_protocol import check, decode, encode, uint
from hil_worksheet import label


# Counters for exercising comparisons on a fake clock only. No board rating.
VECTOR = dict(source="synthetic", workload="synthetic", period_us=1000, samples=3,
              start_us=50, quiet_us=20, deadline_us=500, latency_us=300,
              jitter_us=10, error_us=1, noise_uv=50, deviation_uv=10, error_uv=1)
INTERVALS = ("wire", "mask", "bridge")


def validate_schedule(schedule, synthetic):
    """Return the earliest possible end (including uncertainty) of a loaded set."""
    s = schedule
    admit(isinstance(s, dict) and s.keys() == VECTOR.keys(), "conversion fields")
    if synthetic:
        admit(encode(s) == encode(VECTOR), "changed fake schedule")
    else:
        admit(label(s["source"]) and label(s["workload"]), "missing conversion basis")
    admit(all(uint(s[k], 0xffffffff, 1) for k in s.keys() - {"source", "workload"})
          and 2 <= s["samples"] <= 128 and s["start_us"] >= s["error_us"]
          and s["start_us"] + s["deadline_us"] <= s["period_us"]
          and s["jitter_us"] >= 4 * s["error_us"]
          and min(s["noise_uv"], s["deviation_uv"]) >= 2 * s["error_uv"]
          # A loaded sample needs positive wire time after four two-endpoint
          # allowances for quiet, wire width, final separation and latency.
          and s["quiet_us"] + 8 * s["error_us"] < s["latency_us"] <= s["deadline_us"],
          "conversion schedule")
    # Put the required wire interval first. Later samples can be shorter by
    # at most the permitted latency spread and still have to stay distinct.
    error, jitter = s["error_us"], s["jitter_us"]
    occupied = s["quiet_us"] + 6 * error + 1
    shortest = max(s["quiet_us"] + 2 * error, occupied - (jitter - 4 * error))
    start = error
    for i in range(s["samples"]):
        due = i * s["period_us"] + s["start_us"]
        end = max(start, due - jitter + error) + (shortest if i else occupied)
        start = end + 2 * error
    return end + error


def conversion_fixture(binding):
    """Independent vectors with idle and loaded readings on the same schedule."""
    loaded = binding["operation"] is not None
    samples = []
    for i in range(3):
        start = i * 1000 + 50
        samples.append(dict(start_us=start, end_us=start + (250 if loaded else 200),
                            value_uv=104 if loaded else 100,
                            wire=[[start + 30, start + 220]] if loaded else [],
                            mask=[[start + 40, start + 60]] if loaded else [], bridge=[]))
    return dict(binding=digest(encode(binding)), samples=samples, missed=0, simulated=True)


def evaluate(schedule, binding, sample, baseline=None):
    """Times are relative to submission, or idle trigger for the baseline."""
    s = schedule
    if isinstance(sample, dict) and sample.get("simulated") is True:
        sample = {k: v for k, v in sample.items() if k != "simulated"}
    check(isinstance(sample, dict) and set(sample) == {"binding", "samples", "missed"}
          and sample["binding"] == digest(encode(binding)) and uint(sample["missed"], 0)
          and isinstance(sample["samples"], list) and len(sample["samples"]) == s["samples"],
          "missing or stale conversions")
    error = s["error_us"]
    times, values = [], []
    overlap = dict.fromkeys(INTERVALS, 0)
    op = binding["operation"]
    previous_end = None
    for i, row in enumerate(sample["samples"]):
        check(set(row) == {"start_us", "end_us", "value_uv", *INTERVALS}, "conversion fields")
        begin, end, value = row["start_us"], row["end_us"], row["value_uv"]
        due = i * s["period_us"] + s["start_us"]
        check(uint(begin, minimum=error) and uint(end) and type(value) is int and abs(value) < 1 << 32
              and (previous_end is None or previous_end + 2 * error <= begin)
              and abs(begin - due) + error <= s["jitter_us"]
              and s["quiet_us"] + 2 * error <= end - begin <= s["latency_us"] - 2 * error
              and end + error <= due + s["deadline_us"], "conversion timing", "failed")
        previous_end = end
        if op:
            check(end + error <= op["received_us"] - op["submitted_us"], "uncorrelated conversion")
        for key in INTERVALS:
            last = begin + s["quiet_us"] + 2 * error
            check(isinstance(row[key], list) and len(row[key]) <= 16, "occupancy count")
            for left, right in row[key]:
                check(uint(left) and uint(right) and last <= left and
                      left + 2 * error < right <= end - 2 * error,
                      "quiet window or occupancy", "failed")
                overlap[key] += right - left - 2 * error
                last = right + 2 * error
        if baseline:
            check(abs(value - baseline[i]) + 2 * s["error_uv"] <= s["deviation_uv"],
                  "sample disturbance", "failed")
        values.append(value)
        times.append(end - begin)
    check(bool(overlap["wire"]) == bool(op) and
          max(times) - min(times) + 4 * error <= s["jitter_us"]
          and max(values) - min(values) + 2 * s["error_uv"] <= s["noise_uv"],
          "conversion overlap, jitter or noise", "failed")
    return values, overlap


class Measurements:
    """One baseline and one correlated conversion record per wire operation."""

    def __init__(self, path, scope, schedule, instrument=None, checkpoint=None, files=None):
        self.files = files
        self.path, self.scope, self.schedule = path / "conversion", scope, schedule
        self.instrument, self.checkpoint = instrument, checkpoint
        self.cleanup_failed = False
        self.results = {}
        self.baseline = None

    def begin(self):
        self.path.mkdir()
        self.measure(None, False)
        if self.checkpoint:
            self.checkpoint("armed")

    def measure(self, op, replay):
        if replay and self.baseline is None and op:
            self.measure(None, True)
        binding = dict(scope=self.scope, operation=op, schedule=self.schedule)
        data = None
        if not replay:
            data = (frozen_call(self.instrument, "conversion", binding)
                    if self.instrument else conversion_fixture(binding))
        name = str(op["sequence"] if op else 0) + ".json"
        raw = record(self.path / name, data, replay, self.files)
        sample = decode(raw)
        if self.files:
            check(sample.get("simulated", False) is self.files.simulated, "conversion origin")
        values, overlap = evaluate(self.schedule, binding, sample, self.baseline)
        if not op:
            self.baseline = values
        self.results[name] = dict(sha256=digest(raw), overlap_us=overlap)

    def finish(self, operations):
        check(len(self.results) == len(operations) + 1 and
              set(self.results) == {p.name for p in self.path.iterdir()}, "conversion inventory")
        return digest(encode(self.results))
