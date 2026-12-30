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
            sync(self.file, line)
        self.hash.update(line)
        return value

    def backup(self, image, create=False):
        path = self.path / "backup.bin"
        if create:
            self.used += len(image)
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
        if not self.replay:
            self.used += len(summary)
            with (self.path / "summary.md").open("xb") as stream:
                sync(stream, summary)
        self.record({"final": result, "digest": self.hash.hexdigest()})
        if self.replay:
            check(not self.file.read(1), "trailing evidence")


class FakeClock:
    def __init__(self):
        self.us = 0

    def now(self):
        return self.us

    def wait(self, target):
        self.us = max(self.us, target)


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
        while True:
            try:
                line = self.responses.get(timeout=max(0, deadline - time.monotonic()))
            except queue.Empty as error:
                raise Stop("native response timeout") from error
            check(line and len(line) <= FRAME, "lost native reply")
            if line.startswith(b"#"):
                self.clock.us += 1000
                return lines, decode(line[1:])
            check(len(lines) < 2, "unsolicited reply")
            lines.append(line)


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
              self.owner.verify_image(plan) and self.current(plan, "version", None),
              "physical identity or authority", "rejected")
        policy = self.owner.modem_policy(plan)
        check(len(policy) == 2 and all(type(x) is bool for x in policy), "modem policy", "rejected")
        self.endpoint.configure(plan["endpoint"], *policy)
        self.endpoint.open()
        self.opened = True

    def close(self):
        if self.opened:
            self.endpoint.close()
            self.opened = False

    def setup(self, plan, sequence, step):
        if step is not None:
            check(self.owner.reserve(plan, sequence, step), "owner reservation", "rejected")
        return b""

    def exchange(self, frame, timeout, setup=b""):
        port = self.endpoint
        check(port.clean(), "unsolicited input or loss")
        end = self.clock.now() + timeout
        check(port.write(frame, timeout) == len(frame), "short outbound write")
        left = end - self.clock.now()
        check(left > 0, "write timeout")
        raw = port.readline(FRAME + 1, left)
        check(port.clean(), "extra bytes or loss")
        return [raw], None
