#!/usr/bin/env python3
"""Offline regression suite. No serial library, device search or live fallback."""

import argparse
from copy import deepcopy
from io import BytesIO
from pathlib import Path
import random
import subprocess
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from check_promptset import workspace
from hil_campaign import EXIT, Runner, execute
from hil_io import FakeClock, Journal, Live, Native, sync
from hil_plan import IDENTITY, TARGET, fixture
from hil_protocol import (CHANGES, FRAME, MAX_ID, Stop, decode, encode, exact, minimum_wire_us,
                          negotiate, terminal)

TIMEOUT = 2500000
# The separate CLI process always validates its own baseline selection.
CLI_PROFILES = fixture()["profiles"]


def programming(name="row", command="scratch", *, equal=False, crossing=False):
    p = fixture(name)
    width = p["unit"]
    size = 2 * width if crossing else width
    before = bytes.fromhex(p["baseline"])[:size]
    after = bytearray(before)
    offset = width - 1
    data = before[offset:] if equal else (b"\xa5\x5a" if crossing else b"\xa5")
    after[offset:offset + len(data)] = data
    steps = [dict(command=command, offset=offset, data=data.hex(), expected=before.hex()),
             dict(command="restore", offset=0, data=before.hex(), expected=after.hex())]
    p.update(mode="program", operations=10)
    p["maintenance"] = dict(ref="scratch-A", ticket=19, restore_ref="restore-B", soak_ref=None,
                            binding={k: p[k] for k in (*IDENTITY, *TARGET, "endpoint", "setup")},
                            region=[0, size], backup=before.hex(), steps=steps,
                            cycles={str(n): 4 if width == 32 else 2 for n in range(0, size, width)})
    return p


def timeout_program(name):
    p = programming(name, "fill")
    p["mode"] = "program-timeouts"
    grant = p["maintenance"]
    grant.update(steps=[], cycles={"0": 6 if p["unit"] == 32 else 4})
    before = grant["backup"]
    binding = grant["binding"].copy()
    for i, timeout in enumerate((100000000, 110000000, 120000000)):
        for key in ("connection", "configuration", "epoch"):
            binding[key] += 1
        data = bytes([160 + i] * p["unit"]).hex()
        grant["steps"].append(dict(command="fill", offset=0, data=data, expected=before,
                                   deadline_us=timeout, binding=binding.copy(), ref=f"fill-{i}"))
        before = data
    return p


class Instrumented(Native):
    """Faults behind the compiled console. Retain the actual frames even on reply loss."""

    def __init__(self, fault="", when=1):
        super().__init__(EXE)
        self.fault, self.when = fault, when
        self.frames, self.traces, self.rows = [], [], []
        self.steps = 0

    def open(self, plan):
        self.target = f"{plan['port']} {plan['profile']}"
        super().open(plan)

    def current(self, plan, command, step):
        if self.fault == "revoke" and command == "restore":
            return False
        if self.fault == "cancel" and command == "crc":
            return False
        return True

    def exchange(self, frame, timeout, setup=b""):
        line = frame.decode().strip().split(" ", 3)[-1]
        self.frames.append(line)
        stepping = line.startswith("job step ")
        self.steps += int(stepping)
        inject = stepping and self.steps == self.when
        if inject and self.fault.startswith("change"):
            setup = f"@{self.fault.split()[0]} {self.target} {self.fault.split()[1]}\n".encode()
        elif ((self.fault == "loss" and line == "heap" and self.frames.count("heap") == self.when) or
              (self.fault == "flip" and line.startswith("crc ")) or
              (self.fault == "absent" and line == "init") or
              (inject and self.fault == "expire")):
            setup = f"@{self.fault} {self.target}\n".encode()
        elif self.fault in ("interrupt", "disconnect") and setup:
            setup += f"@{self.fault} {self.target}\n".encode()
        replies, trace = super().exchange(frame, timeout, setup)
        self.traces.append(trace)
        self.rows.extend(decode(raw) for raw in replies)
        if inject and self.fault == "lost":
            raise TimeoutError()
        if inject and self.fault == "reboot":
            replies[-1] = encode(dict(self.rows[-1], boot=22)) + b"\n"
        if line.startswith("crc ") and self.fault == "break":
            raise KeyboardInterrupt()
        return replies, trace


class Script:
    """Recorded protocol bytes, deliberately independent of the process boundary."""

    def __init__(self, directory):
        self.events = [decode(line) for line in (directory / "private.jsonl").read_bytes().splitlines()]
        self.replies = [e for e in self.events if "raw" in e]

    def row(self, command, index=0):
        return [event for event in self.replies
                if event["raw"] and decode(event["raw"][0].encode())["command"] == command][index]

    def change(self, command, index=0, **changes):
        event = self.row(command, index)
        r = decode(event["raw"][0].encode())
        r.update(changes)
        event["raw"][0] = encode(r).decode() + "\n"


class Synthetic(Native):
    def __init__(self, script):
        super().__init__(None)
        self.replies = iter(script.replies)
        self.sent = []

    def open(self, plan):
        pass

    def exchange(self, frame, timeout, setup=b""):
        self.sent.append(frame)
        event = next(self.replies)
        self.clock.us += event["received"] - event["submitted"]
        return [s.encode() for s in event["raw"]], event["trace"]


class TimedEndpoint:
    """Scripted owner and byte endpoint with independent host and device clocks."""

    def __init__(self, script, plan):
        self.clock = FakeClock()
        self.plan, self.rows = plan, script.replies
        self.sent = []
        self.before_send = True
        self.delay_at = None
        self.before = self.after = 0
        self.duration = 2000000

    def verify_image(self, plan):
        return True

    def current(self, plan, command, step):
        return True

    def modem_policy(self, plan):
        return False, False

    def configure(self, port, dtr, rts):
        pass

    def open(self):
        pass

    def close(self):
        pass

    def clean(self):
        if self.before_send and len(self.sent) == self.delay_at:
            self.clock.us += self.before
        elif not self.before_send and len(self.sent) - 1 == self.delay_at:
            self.clock.us += self.after
        self.before_send = not self.before_send
        return True

    def write(self, data, timeout):
        self.sent.append((data, self.clock.us, timeout))
        return len(data)

    def readline(self, limit, timeout):
        self.clock.us += self.duration
        raw = self.rows[len(self.sent) - 1]["raw"][0]
        return raw.replace("native-fake", self.plan["build"]).rstrip().encode() + b"\n"


class MutationEndpoint(TimedEndpoint):
    """Deliver the compiled job terminal directly, without native manual stepping."""

    reserved = 0
    fault = ""

    def reserve(self, plan, sequence, step):
        self.reserved += 1
        if self.fault == "reserve":
            self.clock.us += TIMEOUT + 1
        return True

    def clean(self):
        if self.reserved and not self.before_send:
            if self.fault == "loss":
                return False
            if self.fault == "exception":
                raise OSError()
            if self.fault == "trailing":
                self.clock.us += 1
        return super().clean()

    def write(self, data, timeout):
        size = super().write(data, timeout)
        if self.reserved and self.fault == "write":
            self.clock.us += timeout
        return size

    def readline(self, limit, timeout):
        if not self.reserved:
            return super().readline(limit, timeout)
        self.clock.us += timeout + int(self.fault == "late")
        if self.fault == "timeout":
            raise TimeoutError()
        raw = next(e["raw"][1] for e in self.rows if len(e["raw"]) == 2)
        terminal = dict(decode(raw.encode()), build=self.plan["build"], sequence=len(self.sent))
        self.reply = encode(terminal) + b"\n" if self.fault != "oversize" else b"\xff" * limit
        if self.fault == "empty":
            self.reply = b""
        return self.reply


