"""Bounded private journal and byte transports for hil.py."""

import hashlib
import os
from pathlib import Path
import queue
import subprocess
import threading
import time

from hil_protocol import FRAME, Stop, check, decode, encode, uint

RECORD = 131072


def digest(data):
    return hashlib.sha256(data).hexdigest()


def revision():
    root = Path(__file__).parent
    return digest(b"".join((root / f).read_bytes() for f in
                           ("hil.py", "hil_campaign.py", "hil_plan.py", "hil_protocol.py", "hil_io.py")))


def frozen_call(callback, *args):
    """Keep the plan and pending debit private to the runner, even after return."""
    snapshot = encode(args)
    supplied = decode(snapshot)
    result = callback(*supplied)
    check(encode(supplied) == snapshot, "owner changed frozen inputs", "rejected")
    return result


def sync(stream, data):
    check(stream.write(data) == len(data), "short checkpoint")
    stream.flush()
    os.fsync(stream.fileno())


class Journal:
    """Append-only. Replay consumes the original events and recomputes all decisions."""

    def __init__(self, path, plan, replay=False):
        self.path = Path(path)
        self.replay = replay
        self.limit = plan["storage_cap"]
        self.used = 0
        self.hash = hashlib.sha256()
        if not replay:
            # Windows inherits the owner's private parent ACL. Explicit
            # 0700 there can exclude the restricted token running CTest.
            self.path.mkdir(mode=0o777 if os.name == "nt" else 0o700, parents=True, exist_ok=False)
        self.file = (self.path / "private.jsonl").open("rb" if replay else "xb")

    def record(self, value=None):
        if self.replay:
            line = self.file.readline(RECORD + 1)
            check(line.endswith(b"\n"), "missing finalization or interrupted transcript")
            found = decode(line)
            check(value is None or encode(found) == encode(value), "stale or reordered evidence")
            value = found
        else:
            line = encode(value) + b"\n"
        self.used += len(line)
        check(len(line) <= RECORD and self.used <= self.limit, "storage cap")
        if not self.replay:
            # A failed flush/fsync can leave a complete but uncommitted
            # resolution visible. Discard only the attempted append.
            offset = self.file.tell()
            try:
                sync(self.file, line)
            except (OSError, Stop, KeyboardInterrupt):
                self.file.seek(offset)
                self.file.truncate()
                os.fsync(self.file.fileno())
                raise
        self.hash.update(line)
        return value

    def backup(self, image, create=False):
        path = self.path / "backup.bin"
        if create:
            self.used += len(image)
            check(self.used <= self.limit, "storage cap")
            if not self.replay:
                with path.open("xb") as stream:
                    sync(stream, image)
                if os.name == "posix":
                    fd = os.open(self.path, os.O_RDONLY)
                    try:
                        os.fsync(fd)
                    finally:
                        os.close(fd)
        with path.open("rb") as stream:
            check(stream.read(len(image) + 1) == image, "unverified backup", "rejected")

    def finish(self, result, summary):
        self.used += len(summary)
        check(self.used <= self.limit, "storage cap")
        self.record({"final": result, "digest": self.hash.hexdigest()})
        path = self.path / "summary.md"
        if self.replay:
            check(not self.file.read(1), "trailing evidence")
            with path.open("rb") as stream:
                check(stream.read(len(summary) + 1) == summary, "stale summary")
        else:
            with path.open("xb") as stream:
                sync(stream, summary)


class FakeClock:
    def __init__(self):
        self.us = 0

    def now(self):
        return self.us

    def wait(self, target):
        self.us = max(self.us, target)


class NativeReplyError(Stop):
    """Keep terminal bytes even if the simulator cannot supply a time or trace."""

    def __init__(self, error, replies, timed):
        super().__init__(str(error) if isinstance(error, Stop) else type(error).__name__)
        self.replies, self.timed = replies, timed


