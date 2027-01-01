#!/usr/bin/env python3
"""Verify the PlatformIO archive and prepare a standalone CMake client."""

import argparse
import hashlib
import json
import os
import posixpath
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
from urllib.parse import unquote, urlsplit

from check_promptset import CheckError, decode_json
from generate_version import REVISION, check_version, render_revision

ROOT = Path(__file__).resolve().parents[1]
# The manifest describes what to pack. Review this independent expectation
# when adding a consumer file. Never derive it from a dirty working tree.
CONSUMER_FILES = {
    "CHANGELOG.md", "CMakeLists.txt", "LICENSE", "README.md", "SECURITY.md", "library.json",
    "examples/README.md", "examples/host/rom_crc.cpp", "docs/irreversible-operations.md", "docs/optional-profiles.md",
    "examples/common/Job.h", "examples/common/Job.cpp", "examples/common/Console.h",
    "examples/common/Console.cpp", "examples/common/Protocol.cpp",
    "examples/owner/Port.h", "examples/owner/Reader.h", "examples/owner/Reader.cpp",
    "examples/owner/Maintenance.h", "examples/owner/Maintenance.cpp",
    "examples/owner/Recovery.h", "examples/owner/Recovery.cpp",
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
    "docs/esp-idf.md", "backends/esp32/idf/CMakeLists.txt", "backends/esp32/idf/Sources.cmake",
    "backends/esp32/idf/include/OneWireIdf.h", "backends/esp32/idf/Gpio.cpp", "backends/esp32/idf/Master.cpp",
    "examples/esp_idf/CMakeLists.txt", "examples/esp_idf/sdkconfig.defaults",
    "examples/esp_idf/sdkconfig.defaults.esp32p4", "examples/esp_idf/sdkconfig.defaults.esp32s31",
    "examples/esp_idf/sdkconfig.defaults.esp32s3",
    "examples/esp_idf/main/CMakeLists.txt", "examples/esp_idf/main/Board.h",
    "examples/esp_idf/main/Owner.h", "examples/esp_idf/main/main.cpp",
    "include/OneWireEEPROM/Crc.h", "include/OneWireEEPROM/OneWireEEPROM.h",
    "include/OneWireEEPROM/RomId.h", "include/OneWireEEPROM/Status.h",
    "include/OneWireEEPROM/Types.h", "src/Crc.cpp", "src/RomId.cpp", "src/Types.cpp",
    "include/OneWireEEPROM/Bus.h", "src/Bus.cpp", "src/Search.cpp", "src/Session.h",
    "include/OneWireEEPROM/Transport.h", "src/Transport.cpp",
    "src/Ds28e54.cpp", "src/Ds28e54.h",
    "src/Ds2432.cpp", "src/Ds2432.h",
    "src/Gx2431.cpp", "src/Gx2431.h",
    "src/Gxe00.cpp", "src/Gxe00.h", "src/Gx2505.cpp", "src/Gx2505.h",
    "src/Ds2433.cpp", "src/Ds2433.h",
    "src/Ds24b33A.cpp", "src/Ds24b33A.h",
    "include/OneWireEEPROM/Profile.h", "src/Profile.cpp", "Kconfig", "src/Ds28e07.h", "src/Ds28e07.cpp",
    "include/OneWireEEPROM/Ds2430a.h", "src/Ds2430a.h", "src/Ds2430a.cpp",
    "src/Ds28ec20.h", "src/Ds28ec20.cpp",
    "include/OneWireEEPROM/Ds28e04.h", "src/Ds28e04.h", "src/Ds28e04.cpp",
    "include/OneWireEEPROM/Ds28e05.h", "src/Ds28e05.h", "src/Ds28e05.cpp",
    "src/Ds2502.h", "src/Ds2502.cpp",
    "src/Ds2505.h", "src/Ds2505.cpp",
    "src/Ds2506.h", "src/Ds2506.cpp",
    "include/OneWireEEPROM/Eprom.h", "src/Eprom.h", "src/EpromRead.h",
    "src/Tmf.h", "src/Tmf.cpp", "src/TmfProfile.h", "src/Tmf0008.h", "src/Tmf0008.cpp",
    "src/Tmf0020.h", "src/Tmf0020.cpp", "src/Tmf0064.h", "src/Tmf0064.cpp",
    "include/OneWireEEPROM/Memory.h", "include/OneWireEEPROM/MemoryHelpers.h", "src/Memory.cpp",
    "include/OneWireEEPROM/Config.h", "include/OneWireEEPROM/Driver.h", "src/Driver.cpp",
    "cmake/OneWireEEPROMSources.cmake", "cmake/OneWireEEPROMConfig.cmake.in",
    "cmake/OneWireEEPROMVersion.cmake", "include/OneWireEEPROM/Version.h", REVISION, "src/Version.cpp",
}
SUPPORT_IDENTITY = "TestSupportIdentity.cmake"
SUPPORT_FILES = {
    "LICENSE", SUPPORT_IDENTITY, "tests/fake_client.cpp", "tests/support/FakeBus.cpp", "tests/support/FakeBus.h",
    "tests/support/LineTiming.h", "tests/support/LineWorksheet.h", "tests/support/TestLine.h",
    "tests/support/OwnerFake.h", "tests/support/LiveView.h",
    "tests/owner_read.cpp", "tests/owner_maintenance.cpp", "tests/owner_recovery.cpp",
}
CLIENT_FILES = ("CMakeLists.txt", "main.cpp", "adapter.cpp")
# PlatformIO Core 6.1.19 appends these root names to the filters even
# with an explicit include list. Check the checkout before making a copy.
EXTRA_DEFAULTS = {"library.properties", "module.json", "package.json",
                  "platform.json", "README", "README.rst"}
