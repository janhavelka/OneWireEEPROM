#!/usr/bin/env python3
"""Replay the compiled fake-only console and check correlated JSON records."""

import argparse
import json
from pathlib import Path
import subprocess


def run(executable, lines, *args):
    return subprocess.run([str(executable), *args], input="\n".join(lines) + "\n",
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                          timeout=15, check=True).stdout


def records(transcript, sequences):
    if "\x1b" in transcript:
        raise ValueError("ANSI in machine output")
    rows = [json.loads(line) for line in transcript.splitlines()]
    if sorted(row["sequence"] for row in rows) != sequences:
        raise ValueError(f"wrong terminal record IDs: {[row['sequence'] for row in rows]}")
    if any((row["protocol"], row["boot"], row["session"]) != (1, 21, 1) for row in rows):
        raise ValueError("uncorrelated console response")
    return {row["sequence"]: row for row in rows}


def check(executable):
    startup = ["1 0 1 version", "1 1 2 select 0 2d01020304050657", "1 1 3 init"]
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
    if (rows[1]["ports"] != [[0, 1, 0, 15], [1, 1, 0, 15]] or
            {tuple(profile[:2]) for profile in rows[1]["profiles"]} != {(1, 0), (2, 0), (3, 0), (4, 0)}):
        raise ValueError("unexpected compiled profile or route capabilities")
    if len(rows[4]["observations"]) != 2 or rows[5]["data"] != "0708" or rows[5]["acquisitions"] != 4:
        raise ValueError("wrong discovery or split acquisition")
    if rows[7]["crc32"] != "24650d57" or rows[7]["corroborated_bytes"] != 128 or rows[7]["acquisitions"] != 32:
        raise ValueError("incomplete selftest evidence")
    if rows[9]["status"] != "InvalidArgument" or rows[10]["status"] != "Protected" or rows[11]["telemetry"][3]:
        raise ValueError("read-only replay admitted a mutation")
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
    args = parser.parse_args()
    check(args.executable.resolve())
