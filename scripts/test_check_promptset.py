#!/usr/bin/env python3
"""Exercise the prompt checker on disposable plans and synthetic progress records."""

import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
from unittest.mock import patch

from check_package import validate_exports, verify_archive
from hil import campaign_plan
from check_promptset import (ARCHIVE_STAGES, CI_JOBS, HIL_CASES, REVIEW_INPUTS, SCOPED_DECISIONS, SCOPE_PRODUCERS,
                             CheckError, available, check_revision, decode_json, evidence_order, git_commits,
                             report_instructions, validate, workspace)
from check_repository import (REQUIRED, SOURCE_REGISTER, TEDS_LINKS, check_inventory, check_link,
                              check_local_sources, check_master_mapping, check_portable_includes, check_production,
                              check_safety_guidance, check_sources, check_teds_links, prose,
                              source_references, valid_version)

ROOT = Path(__file__).resolve().parents[1]
REVISION = "0123456789abcdef0123456789abcdef01234567"


def fixture_outputs(stage):
    return ", ".join(f"`{item}`" for item in stage["produces"])


def report_text(stage, state, record, revision):
    outputs = fixture_outputs(stage)
    checks = {"COMPLETE": "PASS", "BLOCKED": "BLOCKED", "CLOSED": "NOT RUN"}.get(state, "FAIL")
    owner = "\n## Owner decision\n\nSynthetic retirement decision for this test.\n" if state == "CLOSED" else ""
    return f"""# Prompt {stage['id']} — {stage['title']}

| Field | Value |
| --- | --- |
| Stage | {stage['id']} |
| Status | {state} |
| Revision | {revision} |
| Outputs | {outputs} |
| Checks | {checks} |

## Evidence

Synthetic fixture for {outputs} in a temporary directory.

## Review

Checked simulated stage {stage['id']} and its supplied inputs.

## Next action

Recheck the selected fixture before resuming the test.
{owner}
## Evidence record

~~~json
{json.dumps(record, indent=2)}
~~~
"""


def must_fail(code, function, *args, detail=None, **kwargs):
    try:
        function(*args, **kwargs)
    except CheckError as error:
        if error.code == code and (detail is None or detail in str(error)):
            return
        raise
    raise RuntimeError(f"expected rejection: {code} {detail or ''}")


def check_exports(base):
    package = decode_json((ROOT / "library.json").read_text(encoding="utf-8"))
    validate_exports(ROOT, package)
    paths = package["export"]["include"]
    handoff_files = (*TEDS_LINKS, SOURCE_REGISTER, "docs/audit-2026-12-16.md",
                     "docs/peer-api.md", "docs/prompts/REUSE.md", "docs/tooling-plan.md",
                     "docs/first-profile-evidence.md", "tests/support/OwnerFake.h", "tests/owner_read.cpp",
                     "tests/owner_maintenance.cpp", "tests/owner_recovery.cpp", "tests/owner_headers.cpp",
                     "Doxyfile", "scripts/run_host_tests.py", "scripts/check_doxygen.py")
    for name in handoff_files:
        expanded = {**package, "export": {"include": paths + [name]}}
        must_fail("PACKAGE_MEMBERS", validate_exports, ROOT, expanded, detail=name)
    checkout = set(REQUIRED) | set(handoff_files)
    for name in set(paths) | checkout:
        (base / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, base / name)
    check_inventory(base)
    check_master_mapping(base)
    for name, old, new in (
        ("docs/master-mapping.md", b"`ownerContext`", b"`context`"),
        ("docs/master-mapping.md", b"| Pin and timer owner |", b"| |"),
        ("include/OneWireEEPROM/Transport.h", b"struct Reply {", b"struct Reply {\n    bool extra{};"),
        ("include/OneWireEEPROM/Types.h", b"struct Transfer {", b"struct Transfer {\n    bool extra{};"),
    ):
        path = base / name
        original = path.read_bytes()
        path.write_bytes(original.replace(old, new, 1))
        must_fail("MASTER_MAPPING", check_master_mapping, base, detail="docs/master-mapping.md")
        path.write_bytes(original)
    check_safety_guidance(base)
    guide = "docs/irreversible-operations.md"
    for name, old, new, code in (
        (guide, "Never replay an uncertain operation.", "", "PROTECTION_GUIDE"),
        (guide, "A connector indicator is optional.", "A detect pin is mandatory.", "PROTECTION_GUIDE"),
        ("include/OneWireEEPROM/Driver.h", "Never replay after uncertainty.", "", "PROTECTION_WARNING"),
    ):
        path = base / name
        original = path.read_bytes()
        path.write_bytes(original.replace(old.encode(), new.encode(), 1))
        must_fail(code, check_safety_guidance, base, detail=name)
        path.write_bytes(original)
    check_safety_guidance(base)
    repository = "https://github.com/janhavelka/OneWireEEPROM"
    for link in ("docs/prompts/README.md", f"{repository}/blob/main/docs/prompts/README.md#ordered-prompts",
                 f"{repository}/tree/main/docs/prompts"):
        if not check_link(base, "README.md", link):
            raise RuntimeError(f"skipped checkout link: {link}")
    for link in ("docs/retired.md", f"{repository}/blob/main/docs/retired.md",
                 f"{repository}/tree/main/docs/retired", f"{repository}/blob/main/%2e%2e/README.md"):
        must_fail("REPO_LINK", check_link, base, "README.md", link, detail=link)
    if check_link(base, "README.md", f"{repository}/blob/{REVISION}/docs/retired.md"):
        raise RuntimeError("checked an archived link against the current tree")
    developer = "scripts/check_repository.py"
    for name in sorted(checkout):
        (base / name).unlink()
        must_fail("CHECKOUT_FILE", check_inventory, base, detail=name)
        if name == developer:
            validate_exports(base, package)
        shutil.copyfile(ROOT / name, base / name)
    for name in paths:
        (base / name).unlink()
        must_fail("PACKAGE_FILE", validate_exports, base, package, detail=name)
        shutil.copyfile(ROOT / name, base / name)
    for name in ("CMakeLists.txt", "LICENSE"):
        source = base / name
        original = source.read_bytes()
        source.write_bytes(original.replace(b"\n", b"\r\n"))
        must_fail("PACKAGE_EOL", validate_exports, base, package, detail=name)
        source.write_bytes(original)
    validate_exports(base, package)
    for name in ("include/OneWireEEPROM/New.hpp", "include/OneWireEEPROM/Extensionless", "src/New.c",
                 "src/Detail.inl", "backends/esp32/New.cpp", "backends/esp32/include/Extensionless"):
        extra = base / name
        extra.parent.mkdir(parents=True, exist_ok=True)
        extra.touch()
        must_fail("PACKAGE_UNLISTED", validate_exports, base, package, detail=name)
        extra.unlink()
    for key in ("export", "include"):
        manifest = json.dumps(package).replace(f'"{key}":', f'"{key}": [], "{key}":', 1)
        must_fail("JSON_DUPLICATE", decode_json, manifest, detail=key)
    must_fail("PACKAGE_MANIFEST", validate_exports, base, [])
    for field in ("dependencies", "scripts"):
        must_fail("PACKAGE_DEPENDENCY", validate_exports,
                  base, {**package, field: {"unreviewed": "fixture"}})
    must_fail("PACKAGE_FILTER", validate_exports, base,
              {**package, "export": {"include": paths, "exclude": ["src/Crc.cpp"]}})
    must_fail("PACKAGE_DUPLICATE", validate_exports, base,
              {**package, "export": {"include": paths + [paths[0]]}})
    for name in paths:
        must_fail("PACKAGE_MEMBERS", validate_exports, base,
                  {**package, "export": {"include": [p for p in paths if p != name]}},
                  detail=f"missing ['{name}']")
    for name in ("docs/**", "../README.md", "docs/prompts/SEQUENCE.json",
                 "docs/reports/index.md", "AGENTS.md", "tests/test_crc_rom.cpp",
                 developer, "private.txt"):
        must_fail("PACKAGE_MEMBERS", validate_exports, base,
                  {**package, "export": {"include": paths + [name]}}, detail=f"unexpected ['{name}']")

    def pack(names):
        archive = base / "fixture.tar.gz"
        with tarfile.open(archive, "w:gz") as packed:
            for name in names:
                packed.add(base / name, arcname=name)
        return archive

    (base / "private.txt").write_bytes(b"synthetic sentinel")
    out = base / "unpacked"
    # These bypass the include list in PlatformIO. A filtered copy alone
    # could pass while a direct pack of the same checkout leaks the file.
    for name in ("README", "README.rst", "library.properties", "module.json",
                 "package.json", "platform.json"):
        (base / name).write_bytes(b"synthetic sentinel")
        must_fail("PACKAGE_DEFAULT", validate_exports, base, package, detail=name)
        must_fail("PACKAGE_MEMBERS", verify_archive, ROOT, pack(paths + [name]), out,
                  detail=f"unexpected ['{name}']")
        (base / name).unlink()
    for name in (*handoff_files, "private.txt", developer, "tests/test_crc_rom.cpp", "AGENTS.md",
                 "docs/prompts/SEQUENCE.json", "docs/reports/index.md"):
        must_fail("PACKAGE_MEMBERS", verify_archive, ROOT, pack(paths + [name]), out,
                  detail=f"unexpected ['{name}']")
    must_fail("PACKAGE_DUPLICATE", verify_archive, ROOT, pack(paths + [paths[0]]), out)
    for name in paths:
        must_fail("PACKAGE_MEMBERS", verify_archive, ROOT, pack([p for p in paths if p != name]), out,
                  detail=f"missing ['{name}']")
    archive = base / "link.tar.gz"
    with tarfile.open(archive, "w:gz") as packed:
        link = tarfile.TarInfo("src/Crc.cpp")
        link.type = tarfile.SYMTYPE
        link.linkname = "../private.txt"
        packed.addfile(link)
        for name in paths:
            if name != link.name:
                packed.add(base / name, arcname=name)
    must_fail("ARCHIVE_TYPE_SIZE", verify_archive, ROOT, archive, out, detail="src/Crc.cpp")
    identity = verify_archive(ROOT, pack(paths), out)
    if verify_archive(ROOT, pack(reversed(paths)), base / "repacked") != identity:
        raise RuntimeError("archive ordering changed content identity")
    validate_exports(out, package)
    source = base / "src/Crc.cpp"
    source.write_bytes(b"!" + source.read_bytes()[1:])
    must_fail("ARCHIVE_CONTENT", verify_archive, ROOT, pack(paths), base / "altered",
              detail="src/Crc.cpp")
    after = verify_archive(base, pack(paths), base / "changed")
    if after["members_sha256"] != identity["members_sha256"] or \
            after["contents_sha256"] == identity["contents_sha256"]:
        raise RuntimeError("archive did not isolate the file-content identity change")
    print("PASS: independent checkout, export and packed membership and content checks")


