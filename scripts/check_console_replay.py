#!/usr/bin/env python3
"""Replay the compiled fake-only console and check correlated JSON records."""

import argparse
from pathlib import Path
import subprocess

from check_promptset import workspace
from hil_campaign import execute
from hil_io import Native
from hil_plan import OBSERVATION_FIXTURES, OPTIONAL_PROFILES, fixture
from hil_protocol import BASE_FIELDS, EMPTY, TARGET, check_trace, correlated, exact, negotiate, terminal


def run(executable, lines, *args):
    return subprocess.run([str(executable), *args], input=("\n".join(lines) + "\n").encode("ascii"),
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          timeout=15, check=True).stdout.decode("ascii")


def records(transcript, sequences):
    lines = transcript.encode("ascii").splitlines(keepends=True)
    if len(lines) != len(sequences):
        raise ValueError("incomplete terminal record")
    identity = dict(build="native-fake", version="0.1.0-dev.1", source="1" * 40, boot=21, session=1)
    return {seq: correlated(line, identity, seq) for line, seq in zip(lines, sequences)}


def check_observations(executable, selection):
    """Check original DS24B33 and each supported optional owner independently."""
    check_owner(executable, selection, "page")
    for profile, *_ in selection["profiles"]:
        if profile in OBSERVATION_FIXTURES:
            check_owner(executable, selection, OBSERVATION_FIXTURES[profile])


def check_owner(executable, selection, fixture_name):
    plan = fixture(fixture_name)
    profile = plan["profile"]
    family = next(ids for ids in ((1, 2, 3, 8, 24), (4, 6, 9), (10, 25), (11, 12, 17)) if profile in ids)
    eligible = {4: ("read", "update"), 10: ("read", "lock")}.get(profile, ("read",))
    if profile in (8, 11, 12, 24):
        eligible = ("read", "protection", "lock")
    refused = [f"read {profile} 1 1 0 1", f"read {profile} 0 2 0 1"]
    if profile in (11, 12):
        refused.extend((f"selftest {profile} 0 1", f"stress {profile} 0 1 0 1 1 100"))
    for sibling in family:
        if sibling != profile:
            refused.append(f"read {sibling} 0 1 0 1")
        if sibling != profile or "update" not in eligible:
            refused.append(f"update {sibling} 0 1 19 1 1 1")
        for query in ("protection", "lock"):
            if sibling != profile or query not in eligible:
                refused.append(f"{query} {sibling} 0 1")
            else:
                refused.extend((f"{query} {profile} 1 1", f"{query} {profile} 0 2"))
    plan.update({key: selection[key] for key in ("version", "source", "profiles")})
    io = Native(executable)
    io.open(plan)
    try:
        topics = ["help lock", "help read", "help protection", "help update"]
        if profile in (11, 12):
            topics.extend(("help selftest", "help stress"))
        for sequence, line in enumerate(("version", "select 1 " + plan["rom"], *topics, *refused), 1):
            frame = f"1 {int(sequence != 1)} {sequence} {line}\n".encode("ascii")
            (raw,), trace = io.exchange(frame, plan["timeout_us"])
            command = line.split()[0]
            row = terminal(raw, plan, sequence, command)
            ok = command in ("version", "select", "help")
            exact(row, status="Ok" if ok else "UnsupportedProfile", tx=0, rx=0)
            check_trace(trace, plan)
            if command == "version":
                negotiate(row, plan)
            elif command == "help":
                (entry,) = row["commands"]
                name = line.split()[1]
                if entry[0] != name or entry[-1] != int(name in eligible):
                    raise ValueError(f"wrong {fixture_name} eligibility for {name}")
            else:
                exact(row, **{key: plan[key] for key in TARGET})
                if not ok:
                    if row.keys() != BASE_FIELDS:
                        raise ValueError(f"unexpected fields on refused {line}")
                    exact(row, **dict(EMPTY, primary=["UnsupportedProfile", 0]))
    finally:
        io.close()
    if profile == 4:
        return  # The baseline campaign has its own full replay.
    with workspace(executable.parent) as temp:
        directory = temp / "observation"
        result = execute(plan, directory, Native(executable))
        exact(result, outcome="complete", live_pass=False)
        exact(execute(plan, directory, replay=True), **dict(result, mode="replay"))


