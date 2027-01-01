"""Attended case selection, checkpoints and independent offline reconciliation."""

from pathlib import Path
from secrets import token_hex

from check_promptset import HIL, available, deferred_ci, pending_software, validate as reports
from hil_acquisition import Measurements
from hil_bench import GrantCheck, actions
from hil_campaign import ERRORS, _attended, execute
from hil_capture import image_digest
from hil_io import Evidence, Live, Native, call_owner, digest, frozen_call
from hil_matrix import ROOT, STEPS, delivered, read_json, validate
from hil_plan import admit, validate_plan
from hil_protocol import check, decode, encode, failure
from hil_reviews import load_reviews


def scope_for(frozen, index):
    return digest(encode([digest(encode(frozen)), index]))


def software_ready():
    stages, status = reports(ROOT)
    campaign = next(s for s in stages if s["id"] == HIL)
    return (not deferred_ci(stages) and not pending_software(stages, status)
            and all(status[n] == "COMPLETE" for n in (38, 61, 62, 66))
            and available(campaign, status))


def terminal(index, row, outcome, **details):
    return dict(index=index, case=row["case"], operation=row["operation"], outcome=outcome,
                case_sha256=digest(encode(row)), **details)


def wear(rows):
    """Reserve worst cases across all corners for each physical unit and address."""
    ledger = {}
    for row in rows:
        sheet = row.get("sheet")
        if not sheet or not sheet["wear"]:
            continue
        unit = sheet["identity"]["unit"] if sheet["evidence"] == "owner" else row["plan"]["rom"]
        entries = ledger.setdefault(unit, {})
        for base, costs in sheet["wear"].items():
            entry = entries.setdefault(base, dict(remaining=costs["budget"], reserved=0))
            entry["reserved"] += sum(costs[k] for k in ("attempts", "restoration", "recovery"))
            admit(entry["remaining"] == costs["budget"] and entry["reserved"] <= entry["remaining"],
                  "campaign wear exceeded")
    return ledger


class Admission:
    """One owner decision path from preflight through the final receipt."""

    def __init__(self, frozen, owner, authorization, images):
        admit(isinstance(authorization, dict) and set(authorization) == {"pin", "grants"}
              and authorization["pin"] == digest(encode(frozen)), "private authorization required")
        self.owner, self.rows = owner, frozen["rows"][:-1]
        pins = authorization["grants"]
        admit(isinstance(pins, list) and len(pins) == len(self.rows), "grant count")
        self.images, self.grants = images, []
        self.ready = None
        for i, row in enumerate(self.rows):
            required = actions(row["plan"], validate_plan(row["plan"])[1])
            admit(set(pins[i]) == set(required), "grant selection")
            snapshot = lambda keys, n=i: call_owner(owner.grant_snapshot, n, keys)
            grant = GrantCheck(pins[i], None, owner.clock, snapshot)
            scope = scope_for(frozen, i)
            grant.decide(required, scope)
            self.grants.append((grant, required, scope))

    def select(self, index):
        self.index = index
        self.row = self.rows[index]
        self.grant, self.required, self.scope = self.grants[index]

    def decide(self, verify=None, remaining=1):
        def originals():
            image = self.row["image"]
            admit(image_digest(self.images[image]) == image, "changed owner image")
            if verify:
                verify()

        now = self.grant.decide(self.required, self.scope, originals)
        calibration = self.row["sheet"]["instrument"]
        admit(now >= calibration["valid_from_us"] and now + remaining <= calibration["expires_us"],
              "stale calibration")
        return now

    def instrument(self, kind, binding):
        self.decide()
        return call_owner(self.owner.instrument, self.index, kind, binding)

    def take(self, transport, plan, worksheet, bench):
        ready, self.ready = self.ready, None
        return (ready is not None and ready[0] is transport and ready[1] is bench
                and transport.clock is self.owner.clock and
                encode(plan) == encode(self.row["plan"]) and encode(worksheet) == encode(self.row["sheet"]))

    def dispatch(self, transport, bench, path, state):
        self.ready = transport, bench
        return execute(self.row["plan"], path, transport, worksheet=self.row["sheet"],
                       bench=bench, session=self, state=state)


