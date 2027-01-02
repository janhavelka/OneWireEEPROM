#!/usr/bin/env python3
"""Verify distribution fixtures using disposable local Git commits."""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import xml.etree.ElementTree as ET
from unittest.mock import patch

import check_package

from check_console_replay import check_observations
from check_package import (CLIENT_FILES, CONSUMER_FILES, ROOT, SUPPORT_FILES, SUPPORT_IDENTITY,
                           check_distribution_text, check_source_layout, copy_members,
                           drop_platformio_overrides, git, prepare_client, verify_archive)
from check_promptset import CheckError
from generate_version import HEADER, REVISION, check_version, read_version, update
from hil_campaign import execute
from hil_io import Native
from hil_plan import OPTIONAL_PROFILES, fixture
from hil_protocol import Stop, decode, exact, negotiate, terminal

PIO_SOURCES = {Path(name).name for name in CONSUMER_FILES
           if name.startswith("src/") and name.endswith(".cpp")}
# Independent inventory of optional parts in registry order.
PARTS = {"DS24B33A": (6, "Ds24b33A.cpp"), "DS28E07": (8, "Ds28e07.cpp"),
         "DS2433": (9, "Ds2433.cpp"), "DS2430A": (10, "Ds2430a.cpp"),
         "DS28EC20": (11, "Ds28ec20.cpp"), "DS28EC20A": (12, "Ds28ec20.cpp"),
         "DS28E04": (13, "Ds28e04.cpp"),
         "DS28E05": (14, "Ds28e05.cpp"),
         "TMF0008": (16, "Tmf0008.cpp"), "TMF0020": (17, "Tmf0020.cpp"), "TMF0064": (18, "Tmf0064.cpp"),
         "DS2502": (19, "Ds2502.cpp"), "DS2505": (20, "Ds2505.cpp"), "DS2506": (21, "Ds2506.cpp"),
         "DS28E54": (22, "Ds28e54.cpp"), "DS2432": (23, "Ds2432.cpp"), "GX2431": (24, "Gx2431.cpp"),
         "GXE00": (25, "Gxe00.cpp"), "GX2505": (28, "Gx2505.cpp")}
TMF = {"TMF0008", "TMF0020", "TMF0064"}  # Share one more source.
SOURCES = PIO_SOURCES - {"Tmf.cpp", *(name for _, name in PARTS.values())}
# Only the native checkout can supply the overdrive dependency.
PACKAGED = tuple(part for part in PARTS if part != "DS28E05")
SELECTIONS = {"default": (), **{part.lower(): (part,) for part in PACKAGED}, "combined": PACKAGED}
FAST = ("-DONEWIRE_EEPROM_OVERDRIVE=ON", "-DONEWIRE_EEPROM_BUILD_TESTS=ON")


def profile_flags(parts, prefix="-D"):
    return [f"{prefix}ONEWIRE_EEPROM_PROFILE_{part}=1" for part in parts]


def expect_flags(parts, prefix=""):
    return [f"{prefix}ONEWIRE_TEST_EXPECT_{part}=1" for part in parts]


def selected_sources(parts):
    return SOURCES | {PARTS[part][1] for part in parts} | ({"Tmf.cpp"} if TMF & set(parts) else set())


def selected_ids(parts):
    return "standard:1,2,3,4" + "".join(f",{PARTS[part][0]}" for part in parts)


def command(*args, expected_error=None, **options):
    # The fixture must not inherit a developer include path or package prefix.
    env = options.pop("env", os.environ).copy()
    for name in ("CPATH", "CPLUS_INCLUDE_PATH", "C_INCLUDE_PATH", "CXXFLAGS", "CPPFLAGS", "LDFLAGS",
                 "LIBRARY_PATH", "CMAKE_PREFIX_PATH", "CMAKE_TOOLCHAIN_FILE", "OneWireEEPROM_DIR",
                 "OneWireEEPROM_ROOT"):
        env.pop(name, None)
    drop_platformio_overrides(env)
    result = subprocess.run(args, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, errors="replace", **options)
    if expected_error is not None:
        if result.returncode == 0 or expected_error not in result.stdout:
            raise RuntimeError(f"expected {expected_error}: {args}\n{result.stdout}")
        print(f"PASS: rejected {expected_error}", flush=True)
    elif result.returncode:
        raise RuntimeError(f"command failed ({result.returncode}): {args}\n{result.stdout}")
    return result.stdout


def reject(code, function, *args):
    try:
        function(*args)
    except CheckError as error:
        if f"[{code}]" in str(error):
            print(f"PASS: rejected {error}", flush=True)
            return
        raise
    raise RuntimeError(f"expected {code}")


def check_versions(base):
    adapter = "backends/esp32/arduino/library.json"
    metadata = {HEADER, "library.json", adapter, "Doxyfile", "CHANGELOG.md", "cmake/OneWireEEPROMVersion.cmake"}
    for kind, expected in (("patch", "0.1.1-dev.1"), ("minor", "0.2.0-dev.1"), ("major", "1.0.0-dev.1")):
        root = base / kind
        copy_members(ROOT, root, metadata)
        (root / "idf_component.yml").write_bytes(b'version: "0.1.0-dev.1"\n')
        update(root, "set", "0.1.0-dev.1")
        update(root, "bump", kind)
        check_version(root)
        if read_version(root)["version"] != expected:
            raise RuntimeError(f"wrong {kind} bump")
    root = base / "patch"
    update(root, "set", "0.1.1")
    check_version(root)
    if read_version(root)["version"] != "0.1.1":
        raise RuntimeError("explicit stable promotion failed")
    for name in (HEADER, adapter, "Doxyfile", "CHANGELOG.md", "cmake/OneWireEEPROMVersion.cmake", "idf_component.yml"):
        path = root / name
        original = path.read_bytes()
        path.write_bytes(original.replace(b"0.1.1", b"0.1.1-dev.1"))
        reject("VERSION_STALE", check_version, root)
        if path.read_bytes() == original:
            raise RuntimeError(f"read-only check edited {name}")
        update(root, "sync")
        check_version(root)
    (root / HEADER).unlink()
    reject("VERSION_STALE", check_version, root)
    update(root, "sync")
    metadata.add("idf_component.yml")
    digest = {name: (root / name).read_bytes() for name in metadata}
    update(root, "sync")
    if any((root / name).read_bytes() != data for name, data in digest.items()):
        raise RuntimeError("repeated generation changed bytes")
    (root / "Doxyfile").write_bytes(digest["Doxyfile"] + b"  PROJECT_NUMBER = 9.0.0\n")
    reject("VERSION_METADATA", update, root, "set", "2.0.0")
    (root / "Doxyfile").write_bytes(digest["Doxyfile"])
    for invalid in ("v1.0.0", "1.0.0+build", "1.0.0-01", "1.0.0-dev..1", "1.0.0 "):
        reject("PACKAGE_VERSION", update, root, "set", invalid)
        if any((root / name).read_bytes() != data for name, data in digest.items()):
            raise RuntimeError("invalid input changed version metadata")
    update(root, "set", "1.0.65535-dev.1")
    update(root, "bump", "patch")
    if read_version(root)["version"] != "1.0.65536-dev.1":
        raise RuntimeError("narrowed numeric version component")
    for invalid in (None, "1.0", "01.2.3"):
        package = read_version(ROOT)
        if invalid is None:
            package.pop("version")
        else:
            package["version"] = invalid
        (root / "library.json").write_bytes(json.dumps(package).encode("ascii"))
        reject("PACKAGE_VERSION", check_version, root)
    print("PASS: prerelease bumps, stable promotion, stale header and metadata and invalid inputs", flush=True)


