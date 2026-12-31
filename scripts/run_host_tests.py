#!/usr/bin/env python3
"""Run all registered native suites and require actual execution."""

import argparse
from pathlib import Path
import subprocess
import xml.etree.ElementTree as ET

from check_promptset import require, workspace


def run_suites(build, config, suite="host"):
    build = build.resolve()
    require("HOST_BUILD", (build / "CTestTestfile.cmake").is_file(),
            "configure the build with ONEWIRE_EEPROM_BUILD_TESTS=ON" if suite == "host"
            else "configure the independent native client")
    # CTest can succeed for an entirely disabled or skipped suite. Inspect
    # fresh results from this invocation, never an old Testing/ log.
    with workspace(build) as temp:
        report = temp / "results.xml"
        result = subprocess.run(["ctest", "--test-dir", str(build), "-C", config,
                                 "--output-on-failure", "--no-tests=error",
                                 "--output-junit", str(report)])
        require("HOST_CTEST", result.returncode == 0, f"CTest exited {result.returncode}")
        cases = ET.parse(report).findall(".//testcase")
        ran = [case.get("name") for case in cases if case.get("status") == "run"
               and case.find("skipped") is None]
        require("HOST_EMPTY", ran, "zero tests executed")
        require("HOST_SKIPPED", len(ran) == len(cases), "disabled or skipped host test")
        required = ("crc_and_rom", "status_results", "transport_contract", "fake_bus", "fake_client",
                     "session_lifecycle", "worksheet", "timing", "reset", "transfers", "search",
                     "target", "selection", "copy_limits", "power_timer", "power",
                     "master_conformance", "search_conformance", "profiles", "units",
                     "memory_bounds", "memory_access",
                     "driver_health", "driver_claims", "driver_recovery",
                     "ds2431_read", "ds2431_evidence", "read_blocks", "ds2431_controls", "ds2431_scratchpad",
                     "ds2431_program", "ds2431_protection", "ds24b33_read", "ds24b33_scratchpad",
                     "ds24b33_program", "ds24b33_recovery", "cross_profile", "core_client",
                     "owner_read", "owner_maintenance", "owner_recovery", "readme_examples",
                     "console", "console_fuzz", "runner", "runner_fuzz",
                     "idf_transport", "arduino_basic", "arduino_multi")
        cache = build / "CMakeCache.txt"
        if suite == "host" and cache.is_file():
            for line in cache.read_text(encoding="utf-8").splitlines():
                key, _, value = line.partition("=")
                if key == "ONEWIRE_EEPROM_OVERDRIVE:BOOL" and value.upper() in {"ON", "YES", "TRUE", "1", "Y"}:
                    required += ("overdrive",)
        if suite != "host":
            required = ("native_minimal", "native_dependencies", "native_slots", "native_faults")
            if suite == "peers":
                required += ("native_peers",)
        for name in required:
            require("HOST_REQUIRED", name in ran, f"{name} did not execute")
        print(f"PASS: {len(ran)} {suite} tests executed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("-C", "--config", default="Release")
    parser.add_argument("--suite", choices=("host", "client", "peers"), default="host",
                        help="require the checkout, independent GNU client or client with copied peers")
    args = parser.parse_args()
    try:
        run_suites(args.build, args.config, args.suite)
    except (OSError, ValueError, ET.ParseError) as error:
        parser.exit(1, f"ERROR: {error}\n")
