#!/usr/bin/env python3
"""Validate local documentation targets, metadata and portable header boundaries.

This does not fetch links, check normative compliance or qualify hardware.
"""

from __future__ import annotations

import hashlib
from pathlib import Path
import re
import sys
from urllib.parse import unquote, urlsplit

from check_package import check_distribution_text, check_source_layout, code_files, validate_exports
from generate_version import REVISION, check_version, render_revision, valid_version
from check_promptset import CheckError, SHARED, decode_json, require, validate as validate_promptset

ROOT = Path(__file__).resolve().parents[1]
SKIP = {".git", ".pio", ".venv", ".reference-cache", "__pycache__", "managed_components"}
SOURCE_REGISTER = "docs/references/sources.json"
TEDS_GATES = "docs/teds-standards-catalog.md#acquisition-and-release-gates"
TEDS_QUESTIONS = {
    TEDS_GATES: "OWE-Q003",
    "docs/teds-memory-budget.md": "OWE-Q012",
}
# Current handoff links only. Historical comparison pins remain independent.
TEDS_LINKS = {
    "docs/teds-memory-budget.md": ("docs/teds-memory-budget.md",),
    "docs/teds-standards-catalog.md": ("docs/teds-standards-catalog.md", SOURCE_REGISTER),
    "docs/teds-scope.md": ("docs/teds-scope.md",),
    "docs/standards-and-conformance.md": ("docs/standards-and-conformance.md", "docs/references/README.md"),
    "docs/references/README.md": (SOURCE_REGISTER, TEDS_GATES),
    "docs/device-protocol-reference.md": (SOURCE_REGISTER,),
    "docs/open-questions.md": tuple(TEDS_QUESTIONS),
    "docs/prompts/SOURCE_MAP.md": (
        "docs/reader-api.md", "include/TEDS/ReadSource.h", "src/ReadSource.cpp",
        "docs/prompts/39_storage-contract.md", "docs/prompts/40_onewire-read.md",
        "docs/prompts/41_maintenance-plan.md", "docs/prompts/42_onewire-write.md",
        "docs/prompts/56_consumer-packaging.md", "docs/prompts/64_hil-class-one.md",
        "docs/prompts/68_multi-node-adapter.md", "docs/prompts/69_extension-recovery.md",
        "docs/prompts/72_legacy-register-adapter.md",
    ),
    "docs/consumer-integration.md": (
        "docs/prompts/39_storage-contract.md", "docs/consumer-integration.md#identity-and-write-safety",
        "docs/decisions.md", "docs/prompts/69_extension-recovery.md",
    ),
}
SHARED_DOCS = tuple(f"docs/prompts/{name}.md" for name in SHARED)
REQUIRED = (
    "README.md", "AGENTS.md", "LICENSE", "library.json", "CMakeLists.txt",
    "CLAUDE.md", "CONTRIBUTING.md", "START_HERE.md", "SECURITY.md", "Doxyfile",
    "docs/tooling-plan.md", "scripts/run_host_tests.py", "scripts/check_doxygen.py",
    ".gitattributes", ".gitignore", ".github/workflows/ci.yml",
    "scripts/check_repository.py", "scripts/check_promptset.py", "scripts/check_package.py", "scripts/hil.py",
    "scripts/test_check_promptset.py", "tests/README.md", "tests/test_crc_rom.cpp",
    "tests/test_status_results.cpp", "tests/test_transport.cpp",
    "tests/support/FakeBus.h", "tests/support/FakeBus.cpp",
    "tests/support/LineWorksheet.h", "tests/support/LineTiming.h", "tests/support/TestLine.h",
    "tests/support/TestSession.h",
    "tests/test_worksheet.cpp", "tests/test_timing.cpp", "tests/test_reset.cpp", "tests/test_transfers.cpp",
    "tests/test_search.cpp", "tests/test_target.cpp", "tests/test_selection.cpp",
    "tests/overdrive/Transition.h", "tests/overdrive/Transition.cpp",
    "tests/overdrive/Timing.h", "tests/overdrive/test_overdrive.cpp",
    "tests/test_copy_limits.cpp", "tests/test_power_timer.cpp", "tests/test_power.cpp",
    "tests/support/MasterConformance.h", "tests/test_master_conformance.cpp",
    "tests/test_search_conformance.cpp",
    "tests/test_family23.cpp", "tests/test_ds2433_synthetic.cpp", "tests/synthetic23/Ds2433.h",
    "tests/support/Family23Cases.h", "tests/support/Family23Read.h",
    "tests/test_ds28ec20.cpp", "docs/optional-profiles.md",
    "tests/test_ds28e04.cpp", "tests/test_ds28e05.cpp",
    "tests/test_eprom.cpp", "tests/support/EpromFixture.h",
    "tests/test_eprom_program.cpp", "tests/support/EpromPulse.h", "tests/support/EpromProgram.h",
    "tests/test_tmf.cpp", "tests/test_tmf_synthetic.cpp", "tests/synthetic/Tmf.h", "tests/support/TmfFixture.h",
    "tests/profile_mismatch.cpp", "tests/test_ds28e07.cpp", "tests/test_ds28e07_synthetic.cpp", "tests/synthetic/Ds28e07.h",
    "tests/test_ds2430a.cpp", "tests/support/Ds2430aChip.h", "tests/support/Gxe00Page.h",
    "tests/test_authenticated_memory.cpp", "tests/test_gxcas.cpp", "tests/test_gx2431.cpp",
    "tests/test_profiles.cpp", "tests/profile_layout.cpp", "tests/test_units.cpp",
    "tests/test_memory_bounds.cpp", "tests/test_memory_access.cpp",
    "tests/test_provenance.cpp", "tests/test_population.cpp", "tests/support/Ds28ec20Chip.h", "tests/support/GxcasProvenance.h",
    "tests/test_driver_health.cpp", "tests/test_driver_claims.cpp", "tests/test_driver_recovery.cpp",
    "tests/test_ds2431_read.cpp", "tests/test_ds2431_evidence.cpp", "tests/test_read_blocks.cpp",
    "tests/test_ds24b33_program.cpp", "tests/test_ds24b33_recovery.cpp", "tests/support/Ds24b33Fixture.h",
    "tests/test_cross_profile.cpp", "tests/support/CrossProfileCases.h",
    "tests/console_host.cpp", "tests/test_console.cpp", "tests/support/ConsoleFake.h",
    "tests/support/CampaignFake.h", "scripts/hil_campaign.py", "scripts/hil_io.py",
    "scripts/hil_bench.py", "scripts/hil_capture.py", "docs/bench-protocol.md",
    "scripts/hil_acquisition.py", "scripts/hil_cases.py", "scripts/hil_matrix.py",
    "scripts/hil_reviews.py", "scripts/hil_worksheet.py", "scripts/test_hil_cases.py",
    "scripts/test_hil_reviews.py", "scripts/test_hil_worksheet.py", "docs/hil-rehearsal.md",
    "scripts/hil_plan.py", "scripts/hil_protocol.py", "scripts/test_hil.py", "docs/bench-runner.md",
    "tests/test_idf.cpp", "tests/support/IdfRegisters.h", "docs/reports/idf-31.csv",
    "tests/idf_client/CMakeLists.txt", "tests/idf_client/main/CMakeLists.txt",
    "tests/idf_client/main/entry.cpp", "tests/idf_client/adapter/CMakeLists.txt",
    "tests/idf_client/board_memory/CMakeLists.txt", "scripts/check_idf.py", "scripts/test_check_idf.py",
    "docs/arduino.md",
    "backends/esp32/arduino/library.json",
    "backends/esp32/arduino/src/Gpio.cpp",
    "backends/esp32/arduino/src/Master.cpp",
    "backends/esp32/common/Gpio.inc",
    "backends/esp32/common/Master.inc",
    "examples/arduino/platformio.ini",
    "examples/01_basic_bringup_cli/main.cpp",
    "examples/02_multi_device_cli/main.cpp",
    "examples/common/esp32/Board.h",
    "examples/common/esp32/Owner.h",
    "examples/common/esp32/Uart.h",
    "examples/common/esp32/ArduinoOwner.h",
    "examples/common/esp32/ArduinoShell.cpp",
    "examples/common/esp32/ArduinoShell.h",
    "tests/arduino_client/main.cpp",
    "scripts/check_arduino.py",
    "scripts/test_check_arduino.py",
    "tests/test_arduino.cpp",
    "tests/support/ArduinoRegisters.h",
    "docs/reports/arduino-32.csv",
    "docs/reports/images-36.csv",
    "docs/esp-idf.md", "backends/esp32/idf/include/OneWireIdf.h", "backends/esp32/idf/Master.cpp",
    "backends/esp32/idf/Gpio.cpp", "backends/esp32/idf/CMakeLists.txt", "backends/esp32/idf/Sources.cmake",
    "examples/esp_idf/CMakeLists.txt", "examples/esp_idf/sdkconfig.defaults", "examples/esp_idf/main/Board.h",
    "examples/esp_idf/sdkconfig.defaults.esp32p4", "examples/esp_idf/sdkconfig.defaults.esp32s31",
    "examples/esp_idf/sdkconfig.defaults.esp32s3",
    "examples/esp_idf/main/main.cpp", "examples/esp_idf/main/CMakeLists.txt", "examples/esp_idf/main/Owner.h",
    "examples/common/Job.cpp", "examples/common/Job.h", "examples/common/Console.cpp",
    "examples/common/Console.h", "examples/common/Protocol.cpp", "scripts/check_console_replay.py",
    "examples/owner/Port.h", "examples/owner/Reader.h", "examples/owner/Reader.cpp",
    "examples/owner/Maintenance.h", "examples/owner/Maintenance.cpp",
    "examples/owner/Recovery.h", "examples/owner/Recovery.cpp",
    "tests/support/OwnerFake.h", "tests/support/LiveView.h",
    "tests/owner_read.cpp", "tests/owner_maintenance.cpp", "tests/owner_recovery.cpp",
    "tests/owner_headers.cpp", "tests/readme.cpp.in",
    "tests/test_ds24b33_read.cpp", "tests/test_ds24b33_scratchpad.cpp",
    "tests/test_ds2431_controls.cpp",
    "tests/test_ds2431_scratchpad.cpp", "tests/test_ds2431_program.cpp",
    "tests/test_ds2431_protection.cpp", "tests/support/Ds2431Fixture.h", "docs/irreversible-operations.md",
    "tests/test_session.cpp", "tests/test_fake_bus.cpp", "tests/fake_client.cpp", "tests/core_client.cpp",
    "tests/package_client/CMakeLists.txt", "tests/package_client/main.cpp",
    "tests/package_client/adapter.cpp", "scripts/generate_version.py", "scripts/pio.cmd",
    "docs/distribution.md",
    "scripts/test_distribution.py", "cmake/OneWireEEPROMSources.cmake",
    "cmake/OneWireEEPROMVersion.cmake", "cmake/OneWireEEPROMConfig.cmake.in",
    "scripts/prepare_native_client.py", "tests/native_client/CMakeLists.txt", "tests/native_client/minimal.cpp",
    "tests/native_client/coexistence.cpp", "tests/native_client/audit_symbols.cmake",
    "docs/audit-2026-12-16.md", "docs/peer-api.md", "docs/reports/index.md",
    "docs/first-profile-evidence.md", "docs/master-conformance.md", "docs/master-mapping.md",
    "docs/prompts/SEQUENCE.json",
    "docs/gx2431-compatibility.md",
    "docs/decisions.md", "docs/requirements.md", "docs/architecture.md",
    "docs/device-support.md", "docs/device-profile-contract.md",
    "docs/roadmap.md", "docs/verification.md", "docs/foundation-verification.md", SOURCE_REGISTER,
) + SHARED_DOCS + tuple(name for name in TEDS_LINKS if name not in SHARED_DOCS)
FRAMEWORK_HEADER = re.compile(
    r"(?:^|/)(?:arduino|esp_|esp32(?:[a-z]\d+)?[-/]|nvs_|onewire_bus|freertos[./]|"
    r"(?:driver|hal|soc|rom|lwip|xtensa|riscv|esp|esp-idf|tinyusb|mbedtls)/|"
    r"(?:sdkconfig|esp|nvs|wire|spi|onewire|hardwareserial|wprogram|wstring|wifi|print|stream|"
    r"pins_arduino|freertosconfig|task|queue|semphr|timers|portmacro|event_groups|"
    r"message_buffer|stream_buffer)\.h$)", re.I)