CODE_SUFFIXES = {".h", ".hpp", ".hh", ".hxx", ".h++", ".inc", ".ipp", ".tpp", ".inl",
                 ".c", ".cpp", ".cc", ".cxx", ".c++", ".ixx", ".s", ".asm", ".ino"}


def code_files(root, folder):
    for path in sorted((root / folder).rglob("*")):
        if path.is_file() and ("include" in path.relative_to(root).parts or
                               path.suffix.lower() in CODE_SUFFIXES):
            yield path


def check_members(names, label, expected=CONSUMER_FILES):
    if not isinstance(names, list) or not all(isinstance(s, str) for s in names):
        raise CheckError("PACKAGE_LIST", f"{label}: expected a file list")
    actual = set(names)
    if len(actual) != len(names):
        raise CheckError("PACKAGE_DUPLICATE", f"{label}: duplicate member")
    if actual != expected:
        raise CheckError("PACKAGE_MEMBERS", f"{label}: missing {sorted(expected - actual)}, "
                         f"unexpected {sorted(actual - expected)}")


def validate_exports(root, package):
    if not isinstance(package, dict):
        raise CheckError("PACKAGE_MANIFEST", "library.json: expected a manifest object")
    if package.get("dependencies") or package.get("scripts"):
        raise CheckError("PACKAGE_DEPENDENCY", "library.json: unexpected core dependencies or install scripts")
    export = package.get("export")
    if not isinstance(export, dict) or set(export) != {"include"}:
        raise CheckError("PACKAGE_FILTER", "export: use only an exact include list without exclusions")
    check_members(export["include"], "export")
    for name in sorted(EXTRA_DEFAULTS):
        path = root / name
        if path.exists() or path.is_symlink():
            raise CheckError("PACKAGE_DEFAULT", f"unlisted PlatformIO default export: {name}")
    for name in sorted(CONSUMER_FILES):
        path = root / name
        if not path.is_file() or path.resolve() != root.resolve() / name:
            raise CheckError("PACKAGE_FILE", f"unsafe or missing export: {name}")
        # All current consumer inputs are text. Compare actual bytes even on
        # checkouts created before the LF attributes took effect.
        if b"\r" in path.read_bytes():
            raise CheckError("PACKAGE_EOL", f"expected LF in consumer input: {name}")
    for folder in ("include", "src", "backends"):
        for path in code_files(root, folder):
            name = path.relative_to(root).as_posix()
            if name not in CONSUMER_FILES:
                raise CheckError("PACKAGE_UNLISTED", f"unlisted production file: {name}")


