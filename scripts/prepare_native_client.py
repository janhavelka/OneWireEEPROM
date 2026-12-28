#!/usr/bin/env python3
"""Prepare an offline native consumer and separate test fixtures in a fresh directory."""

import argparse
import io
from pathlib import Path
import shutil
import subprocess
import zipfile

from check_package import CONSUMER_FILES, ROOT


FIXTURES = ("FakeBus.cpp", "FakeBus.h", "CrossProfileCases.h", "Ds2431Fixture.h",
            "TestLine.h", "LineTiming.h", "LineWorksheet.h")
PEERS = (
    ("AT21CS11", "7c940041a16d85d68128a1c33f4e931a13fc22d5",
     ["include", "src/AT21CS.cpp", "src/Bus.cpp", "src/TransferValidation.h", "LICENSE"]),
    ("24Cxx", "104dd7e3cd680a298f1118130307446060bab8ff",
     ["include", "src/EEPROM24Cxx.cpp", "src/BlockingMemory.cpp", "CMakeLists.txt", "LICENSE"]),
)


def copy_tree_files(paths, source, destination):
    for name in paths:
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source / name, target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="fresh work directory")
    parser.add_argument("--peers", type=Path, help="parent of the local AT21CS11 and 24Cxx checkouts")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    copy_tree_files(CONSUMER_FILES, ROOT, output / "OneWireEEPROM")
    copy_tree_files(("CMakeLists.txt", "minimal.cpp", "coexistence.cpp", "audit_symbols.cmake"),
                    ROOT / "tests/native_client", output)
    copy_tree_files(("core_client.cpp", "test_cross_profile.cpp"), ROOT / "tests", output)
    copy_tree_files(FIXTURES, ROOT / "tests/support", output / "support")
    if args.peers:
        for name, revision, paths in PEERS:
            # Keep the pinned sources independent of checkout line endings.
            data = subprocess.check_output(["git", "-C", str(args.peers / name),
                                            "-c", "core.autocrlf=false", "-c", "core.eol=lf",
                                            "archive", "--format=zip", revision, "--", *paths])
            with zipfile.ZipFile(io.BytesIO(data)) as archive:
                archive.extractall(output / name)
            print(f"Copied {name} {revision}")
    print(f"Prepared portable consumer and separate fixtures in {output}")


if __name__ == "__main__":
    main()
