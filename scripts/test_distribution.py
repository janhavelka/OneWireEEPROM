#!/usr/bin/env python3
"""Verify distribution fixtures using disposable local Git commits."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

from check_package import (CLIENT_FILES, CONSUMER_FILES, ROOT, SUPPORT_FILES, SUPPORT_IDENTITY,
                           copy_members, git, prepare_client, verify_archive)
from check_promptset import CheckError
from generate_version import HEADER, REVISION, check_version, read_version, update

SOURCES = {Path(name).name for name in CONSUMER_FILES
           if name.startswith("src/") and name.endswith(".cpp")}


def command(*args, expected_error=None, **options):
    result = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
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
    metadata = {HEADER, "library.json", "Doxyfile", "CHANGELOG.md", "cmake/OneWireEEPROMVersion.cmake"}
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
    for name in (HEADER, "Doxyfile", "CHANGELOG.md", "cmake/OneWireEEPROMVersion.cmake", "idf_component.yml"):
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
    digest = {name: (root / name).read_bytes() for name in metadata}
    for invalid in ("v1.0.0", "1.0.0+build", "1.0.0-01", "1.0.0-dev..1", "1.0.0 "):
        reject("PACKAGE_VERSION", update, root, "set", invalid)
        if any((root / name).read_bytes() != data for name, data in digest.items()):
            raise RuntimeError("invalid input changed version metadata")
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
    print(f"PASS: fixture commits {first} and {second}, including repack and input controls", flush=True)
    return repo, first, second, b["version"]


def configure(source, build, *options, expected_error=None):
    generator = ("-G", "MinGW Makefiles") if os.name == "nt" else ()
    command("cmake", "-S", str(source), "-B", str(build), *generator,
            "-DCMAKE_CXX_COMPILER=g++", "-DCMAKE_BUILD_TYPE=Release",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON", *options, expected_error=expected_error)


def compile_inventory(build, portable, expected, other=()):
    records = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    files = [Path(record["file"]).resolve() for record in records]
    allowed = {portable / "src" / name for name in expected} | set(other)
    if set(files) != allowed or len(files) != len(allowed):
        raise RuntimeError(f"unexpected compile inventory in {build}: {files}")
    if any(ROOT.as_posix().lower() in record["command"].replace("\\", "/").lower()
           for record in records) and not build.is_relative_to(ROOT):
        raise RuntimeError(f"compile used the developer checkout: {build}")


def build_and_test(build):
    command("cmake", "--build", str(build), "--parallel", "2")
    result = command("ctest", "--test-dir", str(build), "-V", "--no-tests=error")
    print(f"PASS: {build.name} ({next(line for line in result.splitlines() if 'tests passed' in line)})", flush=True)
    return result


def one_provider(build):
    lines = (build / "packed_client.map").read_text(encoding="utf-8", errors="replace").splitlines()
    loads = [line for line in lines if line.startswith("LOAD ") and line.endswith("libOneWireEEPROM.a")]
    if len(loads) != 1:
        raise RuntimeError(f"expected one portable archive in {build}: {loads}")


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
    configure(b, base / "mixed", identity, f"-DONEWIRE_TEST_SUPPORT_PATH={base / 'a/TestSupport'}",
              expected_error="test support identity mismatch")
    configure(b, base / "wrong-revision", f"-DONEWIRE_TEST_EXPECTED_REVISION={first}", expected_error="revision mismatch")
    configure(b, base / "wrong-selection", identity, "-DONEWIRE_TEST_EXPECTED_SELECTION=overdrive",
              expected_error="selection mismatch")
    configure(b, base / "second-provider", identity, f"-DONEWIRE_TEST_SECOND_SOURCE={a / 'OneWireEEPROM'}",
              expected_error="already has a provider")
    configure(b, base / "same-provider-twice", identity, f"-DONEWIRE_TEST_SECOND_SOURCE={b / 'OneWireEEPROM'}",
              expected_error="already has a provider")
    configure(b, base / "unsupported", identity, "-DONEWIRE_EEPROM_OVERDRIVE=ON",
              expected_error="overdrive is unavailable")

    copied = base / "copied-client"
    copy_members(ROOT / "tests/package_client", copied, CLIENT_FILES)
    copy_members(ROOT, copied / "OneWireEEPROM", CONSUMER_FILES)
    disabled = base / "copied-disabled"
    configure(copied, disabled, "-DONEWIRE_EEPROM_OVERDRIVE=OFF", "-DCMAKE_CXX_FLAGS=-DONEWIRE_EEPROM_OVERDRIVE=0")
    compile_inventory(disabled, copied / "OneWireEEPROM", SOURCES, (copied / "main.cpp",))
    if f"{version} unverified" not in build_and_test(disabled):
        raise RuntimeError("copied consumer did not report unverified")
    prefix = base / "install-original"
    command("cmake", "--install", str(base / "b-composed"), "--prefix", str(prefix))
    moved = base / "install-moved"
    installed = base / "installed-client"
    copy_members(ROOT / "tests/package_client", installed, CLIENT_FILES)
    configure(installed, base / "find-original", "-DONEWIRE_TEST_PROVIDER=installed", identity,
              f"-DCMAKE_PREFIX_PATH={prefix}")
    build_and_test(base / "find-original")
    one_provider(base / "find-original")
    prefix.rename(moved)
    found = {path.name for path in moved.rglob("*") if path.is_file()}
    headers = {Path(name).name for name in CONSUMER_FILES if name.startswith("include/")}
    if found != headers | {"LICENSE", "libOneWireEEPROM.a", "OneWireEEPROMConfig.cmake",
                            "OneWireEEPROMTargets.cmake", "OneWireEEPROMTargets-release.cmake"}:
        raise RuntimeError(f"unexpected production install: {found}")
    configure(installed, base / "find-package", "-DONEWIRE_TEST_PROVIDER=installed", identity,
              f"-DCMAKE_PREFIX_PATH={moved}")
    compile_inventory(base / "find-package", moved, (), (installed / "main.cpp",))
    build_and_test(base / "find-package")
    one_provider(base / "find-package")
    configure(installed, base / "absent", "-DONEWIRE_TEST_MODE=absent")
    build_and_test(base / "absent")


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
    for mode, flags in (("idf-baseline", ()), ("idf-disabled", (
            "-DONEWIRE_EEPROM_OVERDRIVE=OFF", "-DCMAKE_CXX_FLAGS=-DONEWIRE_EEPROM_OVERDRIVE=0"))):
        build = base / mode
        configure(source, build, *flags)
        compile_inventory(build, source / "OneWireEEPROM", SOURCES)
        command("cmake", "--build", str(build), "--parallel", "2")
        print(f"PASS: {mode} component source inventory (host stub)", flush=True)


def verify_git_consumer(base, repo, cache, version):
    for name in ("tests/git_sentinel.cpp", "backends/git_sentinel.cpp", "src/git_sentinel.cpp"):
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
    (project / "platformio.ini").write_text(
        f"[env:native]\nplatform = platformio/native@1.2.1\n"
        f"lib_deps = git+{repo.as_uri()}#{revision}\n"
        "build_flags = -std=c++17 -DONEWIRE_EEPROM_OVERDRIVE=0\n", encoding="utf-8")
    env = dict(os.environ, PLATFORMIO_CORE_DIR=str(core),
               PLATFORMIO_SETTING_ENABLE_TELEMETRY="no", PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL="0")
    pio = [sys.executable, "-m", "platformio", "run", "-e", "native"]
    command(*pio, cwd=project, env=env)
    command(*pio, "-t", "compiledb", cwd=project, env=env)
    records = json.loads((project / "compile_commands.json").read_text(encoding="utf-8"))
    files = [(project / row["file"]).resolve() for row in records]
    library = project / ".pio/libdeps/native/OneWireEEPROM"
    if not all((library / name).is_file() for name in
               ("tests/git_sentinel.cpp", "backends/git_sentinel.cpp", "src/git_sentinel.cpp")):
        raise RuntimeError("local Git install did not retain the exclusion controls")
    wanted = {library / "src" / name for name in SOURCES} | {project / "src/main.cpp"}
    if set(files) != wanted or len(files) != len(wanted):
        raise RuntimeError(f"wrong PlatformIO Git compile inventory: {files}")
    programs = project / ".pio/build/native"
    # PlatformIO native names the executable program or program.exe.
    program = next(path for path in (programs / "program.exe", programs / "program") if path.is_file())
    if command(str(program), "unverified", version).strip() != f"{version} unverified":
        raise RuntimeError("Git-installed client did not report unverified")
    print(f"PASS: local PlatformIO Git reference {revision}, exact portable inventory and unverified identity", flush=True)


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
    for folder in ("bad", "failed", "selected"):
        path = base / folder / "penv/Scripts/pio.exe"
        path.parent.mkdir(parents=True)
        shutil.copyfile(default, path)
    wrapper = ROOT / "scripts/pio.cmd"
    for folder, default_available, code, message in (
        ("bad", False, 1, "9.0.0"),
        ("failed", False, 1, "failed probe"),
        ("missing", False, 1, "executable missing"),
        ("selected", False, 27, "selected"),
        ("bad", True, 27, "profile"),
    ):
        env = dict(os.environ, USERPROFILE=str(base / ("profile" if default_available else "empty")),
                   PLATFORMIO_CORE_DIR=str(base / folder))
        result = subprocess.run(["cmd.exe", "/d", "/c", str(wrapper), "argument with spaces"],
                                env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode != code or message not in result.stdout:
            raise RuntimeError(f"wrong Windows wrapper result: {result.returncode} {result.stdout}")
    print("PASS: Windows wrapper missing, wrong and failed probes, fallback, quoted argument and exit code", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--fixtures-only", action="store_true", help="generate two archives for downstream review")
    parser.add_argument("--pio-cache", type=Path, help="local cache containing pinned native and SCons packages")
    args = parser.parse_args()
    base = args.output.resolve()
    try:
        base.mkdir(parents=True)
        check_versions(base / "versions")
        repo, first, second, version = repack_fixture(base)
        if not args.fixtures_only:
            verify_clients(base, first, second, version)
            verify_idf_registration(base)
            if os.name == "nt":
                verify_windows_wrapper(base / "wrapper")
        if args.pio_cache:
            verify_git_consumer(base, repo, args.pio_cache.resolve(), version)
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        parser.exit(1, f"ERROR: {error}\n")


if __name__ == "__main__":
    main()