def check_host_runner(base):
    base.mkdir()
    runner = [sys.executable, str(ROOT / "scripts/run_host_tests.py"), str(base)]

    def check_run(tests, expected, *args):
        (base / "CTestTestfile.cmake").write_text(tests, encoding="utf-8")
        result = subprocess.run([*runner, *args], text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if (result.returncode == 0) != expected.startswith("PASS") or expected not in result.stdout:
            raise RuntimeError(f"expected {expected} for {tests}, got {result.stdout}")

    command = Path(shutil.which("cmake")).as_posix()
    suite = f'add_test(crc_and_rom "{command}" -E true)\n'
    other = f'add_test(status_results "{command}" -E true)\n'
    transport = f'add_test(transport_contract "{command}" -E true)\n'
    fake = f'add_test(fake_bus "{command}" -E true)\n'
    client = f'add_test(fake_client "{command}" -E true)\n'
    session = f'add_test(session_lifecycle "{command}" -E true)\n'
    worksheet = f'add_test(worksheet "{command}" -E true)\n'
    timing = f'add_test(timing "{command}" -E true)\n'
    reset = f'add_test(reset "{command}" -E true)\n'
    transfers = f'add_test(transfers "{command}" -E true)\n'
    search = f'add_test(search "{command}" -E true)\n'
    target = f'add_test(target "{command}" -E true)\n'
    selection = f'add_test(selection "{command}" -E true)\n'
    copy_limits = f'add_test(copy_limits "{command}" -E true)\n'
    power_timer = f'add_test(power_timer "{command}" -E true)\n'
    power = f'add_test(power "{command}" -E true)\n'
    master_conformance = f'add_test(master_conformance "{command}" -E true)\n'
    search_conformance = f'add_test(search_conformance "{command}" -E true)\n'
    profiles = f'add_test(profiles "{command}" -E true)\n'
    layout = f'add_test(profile_layout "{command}" -E true)\n'
    units = f'add_test(units "{command}" -E true)\n'
    memory_bounds = f'add_test(memory_bounds "{command}" -E true)\n'
    memory_access = f'add_test(memory_access "{command}" -E true)\n'
    driver_health = f'add_test(driver_health "{command}" -E true)\n'
    population = f'add_test(population "{command}" -E true)\n'
    provenance = f'add_test(provenance "{command}" -E true)\n'
    driver_claims = f'add_test(driver_claims "{command}" -E true)\n'
    driver_recovery = f'add_test(driver_recovery "{command}" -E true)\n'
    ds2431_read = f'add_test(ds2431_read "{command}" -E true)\n'
    ds2431_evidence = f'add_test(ds2431_evidence "{command}" -E true)\n'
    read_blocks = f'add_test(read_blocks "{command}" -E true)\n'
    ds2431_controls = f'add_test(ds2431_controls "{command}" -E true)\n'
    ds2431_scratchpad = f'add_test(ds2431_scratchpad "{command}" -E true)\n'
    ds2431_program = f'add_test(ds2431_program "{command}" -E true)\n'
    ds2431_protection = f'add_test(ds2431_protection "{command}" -E true)\n'
    ds24b33_read = f'add_test(ds24b33_read "{command}" -E true)\n'
    ds24b33_program = f'add_test(ds24b33_program "{command}" -E true)\n'
    ds24b33_recovery = f'add_test(ds24b33_recovery "{command}" -E true)\n'
    core_client = f'add_test(core_client "{command}" -E true)\n'
    owner_read = f'add_test(owner_read "{command}" -E true)\n'
    owner_maintenance = f'add_test(owner_maintenance "{command}" -E true)\n'
    owner_recovery = f'add_test(owner_recovery "{command}" -E true)\n'
    family23 = f'add_test(family23 "{command}" -E true)\n'
    ds28e07 = f'add_test(ds28e07 "{command}" -E true)\n'
    ds2430a = f'add_test(ds2430a "{command}" -E true)\n'
    readme = f'add_test(readme_examples "{command}" -E true)\n'
    console = f'add_test(console "{command}" -E true)\n'
    console_fuzz = f'add_test(console_fuzz "{command}" -E true)\n'
    runner_test = f'add_test(runner "{command}" -E true)\n'
    runner_fuzz = f'add_test(runner_fuzz "{command}" -E true)\n'
    idf_transport = f'add_test(idf_transport "{command}" -E true)\n'
    arduino_basic = f'add_test(arduino_basic "{command}" -E true)\n'
    arduino_multi = f'add_test(arduino_multi "{command}" -E true)\n'
    cross_profile = f'add_test(cross_profile "{command}" -E true)\n'
    ds24b33_scratchpad = f'add_test(ds24b33_scratchpad "{command}" -E true)\n'
    ds28ec20 = f'add_test(ds28ec20 "{command}" -E true)\n'
    ds28e04 = f'add_test(ds28e04 "{command}" -E true)\n'
    ds28e05 = f'add_test(ds28e05 "{command}" -E true)\n'
    eprom = f'add_test(eprom "{command}" -E true)\n'
    tmf = f'add_test(tmf "{command}" -E true)\n'
    authenticated = f'add_test(authenticated_memory "{command}" -E true)\n'
    gx2431 = f'add_test(gx2431 "{command}" -E true)\n'
    gxcas = f'add_test(gxcas "{command}" -E true)\n'
    complete = (suite + other + transport + fake + client + session + worksheet + timing + reset
                + transfers + search + target + selection + copy_limits + power_timer + power
                + master_conformance + search_conformance + profiles + layout + units + memory_bounds + memory_access
                + driver_health + driver_claims + provenance + population + driver_recovery
                + ds2431_read + ds2431_evidence + read_blocks + ds2431_controls
                + ds2431_scratchpad + ds2431_program + ds2431_protection + ds24b33_read + ds24b33_scratchpad
                + ds24b33_program + ds24b33_recovery + cross_profile + core_client + console + console_fuzz
                + runner_test + runner_fuzz + idf_transport + arduino_basic + arduino_multi
                + owner_read + owner_maintenance + owner_recovery + readme + ds28e07 + family23 + ds2430a + ds28ec20 + ds28e04 + ds28e05 + tmf + eprom + authenticated + gx2431 + gxcas)
    for tests, expected in (
        (complete, "PASS: 63 host tests executed"),
        (complete.replace(gxcas, ""), "[HOST_REQUIRED] gxcas"),
        (complete.replace(family23, ""), "[HOST_REQUIRED] family23"),
        (complete.replace(ds28ec20, ""), "[HOST_REQUIRED] ds28ec20"),
        (complete.replace(authenticated, ""), "[HOST_REQUIRED] authenticated_memory"),
        (complete.replace(gx2431, ""), "[HOST_REQUIRED] gx2431"),
        (complete.replace(eprom, ""), "[HOST_REQUIRED] eprom"),
        (complete.replace(ds28e04, ""), "[HOST_REQUIRED] ds28e04"),
        (complete.replace(ds28e05, ""), "[HOST_REQUIRED] ds28e05"),
        (complete.replace(tmf, ""), "[HOST_REQUIRED] tmf"),
        (complete.replace(ds28e07, ""), "[HOST_REQUIRED] ds28e07"),
        (complete.replace(ds2430a, ""), "[HOST_REQUIRED] ds2430a"),
        (complete.replace(readme, ""), "[HOST_REQUIRED] readme_examples"),
        ("", "[HOST_CTEST]"),
        (suite + "set_tests_properties(crc_and_rom PROPERTIES DISABLED TRUE)", "[HOST_CTEST]"),
        (suite + "set_tests_properties(crc_and_rom PROPERTIES SKIP_RETURN_CODE 0)", "[HOST_EMPTY]"),
        (complete.replace(suite, ""), "[HOST_REQUIRED] crc_and_rom"),
        (complete.replace(other, ""), "[HOST_REQUIRED] status_results"),
        (complete.replace(transport, ""), "[HOST_REQUIRED] transport_contract"),
        (complete.replace(fake, ""), "[HOST_REQUIRED] fake_bus"),
        (complete.replace(session, ""), "[HOST_REQUIRED] session_lifecycle"),
        (complete.replace(worksheet, ""), "[HOST_REQUIRED] worksheet"),
        (complete.replace(timing, ""), "[HOST_REQUIRED] timing"),
        (complete.replace(reset, ""), "[HOST_REQUIRED] reset"),
        (complete.replace(transfers, ""), "[HOST_REQUIRED] transfers"),
        (complete.replace(search, ""), "[HOST_REQUIRED] search"),
        (complete.replace(target, ""), "[HOST_REQUIRED] target"),
        (complete.replace(selection, ""), "[HOST_REQUIRED] selection"),
        (complete.replace(copy_limits, ""), "[HOST_REQUIRED] copy_limits"),
        (complete.replace(power_timer, ""), "[HOST_REQUIRED] power_timer"),
        (complete.replace(power, ""), "[HOST_REQUIRED] power"),
        (complete.replace(master_conformance, ""), "[HOST_REQUIRED] master_conformance"),
        (complete.replace(search_conformance, ""), "[HOST_REQUIRED] search_conformance"),
        (complete.replace(profiles, ""), "[HOST_REQUIRED] profiles"),
        (complete.replace(layout, ""), "[HOST_REQUIRED] profile_layout"),
        (complete.replace(units, ""), "[HOST_REQUIRED] units"),
        (complete.replace(memory_bounds, ""), "[HOST_REQUIRED] memory_bounds"),
        (complete.replace(memory_access, ""), "[HOST_REQUIRED] memory_access"),
        (complete.replace(driver_health, ""), "[HOST_REQUIRED] driver_health"),
        (complete.replace(population, ""), "[HOST_REQUIRED] population"),
        (complete.replace(provenance, ""), "[HOST_REQUIRED] provenance"),
        (complete.replace(driver_claims, ""), "[HOST_REQUIRED] driver_claims"),
        (complete.replace(driver_recovery, ""), "[HOST_REQUIRED] driver_recovery"),
        (complete.replace(ds2431_read, ""), "[HOST_REQUIRED] ds2431_read"),
        (complete.replace(ds2431_evidence, ""), "[HOST_REQUIRED] ds2431_evidence"),
        (complete.replace(read_blocks, ""), "[HOST_REQUIRED] read_blocks"),
        (complete.replace(ds2431_controls, ""), "[HOST_REQUIRED] ds2431_controls"),
        (complete.replace(ds2431_scratchpad, ""), "[HOST_REQUIRED] ds2431_scratchpad"),
        (complete.replace(ds2431_program, ""), "[HOST_REQUIRED] ds2431_program"),
        (complete.replace(ds2431_protection, ""), "[HOST_REQUIRED] ds2431_protection"),
        (complete.replace(ds24b33_read, ""), "[HOST_REQUIRED] ds24b33_read"),
        (complete.replace(ds24b33_program, ""), "[HOST_REQUIRED] ds24b33_program"),
        (complete.replace(ds24b33_recovery, ""), "[HOST_REQUIRED] ds24b33_recovery"),
        (complete.replace(core_client, ""), "[HOST_REQUIRED] core_client"),
        (complete.replace(owner_read, ""), "[HOST_REQUIRED] owner_read"),
        (complete.replace(owner_maintenance, ""), "[HOST_REQUIRED] owner_maintenance"),
        (complete.replace(owner_recovery, ""), "[HOST_REQUIRED] owner_recovery"),
        (complete.replace(console, ""), "[HOST_REQUIRED] console"),
        (complete.replace(console_fuzz, ""), "[HOST_REQUIRED] console_fuzz"),
        (complete.replace(runner_test, ""), "[HOST_REQUIRED] runner"),
        (complete.replace(runner_fuzz, ""), "[HOST_REQUIRED] runner_fuzz"),
        (complete.replace(idf_transport, ""), "[HOST_REQUIRED] idf_transport"),
        (complete.replace(arduino_basic, ""), "[HOST_REQUIRED] arduino_basic"),
        (complete.replace(arduino_multi, ""), "[HOST_REQUIRED] arduino_multi"),
        (complete.replace(cross_profile, ""), "[HOST_REQUIRED] cross_profile"),
        (complete.replace(ds24b33_scratchpad, ""), "[HOST_REQUIRED] ds24b33_scratchpad"),
        (complete.replace(client, ""), "[HOST_REQUIRED] fake_client"),
        (complete + "set_tests_properties(status_results PROPERTIES DISABLED TRUE)", "[HOST_SKIPPED]"),
        (complete.replace(other, other.replace("-E true", "-E false")), "[HOST_CTEST]"),
    ):
        check_run(tests, expected)

    external = "".join(f'add_test(native_{name} "{command}" -E true)\n'
                       for name in ("minimal", "dependencies", "slots", "faults"))
    peers = external + f'add_test(native_peers "{command}" -E true)\n'
    for mode, tests, expected in (
        ("client", external, "PASS: 4 client tests executed"),
        ("peers", peers, "PASS: 5 peers tests executed"),
        ("peers", external, "[HOST_REQUIRED] native_peers"),
        ("client", external.replace("native_faults", "other"), "[HOST_REQUIRED] native_faults"),
        ("client", external.replace("native_dependencies", "other"), "[HOST_REQUIRED] native_dependencies"),
        ("client", external + "set_tests_properties(native_faults PROPERTIES DISABLED TRUE)", "[HOST_SKIPPED]"),
    ):
        check_run(tests, expected, "--suite", mode)
    print("PASS: CTest discovery, failure, empty, missing, skipped and disabled suites")


def check_offline_guards(base):
    code = base / "src/Driver.cpp"
    code.write_text("double toDouble(int n) { return n; }\n", encoding="utf-8")
    check_production(base)
    for marker in ("// STUB", "// Todo", "// fixme", "// placeholder", "// not implemented",
                   "// NotImplemented", "void stub_read() {}", "void readStub() {}", "// stubbed read"):
        code.write_text(marker + "\n", encoding="utf-8")
        must_fail("PRODUCTION_STUB", check_production, base, detail="src/Driver.cpp:1")
    code.unlink()
    source = {"id": "FIXTURE", "local_path": "note.txt",
              "sha256": "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"}
    cache = base / ".reference-cache"
    cache.mkdir()
    path = cache / "note.txt"
    path.write_bytes(b"abc")
    register = {"sources": [source]}
    if check_local_sources(base, register) != 1:
        raise RuntimeError("skipped local source")
    for name in ("../note.txt", "/note.txt", "C:/note.txt", "a\\note.txt", "NUL.txt", ""):
        must_fail("SOURCE_PATH", check_local_sources, base,
                  {"sources": [{**source, "local_path": name}]}, detail="FIXTURE")
    for digest, code_id in (("bad", "SOURCE_DIGEST"), ("0" * 64, "SOURCE_HASH")):
        must_fail(code_id, check_local_sources, base,
                  {"sources": [{**source, "sha256": digest}]}, detail="FIXTURE")
    path.unlink()
    must_fail("SOURCE_MISSING", check_local_sources, base, register, detail="FIXTURE")
    print("PASS: production markers and offline reference paths, files and digests")


def check_repository_rules(base):
    base.mkdir()
    for version in ("0.1.0-dev.1", "0.1.0", "12.34.56-rc-1.0.01a"):
        if not valid_version(version):
            raise RuntimeError(f"rejected valid version {version}")
    for version in (None, 1, "", "1.2", "v1.2.3", "01.2.3", "1.2.3-", "1.2.3-rc..1",
                    "1.2.3-rc.", "1.2.3-rc.01", "1.2.3+sha", "1.2.3 ", "1.2.３"):
        if valid_version(version):
            raise RuntimeError(f"accepted invalid version {version!r}")
    fixtures = {"src/Portable.c": "<driver/rmt_tx.h>",
                "include/Portable.hpp": '"sdkconfig.h"',
                "src/Portable.cpp": "<FreeRTOS/FreeRTOS.h>",
                "include/Arduino.hpp": "<Arduino.h>",
                "src/Idf.c": "<esp_timer.h>",
                "src/Direct.c": "<FreeRTOS.h>",
                "src/Firmware.hpp": "<esp32-hal-gpio.h>",
                "src/Nvs.c": "<nvs_flash.h>",
                "src/Net.hpp": "<WiFi.h>",
                "src/Output.hpp": '"Print.h"',
                "src/Input.hpp": "<Stream.h>",
                "src/Schedule.c": "<timers.h>",
                "include/Bus.hpp": "<onewire_bus.h>"}
    for name, header in fixtures.items():
        path = base / name
        path.parent.mkdir(exist_ok=True)
        path.write_text(f"/* harmless #include {header} */\n#include <stdint.h>\n", encoding="utf-8")
        before = path.read_text(encoding="utf-8")
        check_portable_includes(base)
        path.write_text(before + f"# /* directive */ include \\\n {header}\n", encoding="utf-8")
        must_fail("FRAMEWORK_INCLUDE", check_portable_includes, base, detail=name)
        if name == "src/Portable.c":
            with patch.dict("check_repository.FRAMEWORK_EXCEPTIONS",
                            {(name, "driver/rmt_tx.h"): "Synthetic exception for this fixture only"}):
                check_portable_includes(base)
                path.write_text(before, encoding="utf-8")
                must_fail("FRAMEWORK_EXCEPTION", check_portable_includes, base)
        path.unlink()
    indirect = base / "src" / "Indirect.cpp"
    indirect.write_text('#define SDK_HEADER <Arduino.h>\n#include SDK_HEADER\n', encoding="utf-8")
    must_fail("INCLUDE_OPERAND", check_portable_includes, base, detail="SDK_HEADER")
    indirect.unlink()
    control = '// delay(1)\nconst char* description = "sleep_for(1)";\n'
    indirect.write_text(control, encoding="utf-8")
    check_portable_includes(base)
    for call in ("delay(1)", "std::this_thread::sleep_for (duration)", "micros()"):
        indirect.write_text(control + call + ";\n", encoding="utf-8")
        must_fail("CORE_TIMING", check_portable_includes, base, detail="src/Indirect.cpp")
    indirect.unlink()
    backend = base / "backends" / "Private.c"
    backend.parent.mkdir()
    backend.write_text("#include <driver/gpio.h>\n", encoding="utf-8")
    check_portable_includes(base)
    check_offline_guards(base)

    register = decode_json((ROOT / SOURCE_REGISTER).read_text(encoding="utf-8"))
    check_teds_links(ROOT, register)
    moving = re.sub(r"/blob/[^/]+/", "/blob/main/", register["teds_sources"])
    must_fail("TEDS_PIN", check_teds_links, ROOT, {**register, "teds_sources": moving})
    for name in TEDS_LINKS:
        (base / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, base / name)
    prefix = register["teds_sources"].removesuffix(SOURCE_REGISTER)
    for name, targets in TEDS_LINKS.items():
        page = base / name
        original = page.read_text(encoding="utf-8")
        for target in targets:
            pinned = prefix + target
            # Break just one reference. A fenced example cannot repair a missing link.
            wrong = re.sub(r"/blob/[^/]+/", "/blob/main/", pinned)
            page.write_text(original.replace(pinned, wrong) + f"~~~\n[example]({pinned})\n~~~\n",
                            encoding="utf-8")
            must_fail("TEDS_LINK", check_teds_links, base, register,
                      detail=f"{name}: missing pinned TEDS link to {target}")
            if name in {"docs/open-questions.md", "docs/prompts/SOURCE_MAP.md"}:
                # The right URL elsewhere cannot replace a referral in its own row or section.
                page.write_text(original.replace(pinned, wrong) + f"\n## Other references\n\n[other]({pinned})\n",
                                encoding="utf-8")
                must_fail("TEDS_LINK", check_teds_links, base, register,
                          detail=f"{name}: missing pinned TEDS link to {target}")
        page.write_text(original, encoding="utf-8")
    identity = register["sources"][0]["id"]
    check_sources(register, source_references("fixture.md", prose(f"[source:{identity}]\n~~~\n[source:ID]\n~~~")))
    must_fail("SOURCE_EMPTY", check_sources, {**register, "sources": []}, [])
    page = "docs/references/README.md"
    citations = list(source_references(page, prose((ROOT / page).read_text(encoding="utf-8"))))
    check_sources(register, citations)
    for missing in ("DS2431", "DS24B33", "DS2482-800", "ESP-ONEWIRE-RMT"):
        remaining = [entry for entry in register["sources"] if entry["id"] != missing]
        must_fail("SOURCE_REFERENCE", check_sources, {**register, "sources": remaining}, citations,
                  detail=f"unknown source ID {missing}")
    for bad in ("MISSING-ID", "invalid ID", ""):
        must_fail("SOURCE_REFERENCE", check_sources, register,
                  source_references("fixture.md", f"[source:{bad}]"), detail="fixture.md")


def check_git_revisions():
    is_commit = git_commits(ROOT)
    if is_commit is None:
        print("SKIP: Git object fixture requires a local checkout and Git")
        return
    revision, tree = subprocess.check_output(
        ["git", "-C", str(ROOT), "log", "-1", "--format=%H %T"], text=True).split()
    parent = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "HEAD^"], text=True).strip()
    check_revision(revision, "commit fixture", is_commit, revision)
    check_revision(parent, "earlier fixture", is_commit, revision)
    must_fail("REVISION_HISTORY", check_revision, revision, "later fixture", is_commit, parent)
    must_fail("REVISION_OBJECT", check_revision, tree, "tree fixture", is_commit)
    must_fail("REVISION_OBJECT", check_revision, "f" * 40, "unknown fixture", is_commit)