# Exact (checkout path, include spelling) entries need a review reference and rationale.
# SDK includes belong in the opt-in backends, which are outside this portable scan.
FRAMEWORK_EXCEPTIONS = {}
SOURCE_ID = r"[A-Z0-9][A-Z0-9-]*"


def check_inventory(root):
    """The numbered stages and their reports are checked by validate_promptset."""
    for name in REQUIRED:
        if not (root / name).is_file():
            raise CheckError("CHECKOUT_FILE", f"missing required file: {name}")


def check_master_mapping(root):
    """Generate the stage 63 inventory from the public records and compare in order."""
    guide = "docs/master-mapping.md"
    text = prose((root / guide).read_text(encoding="utf-8"))
    headers = root / "include/OneWireEEPROM"
    transport = (headers / "Transport.h").read_text(encoding="utf-8")
    types = (headers / "Types.h").read_text(encoding="utf-8")

    def fields(name):
        header = types if name == "Transfer" else transport
        body = header.partition(f"struct {name} {{")[2].partition("\n};")[0]
        result = []
        for line in body.splitlines():
            decl = line.partition("//")[0].strip()
            if not decl or re.search(r"\) (?:const )?noexcept;$", decl):
                continue
            # These records use one value-initialized field per line.
            field = re.fullmatch(r"[\w:<>* ]+\s(\w+)\{[^;]*\};", decl)
            require("MASTER_MAPPING", field, f"{name}: review declaration {decl}")
            result.append(f"`{field[1]}`")
        require("MASTER_MAPPING", result, f"missing public record {name}")
        return result

    matrix = text.partition("## Callback matrix\n")[2].partition("\n## ")[0]
    rows = [[cell.strip() for cell in line[1:-1].split("|")]
            for line in matrix.splitlines() if line.startswith("|") and line.endswith("|")]
    masters = ["GPIO bit-bang", "RMT", "Raw UART", "DS2482-100", "DS2482-800", "DS2484", "DS2480B"]
    require("MASTER_MAPPING", rows and rows[0][2:] == masters, f"{guide}: master columns")
    for row in rows[2:]:
        require("MASTER_MAPPING", len(row) == 9 and all(row) and "../src/" in row[1] and "`" in row[1],
                f"{guide}: missing route, case or master for {row[0]}")
    inventory = [field for row in rows[2:] for field in row[0].split(", ")]
    events = ["`TransportPlan`", "`TransportBounds`", "`Dispatch`", "`Reply`", "`Transfer`",
              "Cancellation and late completion", "Teardown"]
    require("MASTER_MAPPING", inventory == fields("Transport") + events,
            f"{guide}: Transport fields or lifecycle rows differ from the descriptor")
    records = ["TransportPlan", "TransportBounds", "Occupancy", "OwnerState", "MasterState",
               "Dispatch", "Reply", "Triplet", "Transfer"]
    lines = text.splitlines()
    for name in records:
        expected = f"| `{name}` | {', '.join(fields(name))} |"
        require("MASTER_MAPPING", expected in lines, f"{guide}: expected {expected}")