def reconcile(row, path, files, state):
    """Only a successful replay can supply state for the next case."""
    bench = Measurements(path, files.scope(int(path.name)), row["schedule"], files=files)
    result = execute(row["plan"], path, replay=True, worksheet=row["sheet"], bench=bench, state=state)
    check(result["outcome"] == "complete" and not result["pending"], "incomplete replay")
    if row["plan"]["mode"] in ("soak", "program-soak"):
        check(result["samples"] == row["plan"]["samples"], "short soak")
    delivered(row, result)
    return dict(journal=image_digest(path / "private.jsonl"), samples=result["samples"],
                captures=result["captures"], debits=result["debits"],
                acquisition=result["acquisition_sha256"], waveforms=result["capture_sha256"])


def excluded(i, row, selection):
    return terminal(i, row, "excluded", **selection, reason="no linked optional route")


def audit(frozen, directory, selections, originals=None):
    """Case 59 always reads stored outcomes and derives the entire file set again."""
    rows = frozen["rows"]
    receipt = read_json(directory / "run.json")
    check(set(receipt) == {"run_id", "authorization", "simulated", "wear"} and
          type(receipt["simulated"]) is bool and (receipt["simulated"] or frozen["evidence"] == "owner")
          and receipt["wear"] == wear(rows), "run receipt")
    files = Evidence(directory, receipt)
    files.keep(directory / "run.json", digest(encode(receipt)))
    check(encode(files.document("matrix.json")) == encode(frozen), "wrong campaign")
    reviewed, results, states = [], [], {}
    for i, (row, selection) in enumerate(zip(rows[:-1], selections, strict=True)):
        result = files.document(f"{i}.result")
        if row["expected"] == "excluded":
            expected = excluded(i, row, selection)
        else:
            state = states[i] = states.get(selection["observation"], {}).copy()
            details = reconcile(row, directory / str(i), files, state)
            expected = terminal(i, row, "complete", **selection, **details, cleanup="safe")
            check(files.document(f"{i}.steps") == [dict(scope=files.scope(i), step=s) for s in STEPS],
                  "stale checkpoint")
            reviewed.append(i)
        expected["simulated"] = files.simulated
        check(encode(result) == encode(expected), "substituted outcome")
        results.append(result)
    final = terminal(len(results), rows[-1], "complete", reviewed=reviewed, files=files.hashes.copy(),
                     simulated=files.simulated, evidence_sha256=digest(encode(files.hashes)), qualified=[])
    if originals:
        check(files.hashes == originals.hashes, "edited originals")
    else:
        check(encode(files.document(f"{len(results)}.result")) == encode(final) and
              encode(files.document("results.json")) == encode(results + [final]), "stale audit")
    files.verify(exact=True)
    return results + [final]


def replay(frozen, directory):
    return audit(frozen, directory, validate(frozen))


def run_case(index, row, files, selection, observation, transport, session, state):
    plan, sheet = row["plan"], row["sheet"]
    path, scope = files.path / str(index), files.scope(index)
    steps, safe, result = [], True, {}

    def checkpoint(step):
        check(step == STEPS[len(steps)], "checkpoint order")
        if session:
            remaining = 1 if step in ("release", "replay") else plan["total_us"]
            session.decide(remaining=remaining)
            admit(call_owner(session.owner.checkpoint, index, step, session.scope) is True, "operator stopped")
            session.decide(remaining=remaining)
        steps.append(dict(scope=scope, step=step))

    try:
        if session:
            session.select(index)
        checkpoint("identity")
        if observation is not None:
            check(observation["outcome"] == "complete" and state, "local observation")
            if session:
                admit(call_owner(frozen_call, session.owner.review_read, index, observation) is True,
                      "local observation not accepted")
            files.verify()
        checkpoint("wiring")
        bench = Measurements(path, scope, row["schedule"], instrument=session.instrument if session else None,
                             checkpoint=checkpoint, files=files)
        try:
            if session:
                owner = session.owner
                transport = call_owner(owner.transport, index)
                admit(type(transport) is Live and not transport.opened and transport.clock is owner.clock,
                      "closed owner endpoint required")
            checkpoint("baseline")
            result = (session.dispatch(transport, bench, path, state.copy()) if session else
                      execute(plan, path, transport, worksheet=sheet, bench=bench))
        finally:
            safe = False
            released = not session or call_owner(owner.safe_release, index, session.scope) is True
            safe = released and not bench.cleanup_failed
        check(safe, "unsafe release")
        check(result["outcome"] == "complete", result["reason"], result["outcome"])
        checkpoint("release")
        details = reconcile(row, path, files, state)
        checkpoint("replay")
        files.verify()
        files.document(f"{index}.steps", steps)
        return terminal(index, row, "complete", **selection, **details, cleanup="safe")
    except ERRORS as error:
        outcome, reason = failure(error, None if safe else "inconclusive")
        return terminal(index, row, outcome, **selection, steps=steps,
                        cleanup="safe" if safe else "unconfirmed", quarantine=not safe or bool(
                            result.get("pending") or result.get("debits") or plan["maintenance"] and
                            any(s["step"] == "dispatch" for s in steps)),
                        pending=result.get("pending"), debits=result.get("debits", {}), reason=reason)


