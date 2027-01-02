"""Protocol 1 campaign execution. No arbitrary command input or chip dispatcher."""

from collections import Counter
from contextvars import ContextVar
from functools import partial
from secrets import token_hex

from hil_bench import actions, synthetic_grants
from hil_capture import capture_one, captures, check_sheet, load_test
from hil_io import Evidence, Journal, Live, Native, NativeReplyError, digest, frozen_call, read_json, revision
from hil_plan import OBSERVATION_FIXTURES, SWEEP_US, admit, validate_plan
from hil_protocol import (CHANGES, COPY_HOLD_US, EMPTY, FRAME, JOBS, OK, ROUTE, TARGET, Stop,
                          campaign_terminal, check, check_trace, decode, edit_counts, edit_result,
                          encode, exact, extent, failure, minimum_wire_us, negotiate, read_counts, read_result, uint, wire_counts,
                          wire_intervals)

EXIT = {"complete": 0, "rejected": 2, "failed": 3, "inconclusive": 4}
TX_CAPACITY = 12288  # examples/common/Console.h, Console::tx_
CLOCK_RESOLUTION_US = 2  # Combined host and device interval quantization.
CLOCK_DRIFT_PPM = 200  # Maximum relative rate difference admitted by this runner.
ERRORS = (Exception, KeyboardInterrupt)
_attended = ContextVar("attended", default=None)


def claim(session, transport, plan, worksheet, bench):
    admit(session is not None and _attended.get() is session and
          session.take(transport, plan, worksheet, bench), "admitted campaign required")


# Only carry independently checked console state, never authority or job state.
CONTINUATION = ("seq", "selected", "progress", "health", "heap", "minimum", "console_rx",
                "console_tx", "queue_peak", "last_rx", "last_tx", "counters", "console",
                "counter_epoch", "rejected")


def allowance(duration):
    return CLOCK_RESOLUTION_US + (duration * CLOCK_DRIFT_PPM + 999999) // 1000000