def check_safety_guidance(root):
    """Keep the shipped protection warnings with the entry points they cover."""
    guide = "docs/irreversible-operations.md"
    header = "include/OneWireEEPROM/Driver.h"
    text = " ".join(prose((root / guide).read_text(encoding="utf-8")).split())
    api = (root / header).read_text(encoding="utf-8")
    for warning in ("A permanent setting survives reset and power loss.",
                    "Never replay an uncertain operation.", "A connector indicator is optional."):
        require("PROTECTION_GUIDE", warning in text, f"{guide}: missing {warning}")
    for method in ("permanentlyProtectPage", "permanentlyActivateEmulation", "permanentlyLockCopies",
                   "editEmulated", "permanentlyProtectBlock"):
        require("PROTECTION_GUIDE", f"`{method}`" in text, f"{guide}: missing {method}")
        comments = api.partition(f"ProtectionResult {method}(")
        doc = comments[0].rsplit(";", 1)[-1]
        require("PROTECTION_WARNING", comments[1] and "permanent" in doc.lower() and
                "Never replay after uncertainty." in doc, f"{header}: missing warning for {method}")


def check_portable_includes(root):
    seen_exceptions = set()
    tokens = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
    for folder in ("include", "src"):
        for path in code_files(root, folder):
            name = path.relative_to(root).as_posix()
            text = path.read_text(encoding="utf-8-sig").replace("\\\n", "")
            text = tokens.sub(lambda m: re.sub(r"[^\n]", " ", m[0]) if m[0].startswith("/")
                              else m[0], text)
            code = tokens.sub(" ", text)
            wait = re.search(r"\b(?:delay|delayMicroseconds|millis|micros|vTaskDelay|sleep_for|"
                             r"sleep_until|usleep|nanosleep|Sleep|sleep|esp_rom_delay_us|ets_delay_us)\s*\(",
                             code)
            require("CORE_TIMING", not wait, f"{name}: use the bounded transport clock and waits")
            for operand in re.findall(r'^[ \t]*#[ \t]*include(?:_next)?\b(.*)$', text, re.M):
                literal = re.fullmatch(r'\s*(?:<([^>\n]+)>|"([^"\n]+)")\s*', operand)
                # The checker cannot determine which SDK a macro will expand to.
                # Any computed include needs a review of its possible expansions.
                if not literal:
                    exception = (name, operand.strip())
                    require("INCLUDE_OPERAND", FRAMEWORK_EXCEPTIONS.get(exception),
                            f"{name}: unreviewed computed include: {operand.strip()}")
                    seen_exceptions.add(exception)
                    continue
                header = literal[1] or literal[2]
                if FRAMEWORK_HEADER.search(header.replace("\\", "/")):
                    exception = (name, header)
                    require("FRAMEWORK_INCLUDE", FRAMEWORK_EXCEPTIONS.get(exception),
                            f"{name}: framework include in portable core: {header}")
                    seen_exceptions.add(exception)
    require("FRAMEWORK_EXCEPTION", seen_exceptions == FRAMEWORK_EXCEPTIONS.keys(),
            "remove unused framework include exceptions")