def commit(repo, text):
    git(repo, "add", "--all")
    git(repo, "-c", "user.name=Distribution fixture", "-c", "user.email=fixture@example.invalid",
        "-c", "commit.gpgsign=false", "-c", "core.hooksPath=" + str(repo / ".git/hooks-unused"),
        "commit", "-qm", text)
    return git(repo, "rev-parse", "HEAD").decode("ascii").strip()


def repack_fixture(base):
    repo = base / "git-fixture"
    copy_members(ROOT, repo, CONSUMER_FILES | (SUPPORT_FILES - {SUPPORT_IDENTITY}) | {"Doxyfile", ".gitattributes"})
    git(repo, "init", "--quiet")
    first = commit(repo, "Fixture inputs")
    a = prepare_client(base / "a", True, repo, first)
    # This file is tracked for identity but outside both export lists.
    (repo / "fixture-marker.txt").write_bytes(b"second candidate\n")
    second = commit(repo, "Fixture marker")
    b = prepare_client(base / "b", True, repo, second)
    again = prepare_client(base / "repack-b", True, repo, second)
    if first == second or b != again or a["version"] != b["version"]:
        raise RuntimeError("fixture identity or repack mismatch")
    for left, right in ((a, b), (a["test_support"], b["test_support"])):
        if left["members_sha256"] != right["members_sha256"] or left["contents_sha256"] == right["contents_sha256"]:
            raise RuntimeError("member lists or revision-dependent contents differ from expectation")
    source = repo / "src/Version.cpp"
    original = source.read_bytes()
    source.write_bytes(original + b"\n")
    reject("SOURCE_INPUT", prepare_client, base / "modified", True, repo, second)
    source.write_bytes(original)
    source.unlink()
    reject("SOURCE_INPUT", prepare_client, base / "missing", True, repo, second)
    source.write_bytes(original)
    untracked = repo / "src/untracked.cpp"
    untracked.write_bytes(b"// untracked source\n")
    reject("PACKAGE_UNLISTED", prepare_client, base / "untracked", True, repo, second)
    untracked.unlink()

    swapped = base / "swapped.tar.gz"
    with tarfile.open(swapped, "w:gz") as packed:
        for name in sorted(CONSUMER_FILES):
            origin = "a" if name == REVISION else "b"
            packed.add(base / origin / "expected" / name, arcname=name)
    reject("ARCHIVE_CONTENT", verify_archive, base / "b/expected", swapped, base / "swapped-extract")
    reject("PACKAGE_MEMBERS", verify_archive, base / "b/expected", base / "b/test-support.tar.gz", base / "leaked")
    for label, names, expected, root in (
        ("leaked-fake", CONSUMER_FILES | {"tests/support/FakeBus.cpp"}, CONSUMER_FILES, base / "b/expected"),
        ("missing-fake", SUPPORT_FILES - {"tests/support/FakeBus.cpp"}, SUPPORT_FILES, base / "b/TestSupport"),
        ("missing-owner", SUPPORT_FILES - {"tests/support/OwnerFake.h"}, SUPPORT_FILES, base / "b/TestSupport"),
        ("private-support", SUPPORT_FILES | {"private.txt"}, SUPPORT_FILES, base / "b/TestSupport"),
    ):
        archive = base / (label + ".tar.gz")
        with tarfile.open(archive, "w:gz") as packed:
            for name in sorted(names):
                source = root / name
                if not source.is_file():
                    source = repo / "fixture-marker.txt"
                packed.add(source, arcname=name)
        reject("PACKAGE_MEMBERS", verify_archive, root, archive, base / label, expected)
    if (base / "swapped-extract").exists():
        raise RuntimeError("extracted an unverified archive")
    print(f"PASS: fixture commits {first} and {second}, including repack and input controls", flush=True)
    return repo, first, second, b["version"]


def candidate_revision(repo, pack):
    head = git(repo, "rev-parse", "HEAD").decode("ascii").strip()
    check_package.check_extracted_candidate(pack, check_package.verify_candidate(repo, head), head)
    return head


def verify_candidate_inputs(repo, pack):
    candidate_revision(repo, pack)
    # A new quoted include can shadow the reviewed header without changing
    # the translation units in compile_commands.json.
    core = pack / "client/OneWireEEPROM"
    shadow = core / "src/OneWireEEPROM/Version.h"
    shadow.parent.mkdir()
    shadow.write_bytes(b"// unlisted header\n" + (core / "include/OneWireEEPROM/Version.h").read_bytes())
    reject("SOURCE_INPUT", candidate_revision, repo, pack)
    shadow.unlink()
    shadow.parent.rmdir()


def verify_source_guards(repo):
    manifest = read_version(repo)
    entry = repo / "CMakeLists.txt"
    original = entry.read_bytes()
    check_source_layout(repo, manifest)
    registration = b"idf_component_register(SRCS ${onewireeeprom_sources} INCLUDE_DIRS include)"
    for invalid in (original.replace(registration, b"# " + registration),
                    original.replace(registration, registration + b"\n" + registration),
                    original.replace(b"target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)", b""),
                    original.replace(b"PUBLIC ${onewireeeprom_definitions}", b"PRIVATE ${onewireeeprom_definitions}"),
                    original.replace(b"OWE_OVERDRIVE_TRACE ${onewireeeprom_definitions}", b"OWE_OVERDRIVE_TRACE"),
                    original + b"target_sources(OneWireEEPROM PRIVATE tests/extra.cpp)\n",
                    original + b"target_sources(\n    OneWireEEPROM PRIVATE examples/host/rom_crc.cpp)\n",
                    original + b"target_sources(\n    [[OneWireEEPROM]] PRIVATE tests/extra.cpp)\n",
                    original + b"target_sources(\n    ${PROJECT_NAME} PRIVATE tests/extra.cpp)\n",
                    original + b"target_sources(#[[comment\n    ]] OneWireEEPROM PRIVATE tests/extra.cpp)\n",
                    original + b'target_sources ( # adapter\n    "${COMPONENT_LIB}"\n    PRIVATE tests/extra.cpp)\n'):
        entry.write_bytes(invalid)
        reject("PACKAGE_CMAKE_SOURCES", check_source_layout, repo, manifest)
    entry.write_bytes(original)
    sources = repo / "cmake/OneWireEEPROMSources.cmake"
    original = sources.read_bytes()
    for invalid in (original.replace(b"DS28E07 8", b"DS28E07 9"),
                    original.replace(b"DS2433 9", b"DS2433 6"),
                    original.replace(b"DS24B33A 6", b"DS24B33A 9"),
                    original.replace(b"src/Ds28e07.cpp", b"src/Bus.cpp"),
                    original.replace(b"DS28EC20 11", b"DS28EC20 12"),
                    original.replace(b"DS28EC20A 12 src/Ds28ec20.cpp", b"DS28EC20A 12 src/Ds28e07.cpp"),
                    original.replace(b"DS28E04 13", b"DS28E04 12"),
                    original.replace(b"src/Ds28e04.cpp", b"src/Ds28e07.cpp"),
                    original.replace(b"DS28E05 14", b"DS28E05 13"),
                    original.replace(b"src/Ds28e05.cpp OVERDRIVE", b"src/Ds28e05.cpp"),
                    original.replace(b"DS2430A 10", b"DS2430A 8"),
                    original.replace(b"src/Ds2430a.cpp", b"src/Bus.cpp"),
                    original.replace(b'string(APPEND onewireeeprom_selection ",${id}")', b""),
                    original.replace(b"src/Bus.cpp", b"src/Bus.cpp src/Bus.cpp"),
                    original.replace(b"CONFIG_${name}=1", b"CONFIG_${name}=0"),
                    original.replace(b"ON|OFF|0|1", b"ON|OFF|0|1|2"),
                    original.replace(b"endmacro()", b"list(APPEND onewireeeprom_sources extra.cpp)\nendmacro()")):
        sources.write_bytes(invalid)
        reject("PACKAGE_CMAKE_SOURCES", check_source_layout, repo, manifest)
    sources.write_bytes(original)
    manifest["build"]["srcFilter"].append("+<*.cpp>")
    reject("PACKAGE_LAYOUT", check_source_layout, repo, manifest)


