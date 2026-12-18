#!/usr/bin/env python3
"""Validate local documentation targets, metadata and portable header boundaries.

This does not fetch links, check normative compliance or qualify hardware.
"""

from __future__ import annotations

import json
from pathlib import Path
import re
import sys
from urllib.parse import unquote, urlsplit

from check_package import validate_exports
from check_promptset import unique_keys, validate as validate_promptset

ROOT = Path(__file__).resolve().parents[1]
SKIP = {".git", ".pio", ".venv", ".reference-cache", "__pycache__", "managed_components"}
REQUIRED = (
    "README.md", "AGENTS.md", "LICENSE", "library.json", "CMakeLists.txt",
    "CLAUDE.md", "CONTRIBUTING.md", "START_HERE.md",
    ".gitattributes", ".gitignore", ".github/workflows/ci.yml",
    "scripts/check_repository.py", "scripts/check_promptset.py", "scripts/check_package.py",
    "scripts/test_check_promptset.py", "tests/README.md", "tests/test_crc_rom.cpp",
    "tests/package_client/CMakeLists.txt", "tests/package_client/main.cpp",
    "docs/audit-2026-12-16.md", "docs/references/README.md", "docs/reports/index.md",
    "docs/prompts/pre/README.md", "docs/prompts/pre/PROGRESS.md",
    "docs/prompts/pre/P1_decisions.md", "docs/prompts/pre/P2_silicon-electrical.md",
    "docs/prompts/pre/P3_transport-backends.md", "docs/prompts/pre/P4_plan-gates-checkers.md",
    "docs/prompts/pre/P5_parity-tooling.md", "docs/prompts/pre/P6_teds-consumers.md",
    "docs/reports/pre/P1.md", "docs/reports/pre/P2.md", "docs/reports/pre/P3.md",
    "docs/device-protocol-reference.md", "docs/gx2431-compatibility.md", "docs/open-questions.md",
    "docs/teds-memory-budget.md", "docs/teds-standards-catalog.md",
    "docs/decisions.md", "docs/requirements.md", "docs/architecture.md",
    "docs/device-support.md", "docs/device-profile-contract.md",
    "docs/teds-scope.md", "docs/standards-and-conformance.md",
    "docs/consumer-integration.md", "docs/roadmap.md", "docs/verification.md",
    "docs/foundation-verification.md", "docs/references/sources.json",
)


def check_inventory(root):
    """The numbered stages and their reports are checked by validate_promptset."""
    for name in REQUIRED:
        if not (root / name).is_file():
            raise ValueError(f"missing required file: {name}")


def files():
    for path in sorted(ROOT.rglob("*")):
        parts = path.relative_to(ROOT).parts
        if any(part in SKIP or part.startswith("build") for part in parts[:-1]):
            continue
        if path.is_file():
            yield path


def prose(text: str) -> str:
    output = []
    fence = None
    for line in text.splitlines():
        match = re.match(r"^\s{0,3}(`{3,}|~{3,})", line)
        if fence:
            if match and match[1][0] == fence[0] and len(match[1]) >= len(fence):
                fence = None
            continue
        if match:
            fence = match[1]
        else:
            output.append(line)
    return "\n".join(output)


def main() -> int:
    errors = []
    try:
        validate_promptset(ROOT)
    except (OSError, ValueError) as error:
        errors.append(f"promptset: {error}")
    links = 0
    try:
        check_inventory(ROOT)
    except ValueError as error:
        errors.append(str(error))
    documents = {}
    for path in files():
        if path.suffix not in {".md", ".json", ".h", ".cpp", ".py", ".yml"}:
            continue
        label = path.relative_to(ROOT).as_posix()
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as exc:
            errors.append(f"{label}: {exc}")
            continue
        if not text.endswith("\n"):
            errors.append(f"{label}: missing final newline")
        if any(line.rstrip() != line for line in text.splitlines()):
            errors.append(f"{label}: trailing whitespace")
        if path.suffix == ".json":
            try:
                documents[label] = json.loads(text, object_pairs_hook=unique_keys)
            except ValueError as exc:
                errors.append(f"{label}: {exc}")
        if path.suffix == ".md":
            for match in re.finditer(r"\[[^\]\n]+\]\(([^\s)]+)\)", prose(text)):
                target = match[1]
                parsed = urlsplit(target)
                if parsed.scheme or parsed.netloc or not parsed.path:
                    continue
                links += 1
                resolved = (path.parent / unquote(parsed.path)).resolve()
                if not resolved.is_relative_to(ROOT) or not resolved.exists():
                    errors.append(f"{label}: missing/outside local target: {target}")
        if path.suffix in {".h", ".cpp"} and label.startswith(("include/", "src/")):
            if re.search(r'#\s*include\s*[<"](?:Arduino|esp_|freertos/)', text):
                errors.append(f"{label}: framework include in portable core")

    package = documents.get("library.json", {})
    try:
        validate_exports(ROOT, package)
    except (OSError, ValueError) as error:
        errors.append(f"package: {error}")
    if not isinstance(package, dict):
        package = {}
    if package.get("name") != "OneWireEEPROM" or package.get("license") != "MIT":
        errors.append("library.json: unexpected package name/license")
    version = package.get("version")
    if not isinstance(version, str) or not re.fullmatch(r"\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?", version):
        errors.append("library.json: missing/invalid version")
    if package.get("build") != {"includeDir": "include", "srcDir": "src"}:
        errors.append("library.json: source/header layout mismatch")
    sources = documents.get("docs/references/sources.json", {})
    if sources.get("schema_version") != 1:
        errors.append("source register: expected schema_version 1")
    seen = set()
    for source in sources.get("sources", []):
        identity = source.get("id")
        if not identity or identity in seen:
            errors.append("source register: missing/duplicate source ID")
        seen.add(identity)
        if not source.get("url", "").startswith("https://"):
            errors.append(f"source {identity}: expected HTTPS URL")
        if not source.get("use") or not source.get("edition"):
            errors.append(f"source {identity}: missing scope/edition")

    for name, prefix in (("decisions", "OWE-D"), ("requirements", "OWE-R"), ("open-questions", "OWE-Q")):
        path = ROOT / "docs" / f"{name}.md"
        if not path.exists():
            errors.append(f"missing {name} register")
            continue
        ids = re.findall(r"^\| (" + prefix + r"\d+) \|", path.read_text(encoding="utf-8"), re.MULTILINE)
        if not ids or len(ids) != len(set(ids)):
            errors.append(f"{name}: missing/duplicate register IDs")

    for error in errors:
        print(f"ERROR: {error}", file=sys.stderr)
    print(f"Repository {'FAILED' if errors else 'OK'}: {links} local link targets, "
          f"{len(documents)} JSON files, {len(errors)} error(s).")
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