def check_production(root):
    # Match markers at word, underscore and camel-case boundaries. A naive
    # case-insensitive substring search also flags names such as toDouble.
    markers = re.compile(r"(?<![a-zA-Z])(?i:todo|fixme)(?![a-z])|"
                         r"(?i:placeholder|not[\s_-]*implemented|unimplemented)|"
                         r"(?:(?<![a-zA-Z])|(?<=[a-z])(?=[A-Z]))(?i:stub(?:bed|s)?)(?![a-z])")
    for folder in ("include", "src", "backends"):
        if folder != "backends":
            require("PRODUCTION_ROOT", (root / folder).is_dir(), f"missing {folder}")
        for path in code_files(root, folder):
            name = path.relative_to(root).as_posix()
            text = path.read_text(encoding="utf-8-sig")
            hit = markers.search(text)
            if hit:
                line = text.count("\n", 0, hit.start()) + 1
                raise CheckError("PRODUCTION_STUB", f"{name}:{line}: unfinished implementation")


def check_local_sources(root, register):
    """Only explicit local_path entries require bytes in the ignored cache."""
    cache = root / ".reference-cache"
    checked = 0
    for source in register["sources"]:
        identity = source["id"]
        if "sha256" in source or "local_path" in source:
            digest = source.get("sha256")
            require("SOURCE_DIGEST", isinstance(digest, str) and re.fullmatch("[0-9a-f]{64}", digest),
                    f"{identity}: expected SHA-256")
        if "local_path" not in source:
            continue
        name = source["local_path"]
        # Portable relative paths only. Reject traversal, drives, streams and links.
        require("SOURCE_PATH", isinstance(name, str) and all(
            re.fullmatch(r"[a-zA-Z0-9_-][a-zA-Z0-9_.-]*", part) and not part.endswith(".")
            and not re.fullmatch(r"CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9]", part.split(".")[0], re.I)
            for part in name.split("/")), f"{identity}: invalid local_path")
        path = cache / name
        require("SOURCE_PATH", path.resolve() == root.resolve() / ".reference-cache" / name,
                f"{identity}: redirected local_path")
        require("SOURCE_MISSING", path.is_file(), f"{identity}: missing local file")
        checksum = hashlib.sha256()
        with path.open("rb") as stream:
            for block in iter(lambda: stream.read(65536), b""):
                checksum.update(block)
        require("SOURCE_HASH", checksum.hexdigest() == digest, f"{identity}: SHA-256 mismatch")
        checked += 1
    return checked