def verify_pack_guards(base, repo, revision):
    verify_candidate_inputs(repo, base / "b")
    verify_source_guards(repo)
    for code, name, invalid in (
        ("PACKAGE_LINK", "README.md", b"[developer](fixture-marker.txt)"),
        ("PACKAGE_PATH", "README.md", b"C:/Users/example/source"),
        ("PACKAGE_FRAMEWORK", "README.md", b"Supports Arduino"),
        ("PACKAGE_LICENSE", "LICENSE", b"unrelated license"),
    ):
        path = repo / name
        original = path.read_bytes()
        path.write_bytes(original + b"\n" + invalid if name.endswith(".md") else invalid)
        reject(code, check_distribution_text, repo)
        path.write_bytes(original)

    digest = json.loads((base / "b/archive-sha256.json").read_bytes())
    original = base / "b/library.tar.gz"
    altered = base / "altered.tar.gz"
    altered.write_bytes(original.read_bytes() + b"!")
    destination = base / "transfer"
    reject("ARCHIVE_CHECKSUM", verify_archive, base / "b/expected", altered, destination,
           CONSUMER_FILES, digest["library.tar.gz"])
    destination.mkdir()
    existing = destination / "README.md"
    existing.write_bytes(b"keep")
    reject("ARCHIVE_DESTINATION", verify_archive, base / "b/expected", original, destination)
    if existing.read_bytes() != b"keep" or len(list(destination.iterdir())) != 1:
        raise RuntimeError("overwrote an existing extraction destination")

    # A temporary edit could enter both staging and expected copies while
    # leaving identical repository snapshots on either side of the pack.
    pack = check_package.pack_archives
    for name in ("src/Version.cpp", "tests/support/FakeBus.cpp"):
        path = repo / name
        original = path.read_bytes()

        def transient(*args):
            path.write_bytes(original + b"\n")
            try:
                return pack(*args)
            finally:
                path.write_bytes(original)

        output = base / ("transient-" + path.stem)
        with patch.object(check_package, "pack_archives", transient):
            reject("SOURCE_INPUT", prepare_client, output, True, repo, revision)
        if list(output.glob("*.tar.gz")) or list(output.glob("*identity.json")):
            raise RuntimeError("published an archive after a temporary source change")

    # A status-only comparison misses a second edit to an already dirty file.
    for name, fail in (("fixture-marker.txt", False), ("untracked.txt", True)):
        path = repo / name
        path.write_bytes(b"before\n")

        def mutate(*args):
            result = write_support(*args)
            path.write_bytes(b"during\n")
            if fail:
                raise RuntimeError("simulated failure after the pack")
            return result

        output = base / ("drift-" + name)
        write_support = check_package.write_support_archive
        with patch.object(check_package, "write_support_archive", mutate):
            reject("SOURCE_DRIFT", prepare_client, output, True, repo, revision)
        if list(output.glob("*.tar.gz")) or list(output.glob("*identity.json")):
            raise RuntimeError("published an archive after source drift")
        if fail:
            path.unlink()
        else:
            path.write_bytes(git(repo, "show", f"{revision}:{name}"))


def configure(source, build, *options, expected_error=None):
    generator = ("-G", "MinGW Makefiles") if os.name == "nt" else ()
    command("cmake", "-S", str(source), "-B", str(build), *generator,
            "-DCMAKE_CXX_COMPILER=g++", "-DCMAKE_BUILD_TYPE=Release",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON", "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF",
            "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF", *options, expected_error=expected_error)


def compile_inventory(build, portable, expected, other=()):
    records = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    files = [Path(record["file"]).resolve() for record in records]
    allowed = Counter(portable / "src" / name for name in expected)
    allowed.update(other)
    if Counter(files) != allowed:
        raise RuntimeError(f"unexpected compile inventory in {build}: {files}")
    if any(ROOT.as_posix().lower() in record["command"].replace("\\", "/").lower()
           for record in records) and not build.is_relative_to(ROOT):
        raise RuntimeError(f"compile used the developer checkout: {build}")


def build_and_test(build, required=()):
    command("cmake", "--build", str(build), "--parallel", "2")
    if not build.is_relative_to(ROOT):
        for dep in build.rglob("*.d"):
            deps = dep.read_text(encoding="utf-8", errors="replace").replace("\\ ", " ").replace("\\", "/")
            if ROOT.as_posix().lower() in deps.lower():
                raise RuntimeError(f"compiler borrowed a checkout dependency in {dep}")
    report = build / "tests.xml"
    options = ("--output-junit", str(report)) if required else ()
    result = command("ctest", "--test-dir", str(build), "-V", "--no-tests=error", *options)
    if required:
        ran = {case.get("name") for case in ET.parse(report).findall(".//testcase")
               if case.get("status") == "run" and case.find("skipped") is None}
        if missing := set(required) - ran:
            raise RuntimeError(f"packed tests did not execute: {sorted(missing)}")
    print(f"PASS: {build.name} ({next(line for line in result.splitlines() if 'tests passed' in line)})", flush=True)
    return result


def one_provider(build, target="packed_client"):
    lines = (build / f"{target}.map").read_text(encoding="utf-8", errors="replace").splitlines()
    loads = [line for line in lines if line.startswith("LOAD ") and line.endswith("libOneWireEEPROM.a")]
    if len(loads) != 1:
        raise RuntimeError(f"expected one portable archive in {build}: {loads}")