def check_source_layout(root, package):
    source_files = sorted(name for name in CONSUMER_FILES if name.endswith(".cpp") and name.startswith("src/"))
    cmake = (root / "cmake/OneWireEEPROMSources.cmake").read_text(encoding="utf-8")
    # Match the complete source declaration. Comments cannot register a target.
    cmake = re.sub(r"#[^\n]*", "", cmake).strip()
    # Keep one independent inventory of the baseline and optional additions.
    # Pin the complete mapping too, including validation and the omission guard.
    optional = [("DS24B33A", 6, "src/Ds24b33A.cpp"), ("DS28E07", 8, "src/Ds28e07.cpp"),
                ("DS2433", 9, "src/Ds2433.cpp"), ("DS2430A", 10, "src/Ds2430a.cpp"),
                ("DS28EC20", 11, "src/Ds28ec20.cpp"), ("DS28EC20A", 12, "src/Ds28ec20.cpp"),
                ("DS28E04", 13, "src/Ds28e04.cpp"),
                ("DS28E05", 14, "src/Ds28e05.cpp"),
                ("TMF0008", 16, "src/Tmf0008.cpp"), ("TMF0020", 17, "src/Tmf0020.cpp"),
                ("TMF0064", 18, "src/Tmf0064.cpp"),
                ("DS2502", 19, "src/Ds2502.cpp"),
                ("DS2505", 20, "src/Ds2505.cpp"),
                ("DS2506", 21, "src/Ds2506.cpp"),
                ("DS28E54", 22, "src/Ds28e54.cpp"), ("DS2432", 23, "src/Ds2432.cpp"),
                ("GX2431", 24, "src/Gx2431.cpp"),
                ("GXE00", 25, "src/Gxe00.cpp"), ("GX2505", 28, "src/Gx2505.cpp")]
    additions = sorted({path for _, _, path in optional} | {"src/Tmf.cpp"})
    baseline = [name for name in source_files if name not in additions]
    registrations = [f"_onewireeeprom_profile({part} {number} {path}{' OVERDRIVE' if part == 'DS28E05' else ''})"
                     for part, number, path in optional]
    expected_cmake = '''
set(onewireeeprom_sources @BASELINE@)
set(onewireeeprom_selection "standard:1,2,3,4")
set(onewireeeprom_definitions "")
macro(_onewireeeprom_profile name id source)
    if(COMMAND idf_component_register)
        if(NOT DEFINED ONEWIRE_EEPROM_PROFILE_${name})
            set(ONEWIRE_EEPROM_PROFILE_${name} OFF)
            if(CONFIG_ONEWIRE_EEPROM_PROFILE_${name})
                set(ONEWIRE_EEPROM_PROFILE_${name} ON)
            endif()
        elseif(CONFIG_ONEWIRE_EEPROM_PROFILE_${name} AND NOT ONEWIRE_EEPROM_PROFILE_${name})
            message(FATAL_ERROR "Conflicting ${name} profile selection")
        endif()
    else()
        option(ONEWIRE_EEPROM_PROFILE_${name} "Include the ${name} profile" OFF)
    endif()
    if(NOT "${ONEWIRE_EEPROM_PROFILE_${name}}" MATCHES "^(ON|OFF|0|1|TRUE|FALSE)$")
        message(FATAL_ERROR "Invalid ${name} profile selection")
    endif()
    if(ONEWIRE_EEPROM_PROFILE_${name})
        if("${ARGV3}" STREQUAL "OVERDRIVE")
            if(NOT "${ONEWIRE_EEPROM_OVERDRIVE}" MATCHES "^(ON|1|TRUE)$")
                message(FATAL_ERROR "${name} requires ONEWIRE_EEPROM_OVERDRIVE=ON")
            endif()
            if(COMMAND idf_component_register OR CMAKE_CROSSCOMPILING OR NOT ONEWIRE_EEPROM_BUILD_TESTS
               OR NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/../tests/overdrive/Transition.cpp")
                message(FATAL_ERROR "${name} overdrive is unavailable outside native checkout tests")
            endif()
            list(APPEND onewireeeprom_definitions ONEWIRE_EEPROM_OVERDRIVE=1)
        endif()
        if(NOT "${source}" IN_LIST onewireeeprom_sources)
            list(APPEND onewireeeprom_sources ${source})
        endif()
        string(APPEND onewireeeprom_selection ",${id}")
        list(APPEND onewireeeprom_definitions ONEWIRE_EEPROM_CONFIG_${name}=1)
        if(NOT CMAKE_SCRIPT_MODE_FILE)
            set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/../${source}" APPEND PROPERTY
                         COMPILE_DEFINITIONS ONEWIRE_EEPROM_SELECTED_SOURCE)
        endif()
    else()
        list(APPEND onewireeeprom_definitions ONEWIRE_EEPROM_CONFIG_${name}=0)
    endif()
endmacro()
@PROFILES@
if(ONEWIRE_EEPROM_PROFILE_TMF0008 OR ONEWIRE_EEPROM_PROFILE_TMF0020 OR ONEWIRE_EEPROM_PROFILE_TMF0064)
    list(APPEND onewireeeprom_sources src/Tmf.cpp)
endif()
list(TRANSFORM onewireeeprom_sources PREPEND "${CMAKE_CURRENT_LIST_DIR}/../")
'''
    expected_cmake = expected_cmake.replace("@BASELINE@", " ".join(baseline)).replace("@PROFILES@", " ".join(registrations))
    if sorted(baseline + additions) != source_files or cmake.split() != expected_cmake.split():
        raise CheckError("PACKAGE_CMAKE_SOURCES", "portable CMake inventory differs from the package")
    entry = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    lines = [line.partition("#")[0].strip() for line in entry.splitlines()]
    for line in ('include("${CMAKE_CURRENT_LIST_DIR}/cmake/OneWireEEPROMSources.cmake")',
                 'include("${CMAKE_CURRENT_LIST_DIR}/cmake/OneWireEEPROMVersion.cmake")',
                 "idf_component_register(SRCS ${onewireeeprom_sources} INCLUDE_DIRS include)",
                 "target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)",
                 "target_compile_definitions(${COMPONENT_LIB} PUBLIC ${onewireeeprom_definitions})",
                 "add_library(OneWireEEPROM STATIC ${onewireeeprom_sources})",
                 "target_compile_definitions(OneWireEEPROM PUBLIC ${onewireeeprom_definitions})",
                 "target_compile_definitions(overdrive PRIVATE OWE_OVERDRIVE_TRACE ${onewireeeprom_definitions})",
                 "target_compile_features(OneWireEEPROM PUBLIC cxx_std_17)"):
        if lines.count(line) != 1:
            raise CheckError("PACKAGE_CMAKE_SOURCES", f"missing or duplicate registration: {line}")
    # Only the owner header test extends a target. Check the call start
    # even when the target is on another line or supplied indirectly.
    override = re.search(r"^target_sources\s*\((?!\s*owner_maintenance\s)", "\n".join(lines), re.I | re.M)
    if override or any(name in line and "${" + name + "}" not in line
                       for name in ("onewireeeprom_sources", "onewireeeprom_definitions", "onewireeeprom_selection")
                       for line in lines):
        raise CheckError("PACKAGE_CMAKE_SOURCES", "unexpected portable source override")
    expected = {"includeDir": "include", "srcDir": "src",
                "srcFilter": [f"+<{Path(name).name}>" for name in source_files]}
    if package.get("build") != expected:
        raise CheckError("PACKAGE_LAYOUT", "library.json: portable PlatformIO source filters differ")
    adapter = "backends/esp32/arduino/library.json"
    if decode_json((root / adapter).read_text(encoding="utf-8")) != {
            "name": "OneWireEEPROM-Arduino", "version": package["version"], "license": "MIT",
            "frameworks": ["arduino"], "platforms": ["espressif32"],
            "build": {"includeDir": "../idf/include", "srcDir": "src",
                      "srcFilter": ["+<Gpio.cpp>", "+<Master.cpp>"]}}:
        raise CheckError("PACKAGE_ADAPTER", f"{adapter}: unexpected opt-in registration")


