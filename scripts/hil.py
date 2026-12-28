#!/usr/bin/env python3
"""Inspect the offline handoff for a single OneWireEEPROM HIL campaign."""

import argparse
import json
from pathlib import Path
import sys

from check_promptset import HIL, HIL_CASES, CheckError, available, pending_software, validate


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


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--plan", action="store_true", help="list case dependencies and report paths")
    modes.add_argument("--check-software", action="store_true",
                       help="also exit 2 if the offline handoff is pending")
    args = parser.parse_args()
    try:
        plan = campaign_plan(*validate(ROOT))
    except (CheckError, OSError, UnicodeError) as error:
        print(f"Invalid campaign plan: {error}", file=sys.stderr)
        return 1
    print(json.dumps(plan, indent=2))
    return 2 if args.check_software and not plan["software_handoff"] else 0


if __name__ == "__main__":
    sys.exit(main())