def build_console(base, pack, version, revision, parts=None):
    """Use only the extracted example, core and matching fake behind the test harness."""
    harness = base / "harness"
    copy_members(ROOT / "tests", harness, ("console_host.cpp", "support/ConsoleFake.h",
                                          "support/CampaignFake.h", "support/CrossProfileCases.h",
                                          "support/Ds2430aChip.h", "support/Ds28ec20Chip.h", "support/Gxe00Page.h",
                                          "support/Family23Read.h"))
    client, support = pack / "client", pack / "TestSupport"
    core, build = client / "OneWireEEPROM", base / "build"
    common = core / "examples/common"
    extra = [client / "main.cpp", support / "tests/support/FakeBus.cpp", support / "tests/fake_client.cpp",
             harness / "console_host.cpp", common / "Job.cpp", common / "Console.cpp", common / "Protocol.cpp"]
    options = []
    required = ["packed_client", "packed_fake_client"]
    if parts is not None:
        files = ("test_ds2430a.cpp", "test_family23.cpp", "test_ds28e07.cpp", "test_gx2431.cpp",
                 "test_ds28ec20.cpp", "profile_mismatch.cpp")
        copy_members(ROOT / "tests", harness, (*files, "support/Family23Cases.h", "support/Ds24b33Fixture.h",
                                               "support/Ds2431Fixture.h"))
        extra.extend(harness / name for name in files)
        # One mismatch object per independently inverted client option.
        extra.extend([harness / "profile_mismatch.cpp"] * 6)
        options = [*profile_flags(parts), f"-DONEWIRE_TEST_EXPECTED_SELECTION={selected_ids(parts)}",
                   f"-DONEWIRE_TEST_CAPTURE_PATH={harness}"]
        required.extend(("packed_capture", "packed_family23", "packed_ds28e07", "packed_gx2431", "packed_ds28ec20"))
    configure(client, build, f"-DONEWIRE_TEST_EXPECTED_REVISION={revision}",
              f"-DONEWIRE_TEST_EXPECTED_VERSION={version}", f"-DONEWIRE_TEST_SUPPORT_PATH={support}",
              f"-DONEWIRE_TEST_CONSOLE_PATH={harness}", *options)
    compile_inventory(build, core, selected_sources(parts or ()), extra)
    build_and_test(build, required)
    one_provider(build)
    one_provider(build, "packed_console")
    return build / ("packed_console.exe" if os.name == "nt" else "packed_console")


def verify_console(base, pack, version, revision, other):
    host = build_console(base, pack, version, revision)
    plan = dict(fixture(), version=version, source=revision)
    for label, expected in (("matching", revision), ("swapped", other)):
        directory = base / label
        result = execute(dict(plan, source=expected), directory, Native(host))
        events = [decode(line) for line in (directory / "private.jsonl").read_bytes().splitlines()]
        requests = [event["send"] for event in events if "send" in event]
        replies = [event for event in events if "raw" in event]
        (raw,) = replies[0]["raw"]
        exact(terminal(raw.encode("ascii"), plan, 1, "version"), status="Ok")
        if replies[0]["trace"][0] != 0:
            raise RuntimeError("handshake accessed the simulated bus")
        if label == "matching":
            exact(result, outcome="complete", samples=plan["samples"])
            exact(execute(plan, directory, replay=True), outcome="complete")
        else:
            # The runner keeps mismatched evidence inconclusive. Reject it
            # before even the first diagnostic or discovery request.
            exact(result, outcome="inconclusive", reason="wrong or missing source", samples=0)
            if requests != ["1 0 1 version\n"] or len(replies) != 1:
                raise RuntimeError("continued after source mismatch")
        print(f"PASS: {version} {revision} console {label} against {expected}", flush=True)


def verify_profile_symbols(host, parts):
    # Check one definition per optional source. Both EC variants share
    # a translation unit, so distinguish their entries in the registry check.
    anchors = {
        "Ds24b33A.cpp": "fitsDs24b33A", "Ds28e07.cpp": "fitsDs28e07", "Ds2433.cpp": "fitsDs2433",
        "Ds2430a.cpp": "fitsDs2430a", "Ds28ec20.cpp": "fitsEcTiming", "Ds28e04.cpp": "fitsExternalTiming",
        "Ds28e05.cpp": "fitsSegmentTiming", "Tmf.cpp": "fitsTmfWindow", "Tmf0008.cpp": "mapTmf0008",
        "Tmf0020.cpp": "mapTmf0020", "Tmf0064.cpp": "mapTmf0064", "Ds2502.cpp": "ds2502Map",
        "Ds2505.cpp": "ds2505Map", "Ds2506.cpp": "ds2506Map", "Ds28e54.cpp": "fitsDs28e54",
        "Ds2432.cpp": "fitsDs2432", "Gx2431.cpp": "fitsGx2431", "Gxe00.cpp": "fitsGxe00",
        "Gx2505.cpp": "gx2505Map",
    }
    if anchors.keys() != PIO_SOURCES - SOURCES:
        raise RuntimeError("missing optional implementation symbol check")
    symbols = command("nm", "-C", "--defined-only", str(host))
    selected = selected_sources(parts)
    for source, symbol in anchors.items():
        if ("onewireeeprom::" + symbol in symbols) != (source in selected):
            raise RuntimeError(f"{host}: unexpected link selection for {source} ({symbol})")
    if "PulseMaster::" in symbols or "Program::run(" in symbols:
        raise RuntimeError(f"{host}: test-only EPROM programming linked")


def verify_profile_selection(host, parts, version, revision):
    """Compare the complete packed handshake and exercise every operation bit passively."""
    plan = dict(fixture(), version=version, source=revision)
    plan["profiles"].extend(OPTIONAL_PROFILES[part] for part in parts)
    io = Native(host)

    def passive(sequence, request, status="Ok"):
        session = 0 if sequence == 1 else plan["session"]
        frame = f"1 {session} {sequence} {request}\n".encode("ascii")
        (raw,), trace = io.exchange(frame, plan["timeout_us"])
        response = terminal(raw, plan, sequence, request.split()[0])
        exact(response, status=status, tx=0, rx=0)
        if trace[0]:
            raise RuntimeError(f"{request} touched the simulated bus")
        return response

    io.open(plan)
    try:
        negotiate(passive(1, "version"), plan)
        response = passive(2, "profile")
        negotiate(response, plan)
        # Keep the original DS2431 selected. Even a compiled sibling sharing
        # family 2Dh cannot stand in for its owner-declared exact identity.
        exact(passive(3, "select 0 " + plan["rom"]), profile=2)
        exact(passive(4, "help read"), commands=[["read", "dump", 5, 5, 2, "target offset length", 1]])
        for sequence, row in enumerate(OPTIONAL_PROFILES.values(), 5):
            profile, speed = row[:2]
            exact(passive(sequence, f"read {profile} {speed} 1 0 1", "UnsupportedProfile"), profile=2)
    finally:
        io.close()
    check_observations(host, plan)
    for part, (profile, speed, mask, capacity, unit) in OPTIONAL_PROFILES.items():
        for bit in (1, 2, 4, 8, 2048):
            request = dict(plan, profile=profile, speed=speed, capacity=capacity, unit=unit, operations=bit)
            available = part in parts and speed == plan["speed"] and bool(mask & plan["ports"][0][3] & bit)
            try:
                negotiate(response, request)
            except Stop as error:
                if str(error) != "operation unavailable" or error.outcome != "rejected" or available:
                    raise
            else:
                if not available:
                    raise RuntimeError(f"unavailable operation negotiated: {part} bit {bit}")


def verify_packaged_speed(base, client, identity):
    configure(client, base / "unsupported", identity, "-DONEWIRE_EEPROM_OVERDRIVE=ON",
              expected_error="overdrive is unavailable")
    configure(client, base / "missing-speed", identity, "-DONEWIRE_EEPROM_PROFILE_DS28E05=ON",
              expected_error="DS28E05 requires ONEWIRE_EEPROM_OVERDRIVE=ON")
    configure(client, base / "unpacked-fast", identity, "-DONEWIRE_EEPROM_PROFILE_DS28E05=ON", *FAST,
              expected_error="DS28E05 overdrive is unavailable")
    for flag in ("1", "ON"):
        command("g++", "-std=c++17", "-fsyntax-only", f"-DONEWIRE_EEPROM_OVERDRIVE={flag}",
                "-I", str(client / "OneWireEEPROM/include"), str(client / "main.cpp"),
                expected_error="ONEWIRE_EEPROM_OVERDRIVE" if flag == "ON" else "overdrive is unavailable")