def check_distribution_text(root):
    license_text = (root / "LICENSE").read_text(encoding="utf-8")
    if not license_text.startswith("MIT License\n") or not all(
            text in license_text for text in ("Copyright (c)", "THYMOS Solution", "Jan Havelka",
                                              "Permission is hereby granted", "WITHOUT WARRANTY")):
        raise CheckError("PACKAGE_LICENSE", "missing MIT notice or attribution")
    for name in sorted(CONSUMER_FILES | (SUPPORT_FILES - {SUPPORT_IDENTITY})):
        path = root / name
        if not path.is_file() or path.resolve() != root.resolve() / name:
            raise CheckError("PACKAGE_FILE", f"unsafe or missing package input: {name}")
        text = path.read_text(encoding="utf-8")
        if re.search(r"(?i)(?:\b[a-z]:[/\\]|/(?:home|Users)/|file://)", text):
            raise CheckError("PACKAGE_PATH", f"{name}: private or absolute path")
        if not name.endswith(".md"):
            continue
        if re.search(r"(?i)\b(?:supports?|tested (?:on|with)|qualified (?:on|for))\s+"
                     r"(?:Arduino|ESP-IDF|ESP32)\b|\b(?:Arduino|ESP-IDF|ESP32) (?:is )?"
                     r"(?:supported|tested|qualified)\b", text):
            raise CheckError("PACKAGE_FRAMEWORK", f"{name}: unsupported target claim")
        for raw in re.findall(r"\]\(([^)\s]+)", text):
            link = urlsplit(raw)
            if link.scheme or link.netloc or not link.path:
                continue
            target = posixpath.normpath(posixpath.join(posixpath.dirname(name), unquote(link.path)))
            if target not in CONSUMER_FILES:
                raise CheckError("PACKAGE_LINK", f"{name}: link outside the consumer package")