class Native:
    """Line boundaries starting with # or @ belong only to console_host --campaign."""

    def __init__(self, executable):
        self.executable = executable
        self.clock = FakeClock()
        self.process = None
        self.responses = queue.Queue(maxsize=4)

    def open(self, plan):
        self.process = subprocess.Popen([str(Path(self.executable).resolve()), "--campaign"],
                                        stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.thread = threading.Thread(target=self._read, daemon=True)
        self.thread.start()

    def _read(self):
        while True:
            line = self.process.stdout.readline(FRAME + 1)
            try:
                self.responses.put_nowait(line)
            except queue.Full:
                return
            if not line or len(line) > FRAME:
                return

    def close(self):
        if not self.process:
            return
        try:
            self.process.stdin.close()
            check(self.process.wait(timeout=3) == 0, "native exit")
        finally:
            if self.process.poll() is None:
                self.process.kill()
                self.process.wait()
            self.thread.join(timeout=3)
            self.process.stdout.close()
        check(not self.thread.is_alive() and self.responses.qsize() == 1
              and self.responses.get_nowait() == b"", "trailing native output")

    def current(self, plan, command, step):
        return True

    def setup(self, plan, sequence, step):
        if step is None:
            return b""
        return (f"@grant {plan['port']} {plan['profile']} {step['command']} {sequence} "
                f"{step['caller'][0]} {step['before']} {step['data']}\n").encode("ascii")

    def exchange(self, frame, timeout, setup=b""):
        deadline = time.monotonic() + timeout / 1e6
        pipe = self.process.stdin
        check(pipe.write(setup + frame) == len(setup) + len(frame), "short native write")
        pipe.flush()
        lines = []
        timed = False
        try:
            while True:
                try:
                    line = self.responses.get(timeout=max(0, deadline - time.monotonic()))
                except queue.Empty as error:
                    raise Stop("native response timeout") from error
                if line.startswith(b"#") and len(line) <= FRAME:
                    break
                # Retain even the offending fragment. _read bounds each
                # read to FRAME + 1 and we stop at the third reply.
                lines.append(line)
                check(line and len(line) <= FRAME, "lost native reply")
                check(len(lines) <= 2, "unsolicited reply")
            # Manual acknowledgement and terminal share one dispatch.
            durations = [decode(raw)["elapsed_us"] for raw in lines]
            check(all(uint(us) for us in durations), "invalid native duration")
            self.clock.us += 1000 + max(durations, default=0)
            timed = True
            return lines, decode(line[1:])
        except (Stop, KeyError, TypeError) as error:
            raise NativeReplyError(error, lines, timed) from error


class Live:
    """Caller supplies an approved closed endpoint, independent grant and monotonic clock.

    The owner must enforce the supplied I/O timeout, report loss and pending
    bytes, and never retry, reopen or change modem lines on error.
    """

    def __init__(self, endpoint, owner, clock):
        self.endpoint, self.owner, self.clock = endpoint, owner, clock
        self.opened = False

    def current(self, plan, command, step):
        return self.owner.current(plan, command, step)

    def open(self, plan):
        check(plan["framework"] != "native" and plan["endpoint"] != "fake" and
              frozen_call(self.owner.verify_image, plan) is True and
              frozen_call(self.current, plan, "version", None) is True,
              "physical identity or authority", "rejected")
        policy = frozen_call(self.owner.modem_policy, plan)
        check(len(policy) == 2 and all(type(x) is bool for x in policy), "modem policy", "rejected")
        self.endpoint.configure(plan["endpoint"], *policy)
        check(frozen_call(self.current, plan, "version", None) is True, "authority withdrawn", "rejected")
        self.endpoint.open()
        self.opened = True

    def close(self):
        if self.opened:
            self.endpoint.close()
            self.opened = False

    def setup(self, plan, sequence, step):
        if step is not None:
            check(self.owner.reserve(plan, sequence, step) is True, "owner reservation", "rejected")
        return b""

    def prepare(self):
        check(self.endpoint.clean() is True, "unsolicited input or loss")

    def exchange(self, frame, submitted, deadline):
        left = deadline - submitted
        check(left > 0, "pre-write timeout")
        check(self.endpoint.write(frame, left) == len(frame), "short outbound write")
        read_start = self.clock.now()
        check(submitted <= read_start < deadline, "write timeout")
        # Hand off the bytes before any trailing check can discard them.
        return [self.endpoint.readline(FRAME + 1, deadline - read_start)], read_start

    def check_receipt(self, read_start, received, deadline):
        check(read_start <= received <= deadline, "read timeout")
        check(self.endpoint.clean() is True, "extra bytes or loss")