def check_sources(register, references):
    require("SOURCE_SCHEMA", isinstance(register, dict) and type(register.get("schema_version")) is int
            and register["schema_version"] == 1, "source register: expected schema_version 1")
    sources = register.get("sources")
    require("SOURCE_EMPTY", isinstance(sources, list) and sources, "source register: expected nonempty sources")
    seen = set()
    for source in sources:
        identity = source.get("id") if isinstance(source, dict) else None
        require("SOURCE_ID", isinstance(identity, str) and re.fullmatch(SOURCE_ID, identity)
                and identity not in seen, "source register: missing/invalid/duplicate source ID")
        seen.add(identity)
        url = source.get("url")
        try:
            valid = isinstance(url, str) and url.startswith("https://") and urlsplit(url).hostname
        except ValueError:
            valid = False
        require("SOURCE_URL", valid, f"source {identity}: expected HTTPS URL")
        require("SOURCE_DETAILS", all(isinstance(source.get(key), str) and source[key].strip()
                                     for key in ("use", "edition")), f"source {identity}: missing scope/edition")
    for label, identity in references:
        require("SOURCE_REFERENCE", identity in seen, f"{label}: unknown source ID {identity}")


def check_teds_links(root, register):
    """Check current TEDS references against the register's snapshot offline."""
    url = register.get("teds_sources")
    match = re.fullmatch(r"(https://github\.com/janhavelka/TEDS/blob/[0-9a-f]{40}/)"
                         r"docs/references/sources\.json", url) if isinstance(url, str) else None
    require("TEDS_PIN", match, "expected a pinned TEDS source register")
    for name, targets in TEDS_LINKS.items():
        markdown = prose((root / name).read_text(encoding="utf-8"))
        if name == "docs/prompts/SOURCE_MAP.md":
            # The initial comparison above this section has its own historical pin.
            markdown = markdown.partition("\n## Consumer comparison\n")[2].split("\n## ", 1)[0]
        for target in targets:
            scope = markdown
            if name == "docs/open-questions.md":
                question = TEDS_QUESTIONS[target]
                scope = next((line for line in markdown.splitlines()
                              if re.match(rf"^\|\s*{question}\s*\|", line)), "")
            links = re.findall(r"\[[^\]\n]+\]\(([^\s)]+)\)", scope)
            require("TEDS_LINK", match[1] + target in links, f"{name}: missing pinned TEDS link to {target}")