def run(frozen, directory, *, console=None, program=False, images=(), attended=False,
        owner=None, authorization=None):
    """A fresh destination is mandatory. Restart means audit only, never resume."""
    frozen = decode(encode(frozen))
    selections = validate(frozen)
    rows = frozen["rows"]
    admit(type(attended) is bool and program is frozen["program"], "explicit programming selection")
    ledger = wear(rows)
    image_paths = {image_digest(p): p for p in images}
    if attended:
        admit(frozen["evidence"] == "owner" and not console and owner is not None and
              authorization is not None and software_ready() and
              sorted(image_paths) == frozen["images"] and
              encode(load_reviews(ROOT)) == encode(frozen["reviews"]), "owner image or scope")
    else:
        admit(frozen["evidence"] == "synthetic" and owner is None and authorization is None and
              not images and console and [image_digest(console)] == frozen["images"], "rehearsal only")
    directory = Path(directory)
    directory.mkdir(mode=0o700, parents=True, exist_ok=False)
    run_id = token_hex(16)
    session = refused = None
    receipt = dict(run_id=run_id, wear=ledger, authorization=None, simulated=not attended)
    if attended:
        try:
            session = Admission(frozen, owner, authorization, image_paths)
            admit(type(owner.simulated) is bool, "owner origin")
            receipt.update(simulated=owner.simulated, authorization=digest(encode(authorization)))
            if ledger:
                approved = call_owner(frozen_call, owner.reconcile_wear, run_id, ledger)
                admit(encode(approved) == encode(dict(run_id=run_id, ledger=ledger, pending=[])),
                      "fresh wear reconciliation required")
        except ERRORS as error:
            refused = failure(error, "rejected")[0]
    files = Evidence(directory, receipt)
    files.document("matrix.json", frozen)
    files.document("run.json", receipt)
    results, states, consoles = [], {}, {}
    dependencies = {item["observation"] for item in selections}
    stopped = False
    token = _attended.set(None if refused else session)
    try:
        for i, row in enumerate(rows):
            if row["case"] == 59:
                try:
                    result = audit(frozen, directory, selections, files)[-1]
                except ERRORS:
                    result = terminal(i, row, "inconclusive", qualified=[], reason="incomplete evidence",
                                      simulated=files.simulated)
            elif row["expected"] == "excluded":
                result = excluded(i, row, selections[i])
            elif refused:
                result = terminal(i, row, refused, reason="private grant preflight")
            elif stopped:
                result = terminal(i, row, "blocked", reason="earlier stop")
            else:
                selection = selections[i]
                prior = selection["observation"]
                observation = results[prior] if prior is not None else None
                state = states[i] = states.get(prior, {}).copy()
                transport = None
                if not attended:
                    transport = consoles.pop(prior) if observation else Native(console)
                    transport.hold = i in dependencies
                    if transport.hold:
                        consoles[i] = transport
                result = run_case(i, row, files, selection, observation, transport, session, state)
            result["simulated"] = files.simulated
            files.document(f"{i}.result", result)
            results.append(result)
            stopped |= result["outcome"] != row["expected"]
    finally:
        _attended.reset(token)
        for io in consoles.values():
            io.hold = False
            io.close()
    files.document("results.json", results)
    return results