class Campaign(unittest.TestCase):
    recordings = {}

    def setUp(self):
        self.temp = workspace(EXE.parent)
        self.root = self.temp.__enter__()
        self.addCleanup(self.temp.__exit__, None, None, None)
        self.n = 0

    def run_plan(self, p, io=None, expected="complete"):
        self.n += 1
        self.directory = self.root / str(self.n)
        self.io = io or Instrumented()
        result = execute(p, self.directory, self.io)
        self.assertEqual(result["outcome"], expected,
                         (result["reason"], result.get("timing", [])[-2:], p["fixture"]))
        self.assertFalse(result["live_pass"])
        return result

    def recording(self, plan):
        # Only scripted fault tests share clean input. Each mutates a private copy.
        key = encode(plan)
        if key not in self.recordings:
            self.run_plan(plan)
            self.recordings[key] = Script(self.directory)
        return deepcopy(self.recordings[key])

    def rejected(self, p):
        io = Instrumented()
        self.run_plan(p, io, "rejected")
        self.assertIsNone(io.process)
        self.assertFalse(io.frames)

    def test_routes_bench_sweep_and_soak(self):
        for name in ("row", "page", "shared"):
            for mode in ("soak", "procedures", "observe"):
                p = dict(fixture(name), mode=mode)
                result = self.run_plan(p)
                self.assertEqual(result["samples"], 3 if mode == "soak" else 0)
                self.assertTrue(all(not any(t[4:7]) for t in self.io.traces))
                self.assertTrue(all(not (r["edits"] or r["restores"]) for r in self.io.rows))
                self.assertTrue(result["slowest"])
                if mode == "soak":
                    self.assertGreaterEqual(result["elapsed_us"], p["duration_us"])
                    self.assertFalse(any(t[7] for t in self.io.traces))
                if mode == "procedures":
                    self.assertEqual([x for x in self.io.frames if x.startswith("set ")],
                                     [f"set {n}000000 512 3" for n in (100, 110, 120)])
                public = (self.directory / "summary.md").read_text(encoding="utf-8")
                for private in (p["rom"], p["source"], p["grant"], p["setup"], p["baseline"]):
                    self.assertNotIn(private, public)
                replay = execute(p, self.directory, replay=True)
                self.assertEqual(replay, dict(result, mode="replay"))

    def test_program_timeout_sweep(self):
        for name in ("row", "page", "shared"):
            p = timeout_program(name)
            result = self.run_plan(p)
            self.assertEqual(result["debits"], {"0": 3})
            fills = [r for r in self.io.rows if r["command"] == "fill"]
            self.assertEqual([(r["connection"], r["configuration"], r["epoch"], r["verified"],
                               r["confirmed"]) for r in fills], [(i, i, i, p["unit"], 1) for i in (2, 3, 4)])
            self.assertEqual([x for x in self.io.frames if x.startswith("set ")],
                             [f"set {n}000000 512 3" for n in (100, 110, 120)])
            self.assertEqual(sum(x.startswith("verify ") for x in self.io.frames), 3)
            self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))
            r = self.run_plan(p, Instrumented("lost", 2), "inconclusive")
            self.assertEqual(r["debits"], {"0": 2})
            self.assertEqual(self.io.steps, 2)
            self.assertFalse(any(x.startswith("restore ") for x in self.io.frames))
            self.assertTrue(self.io.frames[-1].startswith("job step "))
            for key, value in (("binding", p["maintenance"]["binding"]), ("ref", "fill-0"),
                               ("deadline_us", 1), ("data", "a1"), ("command", "restore")):
                bad = deepcopy(p)
                bad["maintenance"]["steps"][1][key] = value
                self.rejected(bad)
            for key, value in (("backup", ""), ("cycles", {"0": 3}), ("region", [1, p["unit"]])):
                bad = deepcopy(p)
                bad["maintenance"][key] = value
                self.rejected(bad)
            self.rejected(dict(p, timeout_us=4999))
            self.rejected(dict(p, mode="procedures"))

    def test_copy_history_boundary(self):
        for name in ("row", "page"):
            p = programming(name, "update")
            p.update(total_us=1000000000, byte_cap=262144, storage_cap=16 << 20)
            grant = p["maintenance"]
            before = bytearray.fromhex(grant["backup"])
            grant.update(steps=[], cycles={"0": 35})
            for value in range(128, 160):
                grant["steps"].append(dict(command="update", offset=0, data=f"{value:02x}", expected=before.hex()))
                before[0] = value
            self.run_plan(p)
            rows = [r for r in self.io.rows if r["command"] == "update"]
            self.assertEqual(len(rows), 32)
            for n in (16, 17, 32):
                self.assertEqual((rows[n-1]["confirmed"], rows[n-1]["verified"]), (1, 1))

    def test_conditional_crossing_restore_and_equality(self):
        for name in ("row", "page", "shared"):
            for equal, crossing in ((False, True), (True, False)):
                p = programming(name, equal=equal, crossing=crossing)
                result = self.run_plan(p)
                copies = 0 if equal else 4
                self.assertEqual(sum(t[5] for t in self.io.traces), copies)
                self.assertEqual(sum(result["debits"].values()), copies)
                self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))
                self.assertEqual((self.directory / "backup.bin").read_bytes().hex(), p["baseline"])
                if crossing:
                    first = next(event["pending"]["step"] for event in Script(self.directory).events
                                 if event.get("pending"))
                    self.assertEqual(first["exposure"], [0, p["unit"] * 2])
                    self.assertEqual(first["request"], [p["unit"] - 1, 2])

    def test_authorized_diagnostics(self):
        for name in ("row", "page"):
            for command in CHANGES[:-1]:
                result = self.run_plan(programming(name, command))
                self.assertEqual(result["debits"], {"0": 2})
                self.assertEqual([r["command"] for r in self.io.rows if r["confirmed"]], [command, "restore"])
            mixed = Instrumented("interrupt")
            self.run_plan(programming(name, "stress_mix"), mixed, "inconclusive")
            self.assertEqual((mixed.rows[-1]["probes"], mixed.rows[-1]["possible"]), (1, 1))
            self.assertEqual(mixed.steps, 2)
            result = self.run_plan(programming(name, "update", equal=True))
            self.assertEqual(result["debits"], {"0": 0})
            self.assertFalse(any(t[4] or t[5] for t in self.io.traces))

    def test_maintenance_spellings_and_polling(self):
        # Compare actual terminal records and callback effects without Runner.
        # Pin the aliases independently so deleting one from help also fails.
        aliases = dict(update="write write-page writebyte wverify uverify", fill="fill_verify fillverify",
                       scratch="scratch_test", typed_demo="typed", rw_suite="write_verify",
                       xfer_demo="transfer_demo", stress_mix="mixed", randbench="benchmark",
                       restore="restore_backup")
        p = fixture()
        original, changed = "2021222324252627", "20212223242526a5"
        canonical = {}

        def compare(command, automatic):
            # One fresh fake per command, including its aliases and restores.
            io = Native(EXE)
            io.open(p)
            seq = 0

            def send(line, setup=b""):
                nonlocal seq
                seq += 1
                return io.exchange(f"1 {int(seq != 1)} {seq} {line}\n".encode(), TIMEOUT, setup)

            def immediate(line):
                (raw,), trace = send(line)
                self.assertFalse(any(trace[4:8]))
                row = terminal(raw, p, seq, line.split()[0])
                self.assertEqual(row["status"], "Ok")
                return row

            def edit(name, spelling):
                restore = name == "restore"
                request = seq + 1
                before, after = (changed, original) if restore else (original, changed)
                grant = f"@grant 0 2 {name} {request} 39 {before} {after[-2:]}\n".encode()
                replies, trace = send(f"{spelling} 2 0 1 19 1 1 1", grant)
                if not automatic:
                    self.assertEqual(replies, [])
                    self.assertEqual(trace[:8], [2] + [0] * 7)  # Acquire and route only.
                    if name == "stress_mix":
                        (ack,), probe = send(f"job step {request}")
                        exact(terminal(ack, p, seq, "job"), status="Ok", tx=0, rx=0)
                        self.assertEqual(probe[:9], [66, 1, 64, 1, 0, 0, 0, 0, 0])
                    (ack, raw), trace = send(f"job step {request}")
                    exact(terminal(ack, p, seq, "job"), status="Ok", tx=0, rx=0)
                    trace[0] += 2
                else:
                    (raw,) = replies
                row = terminal(raw, p, request, name)
                mixed = int(name == "stress_mix")
                action = 4 if restore else 3
                if mixed:
                    exact(row, probes=1)
                    self.assertEqual(row["step_evidence"][0], [5, 16268, 1, 0, 0, 0])
                exact(row, status="Ok", primary=["Ok", 0], cleanup=["Ok", 0], release=["Ok", 0],
                      requested=[39, 1], exposed=[32, 8], steps=1 + mixed, skipped=0, confirmed=1, possible=0,
                      accepted=1, completed=1, verified=1, uncertain=None, failed=None, mismatch=None,
                      backup_retained=1, units=[[32, 8, "Confirmed", action, 8, 0]], tx=128 + mixed, rx=64,
                      edits=int(not restore), restores=int(restore))
                extra = mixed if automatic else 0
                self.assertEqual(trace[:12], [910 + 66 * extra, 13 + extra, 832 + 64 * extra,
                                              22 + extra, 1, 1, 1, 0, 9, p["rom"], 0, 1])
                self.assertEqual(trace[-2:], [after, [128, 128, 32, 32, 32, 32]])
                immediate(f"job take {request}")
                record = {k: v for k, v in row.items() if k != "sequence"}
                self.assertEqual(record, canonical.setdefault(name, record))

            try:
                immediate("version")
                immediate(f"select 0 {p['rom']}")
                immediate("init")
                help_rows = immediate("help maintenance")["commands"]
                self.assertEqual({name: names for name, names, lo, hi, risk, *_ in help_rows
                                  if (lo, hi, risk) == (7, 7, 3)}, aliases)
                immediate(f"job auto {automatic}")
                for spelling in [command, *aliases[command].split()]:
                    edit(command, spelling)
                    edit("restore", "restore" if spelling == command else "restore_backup")
            finally:
                io.close()

        for command in CHANGES[:-1]:
            compare(command, 0)
            compare(command, 1)

    def test_mixed_probe_budget(self):
        p = programming(command="stress_mix")
        p["total_us"] = (20 + 2 * 11) * p["timeout_us"]
        self.rejected(p)
        p["total_us"] += p["timeout_us"]
        self.assertEqual(execute(p)["outcome"], "complete")

    def test_mixed_probe_before_edit(self):
        p = programming(command="stress_mix")
        script = self.recording(p)
        probe = next(event for event in script.replies if event["trace"][:4] == [66, 1, 64, 1])
        probe["raw"][0] = probe["raw"][0].replace("{", "{" + " " * 3900, 1)
        io = Synthetic(script)
        result = self.run_plan(dict(p, queue_max=4096), io, "inconclusive")
        self.assertEqual(result["reason"], "console limits")
        self.assertEqual(sum(b" job step " in frame for frame in io.sent), 1)
        self.assertEqual(result["debits"], {"0": 1})

    def test_mixed_preview_binding(self):
        p = fixture("page")
        io = Native(EXE)
        io.open(p)
        try:
            for seq, line in enumerate(("version", f"select 1 {p['rom']}", "init", "preview stress_mix",
                                        f"select 0 {fixture()['rom']}", "preview stress_mix"), 1):
                setup = f"@grant 1 4 stress_mix 7 0 {p['baseline'][:64]} aa\n".encode() if seq == 4 else b""
                (raw,), trace = io.exchange(f"1 {int(seq != 1)} {seq} {line}\n".encode(), TIMEOUT, setup)
                reply = terminal(raw, p, seq, line.split()[0])
                if seq in (4, 6):
                    self.assertFalse(trace[0])
                    if seq == 4:
                        exact(reply, status="Ok", plan=[[5, 0, 0], [3, 0, 1]])
                    else:
                        exact(reply, status="Protocol")
                        self.assertNotIn("plan", reply)
        finally:
            io.close()

    def test_grant_cannot_replace_borrowed_images(self):
        start = ["1 0 1 version", f"1 1 2 select 0 {fixture()['rom']}", "1 1 3 init", "1 1 4 job auto 0",
                 "@grant 0 2 scratch 5 7 0001020304050607 a5"]
        paused = ["1 1 5 scratch 2 0 1 19 1 1 1", "@change 0 2 0"]
        for extra, count in (([], 4), (paused, 5), (paused + ["1 1 6 job step 5"], 6)):
            lines = start + extra + ["@grant 0 2 update 99 7 8001020304050607 fa", "1 1 7 job step 5"]
            result = subprocess.run([EXE, "--campaign"], input="\n".join(lines) + "\n", text=True,
                                    stdout=subprocess.PIPE, timeout=5)
            self.assertEqual(result.returncode, 2)
            traces = [decode(s[1:].encode()) for s in result.stdout.splitlines() if s.startswith("#")]
            self.assertEqual(len(traces), count)
            self.assertFalse(any(any(trace[4:8]) for trace in traces))

    def test_disguised_restore_and_hold(self):
        for name in ("row", "page"):
            p = programming(name)
            grant = p["maintenance"]
            grant["restore_ref"] = None
            grant["cycles"]["0"] += 1
            restore = grant["steps"][1]
            restore["command"] = "update"
            for partial in (False, True):
                if partial:
                    restore.update(offset=p["unit"] - 1, data=restore["data"][-2:])
                self.rejected(p)
                self.assertEqual(execute(p)["reason"], "disguised restoration")
        for profile, hold in ((1, 12500), (2, 10000), (4, 5000)):
            p = programming("page" if profile == 4 else "row")
            p["maintenance"]["binding"]["profile"] = p["profile"] = profile
            self.rejected(dict(p, timeout_us=hold - 1))
            self.assertEqual(execute(dict(p, timeout_us=hold))["outcome"], "complete")

    def test_frozen_plan_and_paused_deadline(self):
        class Changed(Instrumented):
            def current(self, plan, command, step):
                if command == "scratch":
                    if self.fault == "payload":
                        step["data"] = "fa"
                    else:
                        plan["maintenance"]["cycles"]["0"] += 1
                return True

        for fault in ("payload", "grant"):
            io = Changed(fault)
            r = self.run_plan(programming(), io, "rejected")
            self.assertEqual(r["reason"], "owner changed frozen inputs")
            self.assertFalse(any(t[4] or t[5] for t in io.traces))
            self.assertFalse(any(f.startswith("scratch") for f in io.frames))

        class Paused(Instrumented):
            def exchange(self, frame, timeout, setup=b""):
                if b" job step " in frame:
                    self.remaining = timeout
                result = super().exchange(frame, timeout, setup)
                if b" scratch " in frame:
                    self.clock.us += TIMEOUT - 1001000
                if b" job step " in frame:
                    self.clock.us += 1000000
                return result

        io = Paused()
        r = self.run_plan(programming(), io, "inconclusive")
        self.assertEqual(io.remaining, 1000000)
        self.assertEqual((r["reason"], r["debits"]), ("paused command timeout", {"0": 1}))
        self.assertTrue(io.frames[-1].startswith("job step "))
        self.assertEqual(sum(t[5] for t in io.traces), 1)

    def test_native_step_cancel_and_short_deadline(self):
        for name in ("row", "page"):
            p = fixture(name)
            target = f"{p['profile']} 0 1"
            select = f"select {p['port']} {p['rom']}"
            io = Native(EXE)
            io.open(p)

            def send(seq, line, status="Ok"):
                raw, trace = io.exchange(f"1 {int(seq != 1)} {seq} {line}\n".encode(), TIMEOUT)
                self.assertFalse(any(trace[4:8]))
                if status:
                    reply = terminal(raw[0], p, seq, line.split()[0])
                    self.assertEqual(reply["status"], status)
                return raw, trace

            try:
                send(1, "version")
                send(2, select)
                send(3, "init")
                send(4, "job auto 0")
                self.assertEqual(send(5, f"read {target} {p['unit'] - 1} 2", None)[0], [])
                self.assertEqual(send(6, "job step 5")[1][-1], [0, 0])
                replies, trace = send(7, "job cancel 5")
                self.assertEqual(trace[0], 1)  # Unlock only.
                exact(terminal(replies[1], p, 5, "read"), status="Cancelled", steps=1)
                self.assertEqual(send(8, "job step 5", "StaleBinding")[1][0], 0)
                send(9, "job take 5")
                send(10, "job auto 1")
                send(11, "set 1 512 3")
                send(12, select)
                self.assertEqual(send(13, "init", "Timeout")[1][0], 0)
                send(14, "set 120000000 512 3")
                send(15, select)
                send(16, "init")
                response, _ = send(17, f"verify {target} 1 1 00", "VerifyMismatch")
                exact(decode(response[0]), mismatch=[1, 0, 1])
                send(18, "job take 17")
                response, _ = send(19, "xfer_stats")
                stats = decode(response[0])
                counts = [stats["counter_epoch"], *stats["telemetry"]]
                self.assertEqual(send(20, "xfer_assert " + " ".join(map(str, counts)))[1][0], 0)
                counts[1] += 1
                self.assertEqual(send(21, "xfer_assert " + " ".join(map(str, counts)),
                                      "VerifyMismatch")[1][0], 0)
            finally:
                io.close()

    def test_paused_drift_and_restore_drift(self):
        for name in ("row", "page"):
            for restore in (False, True):
                p = programming(name, crossing=not restore)
                if not restore:
                    # Second edit would be equal. Neither equal-skip nor
                    # staging is permitted after a changed neighbor.
                    grant = p["maintenance"]
                    grant["steps"][0]["data"] = "a5" + f"{p['unit']:02x}"
                    grant["steps"][1]["expected"] = grant["steps"][1]["expected"].replace(
                        "a55a", grant["steps"][0]["data"])
                offset = 0 if restore else p["unit"] + 1
                io = Instrumented(f"change {offset}", 2)
                r = self.run_plan(p, io, "failed")
                last = io.rows[-1]
                self.assertEqual(last["status"], "StalePreimage")
                self.assertEqual(last["command"], "restore" if restore else "scratch")
                self.assertEqual(last["skipped"], 0)
                self.assertEqual(io.traces[-1][-1][-2:], [offset // p["unit"] * p["unit"]] * 2)
                self.assertEqual(sum(t[4] + t[5] for t in io.traces), 2)
                self.assertEqual(sum(r["debits"].values()), 1)
                self.assertEqual((self.directory / "backup.bin").read_bytes().hex(), p["baseline"])

    def test_program_failures_never_continue(self):
        for name in ("row", "page"):
            for fault in ("lost", "reboot", "interrupt", "disconnect", "expire", "revoke"):
                io = Instrumented(fault)
                p = programming(name)
                result = self.run_plan(p, io, "rejected" if fault == "revoke" else "inconclusive")
                self.assertEqual(result["debits"], {"0": 1})
                self.assertFalse(any(x.startswith("restore") for x in io.frames))
                self.assertLessEqual(sum(t[5] for t in io.traces), 1)
                if fault != "revoke":
                    self.assertTrue(io.frames[-1].startswith("job step "))
                    self.assertEqual(result["pending"]["step"]["risk"], [0, p["unit"]])
                if fault in ("lost", "reboot"):
                    self.assertEqual(io.rows[-1]["confirmed"], 1)
                if fault == "interrupt":
                    self.assertEqual(io.rows[-1]["possible"], 1)
                    self.assertEqual(io.rows[-1]["uncertain"], [0, p["unit"]])
                self.assertEqual((self.directory / "backup.bin").read_bytes().hex(), p["baseline"])

    def test_backup_loss_and_false_confirmation(self):
        test = self

        class Damaged(Instrumented):
            def setup(self, plan, sequence, step):
                if step:
                    path = test.directory / "backup.bin"
                    if self.fault == "missing":
                        path.unlink()
                    else:
                        path.write_bytes(b"bad")
                return super().setup(plan, sequence, step)

        for fault in ("missing", "corrupt"):
            io = Damaged(fault)
            self.run_plan(programming(), io, "inconclusive")
            self.assertFalse(any(t[4] or t[5] for t in io.traces))
        p = programming()
        original = self.recording(p)
        for changes in (dict(verified=2), dict(confirmed=0), dict(units=[]), dict(backup_retained=0),
                        dict(possible=1, uncertain=None), dict(restore_status=["Ok", 0])):
            script = deepcopy(original)
            raw = next(x["raw"] for x in script.replies if len(x["raw"]) == 2)
            raw[1] = encode(dict(decode(raw[1].encode()), **changes)).decode() + "\n"
            io = Synthetic(script)
            r = self.run_plan(p, io, "inconclusive")
            self.assertEqual(r["debits"], {"0": 1})
            self.assertIn(b"job step", io.sent[-1])

    def test_wire_and_staged_image(self):
        # Both fake lines have the same page ROM. The address, full staged
        # image and order of callbacks are independent of terminal counts.
        p = programming("page")
        original = self.recording(p)
        for fault in ("line", "address", "order", "neighbor", "early"):
            script = deepcopy(original)
            trace = next(x["trace"] for x in script.replies if len(x["raw"]) == 2)
            if fault == "line":
                trace[11] = 1
            elif fault == "address":
                trace[12][2][2] += 32
            elif fault == "order":
                trace[12].reverse()
            elif fault == "early":
                trace[12][0][1] -= 1
            else:
                trace[13] = "ff" + trace[13][2:]
            io = Synthetic(script)
            r = self.run_plan(p, io, "inconclusive")
            self.assertEqual((r["reason"], r["debits"]), ("physical trace", {"0": 1}))
            self.assertIn(b"job step", io.sent[-1])

    def test_bounds_and_programming_gates(self):
        for field in ("duration_us", "cadence_us", "total_us", "timeout_us", "byte_cap", "storage_cap",
                      "samples", "operations", "connection", "telemetry", "limit"):
            for bad in (0, -1, True, MAX_ID):
                self.rejected(dict(fixture(), **{field: bad}))
        for field, value in (("samples", 4), ("cadence_us", 10), ("duration_us", 30000001),
                             ("byte_cap", 10), ("storage_cap", 1), ("mode", "write-soak"),
                             ("read", [1, 127]), ("rom", "2d01020304050658")):
            self.rejected(dict(fixture(), **{field: value}))
        for command in ("write", "scratch!", "update 1", "update\nrestore", "Recover", "lock", "fill "):
            self.rejected(programming(command=command))
        for mode in ("observe", "soak", "procedures", "program-soak"):
            self.rejected(dict(programming(), mode=mode))
        p = dict(programming("page", crossing=True), mode="program-soak")
        grant = p["maintenance"]
        grant["soak_ref"] = "separate"
        self.assertEqual(execute(p)["outcome"], "complete")
        self.rejected(dict(p, timeout_us=4999))
        for field, value in (("cycles", {"0": 4, "32": 3}), ("region", [0, 33]),
                             ("backup", ""), ("restore_ref", ""), ("binding", {})):
            bad = deepcopy(p)
            bad["maintenance"][field] = value
            self.rejected(bad)
            if field in ("region", "cycles", "backup"):
                refusal = execute(bad)
                self.assertEqual((refusal["request"], refusal["exposure"]), ([31, 2], [0, 64]))
        bad = deepcopy(p)
        del bad["maintenance"]["steps"][0]["expected"]
        self.rejected(bad)
        self.assertEqual(execute(bad)["exposure"], [0, 64])
        for expected in ("", "ff" * 64, "00"):
            bad = deepcopy(p)
            bad["maintenance"]["steps"][0]["expected"] = expected
            self.rejected(bad)
        bad = deepcopy(p)
        bad["maintenance"]["steps"][1]["expected"] = grant["backup"]
        self.rejected(bad)

    def test_register_row(self):
        controls = "ffffffffff551234"
        p = programming()
        grant = p["maintenance"]
        grant.update(backup=controls, cycles={"128": 2}, region=[128, 8],
                     steps=[dict(command="scratch", offset=134, data="a5", expected=controls)])
        self.rejected(p)
        for command in ("update", "scratch"):
            io = Native(EXE)
            io.open(p)
            try:
                for frame in ("1 0 1 version", f"1 1 2 select 0 {p['rom']}", "1 1 3 init"):
                    io.exchange((frame + "\n").encode(), TIMEOUT)
                raw, trace = io.exchange(f"1 1 4 {command} 2 0 1 19 1 1 1\n".encode(), TIMEOUT,
                                         f"@grant 0 2 {command} 4 134 {controls} a5\n".encode())
                r = terminal(raw[0], p, 4, command)
                self.assertEqual((r["status"], trace[0]), ("OutOfRange", 0))
            finally:
                io.close()

    def test_second_acquisition_and_absence(self):
        for name in ("row", "page", "shared"):
            p = fixture(name)
            io = Instrumented("flip")
            result = self.run_plan(p, io, "failed")
            self.assertEqual(result["samples"], 0)
            self.assertEqual(io.rows[-1]["status"], "ConflictingReads")
            self.assertEqual(io.traces[-1][-1], [0, 0])
            self.assertEqual(sum(line.startswith("crc ") for line in io.frames), 1)
            io = Instrumented("absent")
            self.run_plan(p, io, "failed")
            self.assertEqual(io.frames[-1], "init")
            self.assertFalse(any(t[4] or t[5] or t[-1] for t in io.traces))

    def test_stale_interrupted_and_missing_records(self):
        p = fixture()
        self.run_plan(p)
        directory = self.directory
        path = directory / "private.jsonl"
        original = path.read_bytes()
        summary = directory / "summary.md"
        saved = summary.read_bytes()
        self.assertIn(decode(original.splitlines()[-1])["digest"].encode(), saved)
        summary.write_bytes(saved.replace(b"complete", b"failed"))
        self.assertEqual(execute(p, directory, replay=True)["reason"], "stale summary")
        summary.write_bytes(saved)
        for drift in (dict(p, setup="other"), dict(p, baseline="ff" * 128), dict(p, free_min=899)):
            self.assertNotEqual(execute(drift, directory, replay=True)["outcome"], "complete")
        lines = original.splitlines(keepends=True)
        for damaged in (original[:-1], b"".join(lines[:-1]), original + lines[-1],
                        original.replace(b'"samples":3', b'"samples":3,"samples":3', 1),
                        b"".join(lines[:3] + lines[5:7] + lines[3:5] + lines[7:])):
            path.write_bytes(damaged)
            self.assertNotEqual(execute(p, directory, replay=True)["outcome"], "complete")
        for fault, outcome in (("cancel", "rejected"), ("break", "inconclusive")):
            r = self.run_plan(p, Instrumented(fault), outcome)
            self.assertEqual(r["samples"], 0)
            self.assertNotEqual(execute(p, self.directory, replay=True)["outcome"], "complete")

    def test_handshake_and_framing(self):
        p = fixture()
        source = self.recording(p)
        self.rejected(dict(p, rom=p["inventory"][1]))
        for framework, build, backend in (("esp-idf", "idf-esp32s3", 1), ("arduino", "multi-esp32s2", 2)):
            board = dict(p, framework=framework, build=build, stress=0, mode="observe",
                         backend=backend, ports=[[0, backend, 0, 7]])
            self.assertEqual(execute(board)["outcome"], "complete")
            wrong = 3 - backend
            self.rejected(dict(board, backend=wrong, ports=[[0, wrong, 0, 7]]))
            handshake = dict(decode(source.replies[0]["raw"][0].encode()), build=build, ports=board["ports"])
            negotiate(handshake, board)
            with self.assertRaises(Stop):
                negotiate(handshake, dict(board, framework="native"))
        for key, bad in (("request_accepted", 0), ("protocol", 2), ("build", "idf-esp32s3"),
                         ("boot", 22), ("source", "unverified"),
                         ("source", "2" * 40), ("source", "1" * 7), ("version", "1.0"), ("limit", 1),
                         ("max_line", 193), ("max_units", 1), ("profiles", []), ("ports", []),
                         ("profiles", [[2, 0, 15, 512, 8]]), ("ports", [[0, 1, 1, 15]]),
                         ("ports", [[0, 1, 0, 1]]), ("ports", [[0, 2, 0, 15]])):
            s = deepcopy(source)
            s.change("version", **{key: bad})
            io = Synthetic(s)
            self.run_plan(p, io, "inconclusive")
            self.assertEqual(len(io.sent), 1)
        raw = source.replies[0]["raw"][0]
        for damaged in (raw[:-1], raw + raw, "boot\n" + raw, raw.replace("{", '{"boot":21,', 1),
                        source.replies[1]["raw"][0]):
            s = deepcopy(source)
            s.replies[0]["raw"] = [damaged]
            io = Synthetic(s)
            self.run_plan(p, io, "inconclusive")
            self.assertEqual(len(io.sent), 1)
        for command, changes in (("diag", dict(job=19)), ("select", dict(connection=2)),
                                 ("init", dict(rom=p["inventory"][1])),
                                 ("discover", dict(epoch=1, profile=4, rom=p["inventory"][1])),
                                 ("discover", dict(observations=[[p["rom"], "Ok"]] * 3))):
            s = deepcopy(source)
            s.change(command, **changes)
            io = Synthetic(s)
            self.run_plan(p, io, "inconclusive")
            self.assertEqual(io.sent[-1].split()[3].decode(), command)

    def test_connector_requires_selection(self):
        plan = fixture()
        original = self.recording(plan)
        for value in (0, 1):
            for index in (0, 1):
                with self.subTest(value=value, selected=bool(index)):
                    script = deepcopy(original)
                    reply = script.row("diag", index)["raw"]
                    # Keep frame length, subsequent counters and peak intact.
                    field = '"connector":null'
                    self.assertIn(field, reply[0])
                    reply[0] = reply[0].replace(field, f'"connector":   {value}')
                    io = Synthetic(script)
                    if index:
                        self.run_plan(plan, io)
                    else:
                        result = self.run_plan(plan, io, "inconclusive")
                        self.assertEqual(result["reason"], "wrong or missing connector")
                        self.assertEqual([f.split()[3] for f in io.sent], [b"version", b"diag"])

    def test_monotonic_but_wrong_diagnostics(self):
        p = fixture()
        source = self.recording(p)
        for field in ("state", "copy_hold_us", "startup_us", "progress", "staged_offline_threshold",
                      "console_rx", "console_tx", "transfer_us"):
            s = deepcopy(source)
            value = decode(s.row("diag", 2)["raw"][0].encode())
            if field.startswith("console_"):
                value["console"][1 if field == "console_rx" else 2] -= 1
            elif field == "transfer_us":
                value["telemetry"][7] -= 1
            elif field == "progress":
                del value[field]
            else:
                value[field] -= 1
            s.row("diag", 2)["raw"][0] = encode(value).decode() + "\n"
            io = Synthetic(s)
            outcome = "failed" if field in ("console_rx", "console_tx", "transfer_us") else "inconclusive"
            result = self.run_plan(p, io, outcome)
            self.assertEqual(result["samples"], 0)
            self.assertEqual(io.sent[-1].split()[3], b"diag")

        class Stalled(Instrumented):
            def exchange(self, *args):
                now = self.clock.us
                answer = super().exchange(*args)
                self.clock.us = now
                return answer

        io = Stalled()
        self.run_plan(p, io, "inconclusive")
        self.assertEqual(io.frames, ["version"])

    def test_loss_at_final_heap(self):
        for plan in (fixture(), dict(fixture(), mode="observe"), programming()):
            with self.subTest(mode=plan["mode"]):
                clean = self.run_plan(plan)
                io = Instrumented("loss", self.io.frames.count("heap"))
                result = self.run_plan(plan, io, "inconclusive")
                self.assertEqual(io.frames[-2:], ["heap", "diag"])
                self.assertEqual(io.rows[-1]["console"][3], 1)
                self.assertEqual(io.rows[-1]["rejected_lines"], 1)
                self.assertEqual(result["debits"], clean["debits"])
                self.assertEqual(result["samples"], clean["samples"])
                self.assertEqual(execute(plan, self.directory, replay=True), dict(result, mode="replay"))

    def test_individual_final_loss_counters(self):
        for mode in ("observe", "soak"):
            plan = dict(fixture(), mode=mode)
            clean = self.recording(plan)
            for index, name in enumerate(("rx", "tx", "overflow", "dropped", "timeout", "truncated"), 1):
                with self.subTest(mode=mode, counter=name):
                    script = deepcopy(clean)
                    counts = decode(script.row("diag", -1)["raw"][0].encode())["console"]
                    counts[index] += 1
                    script.change("diag", -1, console=counts)
                    result = self.run_plan(plan, Synthetic(script), "failed")
                    self.assertEqual(result["reason"], "console loss")
            clean.change("diag", -1, rejected_lines=1)
            result = self.run_plan(plan, Synthetic(clean), "inconclusive")
            self.assertEqual(result["reason"], "wrong or missing rejected_lines")

    def test_queue_high_water_covers_complete_replies(self):
        p = fixture()
        script = self.recording(p)
        # Version includes the full compiled profile list. Keep the forged
        # peak at least that large even when an optional entry is present.
        low = max(1000, len(script.row("version")["raw"][0].rstrip("\r\n")) + 1)
        # Preserve frame widths, byte deltas and monotonicity. Only the
        # complete records already received disprove this reported peak.
        for i in range(1, p["samples"] + 3):
            console = decode(script.row("diag", i)["raw"][0].encode())["console"]
            self.assertGreater(console[-1], low)
            script.change("diag", i, console=console[:-1] + [low])
        for limit, outcome, reason in ((low, "failed", "console limits"),
                                       (p["queue_max"], "inconclusive", "inconsistent console high-water mark")):
            io = Synthetic(script)
            result = self.run_plan(dict(p, queue_max=limit), io, outcome)
            self.assertEqual((result["samples"], result["reason"]), (0, reason))
            self.assertFalse(any(b" crc " in frame for frame in io.sent))

    def test_serialized_console_accounting(self):
        for plan in (fixture(), programming()):
            original = self.recording(plan)
            # Preserve widths and deltas. Only comparison with the actual
            # frames can disprove a constant offset from the first report.
            for index, delta in ((1, -10), (2, -100), (1, 1), (2, 1), (8, 1)):
                with self.subTest(mode=plan["mode"], index=index, delta=delta):
                    script = deepcopy(original)
                    for i in range(5 if plan["mode"] == "program" else plan["samples"] + 3):
                        event = script.row("diag", i)
                        counts = decode(event["raw"][0].encode())["console"]
                        counts[index] += delta
                        script.change("diag", i, console=counts)
                    io = Synthetic(script)
                    result = self.run_plan(plan, io, "inconclusive")
                    self.assertEqual(len(io.sent), 2)
                    self.assertFalse(result["debits"])

            for field in ("copy", "failure", "epoch"):
                with self.subTest(mode=plan["mode"], field=field):
                    script = deepcopy(original)
                    for i in range(5 if plan["mode"] == "program" else plan["samples"] + 3):
                        if field == "epoch":
                            script.change("diag", i, counter_epoch=2)
                        else:
                            stats = decode(script.row("diag", i)["raw"][0].encode())["telemetry"]
                            stats[3 if field == "copy" else 6] += 1
                            script.change("diag", i, telemetry=stats)
                    io = Synthetic(script)
                    self.run_plan(plan, io, "inconclusive")
                    self.assertEqual(len(io.sent), 2)

            # Both replies to a manual step have drained by the time the
            # next diagnostic is requested. Never restore on stale evidence.
            script = deepcopy(original)
            counts = decode(script.row("diag", 2)["raw"][0].encode())["console"]
            counts[7] = 1
            script.change("diag", 2, console=counts)
            io = Synthetic(script)
            result = self.run_plan(plan, io, "inconclusive")
            self.assertEqual(result["reason"], "inconsistent console accounting")
            self.assertEqual(result["debits"], {"0": 1} if plan["mode"] == "program" else {})
            self.assertFalse(any(b" restore " in frame for frame in io.sent))

    def test_persistent_console_baseline(self):
        plan = fixture()
        original = self.recording(plan)
        # Exercise only the persistent-counter rules against synthetic
        # exchanges. No external input or live verdict.
        plan["queue_max"] = 16384
        width = len(original.row("version")["raw"][0].rstrip("\r\n")) + 1
        for label, rx, tx, peak in (("prior", 10, 2, width), ("full", 10, 20000, 12288),
                                    ("short-rx", -1, 2, width), ("short-tx", 10, -1, width),
                                    ("combined", 10, 2, width + 2), ("oversize", 10, 20000, 12289),
                                    ("excess", 10, 2, 8000)):
            script = deepcopy(original)
            for i in range(plan["samples"] + 3):
                raw = script.row("diag", i)["raw"][0]
                counts = decode(raw.encode())["console"]
                counts[1] += rx
                counts[2] += tx
                counts[8] = max(counts[8], width if i == 0 and label == "excess" else peak)
                script.change("diag", i, console=counts)
                # Count the added digits in subsequent transmission totals.
                tx += len(script.row("diag", i)["raw"][0].rstrip()) - len(raw.rstrip())
            log = Journal(self.root / label, plan)
            self.addCleanup(log.file.close)
            endpoint = TimedEndpoint(script, plan)
            runner = Runner(plan, bytes.fromhex(plan["baseline"]), [], log,
                            Live(endpoint, endpoint, endpoint.clock), "live")
            if label in ("prior", "full"):
                runner.run()
                self.assertEqual(runner.samples, plan["samples"])
            else:
                with self.assertRaisesRegex(Stop, "inconsistent console"):
                    runner.run()
                self.assertEqual(runner.samples, 0)

    def test_manual_step_queue_includes_both_records(self):
        p = programming()
        script = self.recording(p)
        # console_host drains only after dispatch queues both the job step
        # acknowledgement and the original command's terminal record.
        pair = next(event["raw"] for event in script.replies if len(event["raw"]) == 2)
        peak = sum(len(line.rstrip("\r\n")) + 1 for line in pair)
        for ending in ("\n", "\r\n"):
            pair[:] = [line.rstrip("\r\n") + ending for line in pair]
            self.run_plan(dict(p, queue_max=peak), Synthetic(script))

        # Keep the byte counters and the reported peak monotone through
        # both edits and final verification, one byte below the real peak.
        for i in (2, 3, 4):
            counters = decode(script.row("diag", i)["raw"][0].encode())["console"]
            self.assertEqual(counters[-1], peak)
            script.change("diag", i, console=counters[:-1] + [peak - 1])
        io = Synthetic(script)
        result = self.run_plan(dict(p, queue_max=peak - 1), io, "inconclusive")
        self.assertEqual(result["reason"], "console limits")
        self.assertEqual(result["pending"]["step"]["command"], "scratch")
        self.assertEqual(result["debits"], {"0": 1})
        self.assertIn(b" job step ", io.sent[-1])

        # A generous limit must still reject an impossible diagnostic peak.
        io = Synthetic(script)
        result = self.run_plan(p, io, "inconclusive")
        self.assertEqual(result["reason"], "inconsistent console high-water mark")
        self.assertEqual(result["debits"], {"0": 1})
        self.assertFalse(any(b" restore " in frame for frame in io.sent))

    def test_limits_counters_and_first_failure(self):
        p = fixture("page")
        original = self.recording(p)
        # Isolate a drop from the low-water floor. Preserve the width of
        # the free count so subsequent console byte deltas still agree.
        drop = deepcopy(original)
        drop.change("heap", 2, heap=["fixture", 1000, 900, 512])
        self.run_plan(dict(p, max_drop=24), Synthetic(drop))
        limited = self.run_plan(dict(p, max_drop=23), Synthetic(drop), "failed")
        self.assertEqual((limited["samples"], limited["reason"]), (0, "heap limits"))
        high = decode(original.row("diag", -1)["raw"][0].encode())["console"][-1]
        self.run_plan(dict(p, queue_max=high), Synthetic(original))
        limited = self.run_plan(dict(p, queue_max=high - 1), Synthetic(original), "failed")
        self.assertEqual(limited["reason"], "console limits")
        for command, index, field, value, outcome in (
                ("crc", 0, "acquisitions", 1, "inconclusive"),
                ("crc", 0, "raw_bytes", 512, "inconclusive"),
                ("crc", 0, "verified", 1, "inconclusive"),
                ("crc", 0, "cleanup", ["Transport", 1], "inconclusive"),
                ("read", 1, "rom", None, "inconclusive"),
                ("heap", 2, "heap", None, "inconclusive"),
                ("heap", 2, "heap", ["fixture", 1024, 899, 512], "failed"),
                ("heap", 2, "heap", ["fixture", 1024, 900, 511], "failed"),
                ("diag", 2, "console", [1, 999, 30000, 0, 1, 0, 0, 0, 2000], "failed"),
                ("diag", 2, "console", [1, 999, 30000, None, 0, 0, 0, 0, 2000], "inconclusive"),
                ("diag", 2, "telemetry", [0] * 8, "failed"),
                ("diag", 2, "counter_epoch", 2, "inconclusive"),
                ("diag", 2, "counter_saturated", 1, "inconclusive"),
                ("diag", -1, "telemetry", [0] * 8, "failed")):
            script = deepcopy(original)
            script.change(command, index, **{field: value})
            io = Synthetic(script)
            result = self.run_plan(p, io, outcome)
            self.assertEqual(result["samples"], 3 if index < 0 else 0)
            self.assertEqual(io.sent[-1].split()[3].decode(), command)
            self.assertEqual(result["reason"] == "heap statistics unavailable", field == "heap" and value is None)
        io = Synthetic(original)
        io.clock.wait = lambda target: setattr(io.clock, "us", target + p["lateness_us"] + 1)
        self.run_plan(p, io, "failed")

    def test_expiry_between_samples_and_overrun(self):
        p = fixture()

        class Expiring(Instrumented):
            def current(self, plan, command, step):
                return self.clock.now() < plan["cadence_us"]

        io = Expiring()
        r = self.run_plan(p, io, "rejected")
        self.assertEqual(r["samples"], 1)
        self.assertEqual(io.frames[-1], "heap")
        self.assertFalse(any(any(t[4:8]) for t in io.traces))

        class Late(Instrumented):
            def current(self, plan, command, step):
                if command == "crc":
                    self.clock.us += plan["cadence_us"]
                return True

        io = Late()
        r = self.run_plan(p, io, "failed")
        self.assertEqual((r["samples"], r["reason"]), (0, "sample overrun"))
        self.assertFalse(any(line.startswith("crc ") for line in io.frames))

        class Slow(Instrumented):
            def exchange(self, frame, timeout, setup=b""):
                result = super().exchange(frame, timeout, setup)
                if b" crc " in frame:
                    self.clock.us += timeout
                return result

        io = Slow()
        r = self.run_plan(p, io, "inconclusive")
        self.assertEqual(r["samples"], 0)
        self.assertTrue(io.frames[-1].startswith("crc "))
        self.assertFalse(any(any(t[4:8]) for t in io.traces))

    def test_submission_and_live_duration(self):
        p = fixture()
        script = self.recording(p)
        first = script.replies.index(script.row("read", 1))
        p.update(build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only")
        # The longest simulated read takes 1,473,732 us. At 1,473,435 us
        # of host time the allowed difference is 2 + ceil(294.687) us.
        for label, delay, duration in (("late", 500000, 2000000), ("too-fast", 0, 1),
                                       ("outside", 0, 1473434), ("limit", p["lateness_us"], 1473435)):
            with self.subTest(label=label):
                endpoint = TimedEndpoint(script, p)
                endpoint.delay_at, endpoint.before, endpoint.duration = first, delay, duration
                if label == "outside":
                    # Slow cleanup on either side cannot extend the measured exchange.
                    endpoint.delay_at = script.replies.index(script.row("read"))
                    endpoint.before = endpoint.after = 5000
                directory = self.root / label
                result = execute(p, directory, Live(endpoint, endpoint, endpoint.clock), require_live=True)
                if label == "late":
                    self.assertEqual(len(endpoint.sent), first)
                    self.assertEqual(result["reason"], "late dispatch")
                elif label in ("too-fast", "outside"):
                    self.assertFalse(result["live_pass"])
                    self.assertEqual(result["reason"], "inconsistent device duration")
                    self.assertEqual(endpoint.sent[-1][0].split()[3], b"discover" if label == "too-fast" else b"read")
                    self.assertEqual(execute(p, directory, replay=True)["reason"], result["reason"])
                else:
                    self.assertTrue(result["live_pass"], result["reason"])
                    self.assertEqual(execute(p, directory, replay=True)["outcome"], "complete")
                    recorded = Script(directory)
                    event = recorded.replies[first]
                    self.assertEqual(event["submitted"], event["start"] + delay)
                    self.assertEqual(endpoint.sent[first][1:], (event["submitted"], TIMEOUT - delay))
                    self.assertEqual(result["timing"][first][2], duration)
                    # Check the decision itself, before replay reaches the changed digest.
                    event["submitted"] += 1
                    (directory / "private.jsonl").write_bytes(b"".join(encode(e) + b"\n" for e in recorded.events))
                    self.assertEqual(execute(p, directory, replay=True)["reason"], "late dispatch")

        # Five commands exactly fill a slot. The last one's preparation
        # spends part of its budget without moving its absolute deadline.
        class AtDeadline(TimedEndpoint):
            def readline(self, limit, timeout):
                self.duration = timeout
                return super().readline(limit, timeout)

        p.update(lateness_us=0, cadence_us=5 * TIMEOUT, duration_us=15 * TIMEOUT)
        endpoint = AtDeadline(script, p)
        endpoint.delay_at, endpoint.before = first + 4, 1
        directory = self.root / "exact-slot"
        result = execute(p, directory, Live(endpoint, endpoint, endpoint.clock), require_live=True)
        self.assertTrue(result["live_pass"], result["reason"])
        self.assertEqual(endpoint.sent[first + 4][2], TIMEOUT - 1)
        self.assertEqual(execute(p, directory, replay=True)["outcome"], "complete")

    def test_wire_minimum_on_both_clocks(self):
        # 200 slots per search plus reset low and the entire reset high.
        for name, minimum in (("row", 13960), ("page", 13785)):
            p = fixture(name)
            source = self.recording(p)
            p.update(build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only")
            edge = minimum - 5  # 2 us plus ceil(200 ppm)
            for label, device, host in (("both", 10000, 10000), ("device", edge - 1, 2000000),
                                        ("host", edge, edge - 1), ("edge", edge, edge)):
                with self.subTest(name=name, label=label):
                    script = deepcopy(source)
                    script.change("init", elapsed_us=device)
                    index = script.replies.index(script.row("init"))

                    class Endpoint(TimedEndpoint):
                        def readline(self, limit, timeout):
                            self.duration = host if len(self.sent) == index + 1 else 2000000
                            return super().readline(limit, timeout)

                    endpoint = Endpoint(script, p)
                    path = self.root / (name + label)
                    result = execute(p, path, Live(endpoint, endpoint, endpoint.clock))
                    replay = execute(p, path, replay=True)
                    self.assertEqual(result["live_pass"], label == "edge", result["reason"])
                    self.assertEqual(replay, dict(result, mode="replay", live_pass=False))
                    if label != "edge":
                        self.assertEqual(len(endpoint.sent), index + 1)
                        self.assertEqual(result["reason"], "impossible wire duration")

    def test_frame_and_copy_minimum(self):
        for name, reset, hold, scratch_bytes in (("row", 960, 10000, 59), ("page", 785, 5000, 105)):
            p = programming(name)
            source = self.recording(p)
            # One pair is two search / Match + F0 / search sequences.
            search = reset + 200 * 65
            pair = 4 * search + 2 * (reset + (12 + p["unit"]) * 520)
            # Control (row only), preimage and verification, plus three
            # scratchpad frames. Leave only half the mandatory hold.
            edit = pair * (3 if name == "row" else 2) + search + 3 * reset + scratch_bytes * 520 + hold // 2
            for command, duration in (("discover", len(p["inventory"]) * search - 100),
                                      ("read", 16 * pair - 1000), ("scratch", edit)):
                with self.subTest(name=name, command=command):
                    script = deepcopy(source)
                    raw = (next(e["raw"] for e in script.replies if len(e["raw"]) == 2)
                           if command == "scratch" else script.row(command)["raw"])
                    r = decode(raw[-1].encode())
                    r["elapsed_us"] = duration
                    for step in r["step_evidence"]:
                        step[1] = duration // r["steps"]
                    raw[-1] = encode(r).decode() + "\n"
                    result = self.run_plan(p, Synthetic(script), "inconclusive")
                    self.assertEqual(result["reason"], "impossible wire duration")
                    self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))
                    self.assertEqual(result["debits"], {"0": 1} if command == "scratch" else {})

    def test_live_callback_time(self):
        # Replay the compiled replies without the simulator's manual job
        # controls. Recount serialized bytes after renumbering the requests.
        case = self

        class Automatic(TimedEndpoint):
            tx = peak = 0

            def reserve(self, plan, sequence, step):
                return True

            def readline(self, limit, timeout):
                self.clock.us += self.duration
                r = next(self.terminals)
                r.update(build=self.plan["build"], sequence=len(self.sent))
                case.assertEqual(r["command"], self.sent[-1][0].split()[3].decode())
                if r["command"] == "diag":
                    r["console"][1:3] = [sum(len(frame) for frame, _, _ in self.sent), self.tx]
                    r["console"][8] = self.peak
                raw = encode(r) + b"\n"
                self.tx += len(raw)
                self.peak = max(self.peak, len(raw))
                return raw

        for mode in ("observe", "soak", "program"):
            p = programming() if mode == "program" else dict(fixture(), mode=mode)
            script = self.recording(p)
            p.update(build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only")
            if p["maintenance"]:
                p["maintenance"]["binding"].update(build=p["build"], endpoint=p["endpoint"])
            rows = [decode(event["raw"][-1].encode()) for request, event in
                    zip((e["send"] for e in script.events if "send" in e), script.replies)
                    if event["raw"] and " job auto " not in request]
            # At most one timer interval per reset or ordinary slot. The
            # final powered slot and the hold are outside this lower bound.
            pair = 78560 - (6 + 4 * 200 + 2 * 20 * 8)
            copy = 13960 + 3 * 960 + 59 * 520 - 65 - (4 + 200 + 59 * 8 - 1)
            minimum = 5 * pair + copy if mode == "program" else 16 * pair
            edge = minimum - 2 - (minimum + 4999) // 5000
            for delta in (None, 1, edge - 1, edge):
                with self.subTest(mode=mode, delta=delta):
                    replies = deepcopy(rows)
                    stats = [r["telemetry"] for r in replies if r["command"] == "diag"]
                    i = 2 if mode == "program" else len(stats) - 1
                    if delta is not None:
                        correction = stats[i - 1][7] + delta - stats[i][7]
                        for sample in stats[i:]:
                            sample[7] += correction
                    endpoint = Automatic(script, p)
                    endpoint.terminals = iter(replies)
                    path = self.root / f"{mode}-{delta}"
                    result = execute(p, path, Live(endpoint, endpoint, endpoint.clock), require_live=True)
                    self.assertEqual(execute(p, path, replay=True), dict(result, mode="replay", live_pass=False))
                    self.assertEqual(result["live_pass"], delta in (None, edge), result["reason"])
                    if not result["live_pass"]:
                        self.assertEqual(result["reason"], "transfer delta")
                        if mode == "program":
                            self.assertEqual(result["debits"], {"0": 1})
                            self.assertFalse(any(b" restore " in frame for frame, _, _ in endpoint.sent))

    def test_native_polling_time(self):
        p = fixture()
        script = self.recording(p)
        event = script.row("read")
        r = decode(event["raw"][0].encode())
        r["step_evidence"][0][1] = 99999
        total = sum(step[1] for step in r["step_evidence"])
        self.assertLess(total, r["elapsed_us"])
        self.assertGreater(total, r["elapsed_us"] - 1000 * r["steps"])
        script.change("read", step_evidence=r["step_evidence"])
        result = self.run_plan(p, Synthetic(script), "inconclusive")
        self.assertEqual(result["reason"], "operation timing")
        self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))

    def test_failed_job_timing(self):
        p = fixture()
        source = self.recording(p)
        io = Native(EXE)
        io.open(p)
        try:
            for n, line in enumerate(("version", "diag", "heap", f"select 0 {p['rom']}", "init",
                                      "job auto 0", "read 2 0 1 0 128", "job step 7", "job cancel 7"), 1):
                raw, _ = io.exchange(f"1 {int(n > 1)} {n} {line}\n".encode(), TIMEOUT)
            cancelled = terminal(raw[-1], p, 7, "read")
            exact(cancelled, status="Cancelled", steps=1)
        finally:
            io.close()
        for status in ("Cancelled", "Transport"):
            for duration in (None, 10000, cancelled["elapsed_us"] + 1):
                with self.subTest(status=status, duration=duration):
                    r = deepcopy(cancelled)
                    r.update(status=status, primary=[status, 0])
                    if duration:
                        r["step_evidence"][0][1] = duration
                    if status == "Transport":
                        # The second dispatch failed before any complete byte.
                        r["step_evidence"].append([1, 0, 0, 0, 0, 6])
                        r.update(steps=2, reads=2)
                    source.row("read")["raw"][0] = encode(r).decode() + "\n"
                    result = self.run_plan(p, Synthetic(source), "inconclusive" if duration else "failed")
                    self.assertIn("terminal " + status, result["reason"])
                    self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))
                    self.assertEqual(len(self.io.sent), 7)

    def test_failed_comparison_timing(self):
        for edit in (False, True):
            p = programming() if edit else fixture()
            source = self.recording(p)
            for short in (False, True):
                with self.subTest(edit=edit, short=short):
                    script = deepcopy(source)
                    raw = (next(e["raw"] for e in script.replies if len(e["raw"]) == 2)
                           if edit else script.row("read")["raw"])
                    r = decode(raw[-1].encode())
                    status = "VerifyMismatch" if edit else "ConflictingReads"
                    r.update(status=status, primary=[status, 0], data=None)
                    if edit:
                        r.update(edit_status=r["primary"], verified=0, failed=[0, 8])
                    else:
                        r.update(rounds=0, bytes=120, corroborated_bytes=120, failed=[120, 8])
                    row = r["step_evidence"][-1]
                    row[-1] = 18 if edit else 9
                    if short:
                        row[1] = 1
                    raw[-1] = encode(r).decode() + "\n"
                    result = self.run_plan(p, Synthetic(script), "inconclusive" if short or edit else "failed")
                    self.assertIn("terminal " + status, result["reason"])
                    self.assertEqual("impossible step duration" in result["reason"], short)
                    self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))

    def test_numeric_reply_bounds(self):
        p = fixture()
        source = self.recording(p)
        for label in ("heap", "startup", "detail", "count", "host", "partial", "bytes", "rounds",
                      "wrong_field", "failed", "mismatch", "unstarted", "lost_prefix", "pause",
                      "partial_credit", "index"):
            with self.subTest(label=label):
                plan = p
                script = deepcopy(source)
                if label == "pause":
                    plan = programming()
                    script = self.recording(plan)
                    event = next(e for e in script.replies if not e["raw"])
                    event["received"] = event["submitted"] + 1
                elif label == "heap":
                    script.change("heap", -1, heap=["fixture", 1 << 32, 900, 512])
                elif label == "startup":
                    script.change("diag", startup_us=-1)
                elif label == "host":
                    # Longer than the wire minimum but shorter than the
                    # simulated device interval and the host overhead.
                    event = script.row("read")
                    event["received"] -= 5000
                elif label == "wrong_field":
                    script.change("diag", -1, rounds=-1)
                elif label in ("index", "partial_credit", "partial", "bytes", "rounds",
                               "failed", "mismatch", "unstarted", "lost_prefix"):
                    r = decode(script.row("read")["raw"][0].encode())
                    r.update(status="Transport", primary=["Transport", 0], data=None)
                    if label == "index":
                        r["index"] = 1 << 40
                    elif label == "partial_credit":
                        r["step_evidence"][-1] = [1, 0, 0, 0, 0, 6]
                        r.update(rounds=0, tx=420, rx=240, acquisitions=30)
                    elif label == "failed":
                        r.update(failed=[1 << 70, -1])
                    elif label == "mismatch":
                        r.update(mismatch=[-1, 256, 1 << 70])
                    elif label == "unstarted":
                        r.update(steps=0, reads=0, tx=0, rx=0, acquisitions=0, rounds=0, step_evidence=[])
                    elif label == "lost_prefix":
                        r.update(bytes=0, corroborated_bytes=0)
                    elif label == "partial":
                        r["step_evidence"][-1][-1] = 6
                        r["step_evidence"][-1][2] += 1
                        r["tx"] += 1
                        r["rounds"] = 0
                    else:
                        r[label] += 1
                    script.row("read")["raw"][0] = encode(r).decode() + "\n"
                else:
                    script.change("read", status="Cancelled",
                                  primary=["Cancelled", (1 << 31) if label == "detail" else 0],
                                  tx=449 if label == "count" else 448)
                if label in ("heap", "index"):
                    # Preserve the final console byte delta.
                    if label == "heap":
                        stats = decode(script.row("diag", -1)["raw"][0].encode())["console"]
                        stats[2] += 6
                        script.change("diag", -1, console=stats)
                    plan = dict(p, build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only")
                    endpoint = TimedEndpoint(script, plan)
                    path = self.root / label
                    result = execute(plan, path, Live(endpoint, endpoint, endpoint.clock))
                    self.assertEqual(result["outcome"], "inconclusive")
                else:
                    result = self.run_plan(plan, Synthetic(script), "inconclusive")
                    path = self.directory
                    if label == "startup":
                        self.assertEqual(len(self.io.sent), 2)
                self.assertEqual(execute(plan, path, replay=True), dict(result, mode="replay"))

    def test_step_wire_minimum(self):
        # Independent minima for a read pair and a complete changed edit.
        # The latter includes verification, scratchpad traffic and the hold.
        row = fixture()
        for profile, minimum in ((1, 291842), (2, 289342)):
            single = dict(row, inventory=[row["rom"]], profile=profile)
            self.assertEqual(minimum_wire_us(single, 128, 64, 3, changed=1), minimum)
        for name, pair, edit in (("row", 78560, 293200), ("page", 102470, 280675)):
            compare = 2 * pair if name == "row" else pair
            for action, minimum in (("read", pair), ("equal", compare), ("stale", compare),
                                    ("changed", edit), ("restore", edit)):
                p = fixture(name) if action == "read" else programming(name, equal=action == "equal")
                if action == "stale":
                    self.run_plan(p, Instrumented("change 0"), "failed")
                    source = Script(self.directory)
                else:
                    source = self.recording(p)
                edge = minimum - 2 - (minimum + 4999) // 5000
                for short in (False, True):
                    with self.subTest(name=name, action=action, short=short):
                        script = deepcopy(source)
                        if action == "read":
                            event = script.row("read")
                        else:
                            event = [e for e in script.replies if len(e["raw"]) == 2][int(action == "restore")]
                        raw = event["raw"]
                        r = decode(raw[-1].encode())
                        # Change only one duration, leaving both clocks, byte counts and trace intact.
                        steps = r["step_evidence"]
                        original = encode(steps).decode()
                        steps[-1][1] = edge - int(short)
                        updated = encode(steps).decode()
                        self.assertEqual(len(updated), len(original))
                        self.assertIn(original, raw[-1])
                        raw[-1] = raw[-1].replace(original, updated, 1)
                        io = Synthetic(script)
                        expected = "failed" if action == "stale" else "complete"
                        result = self.run_plan(p, io, "inconclusive" if short else expected)
                        self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))
                        if short:
                            self.assertEqual(result["reason"], "impossible step duration")
                            self.assertEqual(len(io.sent), script.replies.index(event) + 1)
                            if action != "read":
                                self.assertEqual(result["pending"]["sequence"], r["sequence"])
                                self.assertEqual(result["debits"], {"0": 2 if action == "restore" else 1})

    def test_native_decode_failure(self):
        p = programming()
        source = self.recording(p)

        class Pipe(Native):
            def open(self, plan):
                self.process = SimpleNamespace(stdin=BytesIO())
                self.rows = iter(source.replies)

            def close(self):
                pass

            def exchange(self, frame, timeout, setup=b""):
                event = next(self.rows)
                lines = [s.encode() for s in event["raw"]]
                trace = b"#" + encode(event["trace"]) + b"\n"
                if len(lines) == 2:
                    if fault == "trace":
                        trace = b"#bad\n"
                    elif fault == "eof":
                        trace = b""
                    elif fault == "long":
                        lines[1] = b"x" * FRAME + b"\n"
                    elif fault == "extra":
                        lines.append(b"extra\n")
                    elif fault == "elapsed":
                        r = decode(lines[1])
                        del r["elapsed_us"]
                        lines[1] = encode(r) + b"\n"
                    else:
                        lines[1] = b"{bad\n" if fault == "reply" else b"x" * (FRAME - 1) + b"\n"
                    self.reply = b"".join(lines)
                for line in lines + [trace]:
                    self.responses.put_nowait(line)
                return super().exchange(frame, timeout, setup)

        for fault in ("trace", "reply", "elapsed", "oversize", "eof", "long", "extra"):
            with self.subTest(fault=fault):
                io = Pipe(None)
                result = self.run_plan(p, io, "inconclusive")
                event = Script(self.directory).events[-2]
                self.assertEqual(event["failed_exchange"], result["reason"])
                self.assertEqual(bytes.fromhex(event["raw_hex"]), io.reply[:FRAME])
                self.assertEqual(event["truncated"], len(io.reply) > FRAME)
                self.assertEqual(event["received"], io.clock.now() if fault == "trace" else None)
                self.assertEqual(result["debits"], {"0": 1})
                self.assertEqual(result["pending"]["step"]["command"], "scratch")
                self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))

    def test_range_refusal_has_no_rollback(self):
        p = dict(fixture(), mode="procedures")
        source = self.recording(p)
        for fields in (("cleanup",), ("release",), ("cleanup", "release")):
            with self.subTest(fields=fields):
                script = deepcopy(source)
                delta = 0
                for event in script.replies:
                    raw = event["raw"][0]
                    r = decode(raw.encode())
                    if r["status"] == "OutOfRange":
                        self.assertEqual(event["trace"][0], 0)
                        refused = script.replies.index(event)
                        for field in fields:
                            self.assertIsNone(r[field])
                            r[field] = ["Ok", 0]
                    elif delta and r["command"] == "diag":
                        r["console"][2] += delta  # Count the extra bytes as the console would.
                    else:
                        continue
                    event["raw"][0] = encode(r).decode() + "\n"
                    delta += len(event["raw"][0].rstrip()) - len(raw.rstrip())
                io = Synthetic(script)
                result = self.run_plan(p, io, "inconclusive")
                self.assertEqual(len(io.sent), refused + 1)
                self.assertEqual(result["reason"], "wrong or missing " + fields[0])
                self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))

    def test_command_entry_and_campaign_closure(self):
        p = fixture()
        script = self.recording(p)
        p.update(build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only")

        class Delay(TimedEndpoint):
            opened = False

            def open(self):
                self.opened = True

            def current(self, plan, command, step):
                if label == "permission" and self.opened and not self.sent and not self.clock.us:
                    self.clock.us += TIMEOUT + 1
                if label == "final" and len(self.sent) == len(self.rows):
                    self.clock.us = plan["total_us"] + 1
                return True

            def close(self):
                if label in ("close", "exact"):
                    self.clock.us = p["total_us"] + int(label == "close")

        def delayed_sync(stream, data):
            sync(stream, data)
            if label == "journal" and b"1 0 1 version" in data:
                endpoint.clock.us += 300000

        for label in ("permission", "journal", "final", "close", "exact"):
            with self.subTest(label=label), patch("hil_io.sync", delayed_sync):
                endpoint = Delay(script, p)
                path = self.root / label
                result = execute(p, path, Live(endpoint, endpoint, endpoint.clock))
                self.assertEqual(result["live_pass"], label in ("journal", "exact"))
                self.assertEqual(result["elapsed_us"], endpoint.clock.us)
                if label == "permission":
                    self.assertFalse(endpoint.sent)
                elif label == "journal":
                    self.assertEqual(endpoint.sent[0][2], TIMEOUT - 300000)
                self.assertEqual(execute(p, path, replay=True), dict(result, mode="replay", live_pass=False))

    def test_reservation_and_failed_exchange(self):
        p = programming()
        script = self.recording(p)
        p.update(build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only")
        p["maintenance"]["binding"] = {k: p[k] for k in (*IDENTITY, *TARGET, "endpoint", "setup")}
        for fault in ("reserve", "late", "loss", "exception", "oversize", "trailing", "empty", "write", "timeout"):
            with self.subTest(fault=fault):
                endpoint = MutationEndpoint(script, p)
                endpoint.fault = fault
                path = self.root / fault
                result = execute(p, path, Live(endpoint, endpoint, endpoint.clock))
                self.assertEqual(endpoint.reserved, 1)
                mutations = [f for f, _, _ in endpoint.sent if f.split()[3] in (b"scratch", b"restore")]
                self.assertEqual(len(mutations), int(fault != "reserve"))
                self.assertEqual(result["outcome"], "inconclusive")
                self.assertEqual(result["debits"], {"0": 1})
                self.assertEqual(result["pending"]["step"]["command"], "scratch")
                if fault != "reserve":
                    event = Script(path).events[-2]
                    self.assertIn("failed_exchange", event)
                    self.assertEqual(event["failed_exchange"], result["reason"])
                    self.assertEqual(event["submitted"], endpoint.sent[-1][1])
                    reply = getattr(endpoint, "reply", b"")
                    received = endpoint.clock.us - int(fault == "trailing") if reply else None
                    self.assertEqual(event["received"], received)
                    self.assertEqual(bytes.fromhex(event["raw_hex"]), reply[:FRAME])
                    self.assertEqual(event["truncated"], len(reply) > FRAME)
                    self.assertNotIn("raw", event)
                self.assertEqual(result["elapsed_us"], endpoint.clock.us)
                self.assertEqual(execute(p, path, replay=True), dict(result, mode="replay"))

    def test_resolution_requires_checkpoint(self):
        class Revoked(Instrumented):
            def current(self, plan, command, step):
                return not self.steps

        def fail_resolution(stream, data):
            if b'"resolved":' in data:
                if fault == "flush":
                    stream.write(data)
                    stream.flush()
                raise OSError()
            sync(stream, data)

        for action in ("changed", "equal", "stale"):
            p = programming(equal=action == "equal")
            change = "change 0" if action == "stale" else ""
            for fault in ("revoked", "sync", "flush", "missing", "mismatch"):
                with self.subTest(action=action, fault=fault):
                    if fault in ("missing", "mismatch"):
                        result = self.run_plan(p, Instrumented(change), "failed" if change else "complete")
                        self.assertEqual(execute(p, self.directory, replay=True), dict(result, mode="replay"))
                        events = Script(self.directory).events
                        resolutions = [e for e in events if "resolved" in e]
                        self.assertTrue(resolutions)
                        if fault == "missing":
                            events.remove(resolutions[0])
                        else:
                            resolutions[0]["confirmed"] ^= 1
                        (self.directory / "private.jsonl").write_bytes(b"".join(encode(e) + b"\n" for e in events))
                    else:
                        io = Revoked(change) if fault == "revoked" else Instrumented(change)
                        with patch("hil_io.sync", sync if fault == "revoked" else fail_resolution):
                            result = self.run_plan(p, io, "inconclusive")
                        self.assertEqual(result["debits"], {"0": 1})
                        self.assertTrue(result["pending"])
                        self.assertFalse(any(f.startswith("restore") for f in io.frames))
                    replay = execute(p, self.directory, replay=True)
                    self.assertEqual(replay["outcome"], "inconclusive")
                    self.assertEqual(replay["debits"], {"0": 1})
                    self.assertEqual(replay["bytes"], 2 * p["capacity"] + p["unit"])
                    self.assertEqual(replay["pending"], next(e["pending"] for e in Script(self.directory).events
                                                             if e.get("pending")))

    def test_stale_stop_must_match_resolution(self):
        p = programming()
        self.run_plan(p, Instrumented("change 0"), "failed")
        events = Script(self.directory).events
        pending = next(e["pending"] for e in events if e.get("pending"))
        events[-1]["stopped"].update(pending=pending, debits=pending["debits"])
        (self.directory / "private.jsonl").write_bytes(b"".join(encode(e) + b"\n" for e in events))
        replay = execute(p, self.directory, replay=True)
        self.assertEqual(replay["outcome"], "inconclusive")
        # A conflicting summary cannot undo the matched resolution either.
        self.assertIsNone(replay["pending"])
        self.assertEqual(replay["debits"], {"0": 0})

    def test_owner_endpoint_and_short_write(self):
        # A scripted byte endpoint exercises the same adapter a board
        # owner would supply. Never claim these bytes as live evidence.
        p = fixture()
        script = self.recording(p)
        p.update(build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only",
                 source="a" * 40, grant="owner-test")

        class Stub:
            def __init__(self, fail):
                self.calls, self.fail = [], fail

            def current(self, plan, command, step):
                return self.fail != "denied"

            def verify_image(self, plan):
                return self.fail != "wrong-image"

            def modem_policy(self, plan):
                return False, False

            def configure(self, port, dtr, rts):
                self.calls.append((port, dtr, rts))

            def open(self):
                self.calls.append("open")

            def clean(self):
                if self.fail == "deadline":
                    clock.us += TIMEOUT
                return self.fail != "noise"

            def write(self, data, timeout):
                self.calls.append(data)
                return len(data) - int(self.fail == "short")

            def readline(self, limit, timeout):
                self.calls.append("read")
                fields = dict(decode(script.replies[0]["raw"][0].encode()), build=p["build"])
                return encode(fields) + b"\n"  # Same version, different source.

            def close(self):
                self.calls.append("close")

        for failure in ("denied", "wrong-image", "noise", "deadline", "short", "stale"):
            stub = Stub(failure)
            clock = FakeClock()
            io = Live(stub, stub, clock)
            result = execute(p, self.root / failure, io, require_live=True)
            self.assertFalse(result["live_pass"])
            if failure in ("denied", "wrong-image"):
                self.assertFalse(stub.calls)
            else:
                self.assertEqual(stub.calls[:2], [(p["endpoint"], False, False), "open"])
                self.assertEqual(stub.calls[2:-1], [] if failure in ("noise", "deadline") else
                                 [b"1 0 1 version\n"] + (["read"] if failure == "stale" else []))
                self.assertEqual(stub.calls[-1], "close")

    def test_partial_mutation_loses_framing(self):
        p = programming()
        script = self.recording(p)
        replies = iter(script.replies)
        # A closed in-memory endpoint with an old prompt behind a short
        # write. Reading it, sending a newline or issuing cleanup is unsafe.
        p.update(build="idf-esp32s3", framework="esp-idf", endpoint="synthetic-only",
                 source="a" * 40, grant="owner-test")
        p["maintenance"]["binding"] = {k: p[k] for k in (*IDENTITY, *TARGET, "endpoint", "setup")}
        clock = FakeClock()
        actions = []

        class Stub:
            def verify_image(self, plan):
                return True

            def current(self, plan, command, step):
                return clock.us < self.expiry

            def modem_policy(self, plan):
                return False, False

            def configure(self, port, dtr, rts):
                actions.append("configure")

            def open(self):
                actions.append("open")

            def clean(self):
                if actions[-1] == "reserve" and self.expire:
                    clock.us += 5000
                return True

            def reserve(self, plan, sequence, step):
                actions.append("reserve")
                self.expiry = clock.us + 1000
                return True

            def write(self, data, timeout):
                actions.append(data)
                if b" scratch " in data:
                    clock.us += timeout
                return len(data) - int(b" scratch " in data)

            def readline(self, limit, timeout):
                if b" scratch " in actions[-1]:
                    raise AssertionError("read stale prompt after short write")
                clock.us += 2000000
                r = decode(next(replies)["raw"][0].encode())
                return encode(dict(r, build=p["build"], source=p["source"])) + b"\n"

            def close(self):
                actions.append("close")

        stub = Stub()
        stub.expiry, stub.expire = MAX_ID, False
        directory = self.root / "short"
        result = execute(p, directory, Live(stub, stub, clock), require_live=True)
        self.assertFalse(result["live_pass"])
        self.assertEqual((result["outcome"], result["reason"]), ("inconclusive", "short outbound write"))
        self.assertEqual(result["debits"], {"0": 1})
        self.assertEqual(actions[-3], "reserve")
        self.assertIn(b" scratch ", actions[-2])
        self.assertEqual(actions[-1], "close")
        pending, failure, stopped = Script(directory).events[-3:]
        self.assertIn("failed_exchange", failure)
        self.assertEqual(failure["failed_exchange"], "short outbound write")
        self.assertEqual(failure["submitted"] + TIMEOUT, failure["end"])
        self.assertIsNone(failure["received"])
        self.assertEqual(failure["raw_hex"], "")
        self.assertEqual(result["elapsed_us"], clock.us)
        self.assertEqual(execute(p, directory, replay=True), dict(result, mode="replay"))
        self.assertEqual(pending["pending"], stopped["stopped"]["pending"])
        self.assertGreater(pending["at"], 0)
        self.assertEqual((directory / "backup.bin").read_bytes().hex(), p["baseline"])

        # A step was reserved, but its permission expires during port preparation.
        replies = iter(script.replies)
        actions.clear()
        clock = FakeClock()
        stub.expiry, stub.expire = MAX_ID, True
        result = execute(p, self.root / "expired", Live(stub, stub, clock), require_live=True)
        self.assertEqual(actions[-2:], ["reserve", "close"])
        self.assertEqual((result["outcome"], result["reason"]), ("inconclusive", "authority withdrawn"))
        self.assertEqual(result["pending"]["sequence"], pending["pending"]["sequence"])
        self.assertEqual(result["debits"], {"0": 1})

    def test_live_boundary_and_exit_status(self):
        p = fixture()
        with patch("subprocess.Popen", side_effect=AssertionError):
            for replay in (False, True):
                self.assertEqual(execute(p, require_live=True, replay=replay)["outcome"], "rejected")
            self.assertFalse(execute(p)["live_pass"])
        self.assertEqual(len(set(EXIT.values())), 4)
        script = Path(__file__).with_name("hil.py")
        plan = self.root / "plan.json"
        if p["profiles"] != CLI_PROFILES:
            plan.write_bytes(encode(p))
            rejected = subprocess.run([sys.executable, script, "--dry-run", plan], capture_output=True, timeout=10)
            self.assertEqual(rejected.returncode, 2)
        plan.write_bytes(encode(dict(p, profiles=CLI_PROFILES)))
        for args, code in ((["--dry-run", plan], 0), (["--dry-run", plan, "--require-live"], 2),
                           (["--replay", plan, "--evidence", self.root], 4)):
            call = subprocess.run([sys.executable, script, *args], capture_output=True, timeout=10)
            self.assertEqual(call.returncode, code)
            self.assertFalse(decode(call.stdout)["live_pass"])


class Parser(unittest.TestCase):
    def test_bounded_journal(self):
        p = fixture()
        with workspace(EXE.parent) as root:
            path = root / "journal"
            self.assertEqual(execute(p, path, Native(EXE))["outcome"], "complete")
            log = path / "private.jsonl"
            valid = log.read_bytes()
            self.assertLess(len(valid), p["storage_cap"])
            rng = random.Random(3318)
            with patch("subprocess.Popen", side_effect=AssertionError):
                self.assertEqual(execute(p, path, replay=True)["outcome"], "complete")
                for _ in range(32):
                    cut = rng.randrange(len(valid))
                    log.write_bytes(valid[:cut] + b"\0" + valid[cut:])
                    self.assertNotEqual(execute(p, path, replay=True)["outcome"], "complete")
                    log.write_bytes(valid[:cut])
                    self.assertNotEqual(execute(p, path, replay=True)["outcome"], "complete")

    def test_bounded_frames(self):
        p = fixture()
        io = Native(EXE)
        io.open(p)
        try:
            replies, trace = io.exchange(b"1 0 1 version\n", TIMEOUT)
            self.assertEqual(trace[0], 0)
        finally:
            io.close()
        good = replies[0]
        negotiate(terminal(good, p, 1, "version"), p)
        with self.assertRaisesRegex(Stop, "request_accepted"):
            terminal(encode(dict(decode(good), request_accepted=0)) + b"\n", p, 1, "version")
        # Record::add reserves a trailing NUL. The console emits a single
        # LF before any host-side newline translation.
        body = good.rstrip(b"\r\n")
        for ending in (b"\n", b"\r\n"):
            largest = body[:-1].ljust(6141) + b"}" + ending
            negotiate(terminal(largest, p, 1, "version"), p)
            with self.assertRaisesRegex(Stop, "record capacity"):
                terminal(body[:-1].ljust(6142) + b"}" + ending, p, 1, "version")
        rng = random.Random(3317)
        with patch("subprocess.Popen", side_effect=AssertionError):
            for key in ("sequence", "session"):
                for value in (0, -1, 2, True, "1", None, MAX_ID, MAX_ID + 1):
                    raw = encode(dict(decode(good), **{key: value})) + b"\n"
                    with self.assertRaises(Stop):
                        terminal(raw, p, 1, "version")
            for raw in (good[:-1], good + good, b"x" * FRAME + b"\n", b"\x00\n",
                        good.replace(b'"protocol":1', b'"protocol":1,"protocol":1'),
                        b"[" * FRAME + b"\n"):
                with self.assertRaises(Stop):
                    terminal(raw, p, 1, "version")
            for i in range(512):
                cut = rng.randrange(len(good))
                raw = good[:cut] + rng.randbytes(rng.randrange(1, 65)) + good[cut:]
                try:
                    record = terminal(raw, p, 1, "version")
                    exact(record, protocol=1, session=1, sequence=1, command="version")
                except Stop:
                    pass
                with self.assertRaises(Stop):
                    terminal(good[:cut], p, 1, "version")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--fuzz", action="store_true")
    parser.add_argument("--ds28e07", action="store_true")
    parser.add_argument("--ds2433", action="store_true")
    parser.add_argument("--ds24b33a", action="store_true")
    parser.add_argument("--ds2430a", action="store_true")
    parser.add_argument("--ds28ec20", action="store_true")
    parser.add_argument("--ds28ec20a", action="store_true")
    parser.add_argument("--ds28e04", action="store_true")
    parser.add_argument("--tmf0008", action="store_true")
    parser.add_argument("--tmf0020", action="store_true")
    parser.add_argument("--tmf0064", action="store_true")
    parser.add_argument("--ds2502", action="store_true")
    parser.add_argument("--ds2505", action="store_true")
    parser.add_argument("--ds2506", action="store_true")
    parser.add_argument("--ds28e54", action="store_true")
    parser.add_argument("--ds2432", action="store_true")
    parser.add_argument("--gx2431", action="store_true")
    parser.add_argument("--gxe00", action="store_true")
    parser.add_argument("--gx2505", action="store_true")
    args = parser.parse_args()
    from hil_plan import PROFILES
    if args.ds24b33a:
        PROFILES.append([6, 0, 11, 512, 32])
    if args.ds28e07:
        # Match the exact additional read-only entry in the host fixture.
        PROFILES.append([8, 0, 7, 128, 8])
    if args.ds2433:
        PROFILES.append([9, 0, 3, 512, 32])
    if args.ds2430a:
        # The console reports only ordinary DS2430A operations.
        PROFILES.append([10, 0, 11, 32, 32])
    if args.ds28ec20:
        PROFILES.append([11, 0, 15, 2560, 32])
    if args.ds28ec20a:
        PROFILES.append([12, 0, 15, 2560, 32])
    if args.ds28e04:
        PROFILES.append([13, 0, 15, 512, 32])
    if args.tmf0008:
        PROFILES.append([16, 0, 7, 960, 32])
    if args.tmf0020:
        PROFILES.append([17, 0, 7, 2560, 32])
    if args.tmf0064:
        PROFILES.append([18, 0, 7, 8096, 32])
    if args.ds2502:
        PROFILES.append([19, 0, 7, 128, 32])
    if args.ds2505:
        PROFILES.append([20, 0, 7, 2048, 32])
    if args.ds2506:
        PROFILES.append([21, 0, 7, 8192, 32])
    if args.ds28e54:
        PROFILES.append([22, 0, 15, 128, 8])
    if args.ds2432:
        PROFILES.append([23, 0, 0, 128, 8])
    if args.gx2431:
        PROFILES.append([24, 0, 7, 128, 8])
    if args.gxe00:
        PROFILES.append([25, 0, 3, 32, 32])
    if args.gx2505:
        PROFILES.append([28, 0, 7, 2048, 32])
    EXE = args.executable.resolve()
    unittest.main(argv=[sys.argv[0], "Parser" if args.fuzz else "Campaign"])