def verify_archive(root, archive, destination, expected=CONSUMER_FILES, archive_sha256=None):
    """Validate all members before creating a fresh, link-free destination."""
    if archive_sha256 is not None and hashlib.sha256(archive.read_bytes()).hexdigest() != archive_sha256:
        raise CheckError("ARCHIVE_CHECKSUM", "archive transfer checksum mismatch")
    payload = {}
    with tarfile.open(archive, "r:gz") as packed:
        check_members(packed.getnames(), "archive", expected)
        for member in packed.getmembers():
            source = root / member.name
            if not member.isfile() or member.size != source.stat().st_size:
                raise CheckError("ARCHIVE_TYPE_SIZE", f"archive: invalid type or size: {member.name}")
            data = packed.extractfile(member).read()
            if data != source.read_bytes():
                raise CheckError("ARCHIVE_CONTENT", f"archive: content mismatch: {member.name}")
            payload[member.name] = data
    if destination.exists() or destination.is_symlink() or destination.resolve() != destination.absolute():
        raise CheckError("ARCHIVE_DESTINATION", "extraction requires a fresh destination without links")
    destination.mkdir(parents=True)
    for name, data in payload.items():
        output = destination / name
        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("xb") as stream:
            stream.write(data)
    contents = {name: hashlib.sha256(data).hexdigest() for name, data in payload.items()}
    canonical = json.dumps(contents, sort_keys=True, separators=(",", ":"))
    members = json.dumps(sorted(contents), separators=(",", ":"))
    return {"members_sha256": hashlib.sha256(members.encode("ascii")).hexdigest(),
            "contents_sha256": hashlib.sha256(canonical.encode("ascii")).hexdigest()}


