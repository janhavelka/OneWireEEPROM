#!/usr/bin/env python3
"""Plan, simulate or replay a OneWireEEPROM campaign without opening a port."""

import argparse
import json
from pathlib import Path
import sys

from check_promptset import HIL, HIL_CASES, CheckError, available, pending_software, validate
from hil_bench import worksheet
from hil_capture import image_digest, read_record
from hil_campaign import EXIT, execute
from hil_cases import replay, run
from hil_io import Native, digest
from hil_matrix import pin, read_json, save
from hil_plan import OBSERVATION_FIXTURES, admit, fixture
from hil_protocol import decode, encode


ROOT = Path(__file__).resolve().parents[1]


def campaign_plan(stages, status):
    """Report dependencies and evidence gaps. This never evaluates a grant."""
    by_id = {stage["id"]: stage for stage in stages}
    complete = {n for n, state in status.items() if state == "COMPLETE"}
    cases = []
    for n in HIL_CASES:
        stage = by_id[n]
        choices = stage["requires_any"]
        cases.append({
            "id": n,
            "procedure": stage["file"],
            "report": f"docs/reports/prompt_{n}.md",
            "state": status[n],
            "missing_required": [d for d in stage["depends_on"] if d not in complete],
            "needs_one_of": [] if complete.intersection(choices) else choices,
        })
    remaining = pending_software(stages, status)
    return {
        "campaign": by_id[HIL]["file"],
        "mode": "offline",
        "hardware_authorized": False,
        "pending_software": remaining,
        "blocked": [n for n, state in status.items() if state == "BLOCKED"],
        "software_handoff": (not remaining and {62, 66} <= complete
                             and available(by_id[HIL], status)),
        "cases": cases,
    }


def matrix_command(args, owner):
    """Public output contains only dispositions. Private owner injects closed adapters."""
    try:
        admit(not args.worksheet and not args.require_live, "incompatible flags")
        if args.pin:
            admit(not args.grant and not args.evidence, "pin only")
            frozen = pin(args.console, args.program, args.matrix, args.image, args.source)
            save(args.pin, frozen)
            print(json.dumps(dict(pin=digest(encode(frozen)), cases=len(frozen["rows"]),
                                  evidence=frozen["evidence"], live_pass=False)))
            return 0
        admit(args.evidence and not args.matrix and not args.source, "evidence directory required")
        frozen = read_json(args.rehearse or args.attended or args.audit)
        if args.audit:
            admit(not (args.console or args.grant or args.program or args.image), "audit is offline")
            results = replay(frozen, args.evidence)
        else:
            attended = bool(args.attended)
            admit(attended == bool(args.grant), "private grants required")
            results = run(frozen, args.evidence, console=args.console, images=args.image,
                          program=args.program, attended=attended, owner=owner if attended else None,
                          authorization=read_json(args.grant, 65536) if attended else None)
        public = [{k: row[k] for k in ("index", "case", "operation", "outcome")} for row in results]
        outcome = next((r["outcome"] for r in results if r["outcome"] in
                        ("failed", "rejected", "inconclusive")), "complete")
        evidence = "synthetic" if results[-1]["simulated"] else frozen["evidence"]
        verification = "consistent-unverified" if outcome == "complete" else "incomplete"
        print(json.dumps(dict(outcome=outcome, evidence=evidence, verification=verification,
                              cases=public, live_pass=False)))
        return EXIT[outcome]
    except (Exception, KeyboardInterrupt):
        outcome = "inconclusive" if args.audit else "rejected"
        print(json.dumps(dict(outcome=outcome, live_pass=False)))
        return EXIT[outcome]


class PrivateParser(argparse.ArgumentParser):
    def error(self, message):
        self.exit(2, "Invalid campaign arguments. Use --help for usage.\n")