def check(executable, optional=()):
    startup = ["1 0 1 version", "1 1 2 select 0 2d01020304050657", "1 1 3 init"]
    diagnostics = records(run(executable, [
        *startup, "1 1 4 probe 2301020304050628", "1 1 5 page 127", "1 1 6 stats",
        "1 1 7 timeout 19999", "1 1 8 select 0 2d01020304050657", "1 1 9 timeout",
        "1 1 10 init", "1 1 11 read 2 0 1 0 1", "1 1 12 job take 11", "1 1 13 stats",
        "1 1 14 stats reset", "1 1 15 stats", "1 1 16 status",
    ]), list(range(1, 17)))
    if (any(r["status"] != "Ok" for r in diagnostics.values()) or diagnostics[4]["target_responded"] != 1
            or diagnostics[5]["page"] != [120, 7, 1] or diagnostics[6]["telemetry"][1] != 2
            or diagnostics[9]["callback_us"] != 19999 or diagnostics[9]["deadline_us"] != 120000000
            or diagnostics[13]["jobs"] != [1, 0, 1] or diagnostics[15]["jobs"] != [0, 0, 0]
            or diagnostics[15]["telemetry"] != [0] * 8 or diagnostics[16]["health_success"] != 2):
        raise ValueError("wrong probe, geometry, timeout or statistics baseline")
    # Preserve malformed CRs across the Windows process boundary.
    damaged = [*startup, "1 1 4 write 2 0 1 19 1 1 1\r\r", "1 1 5 diag"]
    diag = records(run(executable, damaged, "--fake-plan", "update", "4"), [1, 2, 3, 5])[5]
    if diag["rejected_lines"] != 1 or diag["telemetry"][3]:
        raise ValueError("malformed CR framing reached an authorized write")
    transcript = run(executable, [
        *startup,
        "1 1 4 discover 0",
        "1 1 5 read 2 0 1 7 2",
        "1 1 6 job take 5",
        "1 1 7 selftest 2 0 1",
        "1 1 8 job take 7",
        "1 1 9 lock 2 0 1 1",
        "1 1 10 write 2 0 1 19 1 1 1",
        "1 1 11 xfer_stats",
    ])
    rows = records(transcript, list(range(1, 12)))
    if rows[1]["version"] != "0.1.0-dev.1" or rows[1]["source"] != "1" * 40:
        raise ValueError("wrong injected build identity")
    expected = fixture()
    by_id = {row[0]: row for row in OPTIONAL_PROFILES.values()}
    if any(number not in by_id for number in optional):
        raise ValueError("unknown optional profile")
    expected["profiles"].extend(by_id[number] for number in optional)
    negotiate(rows[1], expected)
    check_observations(executable, expected)
    if len(rows[4]["observations"]) != 2 or rows[5]["data"] != "0708" or rows[5]["acquisitions"] != 4:
        raise ValueError("wrong discovery or split acquisition")
    if (rows[7]["crc32"] != "24650d57" or rows[7]["corroborated_bytes"] != 128 or
            rows[7]["acquisitions"] != 32 or rows[7]["health_success_percent"] != 100):
        raise ValueError("incomplete selftest evidence")
    if rows[9]["status"] != "InvalidArgument" or rows[10]["status"] != "Protected" or rows[11]["telemetry"][3]:
        raise ValueError("read-only replay admitted a mutation")
    paced = records(run(executable, [
        *startup, "1 1 4 watch 2 0 1 0 1 2 300000", "1 1 5 job take 4", "1 1 6 last",
        "1 1 7 xfer_stats", "1 1 8 diag", "1 1 9 select 1 2301020304050628",
        "1 1 10 init", "1 1 11 text 4 0 1 0 512",
    ]), list(range(1, 12)))
    if paced[4]["rounds"] != 2 or paced[4]["elapsed_us"] < 300000 or paced[6]["result_sequence"] != 4:
        raise ValueError("missing paced result")
    if (paced[7]["telemetry"] != paced[8]["telemetry"] or
            paced[7]["telemetry"][:7] != [2, 9, 4, 0, 57, 32, 0]):
        raise ValueError("physical counts changed during passive diagnostics")
    if paced[11]["text"] != "".join(map(chr, range(256))) * 2:
        raise ValueError("escaped output did not preserve the complete image")
    preview = records(run(executable, [
        *startup, "1 1 4 preview write", "1 1 5 xfer_stats", "1 1 6 write 2 0 1 19 1 1 1",
        "1 1 7 xfer_stats",
    ], "--fake-plan", "update", "6"), list(range(1, 8)))
    if (preview[4]["plan"] != [[3, 0, 1], [2, 0, 1]] or preview[5]["telemetry"][3] or
            preview[6]["confirmed"] != 1 or preview[7]["telemetry"][3] != 1 or
            preview[7]["telemetry"][4] - preview[5]["telemetry"][4] != preview[6]["tx"]):
        raise ValueError("preview or completed authorization byte counted incorrectly")
    for command, copies, skipped in (
        ("scratch", 1, 0), ("fill", 1, 0), ("typed_demo", 1, 0), ("rw_suite", 3, 8),
        ("xfer_demo", 2, 0), ("stress_mix", 2, 8), ("randbench", 2, 0),
    ):
        approved = records(run(executable, [
            *startup, f"1 1 4 {command} 2 0 1 19 1 1 1",
            "1 1 5 read 2 0 1 0 1", "1 1 6 job take 999", "1 1 7 job take 4",
            "1 1 8 job take 4", f"1 1 9 {command} 2 0 1 19 1 1 1",
        ], "--fake-plan", command, "4"), list(range(1, 10)))
        result = approved[4]
        if command == "stress_mix":
            steps = result["step_evidence"]
            if ([s[0] for s in steps] != [0, 3, 2, 5, 3, 3, 2] or result["probes"] != 1 or
                    steps[3][1] <= 0 or steps[3][2:] != [1, 0, 0, 0] or result["tx"] != 383):
                raise ValueError("missing independent mixed probe")
        if (result["status"], result["confirmed"], result["skipped"], result["backup_retained"]) != (
            "Ok", copies, skipped, 1
        ):
            raise ValueError(f"{command} lost authorized plan evidence")
        if [approved[i]["status"] for i in range(5, 10)] != [
            "Busy", "StaleBinding", "Ok", "StaleBinding", "Protected"
        ]:
            raise ValueError(f"{command} did not retain the result or retire the authority")
    if "\x1b" in run(executable, ["help"], "--plain") or "\x1b[36m" not in run(executable, ["?"], "--ansi"):
        raise ValueError("wrong human output styles")
    if "native-fake 0.1.0-dev.1 " + "1" * 40 not in run(executable, ["ver"], "--plain"):
        raise ValueError("missing plain build identity")
    print("PASS: native replay, identity, read and authorized fake mutation transcripts", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--profile", type=int, action="append", default=[],
                        help="exact ID of each enabled optional profile, in registry order")
    args = parser.parse_args()
    check(args.executable.resolve(), args.profile)