def git(root, *args):
    env = os.environ.copy()
    for name in ("GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE", "GIT_COMMON_DIR", "GIT_OBJECT_DIRECTORY"):
        env.pop(name, None)
    return subprocess.check_output(["git", "--no-optional-locks", "--no-replace-objects", "-C", str(root), *args],
                                   stderr=subprocess.PIPE, env=env)


def drop_platformio_overrides(env):
    """Keep the core location, offline mode and service settings. Any other
    inherited PlatformIO variable can change flags, sources or paths."""
    for name in list(env):
        key = name.upper()
        if key.startswith("PLATFORMIO_") and not key.startswith(
                ("PLATFORMIO_CORE_DIR", "PLATFORMIO_OFFLINE", "PLATFORMIO_SETTING_")):
            del env[name]


def repository_snapshot(root):
    """Include dirty bytes even when index and status would not change."""
    status = git(root, "status", "--porcelain=v1", "--untracked-files=all", "-z")
    index = git(root, "ls-files", "--stage", "-z")
    paths = git(root, "ls-files", "--cached", "--others", "--exclude-standard", "-z")
    hashes = {}
    for raw in filter(None, paths.split(b"\0")):
        path = root / os.fsdecode(raw)
        if path.is_file() and not path.is_symlink() and path.resolve().is_relative_to(root):
            hashes[raw] = hashlib.sha256(path.read_bytes()).digest()
    return git(root, "rev-parse", "HEAD"), status, index, hashes


def verify_candidate(root, candidate):
    if not re.fullmatch(r"[a-f0-9]{40}", candidate):
        raise CheckError("SOURCE_CANDIDATE", "supply the exact full lowercase checkout SHA")
    try:
        if git(root, "rev-parse", "HEAD").decode("ascii").strip() != candidate:
            raise CheckError("SOURCE_CANDIDATE", "the selected SHA must be checked out")
        records = git(root, "ls-tree", "-r", "-z", candidate).decode("utf-8").split("\0")
        blobs = {}
        for record in filter(None, records):
            info, name = record.split("\t", 1)
            mode, kind, object_id = info.split()
            if mode in ("100644", "100755") and kind == "blob":
                blobs[name] = object_id
        selected = CONSUMER_FILES | (SUPPORT_FILES - {SUPPORT_IDENTITY}) | {"Doxyfile"}
        if "idf_component.yml" in blobs or (root / "idf_component.yml").exists():
            selected.add("idf_component.yml")
        reviewed = {}
        for name in sorted(selected):
            path = root / name
            if name in blobs:
                reviewed[name] = git(root, "cat-file", "blob", blobs[name])
            if (not path.is_file() or path.resolve() != root / name
                    or path.read_bytes() != reviewed.get(name)):
                raise CheckError("SOURCE_INPUT", f"candidate byte mismatch or missing tracked input: {name}")
        return reviewed
    except subprocess.CalledProcessError as error:
        raise CheckError("SOURCE_CANDIDATE", "could not read local candidate objects") from error


def copy_members(source, destination, names):
    for name in sorted(names):
        path = destination / name
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source / name, path)