def source_references(label, markdown):
    for identity in re.findall(r"\[source:([^\]\n]*)\]", markdown):
        require("SOURCE_REFERENCE", re.fullmatch(SOURCE_ID, identity),
                f"{label}: malformed source ID {identity!r}")
        yield label, identity


def files():
    for path in sorted(ROOT.rglob("*")):
        parts = path.relative_to(ROOT).parts
        if any(part in SKIP or part.startswith("build") for part in parts[:-1]):
            continue
        if path.is_file():
            yield path


def check_link(root, label, target):
    """Check relative paths and links from shipped docs to this repository's main branch."""
    try:
        parsed = urlsplit(target)
    except ValueError as exc:
        raise CheckError("REPO_LINK", f"{label}: invalid URL: {target}") from exc
    if not parsed.path:
        return False
    if parsed.scheme or parsed.netloc:
        # Archived commits and other projects have their own file inventories.
        match = re.fullmatch(r"/janhavelka/OneWireEEPROM/(?:blob|tree)/main/(.+)", parsed.path)
        if parsed.netloc != "github.com" or not match:
            return False
        path = root / unquote(match[1])
    else:
        path = (root / label).parent / unquote(parsed.path)
    resolved = path.resolve()
    require("REPO_LINK", resolved.is_relative_to(root) and resolved.exists(),
            f"{label}: missing/outside local target: {target}")
    return True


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
    except CheckError as error:
        errors.append(f"promptset: {error}")
    except (OSError, UnicodeError) as error:
        errors.append(f"[PLAN_FILE] {error}")
    links = 0
    references = []
    try:
        check_inventory(ROOT)
    except ValueError as error:
        errors.append(str(error))
    documents = {}
    for path in files():
        if path.name != "Doxyfile" and path.suffix not in {
                ".md", ".json", ".h", ".hpp", ".c", ".cpp", ".inc", ".ini", ".py", ".yml"}:
            continue
        label = path.relative_to(ROOT).as_posix()
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as exc:
            errors.append(f"[REPO_FILE] {label}: {exc}")
            continue
        if not text.endswith("\n"):
            errors.append(f"[REPO_NEWLINE] {label}: missing final newline")
        if any(line.rstrip() != line for line in text.splitlines()):
            errors.append(f"[REPO_WHITESPACE] {label}: trailing whitespace")
        if path.suffix == ".json":
            try:
                documents[label] = decode_json(text)
            except ValueError as exc:
                errors.append(f"{label}: {exc}")
        if path.suffix == ".md":
            markdown = prose(text)
            try:
                references.extend(source_references(label, markdown))
            except CheckError as error:
                errors.append(str(error))
            for match in re.finditer(r"\[[^\]\n]+\]\(([^\s)]+)\)", markdown):
                try:
                    links += check_link(ROOT, label, match[1])
                except CheckError as error:
                    errors.append(str(error))

    try:
        check_safety_guidance(ROOT)
        check_master_mapping(ROOT)
        check_portable_includes(ROOT)
        check_production(ROOT)
    except (CheckError, OSError, UnicodeError) as error:
        errors.append(str(error))

    package = documents.get("library.json", {})
    try:
        validate_exports(ROOT, package)
        check_source_layout(ROOT, package)
        check_distribution_text(ROOT)
        if valid_version(package.get("version")):
            check_version(ROOT)
        if (ROOT / REVISION).read_bytes() != render_revision("unverified").encode("ascii"):
            raise CheckError("SOURCE_PLACEHOLDER", f"{REVISION}: checked-in identity must be unverified")
    except (OSError, ValueError) as error:
        errors.append(f"package: {error}")
    if not isinstance(package, dict):
        package = {}
    if package.get("name") != "OneWireEEPROM" or package.get("license") != "MIT":
        errors.append("[PACKAGE_IDENTITY] library.json: unexpected package name/license")
    if not valid_version(package.get("version")):
        errors.append("[PACKAGE_VERSION] library.json: missing/invalid version")
    try:
        register = documents.get(SOURCE_REGISTER)
        check_sources(register, references)
        checked = check_local_sources(ROOT, register)
        print(f"Offline source files verified: {checked}. URL-only evidence is not checked.")
        check_teds_links(ROOT, register)
    except (CheckError, OSError, UnicodeError) as error:
        errors.append(str(error))

    for name, prefix in (("decisions", "OWE-D"), ("requirements", "OWE-R"), ("open-questions", "OWE-Q")):
        path = ROOT / "docs" / f"{name}.md"
        if not path.exists():
            errors.append(f"[REGISTER_MISSING] missing {name} register")
            continue
        ids = re.findall(r"^\| (" + prefix + r"\d+) \|", path.read_text(encoding="utf-8"), re.MULTILINE)
        if not ids or len(ids) != len(set(ids)):
            errors.append(f"[REGISTER_IDS] {name}: missing/duplicate register IDs")

    for error in errors:
        print(f"ERROR: {error}", file=sys.stderr)
    print(f"Repository {'FAILED' if errors else 'OK'}: {links} local link targets, "
          f"{len(documents)} JSON files, {len(errors)} error(s).")
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
