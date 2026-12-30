#!/usr/bin/env python3
"""Plan, simulate or replay a OneWireEEPROM campaign without opening a port."""

import argparse
import json
from pathlib import Path
import sys

from check_promptset import HIL, HIL_CASES, CheckError, available, pending_software, validate
from hil_campaign import EXIT, execute
from hil_io import Native
from hil_plan import fixture
from hil_protocol import decode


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


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--plan", action="store_true", help="list case dependencies and report paths")
    modes.add_argument("--check-software", action="store_true",
                       help="also exit 2 if the offline handoff is pending")
    modes.add_argument("--template", choices=("row", "page", "shared"))
    modes.add_argument("--dry-run", type=Path, metavar="PLAN")
    modes.add_argument("--native", type=Path, metavar="PLAN")
    modes.add_argument("--replay", type=Path, metavar="PLAN")
    parser.add_argument("--console", type=Path, help="trusted native console_host executable")
    parser.add_argument("--evidence", type=Path, help="private run directory")
    parser.add_argument("--require-live", action="store_true", help="reject all offline evidence")
    args = parser.parse_args(argv)
    if bool(args.native) != bool(args.console) or bool(args.native or args.replay) != bool(args.evidence):
        parser.error("--native needs --console and --evidence, --replay needs only --evidence")
    if args.require_live:
        print(json.dumps(dict(outcome="rejected", reason="live execution required", live_pass=False)))
        return EXIT["rejected"]
    if args.template:
        print(json.dumps(fixture(args.template), indent=2))
        return 0
    campaign = args.dry_run or args.native or args.replay
    if campaign:
        try:
            with campaign.open("rb") as stream:
                data = stream.read(65537)
            if len(data) > 65536:
                raise ValueError("oversized plan")
            result = execute(decode(data), args.evidence, Native(args.console) if args.native else None,
                             replay=bool(args.replay))
        except (ValueError, OSError):
            result = dict(outcome="rejected", reason="invalid input", live_pass=False)
        # Never print raw frames, plans, pending writes or grants.
        print(json.dumps({key: result[key] for key in
                          ("mode", "outcome", "live_pass", "workload", "planned_steps", "planned_samples",
                           "samples", "bytes", "slowest") if key in result}))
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
