#!/usr/bin/env python3
"""Verify the PlatformIO archive and prepare a standalone CMake client."""

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

from check_promptset import unique_keys

ROOT = Path(__file__).resolve().parents[1]
# The manifest describes what to pack. Review this independent expectation
# when adding a consumer file. Never derive it from a dirty working tree.
CONSUMER_FILES = {
    "CHANGELOG.md", "CMakeLists.txt", "LICENSE", "README.md", "library.json",
    "examples/README.md", "examples/host/rom_crc.cpp",
    "include/OneWireEEPROM/Crc.h", "include/OneWireEEPROM/OneWireEEPROM.h",
    "include/OneWireEEPROM/RomId.h", "src/Crc.cpp", "src/RomId.cpp",
}
# PlatformIO Core 6.1.19 appends these root names to the filters even
# with an explicit include list. Check the checkout before making a copy.
EXTRA_DEFAULTS = {"library.properties", "module.json", "package.json",
                  "platform.json", "README", "README.rst"}


def check_members(names, label):
    if not isinstance(names, list) or not all(isinstance(s, str) for s in names):
        raise ValueError(f"{label}: expected a file list")
    actual = set(names)
    if len(actual) != len(names):
        raise ValueError(f"{label}: duplicate member")
    if actual != CONSUMER_FILES:
        raise ValueError(f"{label}: missing {sorted(CONSUMER_FILES - actual)}, "
                         f"unexpected {sorted(actual - CONSUMER_FILES)}")


def validate_exports(root, package):
    if not isinstance(package, dict):
        raise ValueError("library.json: expected a manifest object")
    if package.get("dependencies") or package.get("scripts"):
        raise ValueError("library.json: unexpected core dependencies or install scripts")
    export = package.get("export")
    if not isinstance(export, dict) or set(export) != {"include"}:
        raise ValueError("export: use only an exact include list")
    check_members(export["include"], "export")
    for name in sorted(EXTRA_DEFAULTS):
        path = root / name
        if path.exists() or path.is_symlink():
            raise ValueError(f"unlisted PlatformIO default export: {name}")
    for name in sorted(CONSUMER_FILES):
        path = root / name
        if not path.is_file() or path.resolve() != root.resolve() / name:
            raise ValueError(f"unsafe or missing export: {name}")
    for folder in ("include", "src"):
        for path in (root / folder).rglob("*"):
            if path.is_file() and path.suffix.lower() in {
                    ".h", ".hpp", ".hh", ".hxx", ".inc", ".ipp", ".tpp", ".c", ".cpp", ".cc", ".cxx"}:
                name = path.relative_to(root).as_posix()
                if name not in CONSUMER_FILES:
                    raise ValueError(f"unlisted portable file: {name}")


def verify_archive(root, archive, destination):
    """Write only reviewed regular files, never archive paths or links."""
    with tarfile.open(archive, "r:gz") as packed:
        check_members(packed.getnames(), "archive")
        for member in packed.getmembers():
            source = root / member.name
            if not member.isfile() or member.size != source.stat().st_size:
                raise ValueError(f"archive: invalid type or size: {member.name}")
            data = packed.extractfile(member).read()
            if data != source.read_bytes():
                raise ValueError(f"archive: content mismatch: {member.name}")
            output = destination / member.name
            output.parent.mkdir(parents=True, exist_ok=True)
            with output.open("xb") as stream:
                stream.write(data)


def prepare_client(output, offline):
    import platformio
    from platformio.package.pack import PackagePacker

    package = json.loads((ROOT / "library.json").read_text(encoding="utf-8"),
                         object_pairs_hook=unique_keys)
    validate_exports(ROOT, package)
    version = platformio.__version__
    if version != "6.1.19":
        raise ValueError(f"expected PlatformIO Core 6.1.19, got {version}")
    if set(PackagePacker.INCLUDE_DEFAULT) - CONSUMER_FILES != EXTRA_DEFAULTS:
        raise ValueError("PlatformIO default exports differ from reviewed inventory")
    output.mkdir(parents=True)
    archive = output / "library.tar.gz"
    dirty = output / "dirty"
    for name in CONSUMER_FILES:
        (dirty / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, dirty / name)
    for name in ("private.txt", ".reference-cache/private.pdf", "src/untracked.cpp",
                 "include/OneWireEEPROM/private.h", "examples/host/token.txt",
                 "AGENTS.md", "docs/prompts/SEQUENCE.json", "docs/reports/index.md",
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
    verify_archive(ROOT, archive, client / "OneWireEEPROM")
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