class Runner:
    def __init__(self, plan, baseline, jobs, journal, transport, origin):
        self.p, self.jobs, self.log, self.io = plan, jobs, journal, transport
        self.native = origin == "native"
        self.image = bytearray(baseline)
        self.backup = bytes(baseline)
        self.width = plan["unit"]
        self.target = f"{plan['profile']} {plan['speed']} {plan['backend']}"
        self.binding = {k: plan[k] for k in TARGET}
        self.seq = self.time = self.samples = self.bytes = self.health = 0
        self.start = 0 if self.log.replay else self.io.clock.now()
        self.timing, self.debits = [], Counter()
        self.pending = self.counters = self.console = self.heap = None
        self.delta = [0] * 7
        self.transfer_min = self.transfer_us = self.progress = 0
        self.console_rx = self.console_tx = self.queue_peak = 0
        self.timeout = SWEEP_US[-1]
        self.selected = False
        self.sample_due = self.slot_end = None
        self.operations = None
        self.capture_operation = None
        self.guard = None

    def authorize(self, command, active, trigger=False):
        check(frozen_call(self.io.current, self.p, command, active) is True,
              "authority withdrawn", "rejected")
        if self.guard:
            return self.guard(trigger and active) - self.start
        return self.now()

    def now(self):
        return self.io.clock.now() - self.start

    def advance(self, instant):
        check(uint(instant) and self.time <= instant, "clock reversal")
        self.time = instant
        check(instant <= self.p["total_us"], "campaign deadline", "failed")

    def check_dispatch(self, instant, deadline):
        self.advance(instant)
        if self.sample_due is not None:
            check(instant <= self.sample_due + self.p["lateness_us"], "late dispatch", "failed")
        if self.slot_end is not None:
            check(instant <= self.slot_end and deadline <= self.slot_end, "sample overrun", "failed")
        check(instant < deadline <= self.p["total_us"], "insufficient time", "failed")

    def wait(self, target):
        if self.log.replay:
            event = self.log.record()
            exact(event, wait=target)
        else:
            self.io.clock.wait(self.start + target)
            event = self.log.record({"wait": target, "at": self.now()})
        self.advance(event["at"])
        check(target <= self.time <= target + self.p["lateness_us"], "schedule slip", "failed")

    def capture(self, frame, command, active, step, start, deadline, resume):
        def dispatch_time(trigger=False):
            instant = self.authorize(command, active, trigger)
            try:
                self.check_dispatch(instant, deadline)
            except Stop:
                self.log.record({"blocked": instant})
                raise
            return instant

        if active and not self.log.files:
            self.log.backup(self.backup)
        dispatch_time()  # after journaling, immediately before installing the step
        setup = frozen_call(self.io.setup, self.p, self.seq, step)
        payload = frame.encode("ascii")
        if not self.native:
            self.io.prepare()
        submitted = dispatch_time(trigger=True)
        replies, received, trace = [], None, None
        try:
            if self.native:
                replies, trace = self.io.exchange(payload, deadline - submitted, setup)
            else:
                replies, read_start = self.io.exchange(payload, self.start + submitted, self.start + deadline)
                check(replies[0], "missing receipt")
            received = self.now()
            if not self.native:
                self.io.check_receipt(read_start - self.start, received, deadline)
            check(len(replies) <= 2 and all(len(raw) <= FRAME for raw in replies), "extra response")
            raw = [line.decode("ascii") for line in replies]
            end = self.authorize(command, active)
            check(received <= end <= deadline, "paused command timeout" if resume else
                  "stalled clock or command timeout")
        except ERRORS as error:
            if isinstance(error, NativeReplyError):
                replies = error.replies
                received = self.now() if error.timed else None
            _, reason = failure(error)
            data = b"".join(line[:FRAME] for line in replies)
            return self.log.record(dict(failed_exchange=reason, start=start, submitted=submitted,
                                        received=received if data else None, end=self.now(),
                                        raw_hex=data[:FRAME].hex(), truncated=sum(map(len, replies)) > FRAME))
        return self.log.record(dict(start=start, submitted=submitted, received=received, end=end,
                                    raw=raw, trace=trace))

    def exchange(self, line, step=None, resume=None, original=None):
        """One outbound frame. No cleanup writes, cancellation, retry or re-open on loss."""
        if not self.log.replay:
            self.advance(self.now())
        command = line.split()[0]
        self.seq += 1
        session = 0 if self.seq == 1 else self.p["session"]
        frame = f"1 {session} {self.seq} {line}\n"
        check(len(frame) <= 193 and frame[:-1].isprintable(), "invalid request")
        active = step if resume is None else self.pending["step"]
        timeout = self.p["timeout_us"]
        if not self.log.replay:
            self.authorize(command, active)
        pending = self.pending
        if step:
            key = str(step["risk"][0])
            debits = self.debits.copy()
            debits[key] += 1
            pending = dict(step=step, sequence=self.seq, debits=dict(debits))
        outbound = {"send": frame, "pending": pending}
        if self.log.replay:
            checkpoint = self.log.record()
            exact(checkpoint, **outbound)
            self.advance(checkpoint["at"])
        else:
            self.log.record(dict(outbound, at=self.time))
        if step:
            self.debits, self.pending = debits, pending
        start = self.time
        deadline = (start if resume is None else original["start"]) + timeout
        if self.log.replay:
            event = self.log.record()
            if "blocked" in event:
                self.check_dispatch(event["blocked"], deadline)
                raise Stop("inconsistent dispatch refusal")
        else:
            event = self.capture(frame, command, active, step, start, deadline, resume)
        if "failed_exchange" in event:
            self.advance(event["end"])
            raise Stop(event["failed_exchange"])
        check(isinstance(event, dict) and set(event) == {"start", "submitted", "received", "end", "raw", "trace"} and
              isinstance(event["raw"], list) and all(isinstance(s, str) for s in event["raw"]),
              "malformed transcript")
        exact(event, start=start)
        self.check_dispatch(event["submitted"], deadline)
        self.sample_due = None
        self.advance(event["received"])
        self.advance(event["end"])
        elapsed = event["received"] - event["submitted"]
        check(elapsed > 0 and self.time <= deadline, "stalled clock or command timeout")
        raw, trace = event["raw"], event["trace"]
        self.console_rx += len(frame)
        # Console counts its LF before Windows stdout translates it to CRLF.
        self.tx_before_reply = self.console_tx
        # A manual job step queues its acknowledgement and the job result
        # in one dispatch. Neither can drain before the second is enqueued.
        queued = sum(len(line) - int(line.endswith("\r\n")) for line in raw)
        self.console_tx += queued
        self.queue_peak = max(self.queue_peak, queued)
        check(self.queue_peak <= min(self.p["queue_max"], TX_CAPACITY), "console limits", "failed")
        if step and self.native and not raw:
            # Only acquire/select before the explicit step. The job result
            # follows the acknowledgement and retains its own sequence.
            paused = [2, 0, 0, 0, 0, 0, 0, 0, 0, "", 0, 1 << self.p["port"], [], "", []]
            check(elapsed >= 1000, "inconsistent simulated duration")
            check(encode(trace) == encode(paused), "unexpected work while paused")
            return self.exchange(f"job step {self.seq}", resume=self.seq, original=event)
        # A mixed unit starts with a separate borrowed probe. Require its
        # exact trace and acknowledgement before authorizing the edit.
        mixed = resume and active["command"] == "stress_mix"
        if mixed and self.seq == resume + 1 and len(raw) == 1:
            ack = campaign_terminal(raw[0].encode("ascii"), self.p, self.seq, "job")
            exact(ack, status="Ok", **self.binding, **EMPTY)
            expected = [66, 1, 64, 1, 0, 0, 0, 0, 0, "", 0, 1 << self.p["port"], [], "", []]
            check(elapsed >= 1000, "inconsistent simulated duration")
            check(encode(trace) == encode(expected), "mixed probe trace")
            self.timing.append([self.seq, command, elapsed, 0])
            return self.exchange(line, resume=resume, original=original)
        check(len(raw) == (2 if resume else 1), "missing or extra response")
        r = campaign_terminal(raw[0].encode("ascii"), self.p, self.seq, command)
        if resume:
            exact(r, status="Ok", **self.binding, **EMPTY)
            self.timing.append([self.seq, command, elapsed, 0])
            elapsed = event["received"] - original["submitted"]
            check(elapsed <= timeout, "paused command timeout")
            command = active["command"]
            r = campaign_terminal(raw[1].encode("ascii"), self.p, resume, command)
            check(isinstance(trace, list) and trace and uint(trace[0]), "invalid callback count")
            trace = [trace[0] + 2, *trace[1:]]
            if mixed:
                check(self.seq == resume + 2 and all(uint(n) for n in trace[:4]), "missing mixed probe")
                for i, count in enumerate((66, 1, 64, 1)):
                    trace[i] += count
        elif step and self.native:
            check(r["status"] != "Ok", "unrequested automatic edit")
        if command == "discover":
            exact(r, epoch=0, profile=0, rom=None, **{k: self.binding[k] for k in ROUTE})
        elif self.selected or command == "select":
            exact(r, **self.binding)
        else:
            exact(r, **{k: None if k == "rom" else 0 for k in TARGET})
        if self.native:
            check(event["received"] - event["submitted"] >= r["elapsed_us"] + 1000,
                  "inconsistent simulated duration")
        else:
            check(r["elapsed_us"] <= elapsed + allowance(elapsed), "inconsistent device duration")
        check(r["elapsed_us"] <= timeout and r["elapsed_us"] <= self.timeout, "device deadline", "failed")
        self.timing.append([r["sequence"], command, elapsed, r["elapsed_us"]])
        if self.operations is not None and (r["tx"] or r["rx"]):
            self.operations.append(dict(sequence=r["sequence"], command=command,
                                        submitted_us=event["received"] - elapsed, received_us=event["received"],
                                        caller=r["requested"], risk=r["exposed"], confirmed=r["confirmed"],
                                        terminal_sha256=digest(encode(r))))
            if hasattr(self, "recording"):
                self.operations[-1]["scope"] = self.recording
            if self.capture_operation and r["status"] != "Ok":
                self.capture_operation(self.operations[-1])
        return r, trace, elapsed

    def command(self, line, *, span=None, step=None, refusal=None):
        command = line.split()[0]
        check((command in CHANGES) == bool(step), "maintenance gate", "rejected")
        r, trace, elapsed = self.exchange(line, step)
        scans = int(command == "stress_mix")
        recovery = changed = 0
        pairs = []
        if refusal:
            # Range planning fails before Job::start can acquire or roll back a lease.
            exact(r, status=refusal, **dict(EMPTY, primary=[refusal, 0]))
        elif r["status"] != "Ok":
            if command in ("lock", "protection"):
                self.check_failed_control(r, trace, elapsed)
            elif step and r["status"] == "StalePreimage":
                offsets = edit_result(r, step, self.width)
                self.check_timing(r, elapsed, len(offsets), scans)
                if self.native:
                    check_trace(trace, self.p, offsets, scans)
                self.resolve(r, step)
            elif command == "crc" and self.p["profile"] in (11, 12):
                raise Stop("incomplete page CRC evidence")
            elif command in (*JOBS, *CHANGES):
                try:
                    self.check_failed_job(r, elapsed, span, step)
                except Stop as error:
                    raise Stop(f"terminal {r['status']} ({error})") from error
            raise Stop("terminal " + r["status"], "inconclusive" if self.pending else "failed")
        elif command in ("protection", "lock") and self.p["profile"] in (11, 12):
            # Two F0 00 0A acquisitions, independent of the ordinary A5 path.
            original = self.p["profile"] == 11
            blocks = [3 if original else 4] + [2] * 8 + [4 if original else 3]
            exact(r, **dict(EMPTY, requested=[2560, 32], exposed=[2560, 32], tx=28, rx=64, cleanup=OK,
                            reads=1, acquisitions=2, bytes=32, corroborated_bytes=32,
                            elapsed_us=r["elapsed_us"], block_locked=int(original),
                            register_locked=int(not original), protection=blocks))
            pairs = [2560]
            self.health += 1
        elif command in ("protection", "lock") and self.p["profile"] in (8, 24):
            # Two independent F0 80 00 acquisitions. Neither query returns raw control bytes.
            locked, pages = (1, [4, 2, 2, 3]) if self.p["profile"] == 8 else (0, [2, 3, 4, 2])
            exact(r, **dict(EMPTY, requested=[128, 8], exposed=[128, 8], tx=28, rx=16, cleanup=OK,
                            reads=1, acquisitions=2, bytes=8, corroborated_bytes=8,
                            elapsed_us=r["elapsed_us"], copy_locked=locked, protection=pages))
            pairs = [128]
            self.health += 1
        elif command == "lock" and self.p["profile"] == 10:
            # Only the unlocked DS2430A fixture. Two 66 00 reads, no C3 or F0.
            exact(r, **dict(EMPTY, requested=[0, 1], exposed=[0, 1], tx=26, rx=2, cleanup=OK,
                            reads=1, acquisitions=2, bytes=1, corroborated_bytes=1,
                            elapsed_us=r["elapsed_us"], application_locked=0))
            pairs = [0]
            self.health += 1
        elif span:
            pairs = read_result(r, command, self.image, self.width, *span, profile=self.p["profile"])
            self.health += r["reads"]
        elif step:
            pairs = edit_result(r, step, self.width)
            changed = r["confirmed"]
        elif command in ("discover", "init", "recover"):
            scans = len(self.p["inventory"]) if command == "discover" else 1
            recovery = int(command == "recover")
            exact(r, **dict(EMPTY, cleanup=OK, tx=scans, elapsed_us=r["elapsed_us"]))
            if command == "discover":
                exact(r, observations=[[rom, "Ok"] for rom in self.p["inventory"]], complete=1, resumable=0)
            else:
                self.health += 1
        else:
            exact(r, **EMPTY)
        if self.native and command in ("lock", "protection"):
            self.check_control_trace(trace)
        elif self.native:
            check_trace(trace, self.p, pairs, scans, step if changed else None, recovery)
        else:
            check(trace is None, "unexpected simulated trace")
        total_bytes = self.bytes + r["bytes"] + r["verified"]
        check(total_bytes <= self.p["byte_cap"], "byte cap", "failed")
        if pairs or scans:
            traffic = []
            active_us = self.check_timing(r, elapsed, len(pairs), scans, changed, traffic=traffic)
            if self.operations is not None:
                op = self.operations[-1]
                op["traffic"], op["steps"] = traffic[0][:3], traffic[1:]
                if self.capture_operation:
                    self.capture_operation(op)
            if step:
                self.resolve(r, step)
                self.health += 1
            self.transfer_us += active_us
            frames = self.frames_per_unit(command)
            self.transfer_min += minimum_wire_us(self.p, r["tx"], r["rx"], len(pairs), scans,
                                                 changed, callbacks=True, frames=frames)
            searches, _ = wire_counts(len(pairs), scans, changed, frames)
            increments = [1, searches, frames * len(pairs), changed, r["tx"], r["rx"], 0]
            self.delta = [a + b for a, b in zip(self.delta, increments)]
        self.bytes = total_bytes
        if command == "selftest":
            self.check_health(r)
        if not refusal and command in (*JOBS, *CHANGES):
            self.progress = r["steps"]
            self.command(f"job take {r['sequence']}")
        return r

    def resolve(self, r, step):
        debits = self.debits.copy()
        if not r["confirmed"]:
            debits[str(step["risk"][0])] -= 1
        self.log.record(dict(resolved=r["sequence"], debits=dict(debits), confirmed=r["confirmed"],
                             status=r["status"]))
        self.debits, self.pending = debits, None

    def check_control_trace(self, trace, *, quarantined=False):
        application = self.p["profile"] == 10
        effects = [["lock", 0, 0], ["lock", 0, 0]] if application else []
        offset = self.p["capacity"]
        # An unlock error adds the quarantine callback after the two acquisitions.
        expected = [276 if quarantined else 275, 4, 256, 6, 0, 0, 0, 0, 2, self.p["rom"], 0, 2,
                    effects, "", [] if application else [offset, offset]]
        check(encode(trace) == encode(expected), "lock trace" if application else "physical trace")

    def check_failed_control(self, r, trace, elapsed):
        # Only native observation fixtures issue these queries. A partial
        # trace cannot establish the pair or a passive pre-dispatch refusal.
        application = self.p["profile"] == 10
        blocks = self.p["profile"] in (11, 12)
        region = [0, 1] if application else [self.p["capacity"], 32 if blocks else 8]
        fields = ("application_locked",) if application else ("copy_locked",)
        if blocks:
            fields = ("block_locked", "register_locked")
        check("protection" not in r and all(r.get(k) is None for k in fields), "decoded failed control")
        if not r["reads"]:
            span = region if r["requested"] is not None else None
            refused = ("UnsupportedProfile", "StaleBinding", "Protected", "Busy", "Timeout", "InvalidArgument")
            check(r.keys().isdisjoint(fields) and r["status"] in refused, "unexpected control refusal")
            exact(r, **dict(EMPTY, primary=[r["status"], 0], requested=span, exposed=span))
            check_trace(trace, self.p)
            return
        expected = dict(EMPTY, requested=region, exposed=region, reads=1, acquisitions=2,
                        tx=26 if application else 28, rx=2 * region[1], elapsed_us=r["elapsed_us"])
        expected.update(dict.fromkeys(fields))
        if not application and r["status"] == "ConflictingReads":
            expected.update(primary=["ConflictingReads", 0], cleanup=OK, phase="Compare", index=0, failed=region)
        else:
            # Only the tested BackendFull fault has a verified unlock trace.
            count = 0 if application else region[1]
            expected.update(status="BufferTooSmall", cleanup=["BufferTooSmall", -17],
                            bytes=count, corroborated_bytes=count)
        exact(r, **expected)
        self.check_control_trace(trace, quarantined=r["status"] == "BufferTooSmall")
        self.check_timing(r, elapsed, 1)

    def check_failed_job(self, r, elapsed, span, step):
        # stepJob records each dispatch, including a possible final failure.
        # Cancellation and release failure can follow a successful step.
        rows = r["step_evidence"]
        if step:
            action = 4 if r["command"] == "restore" else 3
            limit = 1 + int(r["command"] == "stress_mix")
            _, max_tx, max_rx = edit_counts(self.width, True)
        else:
            action = 2 if r["command"] == "verify" else 1
            offset, length, rounds = span
            group = extent(offset, length, self.width)[1] // self.width
            limit = group * rounds
            max_tx, max_rx, frames = read_counts(self.p["profile"], self.width)
            # A partial CRC frame cannot prove participation or the failed step.
            check(frames == 2, "incomplete page CRC evidence")
            exact(r, reads=r["steps"], edits=0, restores=0, accepted=0, completed=0, verified=0,
                  skipped=0, backup_retained=0, units=[])
        check(isinstance(rows, list) and len(rows) == r["steps"] <= limit, "invalid step count")
        pairs = changed = scans = 0
        for i, row in enumerate(rows):
            check(isinstance(row, list) and len(row) == 6 and all(uint(n) for n in row), "invalid step")
            kind, _, tx, rx, acquisitions, code = row
            if step and limit == 2 and i == 0:
                check(kind == 5 and not code and (tx, rx, acquisitions) == (1, 0, 0), "invalid probe")
                scans = 1
                continue
            check(kind == action and code <= 19 and (not code or i == len(rows) - 1), "invalid step status")
            check(tx <= max_tx and rx <= max_rx and acquisitions <= (0 if step else 2), "invalid step counts")
            if step:
                # Err::StalePreimage proves comparison. VerifyMismatch
                # requires a complete readback after confirmed programming.
                if code not in (0, 17, 18):
                    continue
                changed = int(code == 18 or (not code and step["before"] != step["after"]))
                pairs, want_tx, want_rx = edit_counts(self.width, changed)
                check((tx, rx, acquisitions) == (want_tx, want_rx, 0), "invalid edit counts")
            elif not code or acquisitions == 2 or code in (9, 18):
                # acquireRead counts only fully bracketed frames, even
                # when the subsequent comparison detects a conflict.
                pairs += 1
                check((tx, rx, acquisitions) == (max_tx, max_rx, 2), "invalid read counts")
        for index, key in enumerate(("tx", "rx", "acquisitions"), 2):
            check(sum(row[index] for row in rows) == r[key], "invalid step totals")
        if not step:
            def covered(count):
                sweeps, tail = divmod(count, group)
                return sweeps * length + max(0, tail * self.width - offset % self.width)

            succeeded = sum(row[-1] == 0 for row in rows)
            if rows or "rounds" in r:
                exact(r, rounds=succeeded // group)
            check(covered(succeeded) <= r["corroborated_bytes"] <= r["bytes"] <= covered(pairs)
                  and r["bytes"] == r["raw_bytes"] + r["corroborated_bytes"], "invalid read coverage")
        self.check_timing(r, elapsed, pairs, scans, changed, completed=rows[:pairs + scans])

    def frames_per_unit(self, command):
        if command in (*JOBS, "crc"):
            return read_counts(self.p["profile"], self.width)[2]
        return 2

    def check_timing(self, r, elapsed, pairs, scans=0, changed=0, *, completed=None, traffic=None):
        rows = r["step_evidence"]
        # console_host advances 1 ms per dispatch, including each
        # paused poll before a manual step. This is outside the bus time.
        active = r["elapsed_us"] - (1000 * len(rows) if self.native else 0)
        if completed is None:
            completed = rows
            tx, rx = r["tx"], r["rx"]
        else:
            tx = sum(row[2] for row in completed)
            rx = sum(row[3] for row in completed)

        frames = self.frames_per_unit(r["command"])

        def budget(duration, tx, rx, pairs, searches, copies):
            if traffic is not None:
                counts = wire_intervals(tx + rx, pairs, searches, copies, frames)
                traffic.append([*counts, (duration + allowance(duration)) * 1000, copies])
            minimum = minimum_wire_us(self.p, tx, rx, pairs, searches, copies, frames=frames)
            return minimum - allowance(minimum)

        check(min(elapsed, active) >= budget(active, tx, rx, pairs, scans, changed),
              "impossible wire duration")
        check(all(uint(row[1]) for row in rows) and sum(row[1] for row in rows) <= active,
              "operation timing")
        if self.native and frames == 1 and rows:
            # One identical full A5 frame per step, including partial caller slices.
            # FakeBus adds acquire (1 us), route selection (2 us) and unlock (1 us).
            check(active == sum(row[1] for row in rows) + 4 and len({row[1] for row in rows}) == 1,
                  "inconsistent page timing")
        editing = r["command"] in CHANGES
        for action, duration, tx, rx, _, _ in completed:
            shape = (0, 1, 0) if action == 5 else (pairs if editing else 1, 0, changed)
            check(duration >= budget(duration, tx, rx, *shape), "impossible step duration")
        return active

    def read(self, command="read", offset=0, length=None):
        if length is None and len(self.image) > self.p["limit"]:
            check(command in ("read", "crc") and offset == 0, "unsupported windowed command")
            for base in range(0, len(self.image), self.p["limit"]):
                self.read(command, base, min(self.p["limit"], len(self.image) - base))
            return
        length = len(self.image) if length is None else length
        rounds = 2 if command in ("stress", "watch") else 1
        line = f"{command} {self.target}"
        if command != "selftest":
            line += f" {offset} {length}"
        if command == "verify":
            line += " " + self.image[offset:offset + length].hex()
        if rounds > 1:
            line += " 2 100"
        return self.command(line, span=(offset, length, rounds))

    def check_health(self, r):
        exact(r, state=1, health_failures=0, health_success=self.health, health_success_percent=100,
              last_error="Ok", last_status="Ok")

    def diagnostics(self, startup=False):
        self.snapshot(startup)
        self.check_heap()

    def snapshot(self, startup=False):
        # The snapshot predates enqueueing this diagnostic's own reply.
        prior_peak = self.queue_peak
        r = self.command("diag")
        p = self.p
        exact(r, job=0, progress=self.progress, deadline_us=self.timeout, staged_deadline_us=self.timeout,
              offline_threshold=3, staged_offline_threshold=3,
              limit=p["limit"], staged_limit=p["limit"], counter_saturated=0)
        check(r["connector"] is None or uint(r["connector"], 1), "invalid connector")
        if startup:
            exact(r, bound=0, initialized=0, connector=None, observed_present=None, state=0, health_success=0,
                  health_failures=0, health_success_percent=None, last_status="Ok", last_error="Ok")
        else:
            self.check_health(r)
            exact(r, bound=1, initialized=1, observed_present=1, rom_crc_valid=1,
                  geometry=[len(self.image), 32, self.width], family=int(p["rom"][:2], 16),
                  serial=p["rom"][2:14], startup_us={9: 5, 10: 0, 25: 0}.get(p["profile"], 2000),
                  copy_hold_us=COPY_HOLD_US[p["profile"]])
        counters, console = r["telemetry"], r["console"]
        check(len(counters) == 8 and len(console) == 9 and uint(r["counter_epoch"], minimum=1)
              and all(uint(n) for n in (*counters, *console, r["rejected_lines"])), "unobservable counters")
        check(console[0] == 1 and console[7] <= console[8] <= p["queue_max"], "console limits", "failed")
        # Each request follows a complete reply. The diagnostic has not
        # queued its own reply yet. Only a persistent endpoint can have
        # traffic and a high-water mark from before this campaign.
        check(console[7] == 0, "inconsistent console accounting")
        if startup:
            if self.native:
                exact(r, counter_epoch=1, telemetry=[0] * 8)
                check(console[1:7] == [self.console_rx, self.tx_before_reply, 0, 0, 0, 0]
                      and r["rejected_lines"] == 0, "inconsistent console accounting")
            else:
                check(console[1] >= self.console_rx and console[2] >= self.tx_before_reply,
                      "inconsistent console accounting")
        if self.counters is not None:
            exact(r, counter_epoch=self.counter_epoch, rejected_lines=self.rejected)
            expected = [n + delta for n, delta in zip(self.counters, self.delta)]
            elapsed = counters[7] - self.counters[7]
            floor = max(1, self.transfer_min - allowance(self.transfer_min)) if self.transfer_us else 0
            check(counters[:7] == expected and floor <= elapsed <= self.transfer_us and
                  (not self.native or elapsed == self.transfer_us), "transfer delta", "failed")
            check(console[1] - self.console[1] == self.console_rx - self.last_rx and
                  console[2] - self.console[2] == self.tx_before_reply - self.last_tx and
                  console[3:7] == self.console[3:7] and console[8] >= self.console[8], "console loss", "failed")
        if startup and not self.native:
            # Earlier output cannot overlap the version reply on a clean endpoint.
            earlier = console[2] - self.tx_before_reply + console[4]
            check(prior_peak <= console[8] <= min(TX_CAPACITY, max(earlier, prior_peak)),
                  "inconsistent console high-water mark")
        else:
            expected_peak = prior_peak if startup else max(self.console[8], prior_peak)
            check(console[8] == expected_peak, "inconsistent console high-water mark")
        self.last_rx, self.last_tx = self.console_rx, self.tx_before_reply
        self.counters, self.console = counters, console
        self.counter_epoch, self.rejected = r["counter_epoch"], r["rejected_lines"]
        self.delta = [0] * 7
        self.transfer_min = self.transfer_us = 0

    def check_heap(self):
        p = self.p
        sample = self.command("heap")["heap"]
        # The console sends null when the board cannot supply a sample.
        check(isinstance(sample, list) and len(sample) == 4, "heap statistics unavailable")
        pool, free, minimum, largest = sample
        # HeapStats uses size_t. Both supported firmware targets are 32-bit.
        check(pool == p["pool"] and all(uint(n) and (self.native or n < 1 << 32)
                                        for n in (free, minimum, largest))
              and minimum <= free and largest <= free, "missing or inconsistent heap")
        if self.heap is None:
            self.heap = free
            self.minimum = minimum
        check(p["free_min"] <= minimum <= self.minimum and largest >= p["largest_min"] and
              self.heap - free <= p["max_drop"], "heap limits", "failed")
        self.minimum = minimum

    def select(self):
        self.command(f"select {self.p['port']} {self.p['rom']}")
        self.selected = True
        self.command("init")

    def soak(self):
        p = self.p
        self.wait(self.time)
        start = self.time
        for i in range(p["samples"]):
            due = start + i * p["cadence_us"]
            self.wait(due)
            self.sample_due = due
            self.slot_end = min(start + p["duration_us"], due + p["cadence_us"])
            offset = i * self.width % len(self.image)
            self.read("read", offset, self.width)
            self.read("crc")
            self.diagnostics()
            check(self.time <= self.slot_end, "sample overrun", "failed")
            self.slot_end = None
            self.samples += 1
        self.wait(start + p["duration_us"])

    def program(self):
        self.log.backup(self.backup, create=True)
        scheduled = self.p["mode"] == "program-soak"
        start = self.time
        for step in self.jobs:
            if scheduled and step["command"] == "restore":
                self.wait(start + self.p["duration_us"])
                scheduled = False
            if scheduled:
                due = start + self.samples * self.p["cadence_us"]
                self.wait(due)
                self.sample_due = due
                self.slot_end = min(start + self.p["duration_us"], due + self.p["cadence_us"])
            sweep = self.p["mode"] == "program-timeouts"
            if sweep:
                self.setting(step["deadline_us"])
                exact(step["binding"], **self.binding)
            base = step["risk"][0]
            check(self.image[base:base + self.width].hex() == step["before"], "stale expectation", "rejected")
            self.read("read", base, self.width)
            ticket = self.p["maintenance"]["ticket"]
            ids = " ".join(str(self.binding[k]) for k in ("connection", "configuration", "master"))
            if self.native:
                self.command("job auto 0")
            self.command(f"{step['command']} {self.target} {ticket} {ids}", step=step)
            if self.native:
                self.command("job auto 1")
            self.image[base:base + self.width] = bytes.fromhex(step["after"])
            self.read("verify" if sweep else "read", base, self.width)
            self.diagnostics()
            if scheduled:
                self.samples += 1
                self.slot_end = None
        if scheduled:
            self.wait(start + self.p["duration_us"])
        self.log.backup(self.backup)

    def bench(self):
        for _ in range(self.p["benchmark_rounds"]):
            self.read()
            self.read("crc")
            if len(self.image) <= self.p["limit"]:
                self.read("selftest")
            self.read("verify", len(self.image) - self.width, self.width)
            self.read("text", min(self.width - 1, len(self.image) - 2), 2)
            self.read("watch", 0, 1)
            if self.p["stress"]:
                self.read("stress", 0, min(self.width * 2, len(self.image)))
            self.diagnostics()

    def procedures(self):
        # Deliberately refused range and owner operations are native-only.
        self.command(f"read {self.target} {len(self.image)} 1", refusal="OutOfRange")
        self.command("recover")
        self.selected = False
        self.select()
        self.read()
        for timeout in SWEEP_US:
            self.setting(timeout)

    def setting(self, timeout):
        self.command(f"set {timeout} {self.p['limit']} 3")
        self.selected = False
        for key in ("connection", "configuration", "epoch"):
            self.binding[key] += 1
        self.health = 0
        self.timeout = timeout
        self.select()
        self.read("selftest")
        self.read("stress", 0, self.width)
        self.diagnostics()

    def run(self):
        negotiate(self.command("version"), self.p)
        self.diagnostics(startup=not self.selected)
        self.command(f"discover {self.p['port']}")
        self.select()
        if self.p["profile"] in (8, 11, 12, 24):
            self.command(f"protection {self.target}")
        if self.p["profile"] in (8, 10, 11, 12, 24):
            self.command(f"lock {self.target}")
        self.read()
        if len(self.image) <= self.p["limit"]:
            self.read("selftest")
        self.diagnostics()
        if self.jobs:
            self.program()
        elif self.p["mode"] == "soak":
            self.soak()
        else:
            self.bench()
            if self.p["mode"] == "procedures":
                self.procedures()
        self.read()
        # Cover the last heap exchange in the final loss and byte deltas.
        self.check_heap()
        self.snapshot()

    def result(self, outcome, reason=""):
        return dict(outcome=outcome, reason=reason, samples=self.samples, bytes=self.bytes,
                    elapsed_us=self.time, timing=self.timing, pending=self.pending, debits=dict(self.debits),
                    slowest=max(self.timing, key=lambda row: max(row[2:]), default=None))


def markdown(result, plan, origin, run_digest):
    # No arbitrary fields, even the error string, are safe for publication.
    fixture = {"row": "R1", "page": "P1", "shared": "P2"}.get(plan["fixture"], "private")
    lines = ["# Campaign summary", "", f"{origin} / {fixture} / {result['outcome']}", "",
             f"Workload {plan['mode']}. Transcript SHA-256 `{run_digest}`.", "",
             f"Accepted samples {result['samples']}. Logical bytes {result['bytes']}.", "",
             "| Sequence | Operation | Host µs | Device µs |", "| --- | --- | --- | --- |"]
    for seq, name, elapsed, device in result["timing"]:
        lines.append(f"| {seq} | {name} | {elapsed} | {device} |")
    if result["slowest"]:
        lines.extend(["", f"Slowest operation at sequence {result['slowest'][0]}."])
    return ("\n".join(lines) + "\n").encode()


def execute(plan, directory=None, transport=None, *, replay=False, require_live=False, worksheet=None,
            bench=None, session=None, state=None):
    """No transport means dry run. Replay never opens, resets or closes a caller's endpoint."""
    mode = "replay" if replay else "dry" if transport is None else "live" if isinstance(transport, Live) else "native"
    log = runner = None
    opened = False
    checking_captures = False
    try:
        admit(not require_live or mode == "live", "live execution required")
        p = decode(encode(plan))
        baseline, jobs = validate_plan(p)
        if p["profile"] in OBSERVATION_FIXTURES:
            admit(mode != "live" and worksheet is None and bench is None, "native observation only")
        if mode == "live":
            claim(session, transport, p, worksheet, bench)
        if worksheet is not None:
            admit(mode != "native" or isinstance(transport, Native), "native console required")
            worksheet = decode(encode(worksheet))
            check_sheet(p, worksheet, transport, replay)
        if mode == "dry":
            return dict(mode=mode, outcome="complete", jobs=jobs, live_pass=False,
                        evidence=worksheet["evidence"] if worksheet else "plan",
                        workload=p["mode"], planned_steps=len(jobs),
                        planned_samples=p["samples"] if p["mode"] == "soak" else 0)
        if p["mode"] == "program-soak":
            admit(bench is not None and worksheet is not None, "separate soak campaign required")
        admit(directory is not None, "private directory required")
        if not replay:
            admit(isinstance(transport, (Native, Live)), "transport")
        files = bench.files if bench else None
        log = Journal(directory, p, replay, files)
        if worksheet and not bench:
            receipt = (read_json(log.path / "run.json") if replay else
                       dict(run_id=token_hex(16), simulated=True))
            files = log.files = Evidence(log.path, receipt)
            if not replay:
                files.document("run.json", receipt)
        if mode == "native":
            transport.workdir = log.path
            if state is None:
                state = transport.state
        header = dict(plan=p, runner=revision(), baseline=digest(baseline))
        instrument = None
        if worksheet is not None:
            header["worksheet_sha256"] = digest(encode(worksheet))
            recording = bench.scope if bench else files.scope(0)
            header["case_sha256"] = recording
            if not replay:
                if session:
                    decide = session.decide
                else:
                    required = actions(p, jobs)
                    scope = bench.scope if bench else header["worksheet_sha256"]
                    grant = synthetic_grants(worksheet, transport.clock, scope, required)
                    decide = partial(grant.decide, required, scope)
                decide()
                if bench:
                    instrument = bench.instrument
                    bench.begin()
            if jobs:
                header["load_sha256"] = load_test(log.path, worksheet, replay, instrument, p, files,
                                                  recording)
        if replay:
            saved = log.record()
            check(isinstance(saved, dict) and saved.keys() == header.keys() | {"origin"},
                  "unexpected campaign header")
            exact(saved, **header)
            origin = saved["origin"]
        else:
            origin = mode
            log.record(dict(header, origin=origin))
        admit(origin in ("live", "native") and (origin == "native") == (p["framework"] == "native"),
              "wrong evidence origin")
        admit(origin == "native" or p["mode"] not in ("procedures", "program-timeouts"), "simulation only")
        runner = Runner(p, baseline, jobs, log, transport, origin)
        if state:
            for field in CONTINUATION:
                setattr(runner, field, state[field])
        if worksheet is not None:
            runner.operations = []
            runner.recording = recording
            if not replay or bench:
                def measure(op):
                    capture_one(log.path, p, worksheet, op, replay, instrument, files)
                    if bench:
                        bench.measure(op, replay)
                runner.capture_operation = measure
        if not replay:
            if worksheet is not None:
                def guard(active=None):
                    return decide(partial(files.verify, journal=log) if active else None)
                runner.guard = guard
                if bench:
                    bench.checkpoint("dispatch")
            if mode == "live":
                transport.guard = runner.guard or runner.now
            opened = True
            frozen_call(transport.open, p)
        runner.run()
        if opened:
            opened = False
            try:
                transport.close()
            except ERRORS:
                if bench:
                    bench.cleanup_failed = True
                raise
        closure = log.record() if replay else log.record({"closed": runner.now()})
        runner.advance(closure["closed"])
        result = runner.result("complete")
        if worksheet is not None:
            checking_captures = True
            if not bench and not replay:
                files.verify()
            result.update(evidence="synthetic" if files.simulated else "owner",
                          **captures(log.path, p, worksheet, runner.operations, True))
            if bench:
                result.update(acquisition_sha256=bench.finish(runner.operations))
            checking_captures = False
        label = "synthetic" if files and files.simulated else origin
        log.finish(result, markdown(result, p, label, log.hash.hexdigest()))
        if state is not None:
            state.update({key: getattr(runner, key) for key in CONTINUATION})
        return dict(result, mode=mode, live_pass=False)
    except ERRORS as error:
        default = None if runner else "inconclusive" if replay and not require_live else "rejected"
        outcome, reason = failure(error, default)
        if runner is not None and runner.pending:
            outcome = "inconclusive"
        result = runner.result(outcome, reason) if runner else dict(outcome=outcome, reason=reason)
        if hasattr(error, "ranges"):
            result.update(error.ranges)
        if log and replay and runner and not checking_captures and outcome != "inconclusive":
            # A terminal failure (including a resolved stale preimage) is
            # conclusive only if the recorded stop agrees with replay.
            try:
                log.record({"stopped": result})
                check(not log.file.read(1), "trailing evidence")
            except ERRORS:
                result["outcome"] = "inconclusive"
        elif log and not replay:
            try:
                log.record({"stopped": result})
            except (OSError, Stop):
                pass
        return dict(result, mode=mode, live_pass=False)
    finally:
        if opened:
            try:
                transport.close()
            except ERRORS:
                if bench:
                    bench.cleanup_failed = True
        if log:
            log.file.close()