def write_support_archive(root, output, version, revision):
    expected = output / "support-expected"
    inputs = SUPPORT_FILES - {SUPPORT_IDENTITY}
    for name in sorted(inputs):
        source = root / name
        if not source.is_file() or source.resolve() != root / name:
            raise CheckError("PACKAGE_FILE", f"unsafe or missing test support: {name}")
        if b"\r" in source.read_bytes():
            raise CheckError("PACKAGE_EOL", f"expected LF in test support: {name}")
    copy_members(root, expected, inputs)
    (expected / SUPPORT_IDENTITY).write_bytes(
        (f'set(onewire_test_version "{version}")\n'
         f'set(onewire_test_revision "{revision}")\n').encode("ascii"))
    support = output / "support-dirty"
    copy_members(expected, support, SUPPORT_FILES)
    (support / "tests/support/untracked.cpp").write_text("synthetic sentinel\n", encoding="utf-8")
    archive = output / "test-support.tar.gz"
    with tarfile.open(archive, "w:gz") as packed:
        for name in sorted(SUPPORT_FILES):
            packed.add(support / name, arcname=name)
    return verify_archive(expected, archive, output / "TestSupport", SUPPORT_FILES)


def pack_archives(output, offline, root, candidate):
    import platformio
    from platformio.package.pack import PackagePacker

    package = decode_json((root / "library.json").read_text(encoding="utf-8"))
    validate_exports(root, package)
    if package.get("name") != "OneWireEEPROM" or package.get("license") != "MIT":
        raise CheckError("PACKAGE_IDENTITY", "library.json: unexpected package name or license")
    check_source_layout(root, package)
    check_distribution_text(root)
    check_version(root)
    if (root / REVISION).read_bytes() != render_revision("unverified").encode("ascii"):
        raise CheckError("SOURCE_PLACEHOLDER", f"{REVISION}: checked-in identity must be unverified")
    version = platformio.__version__
    if version != "6.1.19":
        raise CheckError("PACKER_VERSION", f"expected PlatformIO Core 6.1.19, got {version}")
    if set(PackagePacker.INCLUDE_DEFAULT) - CONSUMER_FILES != EXTRA_DEFAULTS:
        raise CheckError("PACKER_DEFAULTS", "PlatformIO default exports differ from reviewed inventory")
    archive = output / "library.tar.gz"
    dirty = output / "dirty"
    copy_members(root, dirty, CONSUMER_FILES)
    revision = candidate or "unverified"
    if candidate is not None:
        (dirty / REVISION).write_bytes(render_revision(revision).encode("ascii"))
    for name in ("private.txt", ".reference-cache/private.pdf", "src/untracked.cpp",
                 "include/OneWireEEPROM/private.h", "examples/host/token.txt",
                 "AGENTS.md", "Doxyfile", "docs/tooling-plan.md", "build/doxygen/html/index.html",
                 "docs/peer-api.md", "docs/prompts/SEQUENCE.json", "docs/reports/index.md",
                 "scripts/check_repository.py", "tests/test_crc_rom.cpp", "tests/support/FakeBus.cpp",
                 "backends/untracked.cpp", "build/a.o"):
        (dirty / name).parent.mkdir(parents=True, exist_ok=True)
        (dirty / name).write_bytes(b"synthetic sentinel\n")
    if offline:
        # Exercise the same export filters without the CLI's online SPDX lookup.
        print("Offline packer only. PlatformIO CLI manifest validation NOT RUN.")
        PackagePacker(str(dirty)).create_tarball(str(dirty), str(archive), package)
    else:
        subprocess.run([sys.executable, "-m", "platformio", "pkg", "pack",
                        str(dirty), "-o", str(archive)], check=True)
    client = output / "client"
    client.mkdir()
    copy_members(ROOT / "tests/package_client", client, CLIENT_FILES)
    expected = output / "expected"
    copy_members(root, expected, CONSUMER_FILES)
    if candidate is not None:
        placeholder = (root / REVISION).read_bytes()
        if placeholder.count(b'"unverified"') != 1:
            raise CheckError("SOURCE_PLACEHOLDER", "expected a single unverified source value")
        (expected / REVISION).write_bytes(placeholder.replace(b'"unverified"', b'"' + candidate.encode("ascii") + b'"'))
    identity = verify_archive(expected, archive, client / "OneWireEEPROM")
    identity["candidate"] = candidate
    test_support = write_support_archive(root, output, package["version"], revision)
    return identity, test_support, package["version"], version