def main():
    check_git_revisions()
    with workspace(ROOT) as base:
        check_host_runner(base / "host")
        check_exports(base / "package")
        check_repository_rules(base / "repository")
        folder = base / "docs" / "prompts"
        shutil.copytree(ROOT / "docs" / "prompts", folder)
        shutil.copyfile(ROOT / "docs" / "requirements.md", base / "docs" / "requirements.md")
        reports = base / "docs" / "reports"
        reports.mkdir()
        index = reports / "index.md"
        index_template = (ROOT / "docs" / "reports" / "index.md").read_text(encoding="utf-8")
        # A real checkpoint in the checkout must not enter the synthetic ledger.
        ledger, remainder = index_template.split("\n## ", 1)
        index_template = re.sub(r"^\|\s*\d+\s*\|.*\n", "", ledger, flags=re.M) + "\n## " + remainder
        progress = folder / "PROGRESS.md"
        manifest = folder / "SEQUENCE.json"
        plan = json.loads(manifest.read_text(encoding="utf-8"))
        stages = evidence_order(plan)
        # A fresh synthetic history has no standalone foundation audit yet.
        next(stage for stage in stages if stage["id"] == 4).pop("archived", None)
        original = json.dumps(plan, ensure_ascii=False, indent=2) + "\n"
        manifest.write_text(original, encoding="utf-8")
        first, second, third = stages[:3]
        command = [sys.executable, "-X", "utf8", str(ROOT / "scripts" / "check_promptset.py"),
                   "--root", str(base), "--next"]
        count = 0

        def run(label, expected=None, *, code=None, detail=None, attended=False):
            nonlocal count
            args = [*command, "--attended"] if attended else command
            result = subprocess.run(args, capture_output=True, text=True, encoding="utf-8")
            output = result.stdout + result.stderr
            # The standalone runner dispatches only a single, unambiguous selection.
            candidates = [line for line in result.stdout.splitlines() if line.startswith("Next candidate:")]
            if code is not None:
                valid = (result.returncode == 1 and not candidates and result.stderr.startswith(f"ERROR: [{code}] ") and
                         (detail is None or detail in result.stderr))
            else:
                selection = (len(candidates) == 1 and candidates[0].startswith(expected)
                             if expected.startswith("Next candidate: none.") else candidates == [expected])
                deferred = any(stage["id"] == 38 and stage.get("archived") for stage in
                               json.loads(manifest.read_text(encoding="utf-8"))["prompts"])
                valid = (result.returncode == 0 and selection and
                         ("Remote CI deferred for development." in result.stdout) == deferred)
            if not valid:
                raise RuntimeError(f"{label} expected {expected or code}, got {output}")
            count += 1

        def reject(path, old, new, code, *, detail=None):
            before = path.read_text(encoding="utf-8")
            after = before.replace(old, new, 1)
            if not old or after == before:
                raise RuntimeError(f"{code} has no matching fixture in {path}")
            path.write_text(after, encoding="utf-8")
            try:
                run(path.name, code=code, detail=detail)
            finally:
                path.write_text(before, encoding="utf-8")

        baseline_read = "fixture/ds2431.a2/standard/read"
        baseline_write = "fixture/ds2431.a2/standard/program"
        fast_read = "fixture/ds2431.a2/overdrive/read"
        extra_read = "fixture/ds2430a/standard/read"
        extra_write = "fixture/ds2430a/standard/program"
        extra_fast = "fixture/ds28e05/overdrive/read"
        dual_fast = "fixture/ds28e07/overdrive/read"
        routes = (baseline_read, baseline_write, fast_read, extra_read, extra_write, extra_fast, dual_fast)
        both_modes = ("dual-speed", "overdrive-only")
        profile_rows = {
            40: "ds2430a/read", 41: "ds2433/read", 42: "ds28e07/read", 43: "ds28ec20/read",
            45: "dual-speed", 46: "ds28e05/read", 47: "ds28e04-100/read", 48: "tmf0008/read",
            49: "ds2502/read", 50: "ds2502/program", 51: "ds2432/read", 52: "gx2431d/read",
            53: "gxe00/read",
        }

        def history(states, edits=None, *, delivered=None):
            edits = edits or {}
            for path in reports.glob("prompt_*.md"):
                path.unlink()
            ledger = ["| Stage | Objective | Current state and evidence |", "| --- | --- | --- |"]
            table = []
            def choose(stage):
                choices = stage.get("requires_any", [])
                return next((d for d in choices if states.get(d) == "COMPLETE"),
                            choices[0] if choices else None)

            selected = choose(next(s for s in stages if s["id"] == 64))
            names = {**profile_rows, 56: baseline_read, 57: baseline_write,
                     58: extra_read if states.get(64) == "COMPLETE" else fast_read,
                     64: profile_rows[selected], 65: fast_read}
            shipped = {}
            for n in SCOPE_PRODUCERS:
                if states.get(n) == "COMPLETE":
                    ids = routes if n in (31, 32) else both_modes if n == 45 else (names[n],)
                    shipped[n] = {f"{n}:{name}": REVISION for name in ids}
            shipped.update(delivered or {})
            for stage in stages:
                n = stage["id"]
                state = states.get(n, "NOT_STARTED")
                cell = state
                if state != "NOT_STARTED":
                    name = f"prompt_{n}.md"
                    cell += f" [report](../reports/{name})"
                    table.append(f"| {n} | [report]({name}) | {REVISION} | {state} |")
                    alternative = choose(stage)
                    required = stage["depends_on"] + stage.get("requires_resolved", [])
                    if alternative is not None:
                        required = required + [alternative]
                    scope = shipped.get(n, {}) if n not in REVIEW_INPUTS else {
                        key: value for d in REVIEW_INPUTS[n] for key, value in shipped.get(d, {}).items()}
                    sources = []
                    if n == 64:
                        sources = [alternative]
                    elif n == 65:
                        sources = [45, alternative]
                    elif n in {56, 57, 58}:
                        sources = [{36: 31, 37: 32}[alternative]]
                        if n == 57:
                            sources.append(56)
                        elif n == 58:
                            sources.append(64 if 64 in shipped else 65)
                    jobs = CI_JOBS | {f"{prefix}/{key.split(':', 1)[1]}"
                                      for d, prefix in ((31, "idf"), (32, "arduino"))
                                      if n in {38, 61} for key in shipped.get(d, {})}
                    record = {
                        "alternative": alternative if state != "CLOSED" else None,
                        "inputs": {str(d): REVISION for d in required} if state != "CLOSED" else {},
                        "reopened": None,
                        "evidence": [{"reference": "fixture.log with named results",
                                      "result": "PASS" if state == "COMPLETE" else "NOT RUN"}],
                        "scope": scope if state != "CLOSED" else {},
                        "archive": {"candidate": REVISION, "members_sha256": "a" * 64,
                                    "contents_sha256": "b" * 64} if n in ARCHIVE_STAGES and state == "COMPLETE" else None,
                        "ci": {job: {"revision": REVISION, "result": "success",
                                     "url": "https://example.invalid/job"} for job in sorted(jobs)}
                        if n in {38, 61} and state == "COMPLETE" else {},
                        "verdict": "partial" if n == 62 and state == "COMPLETE" else None,
                    }
                    if n in SCOPED_DECISIONS:
                        record["accepted"] = sorted(scope) if state == "COMPLETE" else []
                    if sources:
                        rows = [f"{d}:{names[n] if d in (31, 32) else names[d]}" for d in sources]
                        record["uses"] = {key: dict.fromkeys(rows, REVISION) for key in record["scope"]}
                    record.update(edits.get(n, {}))
                    (reports / name).write_text(report_text(stage, state, record, REVISION), encoding="utf-8")
                ledger.append(f"| [{n}]({stage['file']}) | {stage['title']} | {cell} |")
            progress.write_text("\n".join(ledger) + "\n", encoding="utf-8")
            index.write_text(index_template.replace("| --- | --- | --- | --- |\n",
                             "\n".join(["| --- | --- | --- | --- |", *table]) + "\n", 1), encoding="utf-8")

        def candidate(stage):
            return "Next candidate: docs/prompts/" + stage["file"]

        history({})
        run("initial state", candidate(first))
        for mutate, code in (
                (lambda m: m["hil_cases"].pop(), "HIL_CASES"),
                (lambda m: m["hil_cases"].reverse(), "HIL_CASES"),
                (lambda m: m["prompts"].insert(-1, m["hil_cases"][0]), "HIL_CASES"),
                (lambda m: m["hil_cases"][0]["depends_on"].remove(66), "HIL_ORDER"),
                (lambda m: m["prompts"][-1].update(kind="software"), "HIL_ORDER"),
                (lambda m: m["prompts"][-1].update(depends_on=[55]), "HIL_ORDER")):
            data = json.loads(original)
            mutate(data)
            reject(manifest, original, json.dumps(data), code)

        reuse = folder / "REUSE.md"
        reject(reuse, reuse.read_text(encoding="utf-8"), "\n", "SHARED_EMPTY", detail=reuse.name)
        reject(manifest, '"version":', '"version": 2, "version":', "JSON_DUPLICATE")
        for field, value, code in (
                ("id", first["id"], "STAGE_ID"), ("id", True, "STAGE_ID"),
                ("kind", "invalid", "STAGE_KIND"), ("depends_on", [second["id"]], "DEPENDENCIES"),
                ("depends_on", [first["id"]] * 2, "DEPENDENCIES"),
                ("consumes", second["consumes"] + ["undeclared"], "ARTIFACT_UNREACHABLE"),
                ("produces", second["produces"] + first["produces"], "ARTIFACT_DUPLICATE"),
                ("produces", [], "OUTPUTS_EMPTY"), ("file", "../outside.md", "STAGE_FILENAME")):
            data = json.loads(original)
            data["prompts"][1][field] = value
            reject(manifest, original, json.dumps(data), code)

        for n in (2, 4, 26, 27, 34, 39, 62):
            data = json.loads(original)
            consumer = next(stage for stage in data["prompts"] if stage["id"] == n)
            consumer["consumes"].remove("sibling-parity")
            reject(manifest, original, json.dumps(data), "PARITY_HANDOFF", detail=f"{n}: missing")

        prompt = folder / first["file"]
        contents = prompt.read_bytes()
        prompt.unlink()
        run("missing numbered developer input", code="PLAN_FILE", detail=prompt.name)
        prompt.write_bytes(contents)
        reject(prompt, first["title"], "Wrong task", "PROMPT_TITLE")
        reject(prompt, "## Source audit", "## Wrong", "PROMPT_SECTIONS")
        work = prompt.read_text(encoding="utf-8").split("## Complete implementation work\n", 1)[1]
        reject(prompt, work.split("\n## Verification and exit criteria", 1)[0], "\n", "SECTION_EMPTY")
        reject(prompt, "R001", "R0010", "PROMPT_REQUIREMENTS")
        reject(prompt, f"delivered {fixture_outputs(first)}", f"delivered `{first['produces'][0]}`",
               "PROMPT_REPORT_OUTPUTS")
        reject(folder / "README.md", first["title"], "Wrong task", "INDEX_ROW")
        handoffs = folder / "HANDOFFS.md"
        reject(handoffs, f"`{first['produces'][0]}`", "`wrong-handoff`", "HANDOFF_ROW")
        coverage = folder / "FULL_COVERAGE.md"
        reject(coverage, "R001 | ", "R001 | 999, ", "COVERAGE_OWNERS")
        parity = folder / "PARITY.md"
        reject(parity, "| Area | Peer features |", "| Area |", "PARITY_ROW", detail="header")
        reject(parity, "| omit | 1 |", "| defer | 1 |", "PARITY_ROW")
        reject(parity, "| omit | 1 |", "| omit | 999 |", "PARITY_OWNER")
        reject(parity, "| Release |", "| Packaging |", "PARITY_AREAS")
        reject(parity, "| 1, 4, 26, 39, 62 |", "| 1, 4, 39, 62 |", "PARITY_COVERAGE")
        reject(parity, "| 20, 40, 50, 51, 65 |", "| 20, 40, 50, 51 |", "PARITY_COVERAGE")
        matrix = parity.read_text(encoding="utf-8").splitlines()
        for symbol in ("readCurrentAddress", "enterSleep", "wp", "waitUntilReady"):
            omission = next(line for line in matrix if f"`{symbol}`" in line)
            reject(parity, omission, "", "PARITY_COMPARISON", detail=symbol)
        for symbol in ("fillVerify", "updateByte", "crc32", "xfer_assert", "console", "lock", "selftest",
                       "resumeVerifiedWrite", "TypedMemory.h", "Doxyfile", "ESP_IDF.md", "SECURITY.md",
                       "IRREVERSIBLE_OPERATIONS.md", "generate_version.py", "RELEASE_CHECKLIST.md"):
            reject(parity, f"`{symbol}`", "", "PARITY_FEATURE", detail=symbol)
        reject(parity, "| 33, 55, 66, 56, 57, 58, 59, 67 |", "| 55, 66, 56, 57, 58, 59, 67 |",
               "PARITY_FEATURE", detail="soak")
        reject(parity, "| adapt | 27, 34 |", "| omit | 27, 34 |", "PARITY_FEATURE", detail="fill")
        reject(parity, "`crc32Update`", "`fill` and `crc32Update`", "PARITY_FEATURE", detail="fill")
        omission = next(line for line in matrix if "| omit |" in line)
        duplicate = omission.replace("pointer tracking", "implicit position")
        reject(parity, omission, omission + "\n" + duplicate, "PARITY_COMPARISON", detail="readCurrentAddress")
        reject(parity, "`enterSleep`", "`enterSleep` and `wp`", "PARITY_COMPARISON", detail="wp")
        reject(parity, omission, omission.rsplit("|", 2)[0] + "| |", "PARITY_ROW")
        reject(parity, omission, omission.rsplit("|", 2)[0] + "| TODO |", "PARITY_ROW")
        reject(parity, omission, omission.rstrip("|"), "PARITY_ROW")
        reject(parity, omission, omission + "\n" + omission, "PARITY_ROW")
        paths = folder / "COVERAGE.md"
        reject(paths, "| 1–4 |", "| 4–1 |", "PATH_RANGE")
        reject(paths, "| 1–4 |", "| 1–3 |", "PATH_ORDER")
        reject(paths, "| 60–62 |", "| 60–999 |", "PATH_RANGE")
        reject(paths, "Reviews 39 and 62", "Reviews 39 and 999", "STAGE_REFERENCE")
        for reference in ("stage 999", "stages 5 and 999", "prompts 3–4, 9 and 12–999",
                          "stages 3 through 1", "prompt_999.md", "[stage 2](1_ecosystem-core-audit.md)"):
            reject(prompt, "## Source audit", f"## Source audit\n\nInspect {reference}.", "STAGE_REFERENCE")
        reject(folder / "ASSURANCE.md", "Stages 30, 33 and 49", "Stages 30, 33 and 99", "STAGE_REFERENCE")
        reject(folder / "VERIFICATION.md", "| 25 |", "| 999 |", "STAGE_REFERENCE")
        reject(prompt, "## Source audit", "## Source audit\n\nInspect [1](2_tooling-peer-audit.md).",
               "STAGE_REFERENCE")
        for path, key, code in ((handoffs, str(first["id"]), "HANDOFF_ROW"),
                                (coverage, r"[A-Z]+-R001", "COVERAGE_DRIFT")):
            line = next(s for s in path.read_text(encoding="utf-8").splitlines()
                        if re.match(rf"^\| {key} \|", s))
            reject(path, line, line.rsplit("|", 2)[0] + "| Unrelated text |", code)

        n = first["id"]
        history({n: "COMPLETE"})
        run("completed first stage", candidate(second))
        report = reports / f"prompt_{n}.md"
        # Use the real object database without creating or changing any Git metadata.
        lookup = git_commits(ROOT)
        if lookup is not None:
            with patch("check_promptset.git_commits", return_value=lookup):
                must_fail("REVISION_OBJECT", validate, base, detail=report.name)
                actual = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "HEAD"], text=True).strip()
                for path in (index, report):
                    path.write_text(path.read_text(encoding="utf-8").replace(REVISION, actual), encoding="utf-8")
                validate(base)
            history({n: "COMPLETE"})
        link = f"[report](../reports/{report.name})"
        reject(progress, f"COMPLETE {link}", "COMPLETE", "PROGRESS_STATUS")
        reject(progress, "COMPLETE ", "COMPLETE BLOCKED ", "PROGRESS_STATUS")
        reject(index, f"| {n} | [report]({report.name}) | {REVISION} | COMPLETE |\n", "", "REPORT_INDEX")
        reject(index, REVISION, "f" * 40, "REPORT_INDEX")
        reject(index, "| COMPLETE |", "| BLOCKED |", "REPORT_INDEX")
        reject(report, first["title"], "Wrong task", "REPORT_TITLE")
        reject(report, f"| Stage | {n} |", "| Stage | 999 |", "REPORT_IDENTITY")
        reject(report, "| Status | COMPLETE |", "| Status | PARTIAL |", "REPORT_IDENTITY")
        reject(report, REVISION, "invalid", "REVISION_FORMAT")
        reject(report, f"`{first['produces'][0]}`", "`unrelated`", "REPORT_IDENTITY")
        reject(report, "| Checks | PASS |", "| Checks | FAIL |", "REPORT_CHECKS")
        reject(report, "## Evidence\n", "## Notes\n", "SECTION_EMPTY")
        reject(report, "## Review\n", "## Review\n\nPrior review details.\n\n## Review\n",
               "SECTION_DUPLICATE")
        for template in report_instructions(index_template)["Evidence"]:
            reject(report, f"Synthetic fixture for {fixture_outputs(first)} in a temporary directory.",
                   template, "REPORT_TEMPLATE", detail="unreplaced Evidence instructions")
        reject(report, '"result": "PASS"', '"result": "NOT RUN"', "EVIDENCE_ITEMS")
        reject(report, "fixture.log with named results", "TODO", "EVIDENCE_ITEMS")
        reject(report, "Recheck the selected fixture before resuming the test.", "TBD", "REPORT_TEMPLATE")
        reject(report, "## Evidence\n", "## Evidence\n\nSee stage 999.", "STAGE_REFERENCE")
        referral = "See TEDS stage 69 and SensorCore stages 143–145. Check stage 35."
        report.write_text(report.read_text(encoding="utf-8").replace(
            "## Evidence\n", f"## Evidence\n\n{referral}\n"), encoding="utf-8")
        run("foreign stage numbers in a local report", candidate(second))
        reject(report, "Check stage 35.", "Check stage 999.", "STAGE_REFERENCE")
        report.unlink()
        run("missing report", code="REPORT_MISSING")

        history({n: "PARTIAL"})
        run("resume partial", candidate(first))
        history({n: "BLOCKED"})
        run("blocked root", "Next candidate: none. Unresolved")
        reject(report, "Recheck the selected fixture before resuming the test.", "", "SECTION_EMPTY")
        history({n: "CLOSED"})
        run("closed root", "Next candidate: none. Unresolved")
        reject(report, "## Owner decision", "## Notes", "SECTION_EMPTY")
        for state in ("PARTIAL", "BLOCKED", "COMPLETE"):
            history({second["id"]: state})
            run(f"{state} stage whose prerequisite never started", code="PREREQUISITE",
                detail=f"{second['id']}: incomplete prerequisite {n}")
        history({n: "PARTIAL", second["id"]: "PARTIAL"},
                {n: {"reopened": "2026-12-18"}, second["id"]: {"reopened": "2026-12-18"}})
        run("reopened dependents retain prior revisions", candidate(first))
        history({n: "PARTIAL", second["id"]: "COMPLETE"}, {n: {"reopened": "2026-12-18"}})
        run("downstream completion survives reopening", code="PREREQUISITE", detail="2: incomplete prerequisite 1")
        history({second["id"]: "PARTIAL"}, {second["id"]: {"reopened": "2026-12-18"}})
        run("reopening cannot invent a producer", code="PREREQUISITE", detail="2: incomplete prerequisite 1")
        history({n: "BLOCKED"}, {n: {"reopened": "2026-02-29"}})
        run("impossible reopening date", code="REPORT_REOPENED")
        history({n: "COMPLETE", second["id"]: "COMPLETE"},
                {second["id"]: {"inputs": {str(n): "f" * 40}}})
        run("stale completed input", code="INPUT_STALE")
        history({n: "COMPLETE", second["id"]: "BLOCKED"})
        run("independent branch", candidate(third))
        alternative = next(s for s in stages if s.get("requires_any"))
        pos = stages.index(alternative)
        for choices in ([], [first["id"], first["id"]], [alternative["id"]], [False],
                        [alternative["depends_on"][0]]):
            data = json.loads(original)
            data["prompts"][pos]["requires_any"] = choices
            reject(manifest, original, json.dumps(data), "ALTERNATIVES")
        reject(folder / alternative["file"], "One of: ", "Unavailable: ", "PROMPT_ALTERNATIVES")

        by_id = {s["id"]: s for s in stages}

        def through(last, blocked=(), invalid=None, retired=()):
            # IDs are stable even when array positions change.
            result = dict.fromkeys(by_id, "NOT_STARTED")
            for item in stages[:stages.index(by_id[last]) + 1]:
                number = item["id"]
                if number in retired:
                    result[number] = "CLOSED"
                elif number == invalid or available(item, result):
                    result[number] = "BLOCKED" if number in blocked else "COMPLETE"
            return result

        def scenario(last, blocked, expected):
            history(through(last, blocked))
            run(f"skip {blocked}", candidate(by_id[expected]))

        def archive_selection(changes):
            plan = json.loads(original)
            for item in plan["prompts"]:
                item.pop("archived", None)
                if item["id"] in changes:
                    item["archived"] = changes[item["id"]]
            return json.dumps(plan)

        manifest.write_text(archive_selection({4: True, 38: True, 61: True}), encoding="utf-8")
        for state in ("NOT_STARTED", "PARTIAL", "BLOCKED", "CLOSED"):
            history({**through(3), 4: state})
            run(f"cannot hide {state} audit", code="STAGE_ARCHIVED", detail="4:")
        history(through(4))
        run("standalone audit accepted, stage 5 still due", candidate(by_id[5]))
        reject(reports / "prompt_4.md", "| Checks | PASS |", "| Checks | FAIL |", "REPORT_CHECKS", detail="4:")
        history(through(5))
        run("AgentCore takeover after stage 5", candidate(by_id[6]))
        manifest.write_text(archive_selection({4: True}), encoding="utf-8")
        history(through(37))
        run("archived audit alone does not defer CI", candidate(by_id[38]))
        manifest.write_text(original, encoding="utf-8")
        history({**through(3), 4: "PARTIAL"}, {4: {"reopened": "2026-12-25"}})
        run("reopened audit returns to the queue", candidate(by_id[4]))
        history(through(37))
        for number in (5, 13, 39):
            reject(manifest, original, archive_selection({number: True}), "STAGE_ARCHIVED", detail=f"{number}:")
        reject(manifest, original, archive_selection({38: "true"}), "STAGE_ARCHIVED", detail="38:")
        reject(manifest, original, archive_selection({61: True}), "CI_SELECTION", detail="38 and 61")
        manifest.write_text(archive_selection({38: True, 61: True}), encoding="utf-8")
        run("defer foundation CI", candidate(by_id[39]))
        history(through(60))
        run("defer final CI after foundation CI ran", candidate(by_id[62]))
        local = {**through(67), 38: "NOT_STARTED", 61: "NOT_STARTED"}
        history(local)
        run("deferred jobs remain open", "Next candidate: none. Unresolved stages: 38, 61")
        history(local, {62: {"verdict": "release-ready"}})
        run("deferred CI cannot authorize a release", code="RELEASE_CI", detail="62:")
        manifest.write_text(archive_selection({}), encoding="utf-8")
        history(local)
        run("restore foundation CI", candidate(by_id[38]))
        history({**local, 38: "COMPLETE"})
        run("restore final CI", candidate(by_id[61]))
        manifest.write_text(original, encoding="utf-8")

        def incomplete(last, blocked):
            states = through(last, blocked, invalid=last)
            # Test entry to the stage without also inventing any delivered rows.
            states[last] = "BLOCKED"
            history(states)
            stage = by_id[last]
            dependency = next(d for d in stage["depends_on"] + stage.get("requires_resolved", [])
                              + stage.get("requires_any", []) if d in blocked)
            run(f"{last} without {blocked}", code="PREREQUISITE",
                detail=f"{last}: incomplete prerequisite {dependency}")

        # Test both sides of the first alternative gate in isolation.
        alt_id = alternative["id"]
        incomplete(alt_id, alternative["requires_any"])
        inputs = through(stages[pos - 1]["id"], alternative["requires_any"][1:])
        history(inputs)
        run("one alternative suffices", candidate(alternative))
        history({**inputs, alt_id: "COMPLETE"}, {alt_id: {"alternative": None}})
        run("completed alternative stage without a selection", code="REPORT_ALTERNATIVE")
        selected = alternative["requires_any"][1]
        stale = {str(d): REVISION for d in alternative["depends_on"] + [selected]}
        history({**inputs, alt_id: "COMPLETE"}, {alt_id: {"alternative": selected, "inputs": stale}})
        run("selected alternative is blocked despite another completion", code="PREREQUISITE",
            detail=f"{alt_id}: incomplete prerequisite {selected}")
        history(through(44, retired=[40]))
        run("retired extension is resolved for audit 44", candidate(by_id[45]))
        history(through(44, retired=[40, 41, 42, 43]))
        run("all extensions retired at 44", candidate(by_id[45]))
        incomplete(44, [41])
        history(through(44, retired=[40]), {44: {"scope": {f"{d}:{profile_rows[d]}": REVISION
                                                           for d in range(40, 44)}}})
        run("retirement cannot supply implementation evidence", code="SCOPE_STALE", detail="44:")
        scenario(25, [], 63)
        incomplete(63, [25])
        incomplete(26, [63])
        scenario(63, [], 26)
        scenario(32, [31, 32], 33)
        scenario(38, [31, 32, 36, 37, 38], 39)
        profiles = [40, 41, 42, 43, 44, 46, 47, 48, 49, 50, 51, 52, 53]
        scenario(53, [], 64)
        incomplete(64, profiles)
        scenario(53, [n for n in profiles if n != 40] + [45], 64)
        scenario(53, profiles, 65)
        scenario(65, profiles + [64], 54)
        scenario(65, profiles + [64, 65], 54)
        incomplete(54, profiles + [45, 64, 65])
        incomplete(65, [45, 46])
        incomplete(65, [31, 32, 36, 37])
        scenario(64, [31, 32, 36, 37], 54)
        scenario(64, [31, 36], 65)
        scenario(64, [32, 37], 65)
        scenario(55, [36, 37, 38], 66)
        scenario(66, [36, 37, 38], 60)
        incomplete(56, [66])
        incomplete(56, [36, 37])

        def case_after(last, blocked, expected):
            states = through(last, blocked)
            first_case = next(n for n in HIL_CASES if states[n] == "NOT_STARTED" and available(by_id[n], states))
            if first_case != expected:
                raise RuntimeError(f"case {expected} missing from campaign")
            history(states)
            run(f"case {expected} stays inside 67", candidate(by_id[60]))

        case_after(66, [36], 56)
        case_after(56, [37], 57)
        incomplete(57, [56])
        incomplete(58, [54])
        incomplete(58, [36, 37, 56, 57])
        case_after(57, profiles + [64], 58)
        case_after(57, [45, 46, 65], 58)
        case_after(58, [56, 57], 59)
        scenario(61, [38, 61], 62)
        offline = {**through(62), **dict.fromkeys(HIL_CASES, "NOT_STARTED")}
        handoff = campaign_plan(stages, offline)
        if not handoff["software_handoff"] or handoff["hardware_authorized"]:
            raise RuntimeError("offline handoff must be separate from authorization")
        observed, scratch, extended, review = handoff["cases"]
        if (observed["missing_required"] or extended["missing_required"]
                or scratch["missing_required"] != [56] or review["needs_one_of"] != [56, 57, 58]):
            raise RuntimeError("campaign lost independent routes or the scratch observation gate")
        for absent in ([66], [36, 37], [62], [54], [31]):
            pending = {**offline, **dict.fromkeys(absent, "BLOCKED")}
            plan = campaign_plan(stages, pending)
            if plan["software_handoff"] or plan["pending_software"] != absent:
                raise RuntimeError(f"premature software handoff without {absent}")
        history({**offline, 62: "BLOCKED"})
        run("no physical dispatch with an open software verdict", "Next candidate: none. Unresolved stages:")
        run("attended selection still requires the offline verdict",
            "Next candidate: none. Unresolved stages:", attended=True)
        history(offline)
        run("unattended queue stops before the campaign", "Next candidate: none. Unresolved stages:")
        run("one physical campaign after the offline review", candidate(by_id[67]), attended=True)
        history({**offline, 67: "PARTIAL"})
        run("unattended queue cannot resume a partial campaign", "Next candidate: none. Unresolved stages:")
        run("attended campaign can resume", candidate(by_id[67]), attended=True)
        history({**offline, 67: "COMPLETE"})
        run("no campaign pass without review", code="HIL_REVIEW")
        complete = through(67)
        history(complete, {59: {"accepted": []}})
        run("no qualification when all measurements refused", code="HIL_REVIEW")
        history(complete)
        run("all finished with a partial product verdict", "Next candidate: none. All stages complete")
        history(through(67, retired=[41]))
        run("retired work stays distinct from complete work", "Next candidate: none. All stages complete or owner-retired")
        history(through(39, [38]), {39: {"verdict": "partial"}})
        run("partial baseline verdict while CI is blocked", candidate(by_id[40]))
        for stage in (29, 34, 35, 61, 62):
            history(through(stage), {stage: {"archive": None}})
            run(f"{stage} without candidate identity", code="ARCHIVE_IDENTITY", detail=f"prompt_{stage}.md")
        history(through(34), {34: {"archive": {"candidate": "f" * 40, "members_sha256": "a" * 64,
                                              "contents_sha256": "b" * 64}}})
        run("archive from a previous candidate", code="ARCHIVE_IDENTITY", detail="prompt_34.md")
        for stage in (36, 37, 38, 39, 44, 54, 59, 62):
            empty = {"scope": {}, "accepted": []} if stage in SCOPED_DECISIONS else {"scope": {}}
            history(through(stage), {stage: empty})
            run(f"missing reviewed scope at {stage}", code="SCOPE_INCOMPLETE", detail=f"{stage}:")
        def revisions(*keys):
            return dict.fromkeys(keys, REVISION)

        def integration(producer, name):
            return {"alternative": producer,
                    "inputs": revisions(*(str(d) for d in by_id[64]["depends_on"] + [producer])),
                    "uses": {f"64:{name}": revisions(f"{producer}:{name}")}}

        backend = revisions(*(f"31:{route}" for route in routes))
        history(through(36), {36: {"scope": {**backend, f"31:{baseline_read}": "f" * 40}}})
        run("stale backend review", code="SCOPE_STALE", detail="36:")
        history(through(36), {31: {"scope": {**backend, "31:new/ds2431.a2/standard/read": REVISION}}})
        run("new backend configuration requires reopening its review", code="SCOPE_INCOMPLETE", detail="36:")
        history(through(36), {36: {"accepted": [f"32:{baseline_read}"]}})
        run("acceptance outside the reviewed set", code="REVIEW_ACCEPTED", detail="36:")
        history(through(31), delivered={31: revisions(f"32:{baseline_read}")})
        run("row recorded under another producer", code="SCOPE_MEMBERS", detail="31:")
        history(through(45), delivered={45: revisions("45:dual-speed")})
        run("overdrive complete with one transition", code="ROW_TRANSITION", detail="45: record both")
        # A later route is recorded beside unchanged, already measured rows.
        kept = {f"31:{baseline_read}": "e" * 40, f"31:{baseline_write}": "e" * 40}
        mixed = {31: {**backend, **kept}, 56: {f"56:{baseline_read}": "d" * 40}}
        observed = {f"56:{baseline_read}": {f"31:{baseline_read}": "e" * 40}}
        history(through(57), {56: {"uses": observed},
                              57: {"uses": {f"57:{baseline_write}": {**mixed[56],
                                                                     f"31:{baseline_write}": "e" * 40}}}},
                delivered=mixed)
        run("unchanged rows keep their measured revision", candidate(by_id[60]))
        for unrelated, reference in (("e" * 40, "31: scope 31:"), ("d" * 40, "56: scope 56:")):
            def related(revision, within=None):
                return within is None or revision != unrelated
            with patch("check_promptset.git_commits", return_value=related):
                must_fail("REVISION_HISTORY", validate, base, detail=reference)
        history(through(57), delivered=mixed)
        run("campaign cites a revision its producer never recorded", code="ROW_STALE", detail="56:")
        accepted = [f"{d}:{name}" for d, name in profile_rows.items() if d != 45]
        accepted.extend(["64:ds2430a/read", f"65:{fast_read}"])
        history(through(54), {54: {"accepted": accepted}})
        run("overdrive integration despite rejected transitions", code="REVIEW_INPUT", detail="65:fixture")
        history(through(57), {36: {"accepted": [f"31:{baseline_read}"]}})
        run("read-only approval used to program", code="ROW_REVIEW", detail="57:")
        history(through(57), {57: {"alternative": 37, "inputs": revisions("56", "37"),
                                   "uses": {f"57:{baseline_write}": revisions(f"56:{baseline_read}",
                                                                             f"32:{baseline_write}")}}})
        run("programming on another backend", code="ROW_BACKEND", detail="57:")

        for name, code in (("bad/read", "BACKEND_OPERATION"),
                           ("fixture/unknown/standard/read", "BACKEND_PROFILE"),
                           ("fixture/ds2431./standard/read", "PROFILE_ID"),
                           ("fixture/ds28e05/standard/read", "ROW_SPEED"),
                           ("fixture/ds2502/standard/program", "ROW_SIMULATOR"),
                           ("fixture/gx2505/standard/program", "ROW_SIMULATOR")):
            history(through(31), {31: {"scope": revisions(f"31:{name}")}})
            run(f"invalid backend route {name}", code=code, detail=name)
        history(through(40), {40: {"scope": revisions("40:ds2433/read")}})
        run("profile from a different producer", code="PROFILE_ROW", detail="40:ds2433")
        for operation in ("program", "pulse"):
            key = f"53:gx2505.v20/{operation}"
            history(through(53), {53: {"scope": revisions(key)}})
            run("GX2505 mutation without a backend", code="PROFILE_ROW", detail=key)
        history(through(53), {53: {"scope": revisions("53:gx2505..v20/read")}})
        run("missing revision qualifier", code="PROFILE_ID", detail="gx2505..v20")
        history(through(53), {53: {"scope": revisions("53:gx2505.v2.0/read")}})
        run("GX2505 read evidence stays separate", candidate(by_id[64]))
        history(through(56), {56: {"uses": {f"56:{fast_read}": revisions(f"31:{fast_read}")}}},
                delivered={56: revisions(f"56:{fast_read}")})
        run("overdrive in standard observation", code="ROW_BASELINE", detail="56:")

        optional = "64:ds2430a/read"
        for wrong in (baseline_read, extra_write, extra_fast):
            history(through(58), {58: {"uses": {f"58:{extra_read}": revisions(f"31:{wrong}", optional)}}})
            run(f"campaign substituted backend {wrong}", code="ROW_BACKEND", detail="58:")
        history(through(58), {58: {"uses": {f"58:{extra_read}": revisions(f"31:{extra_read}")}}})
        run("extended campaign without an integration", code="ROW_INPUTS", detail="58:")
        history(through(58), {58: {"uses": {f"58:{extra_read}": revisions(f"31:{extra_read}",
                                                                         "64:ds2433/read")}}})
        run("campaign substituted another profile", code="ROW_PROFILE", detail="58:")
        fast = {64: revisions("64:ds28e05/read"), 65: revisions(f"65:{extra_fast}"),
                58: revisions(f"58:{extra_fast}")}
        optional_fast = {64: integration(46, "ds28e05/read"),
                         65: {"uses": {f"65:{extra_fast}": revisions(f"31:{extra_fast}", "45:overdrive-only",
                                                                    "64:ds28e05/read")}}}
        wrong_mode = revisions(f"31:{extra_fast}", "45:dual-speed", "64:ds28e05/read")
        history(through(65), {**optional_fast, 65: {"uses": {f"65:{extra_fast}": wrong_mode}}},
                delivered={n: rows for n, rows in fast.items() if n != 58})
        run("dual-speed trace for an overdrive-only part", code="ROW_TRANSITION", detail="65:")
        unmapped = "fixture/gxe00/overdrive/read"
        history(through(65), {64: integration(53, "gxe00/read"),
                              65: {"uses": {f"65:{unmapped}": revisions(f"31:{unmapped}", "45:dual-speed",
                                                                         "64:gxe00/read")}}},
                delivered={31: {**backend, f"31:{unmapped}": REVISION}, 53: revisions("53:gxe00/read"),
                           64: revisions("64:gxe00/read"), 65: revisions(f"65:{unmapped}")})
        run("unknown transition cannot inherit a dual-speed trace", code="ROW_TRANSITION", detail="65:")
        for transition in ("overdrive-only", "dual-speed"):
            sources = revisions(f"31:{dual_fast}", f"45:{transition}", "64:ds28e07/read")
            history(through(65), {64: integration(42, "ds28e07/read"),
                                  65: {"uses": {f"65:{dual_fast}": sources}}},
                    delivered={64: revisions("64:ds28e07/read"), 65: revisions(f"65:{dual_fast}")})
            if transition == "dual-speed":
                run("dual-speed DS28E07 integration", candidate(by_id[54]))
            else:
                run("overdrive-only trace for DS28E07", code="ROW_TRANSITION", detail="65:")
        measured = revisions(f"31:{extra_fast}", f"65:{extra_fast}", "64:ds28e05/read")
        for missing in ("64:ds28e05/read", f"65:{extra_fast}", None):
            inputs = {k: v for k, v in measured.items() if k != missing}
            history(through(58), {**optional_fast, 58: {"uses": {f"58:{extra_fast}": inputs}}}, delivered=fast)
            if missing:
                run(f"optional overdrive lacks {missing}", code="ROW_INPUTS", detail="58:")
            else:
                run("optional overdrive uses both integrations", candidate(by_id[60]))

        # Stage 50 can demonstrate isolation at 64 but never supply a physical campaign.
        simulation = {64: integration(50, "ds2502/program")}
        isolated = {64: revisions("64:ds2502/program")}
        history(through(54), simulation, delivered=isolated)
        run("simulator isolation is independently reviewable", candidate(by_id[55]))
        history(through(58), {**simulation, 58: {"uses": {
            f"58:{extra_read}": revisions(f"31:{extra_read}", "64:ds2502/program")}}}, delivered=isolated)
        run("simulator substituted for a physical capability", code="ROW_PROFILE", detail="58:")

        history(through(64), {64: {"uses": {optional: {"40:ds2430a/read": "e" * 40}}}})
        run("integration based on a stale producer", code="ROW_STALE", detail="64:")
        unstarted = {**through(65), 64: "NOT_STARTED", 65: "PARTIAL"}
        absent = {65: {"reopened": "2026-12-18", "uses": {f"65:{extra_fast}": revisions(
            f"31:{extra_fast}", "45:overdrive-only", "64:ds28e05/read")}}}
        history(unstarted, absent, delivered={65: revisions(f"65:{extra_fast}")})
        run("reopened row cites an integration that never started", code="ROW_STALE", detail="64 never delivered")
        history({**unstarted, 64: "PARTIAL"}, absent, delivered={65: revisions(f"65:{extra_fast}")})
        run("reopened row cites an unfinished integration", code="ROW_STALE", detail="64 never delivered")
        # In the first of two passes 65 waits for the backend it reopened.
        waiting = {**through(33), 31: "PARTIAL", 32: "NOT_STARTED", 45: "COMPLETE", 65: "PARTIAL"}
        dated = {"reopened": "2026-12-18"}
        history(waiting, {31: dated})
        run("fresh overdrive work without its backend", code="PREREQUISITE", detail="65: incomplete prerequisite 31")
        history(waiting, {31: dated, 65: dated})
        run("overdrive waits for the backend it reopened", candidate(by_id[31]))
        second_profile = "64:ds2433/read"
        history(through(64), {64: {"uses": {second_profile: revisions("41:ds2433/read")}}},
                delivered={64: revisions(second_profile)})
        run("integration with the wrong selected alternative", code="ROW_ALTERNATIVE", detail="64:")
        history(through(64), {64: {"uses": {optional: revisions("40:ds2430a/read", "40:ds2430a/program")}}},
                delivered={40: revisions("40:ds2430a/read", "40:ds2430a/program")})
        run("two operations in one integration", code="ROW_MULTIPLE", detail="64:")
        rows = revisions(optional, second_profile)
        sources = {optional: revisions("40:ds2430a/read"), second_profile: revisions("41:ds2433/read")}
        selected = {str(d): REVISION for d in by_id[64]["depends_on"] + [40, 41]}
        history(through(64), {64: {"scope": rows, "uses": sources, "inputs": selected}})
        run("multiple profile producers are recorded independently", candidate(by_id[65]))

        write_profile = "64:ds2430a/program"
        observations = {f"58:{extra_read}": revisions(f"31:{extra_read}", optional),
                        f"58:{extra_write}": revisions(f"31:{extra_write}", write_profile)}
        delivered = {40: revisions("40:ds2430a/read", "40:ds2430a/program"),
                     64: revisions(optional, write_profile), 58: revisions(*observations)}
        operations = {64: {"uses": {optional: revisions("40:ds2430a/read"),
                                    write_profile: revisions("40:ds2430a/program")}},
                      58: {"uses": observations}}
        history(through(59), operations, delivered=delivered)
        run("extended programming with local observation", candidate(by_id[60]))
        only_write = f"58:{extra_write}"
        history(through(58), {**operations, 58: {"uses": {only_write: observations[only_write]}}},
                delivered={**delivered, 58: revisions(only_write)})
        run("extended programming without local read evidence", code="ROW_OBSERVATION")
        history(through(59), {**operations, 59: {"accepted": [only_write]}}, delivered=delivered)
        run("extended programming accepted despite rejected observation", code="REVIEW_INPUT", detail=only_write)

        advertised = revisions(f"31:{baseline_read}", f"32:{baseline_read}")
        ci = {job: {"revision": REVISION, "result": "success", "url": "https://example.invalid/job"}
              for job in sorted(CI_JOBS | {f"{prefix}/{route}" for prefix in ("idf", "arduino")
                                           for route in routes})}
        claims = {60: {"scope": advertised}, 61: {"scope": advertised, "ci": ci}}
        history(complete, claims)
        run("both advertised backends covered", "Next candidate: none. All stages complete")
        history(complete, {**claims, 62: {"verdict": "release-ready"}})
        run("verified release candidate", "Next candidate: none. All stages complete")
        history(through(67, [61]), {60: claims[60]})
        run("local audit can finish while CI is blocked", "Next candidate: none. Unresolved stages: 61")
        history(through(60), {60: claims[60], 37: {"accepted": []}})
        run("advertising a reviewed but rejected backend", code="CLAIM_AUDIT", detail="60:")
        overdrive = revisions(f"65:{fast_read}", "45:dual-speed")
        history(through(60), {60: {"scope": overdrive}})
        run("advertising an integration without its backend", code="CLAIM_INPUT", detail="60:")
        programming = revisions(f"31:{baseline_write}")
        history(through(60), {60: {"scope": programming}})
        run("advertised programming without a measurement", code="CLAIM_MEASURED", detail="60:")
        programming.update(revisions(f"31:{baseline_read}", f"56:{baseline_read}", f"57:{baseline_write}"))
        history(through(60), {60: {"scope": programming}})
        manifest.write_text(archive_selection({}), encoding="utf-8")
        run("advertised programming with its campaign", candidate(by_id[61]))
        manifest.write_text(original, encoding="utf-8")
        for key in ("40:ds2430a/read", "45:dual-speed", f"31:{fast_read}", f"31:{extra_read}",
                    "50:ds2502/program"):
            code = "CLAIM_SIMULATOR" if key.startswith("50:") else "CLAIM_INTEGRATION"
            history(through(60), {60: {"scope": revisions(key)}})
            run(f"unintegrated claim {key}", code=code, detail="60:")
        for final in (61, 62):
            narrowed = {**claims, final: {**claims.get(final, {}), "scope": {}}}
            history(through(final, [61] if final == 62 else []), narrowed)
            run(f"claims from 60 omitted at {final}", code="SCOPE_INCOMPLETE" if final == 62 else "CLAIM_SCOPE",
                detail=f"{final}:")
        for review in (54, 59):
            history(through(62, [review]), {62: {"verdict": "release-ready"}})
            run(f"release without review {review}", code="RELEASE_REVIEW", detail=f"review {review}")
        full = revisions(f"31:{extra_read}", "40:ds2430a/read", optional, f"58:{extra_read}",
                         f"31:{fast_read}", *overdrive)
        history(complete, {60: {"scope": full}, 61: {"scope": full},
                           62: {"verdict": "release-ready"}})
        run("integrated extension, campaign and baseline overdrive claims", "Next candidate: none. All stages complete")
        for missing in (36, 37):
            history(through(60, [missing]), {60: claims[60]})
            run(f"advertised backend lacks review {missing}", code="CLAIM_AUDIT", detail="60:")
        # extra_read is delivered but not advertised in these claims.
        for job in (f"idf/{baseline_read}", f"arduino/{extra_read}"):
            partial = {k: v for k, v in ci.items() if k != job}
            history(through(61), {**claims, 61: {"scope": advertised, "ci": partial}})
            run(f"final matrix omits {job}", code="CI_TARGET_SCOPE", detail="61:")
            history(through(38), {38: {"ci": partial}})
            run(f"foundation matrix omits {job}", code="CI_TARGET_SCOPE", detail="38:")
        for missing in ("doxygen", "package-windows"):
            history(through(61), {61: {"ci": {job: ci[job] for job in CI_JOBS - {missing}}}})
            run(f"mandatory {missing} job missing", code="CI_TERMINAL", detail="prompt_61.md")
        for result in ("pending", "cancelled"):
            jobs = {**ci, "native": {**ci["native"], "result": result}}
            history(complete, {**claims, 61: {"scope": advertised, "ci": jobs}})
            run(f"{result} CI run treated as incomplete", code="CI_TERMINAL")
        history(through(62, [61]), {62: {"verdict": "release-ready"}})
        run("release verdict without CI", code="RELEASE_CI")
        history(complete, {62: {"verdict": "release-ready",
                                "archive": {"candidate": REVISION, "members_sha256": "a" * 64,
                                            "contents_sha256": "c" * 64}}})
        run("release verdict with different archive bytes", code="RELEASE_ARCHIVE")
        print(f"PASS: {count} prompt metadata, evidence and resume checks")


if __name__ == "__main__":
    main()