def verify_profile_matrix(base, pack, version, revision, full):
    verify_packaged_speed(base, pack / "client", f"-DONEWIRE_TEST_EXPECTED_REVISION={revision}")
    cases = {name: SELECTIONS[name] for name in (
        "ds24b33a", "ds2433", "ds2430a", "ds28e07", "gx2431", "gxe00", "ds28ec20", "ds28ec20a", "combined")}
    if full:
        cases = {**SELECTIONS, **{"without-" + part.lower(): tuple(p for p in PACKAGED if p != part)
                                  for part in PACKAGED}}

    def verify_case(name):
        parts = cases[name]
        host = build_console(base / name, pack, version, revision, parts)
        verify_profile_symbols(host, parts)
        verify_profile_selection(host, parts, version, revision)
        print(f"PASS: packed {name} selection, capture client and passive negotiation", flush=True)

    # Each separate build uses two compiler processes and reads the same immutable pack.
    with ThreadPoolExecutor(max_workers=min(6, max(1, (os.cpu_count() or 1) // 2))) as pool:
        list(pool.map(verify_case, cases))

    # A same-family source and an unlisted copy must not replace the selected implementation.
    for part in ("DS24B33A", "DS2433", "DS2430A", "DS28E07", "GX2431", "GXE00", "DS28EC20", "DS28EC20A"):
        source = PARTS[part][1]
        dirty = base / ("dirty-" + part.lower())
        shutil.copytree(pack / "client", dirty)
        (dirty / "OneWireEEPROM/src" / source).rename(dirty / "OneWireEEPROM/src/unlisted.cpp")
        configure(dirty, base / ("missing-" + part.lower()), f"-DONEWIRE_TEST_EXPECTED_REVISION={revision}",
                  *profile_flags((part,)), f"-DONEWIRE_TEST_EXPECTED_SELECTION={selected_ids((part,))}",
                  expected_error=source)


def verify_conflicts(base, pack, other, revision):
    client = pack / "client"
    identity = f"-DONEWIRE_TEST_EXPECTED_REVISION={revision}"
    configure(client, base / "mixed", identity, f"-DONEWIRE_TEST_SUPPORT_PATH={other / 'TestSupport'}",
              expected_error="test support identity mismatch")
    configure(client, base / "second-provider", identity,
              f"-DONEWIRE_TEST_SECOND_SOURCE={other / 'client/OneWireEEPROM'}",
              expected_error="already has a provider")


def verify_owner(base, pack, older, version, revision):
    """Compile the owner alone first. Only the second build can see the matching fake."""
    client, support = pack / "client", pack / "TestSupport"
    core = client / "OneWireEEPROM"
    options = (f"-DONEWIRE_TEST_EXPECTED_REVISION={revision}", f"-DONEWIRE_TEST_EXPECTED_VERSION={version}",
               "-DONEWIRE_EEPROM_BUILD_EXAMPLES=ON")
    example = [core / "examples" / path for path in ("common/Job.cpp", "host/rom_crc.cpp", "owner/Reader.cpp",
                                                     "owner/Maintenance.cpp", "owner/Recovery.cpp")]
    standalone = base / "standalone"
    configure(client, standalone, *options)
    compile_inventory(standalone, core, SOURCES, [client / "main.cpp", *example])
    build_and_test(standalone, ("packed_client",))
    one_provider(standalone)

    composed = base / "composed"
    options += ("-DONEWIRE_TEST_MODE=composed",)
    configure(client, composed, *options, f"-DONEWIRE_TEST_SUPPORT_PATH={support}")
    suites = ("owner_read", "owner_maintenance", "owner_recovery")
    tests = [support / "tests" / f"{suite}.cpp" for suite in suites]
    compile_inventory(composed, core, SOURCES, [
        client / "main.cpp", client / "adapter.cpp", *example, *tests,
        support / "tests/fake_client.cpp", support / "tests/support/FakeBus.cpp"])
    targets = ["packed_client", *(f"packed_{suite}" for suite in suites)]
    if f"{version} {revision}" not in build_and_test(composed, [*targets, "packed_fake_client"]):
        raise RuntimeError("owner client did not report the expected compiled identity")
    for target in targets:
        one_provider(composed, target)
    # A self-consistent older pair has the same version but the wrong selected SHA.
    configure(older / "client", base / "older", *options, f"-DONEWIRE_TEST_SUPPORT_PATH={older / 'TestSupport'}",
              expected_error="revision mismatch")


def verify_clients(base, first, second, version):
    a, b = base / "a/client", base / "b/client"
    identity = f"-DONEWIRE_TEST_EXPECTED_REVISION={second}"
    version_check = f"-DONEWIRE_TEST_EXPECTED_VERSION={version}"
    for name, client, sha in (("a-direct", a, first), ("b-composed", b, second)):
        build = base / name
        composed = name == "b-composed"
        configure(client, build, f"-DONEWIRE_TEST_EXPECTED_REVISION={sha}", version_check,
                  f"-DONEWIRE_TEST_MODE={'composed' if composed else 'direct'}")
        compile_inventory(build, client / "OneWireEEPROM", SOURCES,
                          (client / "main.cpp", client / "adapter.cpp") if composed else (client / "main.cpp",))
        if f"{version} {sha}" not in build_and_test(build):
            raise RuntimeError("client did not report the expected compiled identity")
        one_provider(build)
    support = base / "b/TestSupport"
    configure(b, base / "support", identity, version_check, f"-DONEWIRE_TEST_SUPPORT_PATH={support}")
    compile_inventory(base / "support", b / "OneWireEEPROM", SOURCES,
                      (b / "main.cpp", support / "tests/support/FakeBus.cpp", support / "tests/fake_client.cpp"))
    build_and_test(base / "support")
    verify_conflicts(base, base / "b", base / "a", second)
    configure(b, base / "wrong-revision", f"-DONEWIRE_TEST_EXPECTED_REVISION={first}", expected_error="revision mismatch")
    configure(b, base / "wrong-selection", identity, "-DONEWIRE_TEST_EXPECTED_SELECTION=overdrive",
              expected_error="selection mismatch")
    configure(b, base / "same-provider-twice", identity, f"-DONEWIRE_TEST_SECOND_SOURCE={b / 'OneWireEEPROM'}",
              expected_error="already has a provider")
    verify_packaged_speed(base, b, identity)

    copied = base / "copied-client"
    copy_members(ROOT / "tests/package_client", copied, CLIENT_FILES)
    copy_members(ROOT, copied / "OneWireEEPROM", CONSUMER_FILES)
    disabled = base / "copied-disabled"
    configure(copied, disabled, "-DONEWIRE_EEPROM_OVERDRIVE=OFF", "-DCMAKE_CXX_FLAGS=-DONEWIRE_EEPROM_OVERDRIVE=0")
    compile_inventory(disabled, copied / "OneWireEEPROM", SOURCES, (copied / "main.cpp",))
    if f"{version} unverified" not in build_and_test(disabled):
        raise RuntimeError("copied consumer did not report unverified")
    for part in PARTS:
        for flag, error in (("2", "Select"), ("0", "Conflicting")):
            command("g++", "-std=c++17", "-fsyntax-only", f"-DONEWIRE_EEPROM_PROFILE_{part}={flag}",
                    *([f"-DONEWIRE_EEPROM_CONFIG_{part}=1"] if flag == "0" else []),
                    "-I", str(copied / "OneWireEEPROM/include"), str(copied / "main.cpp"),
                    expected_error=f"{error} {part}")
    for mode, parts in SELECTIONS.items():
        if not parts:
            continue
        selected = base / ("copied-" + mode)
        configure(copied, selected, *profile_flags(parts),
                  f"-DONEWIRE_TEST_EXPECTED_SELECTION={selected_ids(parts)}")
        compile_inventory(selected, copied / "OneWireEEPROM", selected_sources(parts), (copied / "main.cpp",))
        build_and_test(selected, ("packed_client",))
    verify_install(base, base / "b-composed", second, version)
    installed = base / "installed-client"
    combined = base / "installed-combined"
    command("cmake", "--install", str(base / "copied-combined"), "--prefix", str(combined))
    lookup = ("-DONEWIRE_TEST_PROVIDER=installed", f"-DCMAKE_PREFIX_PATH={combined}",
              f"-DONEWIRE_TEST_EXPECTED_SELECTION={selected_ids(PACKAGED)}")
    configure(installed, base / "combined-pass", *lookup)
    build_and_test(base / "combined-pass", ("packed_client",))
    for part in PACKAGED:
        configure(installed, base / f"combined-conflict-{part}", *lookup, f"-DONEWIRE_EEPROM_PROFILE_{part}=OFF",
                  expected_error=f"Conflicting {part}")
    configure(installed, base / "absent", "-DONEWIRE_TEST_MODE=absent")
    compile_inventory(base / "absent", installed, (), (installed / "main.cpp",))
    build_and_test(base / "absent")

    # A stable numeric version can satisfy an exact package lookup. Exercise
    # numbers that collide when encoded as major*10000 + minor*100 + patch.
    source = copied / "OneWireEEPROM"
    copy_members(ROOT, source, {"Doxyfile"})
    update(source, "set", "1.0.100")
    configure(copied, base / "stable", "-DONEWIRE_TEST_EXPECTED_VERSION=1.0.100")
    build_and_test(base / "stable")
    prefix = base / "stable-prefix"
    command("cmake", "--install", str(base / "stable"), "--prefix", str(prefix))
    check_install(prefix, source)
    lookup = ("-DONEWIRE_TEST_PROVIDER=installed", f"-DCMAKE_PREFIX_PATH={prefix}")
    configure(installed, base / "stable-exact", *lookup, "-DONEWIRE_TEST_EXACT_VERSION=1.0.100",
              "-DONEWIRE_TEST_EXPECTED_VERSION=1.0.100")
    build_and_test(base / "stable-exact")
    configure(installed, base / "stable-wrong", *lookup, "-DONEWIRE_TEST_EXACT_VERSION=1.1.0",
              expected_error="requested version")
    if "-" in version:
        command("cmake", "--install", str(base / "b-composed"), "--prefix", str(prefix))
        configure(installed, base / "stale-stable", *lookup, "-DONEWIRE_TEST_EXACT_VERSION=1.0.100",
                  expected_error="requested version")

    (source / HEADER).unlink()
    with patch.dict(os.environ, {"CPLUS_INCLUDE_PATH": str(ROOT / "include")}):
        configure(copied, base / "no-fallback")
        command("cmake", "--build", str(base / "no-fallback"), "--parallel", "2",
                expected_error="OneWireEEPROM/Version.h")


def check_install(prefix, source):
    found = {path.relative_to(prefix).as_posix() for path in prefix.rglob("*") if path.is_file()}
    expected = {name for name in CONSUMER_FILES if name.startswith("include/")}
    expected.update({"share/OneWireEEPROM/LICENSE", "lib/libOneWireEEPROM.a"})
    suffixes = ["Config", "ConfigVersion", "Targets", "Targets-release"]
    expected.update(f"lib/cmake/OneWireEEPROM/OneWireEEPROM{part}.cmake" for part in suffixes)
    if found != expected:
        raise RuntimeError(f"unexpected production install: {found ^ expected}")
    if (prefix / "share/OneWireEEPROM/LICENSE").read_bytes() != (source / "LICENSE").read_bytes():
        raise RuntimeError("installed license mismatch")
    for name in sorted(CONSUMER_FILES):
        if name.startswith("include/") and (prefix / name).read_bytes() != (source / name).read_bytes():
            raise RuntimeError(f"installed header mismatch: {name}")


def verify_install(base, build, revision, version):
    prefix = base / "install-original"
    command("cmake", "--install", str(build), "--prefix", str(prefix))
    moved = base / "install-moved"
    installed = base / "installed-client"
    copy_members(ROOT / "tests/package_client", installed, CLIENT_FILES)
    options = ("-DONEWIRE_TEST_PROVIDER=installed", f"-DONEWIRE_TEST_EXPECTED_REVISION={revision}",
               f"-DONEWIRE_TEST_EXPECTED_VERSION={version}")
    for path, target in ((prefix, "find-original"), (moved, "find-package")):
        if path == moved:
            prefix.rename(moved)
        check_install(path, base / "b/client/OneWireEEPROM")
        configure(installed, base / target, *options, f"-DCMAKE_PREFIX_PATH={path}")
        compile_inventory(base / target, path, (), (installed / "main.cpp",))
        if f"{version} {revision}" not in build_and_test(base / target):
            raise RuntimeError("installed identity mismatch")
        one_provider(base / target)
    if "-" in version:
        configure(installed, base / "no-promotion", *options, f"-DCMAKE_PREFIX_PATH={moved}",
                  f"-DONEWIRE_TEST_EXACT_VERSION={version.split('-')[0]}", expected_error="requested version")
    for part in PARTS:
        configure(installed, base / ("installed-conflict-" + part), *options, f"-DCMAKE_PREFIX_PATH={moved}",
                  f"-DONEWIRE_EEPROM_PROFILE_{part}=ON", expected_error=f"Conflicting {part} profile")
    # Each sibling calls find_package in its own directory scope. A local
    # imported target would let the second one choose another archive.
    siblings = base / "siblings"
    siblings.mkdir()
    (siblings / "CMakeLists.txt").write_text("""cmake_minimum_required(VERSION 3.16)
project(Siblings LANGUAGES CXX)
add_subdirectory(direct)
add_subdirectory(adapter)
""", encoding="utf-8")
    for name in ("direct", "adapter"):
        folder = siblings / name
        folder.mkdir()
        (folder / "CMakeLists.txt").write_text(
            f'set(OneWireEEPROM_DIR "${{{name}_prefix}}/lib/cmake/OneWireEEPROM")\n'
            'find_package(OneWireEEPROM CONFIG REQUIRED)\n', encoding="utf-8")
    configure(siblings, base / "shared", f"-Ddirect_prefix={moved}", f"-Dadapter_prefix={moved}")
    shutil.copytree(moved, prefix)
    configure(siblings, base / "conflict", f"-Ddirect_prefix={moved}", f"-Dadapter_prefix={prefix}",
              expected_error="already has a different provider")
    config = prefix / "lib/cmake/OneWireEEPROM/OneWireEEPROMConfig.cmake"
    with config.open("a", encoding="utf-8") as stream:
        stream.write('\nset(OneWireEEPROM_VERSION "stale")\n')
    configure(installed, base / "stale-installed", *options, f"-DCMAKE_PREFIX_PATH={prefix}",
              expected_error="installed metadata mismatch")


def verify_source_list(base):
    source = base / "source-list"
    core = source / "OneWireEEPROM"
    copy_members(ROOT, core, CONSUMER_FILES)
    copy_members(ROOT, core, ("tests/overdrive/Transition.cpp", "tests/overdrive/Transition.h",
                              "tests/overdrive/Timing.h", "tests/overdrive/test_overdrive.cpp"))
    copy_members(ROOT / "tests/package_client", source, ["main.cpp"])
    (source / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.16)
project(SourceList LANGUAGES CXX)
include(OneWireEEPROM/cmake/OneWireEEPROMSources.cmake)
add_library(custom STATIC ${onewireeeprom_sources})
target_compile_features(custom PUBLIC cxx_std_17)
target_include_directories(custom PUBLIC OneWireEEPROM/include)
if(NOT OMIT_DEFINITIONS)
    target_compile_definitions(custom PUBLIC ${onewireeeprom_definitions})
endif()
file(WRITE "${CMAKE_BINARY_DIR}/selection.txt" "${onewireeeprom_selection}")
add_executable(probe main.cpp)
target_compile_definitions(probe PRIVATE ${EXPECT_PROFILES})
target_link_libraries(probe PRIVATE custom)
enable_testing()
add_test(NAME source_list COMMAND probe)
''', encoding="utf-8")
    configure(source, base / "source-invalid-speed", "-DONEWIRE_EEPROM_PROFILE_DS28E05=ON",
              "-DONEWIRE_EEPROM_OVERDRIVE=2", "-DONEWIRE_EEPROM_BUILD_TESTS=ON",
              expected_error="DS28E05 requires ONEWIRE_EEPROM_OVERDRIVE=ON")
    for mode, parts in {**SELECTIONS, "ds28e05": ("DS28E05",), "all": tuple(PARTS)}.items():
        build = base / ("source-" + mode)
        flags = FAST if "DS28E05" in parts else ()
        configure(source, build, *profile_flags(parts), *flags, f"-DEXPECT_PROFILES={';'.join(expect_flags(parts))}")
        compile_inventory(build, core, selected_sources(parts), [source / "main.cpp"])
        command("cmake", "--build", str(build), "--parallel", "1")
        command("ctest", "--test-dir", str(build), "--output-on-failure", "--no-tests=error")
        if (build / "selection.txt").read_text(encoding="utf-8") != selected_ids(parts):
            raise RuntimeError(f"wrong source list metadata: {mode}")
        print(f"PASS: source list {mode} inventory and registry", flush=True)
    for part in PARTS:
        option = f"-DONEWIRE_EEPROM_PROFILE_{part}="
        configure(source, base / ("source-invalid-" + part), option + "2", expected_error=f"Invalid {part}")
        omitted = base / ("source-omitted-" + part)
        flags = FAST if part == "DS28E05" else ()
        configure(source, omitted, option + "ON", *flags, "-DOMIT_DEFINITIONS=ON", f"-DEXPECT_PROFILES={expect_flags([part])[0]}")
        command("cmake", "--build", str(omitted), "--target", "custom", "--parallel", "1",
                expected_error="onewireeeprom_definitions")


def verify_idf_registration(base):
    source = base / "idf-component"
    copy_members(ROOT, source / "OneWireEEPROM", CONSUMER_FILES)
    (source / "CMakeLists.txt").write_text('''cmake_minimum_required(VERSION 3.16)
project(ComponentRegistration LANGUAGES CXX)
set(CMAKE_CXX_EXTENSIONS OFF)
function(idf_component_register)
    cmake_parse_arguments(PARSE_ARGV 0 component "" "" "SRCS;INCLUDE_DIRS")
    add_library(portable_component STATIC ${component_SRCS})
    target_include_directories(portable_component PUBLIC ${component_INCLUDE_DIRS})
    set(COMPONENT_LIB portable_component PARENT_SCOPE)
endfunction()
add_subdirectory(OneWireEEPROM)
''', encoding="utf-8")
    # Before configuring, the SDK includes every component from a script
    # process that keeps the caller's working directory.
    outside = base / "idf-outside"
    outside.mkdir()
    (outside / "discover.cmake").write_text('''cmake_minimum_required(VERSION 3.16)
macro(idf_component_register)
    set(registered "${onewireeeprom_selection}")
    return()
endmacro()
function(discover)
    include("${COMPONENT}/CMakeLists.txt")
    if(NOT registered STREQUAL EXPECTED)
        message(FATAL_ERROR "component discovery failed: ${registered}")
    endif()
    foreach(source IN LISTS onewireeeprom_sources)
        if(NOT IS_ABSOLUTE "${source}" OR NOT EXISTS "${source}")
            message(FATAL_ERROR "component path missing: ${source}")
        endif()
    endforeach()
endfunction()
discover()
''', encoding="utf-8")
    for parts in SELECTIONS.values():
        command("cmake", f"-DCOMPONENT={(source / 'OneWireEEPROM').as_posix()}", f"-DEXPECTED={selected_ids(parts)}",
                *profile_flags(parts, "-DCONFIG_"), "-P", "discover.cmake", cwd=outside)
    print("PASS: component discovery outside the library directory (host stub)", flush=True)
    configure(source, base / "idf-fast", "-DCONFIG_ONEWIRE_EEPROM_PROFILE_DS28E05=1", *FAST,
              expected_error="DS28E05 overdrive is unavailable")
    for part in PARTS:
        for value, error in (("2", "Invalid"), ("OFF", "Conflicting")):
            configure(source, base / f"idf-{error.lower()}-{part}", f"-DCONFIG_ONEWIRE_EEPROM_PROFILE_{part}=1",
                      f"-DONEWIRE_EEPROM_PROFILE_{part}={value}", expected_error=f"{error} {part}")
    cases = [(mode, profile_flags(parts, "-DCONFIG_"), selected_sources(parts)) for mode, parts in SELECTIONS.items()]
    cases.append(("disabled", ["-DONEWIRE_EEPROM_OVERDRIVE=OFF",
                                "-DCMAKE_CXX_FLAGS=-DONEWIRE_EEPROM_OVERDRIVE=0"], SOURCES))
    for mode, flags, sources in cases:
        build = base / ("idf-" + mode)
        configure(source, build, *flags)
        compile_inventory(build, source / "OneWireEEPROM", sources)
        command("cmake", "--build", str(build), "--parallel", "2")
        print(f"PASS: {mode} component source inventory (host stub)", flush=True)


def verify_git_consumer(base, repo, cache, version, worktree=False):
    sentinels = ("tests/git_sentinel.cpp", "backends/git_sentinel.cpp",
                 "src/git_sentinel.cpp", "examples/idf/main.cpp")
    for name in sentinels:
        path = repo / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b'#error "Git install compiled an excluded file"\n')
    revision = commit(repo, "Git installation exclusion controls")
    # Copy only the pinned cached native platform and SCons. No writes to the
    # managed installation and no package provisioning from this procedure.
    core = base / "pio-core"
    for folder, version_pin in (("platforms/native", "1.2.1"), ("packages/tool-scons", "4.40801.0")):
        installed = cache / folder
        metadata = json.loads((installed / ".piopm").read_text(encoding="utf-8"))
        if metadata["version"] != version_pin:
            raise RuntimeError(f"offline cache requires {folder} {version_pin}")
        shutil.copytree(installed, core / folder)
    project = base / "pio-git"
    (project / "src").mkdir(parents=True)
    shutil.copyfile(ROOT / "tests/package_client/main.cpp", project / "src/main.cpp")
    dependency = f"lib_deps = git+{repo.as_uri()}#{revision}\n"
    if worktree:
        # Keep Git metadata and all tracked files. A local detached checkout
        # also works on hosts that cannot run PlatformIO's Git transport.
        library = base / "OneWireEEPROM"
        git(repo, "worktree", "add", "--detach", str(library), revision)
        dependency = f"lib_deps = symlink://{library.as_posix()}\n"
    else:
        library = project / ".pio/libdeps/native/OneWireEEPROM"
    env = dict(os.environ, PLATFORMIO_CORE_DIR=str(core),
               PLATFORMIO_SETTING_ENABLE_TELEMETRY="no", PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL="0")
    pio = [sys.executable, "-m", "platformio", "run", "-e", "native"]
    # The client gets the expected selection separately from the library option.
    # Losing a requested option has to fail, including a partial selection.
    cases = [(mode, profile_flags(parts), parts) for mode, parts in SELECTIONS.items()]
    cases += [("disabled", ["-DONEWIRE_EEPROM_OVERDRIVE=0"], ()),
              *((f"lost {part}", profile_flags(other for other in PACKAGED if other != part), PACKAGED)
                for part in PACKAGED),
              ("ds28e05", profile_flags(["DS28E05"]), ("DS28E05",))]
    for mode, flags, parts in cases:
        (project / "platformio.ini").write_text(
            f"[env:native]\nplatform = platformio/native@1.2.1\n{dependency}"
            f"build_flags = -std=c++17 {' '.join([*flags, *expect_flags(parts, '-D')])}\n", encoding="utf-8")
        if mode == "ds28e05":
            command(*pio, cwd=project, env=env, expected_error="DS28E05 requires checkout CMake tests")
            continue
        command(*pio, cwd=project, env=env)
        command(*pio, "-t", "compiledb", cwd=project, env=env)
        records = json.loads((project / "compile_commands.json").read_text(encoding="utf-8"))
        files = [(project / row["file"]).resolve() for row in records]
        if git(library, "rev-parse", "HEAD").decode("ascii").strip() != revision:
            raise RuntimeError("local Git checkout does not match the pin")
        if not all((library / name).is_file() for name in sentinels):
            raise RuntimeError("local Git install did not retain the exclusion controls")
        wanted = {library / "src" / name for name in PIO_SOURCES} | {project / "src/main.cpp"}
        if set(files) != wanted or len(files) != len(wanted):
            raise RuntimeError(f"wrong PlatformIO Git compile inventory: {files}")
        programs = project / ".pio/build/native"
        # PlatformIO native names the executable program or program.exe.
        program = next(path for path in (programs / "program.exe", programs / "program") if path.is_file())
        if mode.startswith("lost "):
            command(str(program), "unverified", version, expected_error=f"{version} unverified")
            continue
        if command(str(program), "unverified", version).strip() != f"{version} unverified":
            raise RuntimeError("Git-installed client did not report unverified")
        method = "symlink worktree" if worktree else "git+file"
        print(f"PASS: {mode} PlatformIO local Git {revision} ({method}), "
              f"exact inventory, {version} unverified", flush=True)


def verify_windows_wrapper(base):
    base.mkdir()
    probe = base / "probe.cpp"
    probe.write_text('''#include <cstdio>
#include <cstring>
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    if (std::strcmp(argv[1], "--version") == 0) {
        std::puts(std::strstr(argv[0], "bad") ? "PlatformIO Core, version 9.0.0" :
                                               "PlatformIO Core, version 6.1.19");
        return std::strstr(argv[0], "failed") ? 1 : 0;
    }
    return std::strcmp(argv[1], "argument with spaces") == 0 ? 27 : 2;
}
''', encoding="utf-8")
    default = base / "profile/.platformio/penv/Scripts/pio.exe"
    default.parent.mkdir(parents=True)
    command("g++", str(probe), "-o", str(default))
    for folder in ("bad", "failed", "selected path"):
        path = base / folder / "penv/Scripts/pio.exe"
        path.parent.mkdir(parents=True)
        shutil.copyfile(default, path)
    wrapper = ROOT / "scripts/pio.cmd"
    for folder, default_available, code, message in (
        ("bad", False, 1, "9.0.0"),
        ("failed", False, 1, "failed probe"),
        ("missing", False, 1, "executable missing"),
        ("selected path", True, 27, "selected path"),
        ("bad", True, 27, "profile"),
    ):
        env = dict(os.environ, USERPROFILE=str(base / ("profile" if default_available else "empty")),
                   PLATFORMIO_CORE_DIR=str(base / folder), ERRORLEVEL="99",
                   PIO_EXE=str(base / "bad/penv/Scripts/pio.exe"))
        result = subprocess.run(["cmd.exe", "/d", "/c", str(wrapper), "argument with spaces"],
                                env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode != code or message not in result.stdout:
            raise RuntimeError(f"wrong Windows wrapper result: {result.returncode} {result.stdout}")
    print("PASS: Windows wrapper missing, wrong and failed probes, fallback, quoted argument and exit code", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--fixtures-only", action="store_true", help="generate two archives for downstream review")
    parser.add_argument("--candidate-pack", type=Path, help="also exercise the owner and console from HEAD archives")
    parser.add_argument("--profile-matrix", type=Path, help="only check standard selections from a verified HEAD pack")
    parser.add_argument("--pio-cache", type=Path, help="local cache containing pinned native and SCons packages")
    parser.add_argument("--pio-worktree", action="store_true",
                        help="build a detached local Git checkout instead of a lib_deps clone")
    args = parser.parse_args()
    if args.profile_matrix and (args.fixtures_only or args.candidate_pack or args.pio_cache):
        parser.error("--profile-matrix takes only the output and pack directories")
    if args.fixtures_only and args.candidate_pack:
        parser.error("--candidate-pack requires the full client suite")
    if args.pio_worktree and not args.pio_cache:
        parser.error("--pio-worktree requires --pio-cache")
    base = args.output.resolve()
    try:
        base.mkdir(parents=True)
        if args.profile_matrix:
            pack = args.profile_matrix.resolve()
            verify_profile_matrix(base, pack, read_version(ROOT)["version"], candidate_revision(ROOT, pack), full=True)
            return
        check_versions(base / "versions")
        repo, first, second, version = repack_fixture(base)
        if not args.fixtures_only:
            verify_pack_guards(base, repo, second)
            verify_clients(base, first, second, version)
            verify_owner(base / "owner-b", base / "b", base / "a", version, second)
            verify_console(base / "console-a", base / "a", version, first, second)
            verify_console(base / "console-b", base / "b", version, second, first)
            if args.candidate_pack:
                pack = args.candidate_pack.resolve()
                head = candidate_revision(ROOT, pack)
                verify_conflicts(base / "candidate", pack, base / "a", head)
                verify_owner(base / "owner-head", pack, base / "a", version, head)
                verify_console(base / "console-head", pack, version, head, first)
                verify_profile_matrix(base / "profiles", pack, version, head, full=False)
            verify_source_list(base)
            verify_idf_registration(base)
            if os.name == "nt":
                verify_windows_wrapper(base / "wrapper")
        if args.pio_cache:
            verify_git_consumer(base, repo, args.pio_cache.resolve(), version, args.pio_worktree)
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        parser.exit(1, f"ERROR: {error}\n")


if __name__ == "__main__":
    main()
