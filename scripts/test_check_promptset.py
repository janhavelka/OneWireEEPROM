#!/usr/bin/env python3
"""Exercise the prompt checker on disposable copies. No network or Git access."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
        folder = base / "docs" / "prompts"
        shutil.copytree(ROOT / "docs" / "prompts", folder)
        shutil.copyfile(ROOT / "docs" / "requirements.md", base / "docs" / "requirements.md")
        reports = base / "docs" / "reports"
        reports.mkdir()
        command = [sys.executable, str(ROOT / "scripts" / "check_promptset.py"),
                   "--root", str(base), "--next"]
        manifest = folder / "SEQUENCE.json"
        original = manifest.read_text(encoding="utf-8")
        stages = json.loads(original)["prompts"]
        first, second = stages[:2]
        progress = folder / "PROGRESS.md"
        initial = [f"| [{s['id']}]({s['file']}) | {s['title']} | NOT_STARTED |" for s in stages]

        def run(expected, ok=False):
            result = subprocess.run(command, capture_output=True, text=True)
            message = result.stdout + result.stderr
            if (result.returncode == 0) != ok or expected not in message:
                raise RuntimeError(f"expected {expected!r}, got {message}")

        def reject(path, old, new, diagnostic):
            data = path.read_text(encoding="utf-8")
            if old not in data:
                raise RuntimeError(f"missing test fixture {old!r}")
            path.write_text(data.replace(old, new, 1), encoding="utf-8")
            run(diagnostic)
            path.write_text(data, encoding="utf-8")

        def set_first(state):
            lines = [initial[0].replace("NOT_STARTED", state)] + initial[1:]
            progress.write_text("\n".join(lines) + "\n", encoding="utf-8")

        set_first("NOT_STARTED")
        run(first["file"], ok=True)
        reject(manifest, '"version":', '"version": 2, "version":', "duplicate JSON key")
        reject(folder / first["file"], "## Source audit", "## Wrong", "sections")
        reject(folder / "README.md", first["title"], "Wrong task", "index mismatch")
        reject(folder / "HANDOFFS.md", "`" + first["produces"][0] + "` |",
               "`wrong-handoff` |", "HANDOFFS.md mismatch")
        reject(folder / "FULL_COVERAGE.md", "R001 | ", "R001 | 999, ", "invalid owners")
        for field, value, error in (("depends_on", [second["id"]], "unique earlier IDs"),
                                    ("consumes", ["undeclared"], "no reachable producer")):
            data = json.loads(original)
            data["prompts"][1][field] = value
            manifest.write_text(json.dumps(data), encoding="utf-8")
            run(error)
        manifest.write_text(original, encoding="utf-8")
        set_first("COMPLETE")
        run("missing stage report")
        (reports / f"prompt_{first['id']}.md").write_text("Synthetic result\n", encoding="utf-8")
        run(second["file"], ok=True)
        set_first("BLOCKED")
        run("Next candidate: none", ok=True)
        print("PASS: malformed metadata, stage consistency, dependencies, reports and resume")


if __name__ == "__main__":
    main()
