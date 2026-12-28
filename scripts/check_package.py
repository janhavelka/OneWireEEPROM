#!/usr/bin/env python3
"""Verify the PlatformIO archive and prepare a standalone CMake client."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

from check_promptset import CheckError, decode_json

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
}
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


def check_members(names, label):
    if not isinstance(names, list) or not all(isinstance(s, str) for s in names):
        raise CheckError("PACKAGE_LIST", f"{label}: expected a file list")
    actual = set(names)
    if len(actual) != len(names):
        raise CheckError("PACKAGE_DUPLICATE", f"{label}: duplicate member")
    if actual != CONSUMER_FILES:
        raise CheckError("PACKAGE_MEMBERS", f"{label}: missing {sorted(CONSUMER_FILES - actual)}, "
                         f"unexpected {sorted(actual - CONSUMER_FILES)}")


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


def verify_archive(root, archive, destination):
    """Write only reviewed regular files, never archive paths or links."""
    contents = {}
    with tarfile.open(archive, "r:gz") as packed:
        check_members(packed.getnames(), "archive")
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


def prepare_client(output, offline):
    import platformio
    from platformio.package.pack import PackagePacker

    package = decode_json((ROOT / "library.json").read_text(encoding="utf-8"))
    validate_exports(ROOT, package)
    version = platformio.__version__
    if version != "6.1.19":
        raise CheckError("PACKER_VERSION", f"expected PlatformIO Core 6.1.19, got {version}")
    if set(PackagePacker.INCLUDE_DEFAULT) - CONSUMER_FILES != EXTRA_DEFAULTS:
        raise CheckError("PACKER_DEFAULTS", "PlatformIO default exports differ from reviewed inventory")
    output.mkdir(parents=True)
    archive = output / "library.tar.gz"
    dirty = output / "dirty"
    for name in CONSUMER_FILES:
        (dirty / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, dirty / name)
    for name in ("private.txt", ".reference-cache/private.pdf", "src/untracked.cpp",
                 "include/OneWireEEPROM/private.h", "examples/host/token.txt",
                 "AGENTS.md", "Doxyfile", "docs/tooling-plan.md", "build/doxygen/html/index.html",
                 "docs/peer-api.md", "docs/prompts/SEQUENCE.json", "docs/reports/index.md",
                 "scripts/check_repository.py", "tests/test_crc_rom.cpp", "build/a.o"):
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
    for name in ("CMakeLists.txt", "main.cpp"):
        shutil.copyfile(ROOT / "tests" / "package_client" / name, client / name)
    identity = verify_archive(ROOT, archive, client / "OneWireEEPROM")
    (output / "archive-identity.json").write_text(json.dumps(identity, indent=2) + "\n", encoding="utf-8")
    print(f"PASS: PlatformIO {version}, {len(CONSUMER_FILES)} members match. Client in {client}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for archive and isolated client")
    parser.add_argument("--offline", action="store_true",
                        help="test archive filters without online CLI manifest validation")
    args = parser.parse_args()
    try:
        prepare_client(args.output.resolve(), args.offline)
    except (ImportError, OSError, ValueError, tarfile.TarError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"ERROR: {error}\n")


if __name__ == "__main__":
    main()