def main(argv=None, *, owner=None):
    parser = PrivateParser(description=__doc__, allow_abbrev=False)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--plan", action="store_true", help="list case dependencies and report paths")
    modes.add_argument("--check-software", action="store_true",
                       help="also exit 2 if the offline handoff is pending")
    modes.add_argument("--template", choices=("row", "page", "shared", *OBSERVATION_FIXTURES.values()))
    modes.add_argument("--dry-run", type=Path, metavar="PLAN")
    modes.add_argument("--native", type=Path, metavar="PLAN")
    modes.add_argument("--replay", type=Path, metavar="PLAN")
    modes.add_argument("--pin", type=Path, metavar="NEW_PIN")
    modes.add_argument("--rehearse", type=Path, metavar="PIN")
    modes.add_argument("--attended", type=Path, metavar="PIN", help="requires private owner and grants")
    modes.add_argument("--audit", type=Path, metavar="PIN", help="independent offline campaign replay")
    parser.add_argument("--source", help="producer SHA for an isolated packed native console")
    parser.add_argument("--program", action="store_true", help="explicitly select planned scratch rows")
    parser.add_argument("--matrix", type=Path, help="private owner cases for pinning")
    parser.add_argument("--image", type=Path, action="append", default=[], help="packaged firmware file")
    parser.add_argument("--grant", type=Path, help="private scope and grant pins")
    parser.add_argument("--console", type=Path, help="trusted native console_host executable")
    parser.add_argument("--evidence", type=Path, help="private run directory")
    parser.add_argument("--worksheet", type=Path,
                        help="version 1 synthetic worksheet (create with --template and --console)")
    parser.add_argument("--require-live", action="store_true", help="reject all offline evidence")
    args = parser.parse_args(argv)
    if args.pin or args.rehearse or args.attended or args.audit:
        return matrix_command(args, owner)
    if args.source or args.program or args.matrix or args.image or args.grant:
        parser.error("campaign options require a matrix mode")
    if args.worksheet and not (args.template or args.dry_run or args.native or args.replay):
        parser.error("--worksheet requires a template or campaign")
    if (bool(args.native or (args.template and args.worksheet)) != bool(args.console)
            or bool(args.native or args.replay) != bool(args.evidence)):
        parser.error("--native needs --console and --evidence, --replay needs only --evidence")
    if args.require_live:
        print(json.dumps(dict(outcome="rejected", reason="live execution required", live_pass=False)))
        return EXIT["rejected"]
    if args.template:
        plan = fixture(args.template)
        if args.worksheet:
            try:
                sheet = worksheet(plan, image_digest(args.console))
                with args.worksheet.open("xb") as stream:
                    stream.write(encode(sheet) + b"\n")
            except (ValueError, OSError):
                parser.error("cannot create synthetic worksheet")
        print(json.dumps(plan, indent=2))
        return 0
    campaign = args.dry_run or args.native or args.replay
    if campaign:
        try:
            with campaign.open("rb") as stream:
                data = stream.read(65537)
            if len(data) > 65536:
                raise ValueError("oversized plan")
            sheet = None
            if args.worksheet:
                sheet = decode(read_record(args.worksheet))
                if not isinstance(sheet, dict):
                    raise ValueError("invalid worksheet")
            result = execute(decode(data), args.evidence, Native(args.console) if args.native else None,
                             replay=bool(args.replay), worksheet=sheet)
        except (ValueError, OSError):
            result = dict(outcome="rejected", reason="invalid input", live_pass=False)
        # Never print raw frames, plans, pending writes or grants.
        print(json.dumps({key: result[key] for key in
                          ("mode", "outcome", "live_pass", "workload", "planned_steps", "planned_samples",
                           "samples", "bytes", "slowest", "captures", "evidence") if key in result}))
        return EXIT[result["outcome"]]
    try:
        plan = campaign_plan(*validate(ROOT))
    except (CheckError, OSError, UnicodeError) as error:
        print(f"Invalid campaign plan: {error}", file=sys.stderr)
        return 1
    print(json.dumps(plan, indent=2))
    return 2 if args.check_software and not plan["software_handoff"] else 0


if __name__ == "__main__":
    sys.exit(main())
