"""Bounded private journal and byte transports for hil.py."""

import hashlib
import os
from pathlib import Path
import queue
import shutil
from tempfile import TemporaryDirectory
import subprocess
import threading
import time

from hil_plan import OBSERVATION_FIXTURES
from hil_protocol import FRAME, Stop, check, decode, encode, uint

RECORD = 131072
MAX_MATRIX = 4 << 20


def digest(data):
    return hashlib.sha256(data).hexdigest()


def image_digest(path):
    image = hashlib.sha256()
    with open(path, "rb") as stream:
        for chunk in iter(lambda: stream.read(65536), b""):
            image.update(chunk)
    return image.hexdigest()


def read_json(path, limit=MAX_MATRIX):
    with path.open("rb") as stream:
        raw = stream.read(limit + 1)
    check(0 < len(raw) <= limit, "document size", "rejected")
    return decode(raw)


def save(path, obj):
    data = encode(obj)
    check(len(data) <= MAX_MATRIX, "matrix size", "rejected")
    with path.open("xb") as stream:
        sync(stream, data)


class Evidence:
    """One inventory, populated from original bytes on write or consumption."""

    def __init__(self, path, receipt):
        self.path, self.receipt = path, receipt
        self.simulated = receipt["simulated"]
        self.hashes = {}

    def scope(self, i):
        return digest(encode([self.receipt, i]))

    def keep(self, path, sha):
        key = path.relative_to(self.path).as_posix()
        check(self.hashes.setdefault(key, sha) == sha, "replaced original")

    def document(self, name, value=None):
        path = self.path / name
        if value is None:
            value = read_json(path)
        else:
            save(path, value)
        self.keep(path, digest(encode(value)))
        return value

    def verify(self, exact=False, journal=None):
        expected = self.hashes
        if journal:
            # The append stream is still open. Include its synced pending debit.
            name = (journal.path / "private.jsonl").relative_to(self.path).as_posix()
            expected = expected | {name: journal.hash.hexdigest()}
        for name, sha in expected.items():
            check(image_digest(self.path / name) == sha, "changed evidence")
        if exact:
            paths = {p.relative_to(self.path).as_posix() for p in self.path.rglob("*") if not p.is_dir()}
            check(paths == self.hashes.keys(), "unexpected evidence")


def revision():
    root = Path(__file__).parent
    return digest(b"".join((root / f).read_bytes() for f in
                           ("hil.py", "hil_campaign.py", "hil_plan.py", "hil_protocol.py", "hil_io.py",
                            "hil_bench.py", "hil_capture.py", "hil_worksheet.py", "hil_reviews.py",
                            "hil_acquisition.py", "hil_matrix.py", "hil_cases.py", "check_promptset.py")))


def call_owner(function, *args):
    """Adapter exceptions are never runner control flow or public text."""
    try:
        return function(*args)
    except Exception:
        raise Stop("adapter failure") from None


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

    def __init__(self, path, plan, replay=False, files=None):
        self.files = files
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
            if self.files:
                self.files.keep(path, digest(image))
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
        if self.files:
            self.files.keep(self.path / "private.jsonl", self.hash.hexdigest())
            self.files.keep(path, digest(summary))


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
        self.expected_image = None
        self.hold = False
        self.state = {}
        self.responses = queue.Queue(maxsize=4)

    def open(self, plan):
        if self.process:
            return
        source = Path(self.executable).resolve()
        if self.expected_image:
            self.private = TemporaryDirectory(dir=self.workdir)
            binary = Path(self.private.name) / source.name
            shutil.copyfile(source, binary)
            binary.chmod(0o700)
            check(image_digest(binary) == self.expected_image, "console digest", "rejected")
            source = binary
        args = [str(source), "--campaign"]
        if plan["profile"] in OBSERVATION_FIXTURES:
            args.append(OBSERVATION_FIXTURES[plan["profile"]])
        self.process = subprocess.Popen(args,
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
        if self.hold:
            return
        try:
            self._shutdown()
        finally:
            if hasattr(self, "private"):
                self.private.cleanup()

    def _shutdown(self):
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
        self.guard = None

    def current(self, plan, command, step):
        return call_owner(self.owner.current, plan, command, step)

    def open(self, plan):
        check(self.guard is not None, "admitted campaign required", "rejected")
        check(plan["framework"] != "native" and plan["endpoint"] != "fake" and
              call_owner(frozen_call, self.owner.verify_image, plan) is True and
              frozen_call(self.current, plan, "version", None) is True,
              "physical identity or authority", "rejected")
        policy = call_owner(frozen_call, self.owner.modem_policy, plan)
        check(len(policy) == 2 and all(type(x) is bool for x in policy), "modem policy", "rejected")
        call_owner(self.endpoint.configure, plan["endpoint"], *policy)
        check(frozen_call(self.current, plan, "version", None) is True, "authority withdrawn", "rejected")
        self.guard()
        self.opened = True  # close even when open only partially succeeds
        call_owner(self.endpoint.open)

    def close(self):
        if self.opened:
            call_owner(self.endpoint.close)
            self.opened = False
        self.guard = None

    def setup(self, plan, sequence, step):
        check(self.opened, "closed endpoint")
        if step is not None:
            check(call_owner(self.owner.reserve, plan, sequence, step) is True, "owner reservation", "rejected")
        return b""

    def prepare(self):
        check(call_owner(self.endpoint.clean) is True, "unsolicited input or loss")

    def exchange(self, frame, submitted, deadline):
        check(self.opened, "closed endpoint")
        left = deadline - submitted
        check(left > 0, "pre-write timeout")
        check(call_owner(self.endpoint.write, frame, left) == len(frame), "short outbound write")
        read_start = self.clock.now()
        check(submitted <= read_start < deadline, "write timeout")
        # Hand off the bytes before any trailing check can discard them.
        return [call_owner(self.endpoint.readline, FRAME + 1, deadline - read_start)], read_start

    def check_receipt(self, read_start, received, deadline):
        check(read_start <= received <= deadline, "read timeout")
        check(call_owner(self.endpoint.clean) is True, "extra bytes or loss")