def extracted_inventory(root):
    """Include directories and reject links before descending into either payload."""
    inventory = set()
    pending = [root]
    while pending:
        directory = pending.pop()
        if directory.is_symlink() or directory.resolve() != directory.absolute() or not directory.is_dir():
            raise CheckError("SOURCE_INPUT", f"invalid extracted directory: {directory}")
        for path in directory.iterdir():
            name = path.relative_to(root).as_posix()
            if path.is_dir():
                pending.append(path)
                inventory.add(name + "/")
            elif path.is_file() and not path.is_symlink():
                inventory.add(name)
            else:
                raise CheckError("SOURCE_INPUT", f"invalid extracted member: {path}")
    return inventory


def check_extracted_candidate(output, reviewed, candidate):
    """Compare both payloads with Git even if a temporary edit was undone during packing."""
    version = decode_json(reviewed["library.json"].decode("utf-8"))["version"]
    reviewed[REVISION] = reviewed[REVISION].replace(b'"unverified"', f'"{candidate}"'.encode("ascii"))
    reviewed[SUPPORT_IDENTITY] = (
        f'set(onewire_test_version "{version}")\n'
        f'set(onewire_test_revision "{candidate}")\n').encode("ascii")
    for directory, names in (("client/OneWireEEPROM", CONSUMER_FILES), ("TestSupport", SUPPORT_FILES)):
        expected = names | {parent.as_posix() + "/" for name in names
                            for parent in Path(name).parents if parent != Path(".")}
        difference = extracted_inventory(output / directory) ^ expected
        if difference:
            raise CheckError("SOURCE_INPUT", f"extracted inventory mismatch: {directory} {sorted(difference)}")
        for name in sorted(names):
            if (output / directory / name).read_bytes() != reviewed[name]:
                raise CheckError("SOURCE_INPUT", f"extracted candidate mismatch: {directory}/{name}")


def prepare_client(output, offline, root=ROOT, candidate=None):
    root = root.resolve()
    before = repository_snapshot(root) if candidate is not None else None
    reviewed = verify_candidate(root, candidate) if candidate is not None else None
    output.mkdir(parents=True)
    try:
        try:
            identity, support, version, packer = pack_archives(output, offline, root, candidate)
            if reviewed is not None:
                check_extracted_candidate(output, reviewed, candidate)
        finally:
            if before is not None and before != repository_snapshot(root):
                raise CheckError("SOURCE_DRIFT", "repository changed during candidate packaging")
    except Exception:
        for name in ("library.tar.gz", "test-support.tar.gz"):
            (output / name).unlink(missing_ok=True)
        raise
    checksums = {name: hashlib.sha256((output / name).read_bytes()).hexdigest()
                 for name in ("library.tar.gz", "test-support.tar.gz")}
    for name, data in (("archive-identity", identity), ("test-support-identity", {"candidate": candidate, **support}),
                       ("archive-sha256", checksums)):
        (output / f"{name}.json").write_bytes((json.dumps(data, indent=2) + "\n").encode("ascii"))
    print(f"PASS: PlatformIO {packer}, {len(CONSUMER_FILES)} consumer and {len(SUPPORT_FILES)} support members")
    return {**identity, "version": version, "test_support": support}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for archive and isolated client")
    parser.add_argument("--offline", action="store_true",
                        help="test archive filters without online CLI manifest validation")
    parser.add_argument("--source", type=Path, default=ROOT)
    parser.add_argument("--candidate", help="full HEAD SHA of the candidate checkout")
    args = parser.parse_args()
    try:
        prepare_client(args.output.resolve(), args.offline, args.source, args.candidate)
    except (ImportError, OSError, ValueError, tarfile.TarError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"ERROR: {error}\n")


if __name__ == "__main__":
    main()
