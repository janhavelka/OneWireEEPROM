#!/usr/bin/env python3
"""Verify the PlatformIO archive and prepare a standalone CMake client."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile

from check_promptset import CheckError, decode_json
from generate_version import REVISION, check_version, render_revision

ROOT = Path(__file__).resolve().parents[1]
# The manifest describes what to pack. Review this independent expectation
# when adding a consumer file. Never derive it from a dirty working tree.
CONSUMER_FILES = {
    "CHANGELOG.md", "CMakeLists.txt", "LICENSE", "README.md", "SECURITY.md", "library.json",
    "examples/README.md", "examples/host/rom_crc.cpp", "docs/irreversible-operations.md",
    "include/OneWireEEPROM/Crc.h", "include/OneWireEEPROM/OneWireEEPROM.h",
    "include/OneWireEEPROM/RomId.h", "include/OneWireEEPROM/Status.h",
    "include/OneWireEEPROM/Types.h", "src/Crc.cpp", "src/RomId.cpp", "src/Types.cpp",
    "include/OneWireEEPROM/Bus.h", "src/Bus.cpp", "src/Search.cpp", "src/Session.h",
    "include/OneWireEEPROM/Transport.h", "src/Transport.cpp",
    "include/OneWireEEPROM/Profile.h", "src/Profile.cpp",
    "include/OneWireEEPROM/Memory.h", "include/OneWireEEPROM/MemoryHelpers.h", "src/Memory.cpp",
    "include/OneWireEEPROM/Config.h", "include/OneWireEEPROM/Driver.h", "src/Driver.cpp",
    "cmake/OneWireEEPROMSources.cmake", "cmake/OneWireEEPROMConfig.cmake.in",
    "cmake/OneWireEEPROMVersion.cmake", "include/OneWireEEPROM/Version.h", REVISION, "src/Version.cpp",
}
SUPPORT_IDENTITY = "TestSupportIdentity.cmake"
SUPPORT_FILES = {
    "LICENSE", SUPPORT_IDENTITY, "tests/fake_client.cpp", "tests/support/FakeBus.cpp", "tests/support/FakeBus.h",
    "tests/support/LineTiming.h", "tests/support/LineWorksheet.h", "tests/support/TestLine.h",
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
    block = re.search(r"set\(onewireeeprom_sources\s+([^)]*)\)", cmake)
    if not block or sorted(block[1].split()) != source_files:
        raise CheckError("PACKAGE_CMAKE_SOURCES", "portable CMake inventory differs from the package")
    entry = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    for line in ("include(cmake/OneWireEEPROMSources.cmake)",
                 "idf_component_register(SRCS ${onewireeeprom_sources} INCLUDE_DIRS include)",
                 "add_library(OneWireEEPROM STATIC ${onewireeeprom_sources})"):
        if line not in entry:
            raise CheckError("PACKAGE_CMAKE_SOURCES", f"missing registration: {line}")
    expected = {"includeDir": "include", "srcDir": "src",
                "srcFilter": [f"+<{Path(name).name}>" for name in source_files]}
    if package.get("build") != expected:
        raise CheckError("PACKAGE_LAYOUT", "library.json: portable PlatformIO source filters differ")


def verify_archive(root, archive, destination, expected=CONSUMER_FILES):
    """Write only reviewed regular files, never archive paths or links."""
    contents = {}
    with tarfile.open(archive, "r:gz") as packed:
        check_members(packed.getnames(), "archive", expected)
        for member in packed.getmembers():
            source = root / member.name
            if not member.isfile() or member.size != source.stat().st_size:
                raise CheckError("ARCHIVE_TYPE_SIZE", f"archive: invalid type or size: {member.name}")
            data = packed.extractfile(member).read()
            if data != source.read_bytes():
                raise CheckError("ARCHIVE_CONTENT", f"archive: content mismatch: {member.name}")
            contents[member.name] = hashlib.sha256(data).hexdigest()
            output = destination / member.name
            output.parent.mkdir(parents=True, exist_ok=True)
            with output.open("xb") as stream:
                stream.write(data)
    canonical = json.dumps(contents, sort_keys=True, separators=(",", ":"))
    members = json.dumps(sorted(contents), separators=(",", ":"))
    return {"members_sha256": hashlib.sha256(members.encode("ascii")).hexdigest(),
            "contents_sha256": hashlib.sha256(canonical.encode("ascii")).hexdigest()}


def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args], stderr=subprocess.PIPE)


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
        if (root / "idf_component.yml").exists():
            selected.add("idf_component.yml")
        for name in sorted(selected):
            path = root / name
            if (name not in blobs or not path.is_file() or path.resolve() != root / name
                    or path.read_bytes() != git(root, "cat-file", "blob", blobs[name])):
                raise CheckError("SOURCE_INPUT", f"candidate byte mismatch or missing tracked input: {name}")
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


def prepare_client(output, offline, root=ROOT, candidate=None):
    import platformio
    from platformio.package.pack import PackagePacker

    root = root.resolve()
    if candidate is not None:
        verify_candidate(root, candidate)
    package = decode_json((root / "library.json").read_text(encoding="utf-8"))
    validate_exports(root, package)
    if package.get("name") != "OneWireEEPROM" or package.get("license") != "MIT":
        raise CheckError("PACKAGE_IDENTITY", "library.json: unexpected package name or license")
    check_source_layout(root, package)
    check_version(root)
    if (root / REVISION).read_bytes() != render_revision("unverified").encode("ascii"):
        raise CheckError("SOURCE_PLACEHOLDER", f"{REVISION}: checked-in identity must be unverified")
    version = platformio.__version__
    if version != "6.1.19":
        raise CheckError("PACKER_VERSION", f"expected PlatformIO Core 6.1.19, got {version}")
    if set(PackagePacker.INCLUDE_DEFAULT) - CONSUMER_FILES != EXTRA_DEFAULTS:
        raise CheckError("PACKER_DEFAULTS", "PlatformIO default exports differ from reviewed inventory")
    output.mkdir(parents=True)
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
    (output / "archive-identity.json").write_text(json.dumps(identity, indent=2) + "\n", encoding="utf-8")
    (output / "test-support-identity.json").write_text(
        json.dumps({"candidate": candidate, **test_support}, indent=2) + "\n", encoding="utf-8")
    print(f"PASS: PlatformIO {version}, {len(CONSUMER_FILES)} consumer and {len(SUPPORT_FILES)} support members")
    return {**identity, "version": package["version"], "test_support": test_support}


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
