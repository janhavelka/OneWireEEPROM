#!/usr/bin/env python3
"""Build and inspect offline PlatformIO clients. No upload or monitor targets.

Detect accidental settings drift in pinned SDK builds. Assumes a trusted build system.
"""
import argparse
import collections
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tarfile

from check_idf import (ADAPTER, CORE as DEFAULT_CORE, TICK_OPTIONS, capture, compiler_arguments, digest, inspect_example,
                       inspect_gpio, inspect_transport, read, reviewed_flags, size_record, verify_macros)
from check_package import (CONSUMER_FILES, REVISION, check_extracted_candidate, copy_members,
                           drop_platformio_overrides, git, verify_archive, verify_candidate)

ROOT = Path(__file__).resolve().parents[1]
# PlatformIO compiles guarded optional sources too.
CORE = [*DEFAULT_CORE, 'Ds28e07', 'Ds2433', 'Ds24b33A', 'Ds2430a', 'Ds28ec20', 'Ds28e04', 'Ds28e05', 'Tmf', 'Tmf0008', 'Tmf0020', 'Tmf0064', 'Ds2502', 'Ds2505', 'Ds2506', 'Ds28e54', 'Ds2432', 'Gx2431', 'Gxe00', 'Gx2505']
BOARDS = {"s3": "esp32-s3-devkitc-1", "s2": "esp32-s2-saola-1"}
MODES = ("core", "optin", "basic", "multi")
PLATFORM = ("https://github.com/pioarduino/platform-espressif32/releases/download/"
            "55.03.311/platform-espressif32.zip")


def require(condition, code, detail):
    if not condition:
        raise ValueError(f"[ARDUINO_{code}] {detail}")


def offline():
    env = dict(os.environ, PLATFORMIO_OFFLINE="1", PIP_NO_INDEX="1", UV_OFFLINE="1",
               PLATFORMIO_SETTING_ENABLE_TELEMETRY="no", PYTHONUTF8="1")
    for kind in ("PLATFORMIO", "PLATFORMS", "LIBRARIES"):
        env[f"PLATFORMIO_SETTING_CHECK_{kind}_INTERVAL"] = "0"
    # pioarduino 55.03.311 otherwise overrides offline detection in CI.
    env.pop("GITHUB_ACTIONS", None)
    drop_platformio_overrides(env)
    for key in ("CPATH", "CPLUS_INCLUDE_PATH"):
        env.pop(key, None)
    return env


def project(package, directory, ref=None):
    directory.mkdir(parents=True)
    library = directory / "OneWireEEPROM"
    if ref:
        # Materialize tracked files only, including development sources that
        # must never be selected. No checkout, fetch or working tree changes.
        with tarfile.open(fileobj=io.BytesIO(git(ROOT, "archive", ref))) as archive:
            for entry in archive:
                if entry.isfile():
                    target = library / entry.name
                    require(target.resolve().is_relative_to(library), "PATH", entry.name)
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(archive.extractfile(entry).read())
    else:
        shutil.copytree(package / "client/OneWireEEPROM", library)
    shutil.copyfile(library / "examples/arduino/platformio.ini", directory / "platformio.ini")
    copy_members(ROOT / "tests/arduino_client", directory / "client", ["main.cpp"])


def build(directory, board, modes, jobs):
    env = offline()
    pio = [str(ROOT / "scripts/pio.cmd")] if os.name == "nt" else [sys.executable, "-m", "platformio"]

    def run(log, *args):
        with (directory / log).open("wb") as stream:
            subprocess.run([*pio, *args], env=env, cwd=directory, check=True,
                           stdout=stream, stderr=subprocess.STDOUT if log.endswith(".log") else None)

    run("config.json", "project", "config", "--json-output")
    for mode in modes:
        name = f"{board}-{mode}"
        selection(json.loads(read(directory / "config.json")), name)
        # Retain both clean links. Move only our generated environment
        # directory so the next run sees exactly the same empty path.
        for attempt in (1, 2):
            output = directory / ".pio/build" / name
            destination = directory / f"{name}-{attempt}"
            require(not output.exists() and not destination.exists(), "STALE", output)
            print(f"Building {name} pass {attempt}", flush=True)
            run(f"{name}-{attempt}.log", "run", "-e", name, "-j", str(jobs))
            for suffix in ("elf", "map", "bin"):
                require((output / ("firmware." + suffix)).is_file(), "OUTPUT", output)
            require(output.resolve() == output and destination.resolve() == destination and
                    output.is_relative_to(directory), "PATH", output)
            output.rename(destination)
        # A change in the project checksum can cause PlatformIO to
        # auto-clean on compiledb. Preserve the actual outputs first.
        run(f"{name}-db.log", "run", "-e", name, "-j", str(jobs), "-t", "compiledb")
        shutil.copyfile(directory / "compile_commands.json", directory / f"{name}.json")


PINS = {"framework-arduinoespressif32": "3.3.11", "framework-arduinoespressif32-libs": "5.5.5+sha.b774170ff46",
        "toolchain-xtensa-esp-elf": "14.2.0+20260121", "tool-esptoolpy": "5.3.0"}
SHELL = ["common/Console.cpp", "common/Protocol.cpp", "common/Job.cpp", "common/esp32/ArduinoShell.cpp"]
ENTRY = {"basic": "01_basic_bringup_cli", "multi": "02_multi_device_cli"}


def toolchain(core, board):
    platform = core / "platforms/espressif32"
    metadata = json.loads(read(platform / ".piopm"))
    require(metadata["spec"]["uri"] == PLATFORM and metadata["version"] == "55.3.311" and
            json.loads(read(platform / "platform.json"))["version"] == "55.03.311", "PIN", platform)
    for package, version in {**PINS, "tool-scons": "4.40801.0"}.items():
        path = core / "packages" / package
        for manifest in (".piopm", "package.json"):
            require(json.loads(read(path / manifest))["version"] == version, "PIN", path / manifest)
    sdk = core / "packages/framework-arduinoespressif32-libs" / ("esp32" + board)
    require(read(sdk / "versions.txt").splitlines()[:3] == [
        "lib-builder: master ee57070", "esp-idf: v5.5.5 b774170ff46", "arduino: master 0d7a8614b"],
        "PIN", sdk / "versions.txt")
    require((platform / "boards" / (BOARDS[board] + ".json")).is_file(), "BOARD", BOARDS[board])
    return sdk


def board_settings(board):
    expected = {"IDF_TARGET": f'"esp32{board}"', "IDF_TARGET_ARCH_XTENSA": "1",
                "IDF_TARGET_ESP32" + board.upper(): "1", "ESP_DEFAULT_CPU_FREQ_MHZ": "240",
                "FREERTOS_HZ": "1000", "COMPILER_OPTIMIZATION_SIZE": "1", "ESP_TIMER_INTERRUPT_LEVEL": "1",
                "ARDUINO_RUNNING_CORE": "1" if board == "s3" else "0", "ARDUINO_LOOP_STACK_SIZE": "8192",
                "FREERTOS_UNICORE": "1" if board == "s2" else None, "ESP_INTR_IN_IRAM": "1",
                "ESP_TIMER_IN_IRAM": "1", "ESP_CONSOLE_UART_DEFAULT": "1", "ESP_CONSOLE_UART_NUM": "0",
                "ESP_CONSOLE_UART_BAUDRATE": "115200", "LOG_DEFAULT_LEVEL": "1", "ARDUHAL_LOG_DEFAULT_LEVEL": "1",
                "PM_ENABLE": None, "ARDUINO_ISR_IRAM": None, "GPIO_CTRL_FUNC_IN_IRAM": None,
                "RMT_TX_ISR_CACHE_SAFE": None, "RMT_RX_ISR_CACHE_SAFE": None, "RMT_OBJ_CACHE_SAFE": "1"}
    if board == "s3":
        expected.update(FREERTOS_TICK_SUPPORT_SYSTIMER="1", FREERTOS_SYSTICK_USES_SYSTIMER="1",
                        FREERTOS_CORETIMER_SYSTIMER_LVL1="1")
    else:
        expected.update(FREERTOS_TICK_SUPPORT_CORETIMER="1", FREERTOS_SYSTICK_USES_CCOUNT="1",
                        FREERTOS_CORETIMER_0="1")
    return expected


def configuration(header, board):
    values = {}
    header = re.sub(r"/\*.*?\*/", " ", header.replace("\\\n", ""), flags=re.S)
    for line in header.splitlines():
        directive = re.match(r"\s*#\s*(define|undef)\s+CONFIG_(\w+)\b(.*)", line)
        if directive:
            action, key, value = directive.groups()
            require(action == "define" and key not in values, "CONFIG", f"{board} conflicting CONFIG_{key}")
            values[key] = value.strip()
    expected = board_settings(board)
    for key, value in expected.items():
        require(values.get(key) == value, "CONFIG", f"{board} CONFIG_{key} expected {value}")
    for key in values:
        if key.startswith(TICK_OPTIONS):
            require(key in expected, "CONFIG", f"{board} conflicting CONFIG_{key}")


def selection(config, name):
    board, mode = name.split("-")
    deps = ["symlink://OneWireEEPROM"]
    if mode != "core":
        deps.append("symlink://OneWireEEPROM/backends/esp32/arduino")
    options = dict(dict(config)["env:" + name])
    require(options.get("board") == BOARDS[board] and options.get("platform") == PLATFORM and
            options.get("framework") == ["arduino"] and options.get("lib_ldf_mode") == "off" and
            options.get("lib_deps") == deps, "ENV", name)
    flags = "-DARDUINO_LOOP_STACK_SIZE=16384" + (" -DONEWIRE_TEST_GPIO" if mode == "optin" else "")
    require(" ".join(options["build_flags"]) == flags, "FLAGS", name)
    files = ["client/main.cpp"]
    if mode in ENTRY:
        files = ["OneWireEEPROM/examples/" + path for path in [*SHELL, ENTRY[mode] + "/main.cpp"]]
    filters = " ".join(options["build_src_filter"]).split()
    require(sorted(filters) == sorted(f"+<{source}>" for source in files), "FILTER", f"{name} {filters}")
    return files


def providers(project_dir, core, name, files, entries, log, link):
    jobs = []
    board, mode = name.split("-")
    sdk = core / "packages/framework-arduinoespressif32-libs" / ("esp32" + board)
    framework = core / "packages/framework-arduinoespressif32/cores/esp32"
    sources = [*files, *(f"OneWireEEPROM/src/{source}.cpp" for source in CORE)]
    if mode != "core":
        sources.extend(f"OneWireEEPROM/backends/esp32/arduino/src/{source}.cpp" for source in ADAPTER)
    seen, objects, checked = [], [], set()
    outputs = {}
    prefix = f".pio/build/{name}/"
    defines = ["-DPLATFORMIO=60119", "-DF_CPU=240000000L", "-DARDUINO_LOOP_STACK_SIZE=16384",
               "-DARDUINO_ESP32" + board.upper() + "_DEV"]
    if board == "s3":
        defines.extend(["-DARDUINO_RUNNING_CORE=1", "-DARDUINO_USB_MODE=1"])
    if mode == "optin":
        defines.append("-DONEWIRE_TEST_GPIO")
    # Client and library must agree on every library option, including profiles.
    pinned = re.compile(r"-[DU](?:PLATFORMIO|F_CPU|ONEWIRE_\w+|ARDUINO_"
                        r"(?:LOOP_STACK_SIZE|RUNNING_CORE|USB_MODE|ESP32S[23]_DEV))\b")
    forbidden = re.compile(r"-[DU](?:$|\s|CONFIG_|CORE_DEBUG_LEVEL|ARDUINO_USB_\w*ON_BOOT|NO_GLOBAL_)")
    for entry in entries:
        base = Path(entry["directory"]).resolve()
        source = (base / entry["file"]).resolve()
        output = entry["output"].replace("\\", "/")
        args = compiler_arguments(entry["command"])
        require(base == project_dir and output.startswith(prefix) and ".." not in output and
                args[1:3] == ["-o", output] and args.count("-o") == 1 and
                args[-1] == entry["file"].replace("\\", "/") and
                output.endswith("/" + source.name + ".o"), "INPUT", source)
        compiler = Path(args[0])
        flags = reviewed_flags(entry, args, arduino=True)
        macros = [f for f in flags if f.startswith(("-D", "-U"))]
        require(compiler.stem in (f"xtensa-esp32{board}-elf-gcc", f"xtensa-esp32{board}-elf-g++") and
                (compiler.parent == Path(".") or compiler.parent == core / "packages/toolchain-xtensa-esp-elf/bin") and
                [f for f in flags if f.startswith("-O")] == ["-Os"] and
                sorted(f for f in macros if pinned.match(f)) == sorted(defines) and
                not any(forbidden.match(f) for f in macros),
                "FLAGS", source)
        require(f"-I{sdk.as_posix()}/qio_qspi/include" in flags, "SDK", source)
        for directory in (f[2:] for f in flags if f.startswith("-I")):
            require(directory and not directory.startswith("-"), "INCLUDE", source)
            if directory in checked:
                continue
            checked.add(directory)
            path = (base / directory).resolve()
            require(path.is_relative_to(project_dir) or path.is_relative_to(core / "packages"), "INCLUDE", path)
        if source.is_relative_to(framework):
            require(output.startswith(prefix + "FrameworkArduino/"), "INPUT", output)
            continue
        require(source.is_relative_to(project_dir), "INPUT", source)
        relative = source.relative_to(project_dir).as_posix()
        require(relative in sources and args[-1] == relative and
                not output.startswith(prefix + "FrameworkArduino/"), "INPUT", source)
        jobs.append((entry, args[0], flags, defines))
        seen.append(relative)
        objects.append(output)
        outputs[source.name] = output[len(prefix):]
    require(sorted(seen) == sorted(sources), "SOURCES", f"{name} {seen}")
    compiled = [p.replace("\\", "/") for p in re.findall(r"^Compiling (.+\.o)$", log, re.M)]
    require(collections.Counter(compiled) == collections.Counter(
        e["output"].replace("\\", "/") for e in entries), "COMPILE", name)
    loaded = re.findall(r"^LOAD (.+)$", link.replace("\\", "/"), re.M)
    require(sorted(p for p in loaded if p.endswith((".o", ".obj"))) == sorted(objects), "LINK", name)
    for path in loaded:
        if path.endswith(".a") and path != prefix + "libFrameworkArduino.a":
            require(Path(path).resolve().is_relative_to(core / "packages"), "ARCHIVE", path)
    names = "|".join([*CORE, *ADAPTER, "ArduinoShell", "Console", "Protocol", "Job"])
    require(not re.search(r"\.a\((?:[^()\n]+/)?(?:" + names + r")\.cpp\.(?:o|obj)\)", link),
            "PROVIDER", name)
    verify_macros(jobs, board_settings(board), True)
    return outputs


def dependencies(directory, out, core, name, entries):
    """Check the inputs GCC actually read, including the private shared sources."""
    board, mode = name.split("-")
    prefix = f".pio/build/{name}/"
    sdk = core / "packages/framework-arduinoespressif32-libs" / ("esp32" + board)
    framework = core / "packages/framework-arduinoespressif32"
    library = directory / "OneWireEEPROM"
    startup = framework / "cores/esp32/main.cpp"
    seen = []
    checked = set()
    for entry in entries:
        target = entry["output"].replace("\\", "/")
        source = directory / entry["file"]
        if target.startswith(prefix + "FrameworkArduino/") and source != startup:
            continue
        path = (out / target.removeprefix(prefix)).with_suffix(".d")
        require(path.is_file(), "DEPENDENCY", path)
        output, _, inputs = read(path).replace("\\\n", " ").partition(": ")
        files = [directory / os.path.normpath(token.replace("\\ ", " "))
                 for token in re.findall(r"(?:\\ |\S)+", inputs)]
        require(output == target and files and files[0] == source, "DEPENDENCY", path)
        if source == startup:
            require(sdk / "qio_qspi/include/sdkconfig.h" in files, "SDK", path)
            seen.append("startup")
        for header in files[1:]:
            if header not in checked:
                require(header.resolve() == header, "DEPENDENCY", header)
                checked.add(header)
            if header.is_relative_to(sdk) or header.is_relative_to(framework):
                require(header.name != "sdkconfig.h" or header == sdk / "qio_qspi/include/sdkconfig.h",
                        "SDK", header)
                continue
            require(header.is_relative_to(library) and header.relative_to(library).as_posix() in CONSUMER_FILES
                    and header.suffix in (".h", ".inc") and not header.is_relative_to(library / "examples/esp_idf"),
                    "DEPENDENCY", header)
            if header.suffix == ".inc":
                require(header == library / "backends/esp32/common" / (source.stem + ".inc"),
                        "SHARED", header)
                seen.append(header.stem)
            elif header.is_relative_to(library / "backends"):
                require(mode != "core", "DEPENDENCY", header)
    require(sorted(seen) == sorted(["startup"] + ([] if mode == "core" else ADAPTER)), "SHARED", name)


def instructions(dump, elf, symbols):
    # Xtensa instructions have variable length. In -Os builds, linear
    # decoding after a jump can consume alignment padding and part of the
    # next instruction. Decode again at each missing branch destination.
    match = re.search(r"^([0-9a-f]+)\s+g\s+F\s+\.iram0\.text\s+(\w+)\s+owe_gpio_window$", symbols, re.M)
    require(match, "WINDOW", elf)
    entry, length = (int(value, 16) for value in match.groups())
    end = entry + length
    pending = [entry]
    decoded = {}
    visited = {}
    while pending:
        pc = pending.pop()
        while pc not in visited:
            require(entry <= pc < end, "BRANCH", hex(pc))
            if pc not in decoded:
                block = capture(dump, "-d", "--start-address=" + hex(pc), "--stop-address=" + hex(end), elf)
                for line in block.splitlines():
                    row = re.match(r"^([0-9a-f]+):\s+([0-9a-f]+)\s+(\S+)", line)
                    if row:
                        decoded[int(row[1], 16)] = (line, len(row[2]) // 2, row[3])
                require(pc in decoded, "DECODE", hex(pc))
            line, size, op = decoded[pc]
            require(size in (2, 3) and not op.startswith((".", "call", "loop", "jx")), "OPCODE", line)
            visited[pc] = line
            if op == "retw.n":
                break
            if op.startswith("b") or op == "j":
                target = re.search(r"\s([0-9a-f]+) <owe_gpio_window(?:\+0x\w+)?>", line)
                require(target, "BRANCH", line)
                pending.append(int(target[1], 16))
                if op == "j":
                    break
            pc += size
    result = f"{entry:x} <owe_gpio_window>:\n" + "\n".join(visited[k] for k in sorted(visited))
    require("retw.n" in result and "memw" in result and "s32i" in result and "l32i" in result,
            "WINDOW", elf)
    return result


def metadata(image, elf_hash):
    # esp_app_desc_t at the first segment payload, and the 3.3.11
    # chip-debug-report.cpp:215 string pair. Check the checksums before
    # attributing any differences to build metadata.
    require(image[:1] == b"\xe9" and image[23] == 1 and image[32:36] == b"2T\xcd\xab" and
            image[176:208] == bytes.fromhex(elf_hash), "DESCRIPTOR", elf_hash)
    offset = 24
    checksum = 0xef
    for _ in range(image[1]):
        size = struct.unpack_from("<I", image, offset + 4)[0]
        offset += 8
        for byte in image[offset:offset + size]:
            checksum ^= byte
        offset += size
    require((offset | 15) == len(image) - 33 and image[-33] == checksum and
            hashlib.sha256(image[:-32]).digest() == image[-32:], "CHECKSUM", elf_hash)
    fields = {"elf_sha256": (176, 208), "xor": (len(image) - 33, len(image) - 32),
              "sha256": (len(image) - 32, len(image))}
    stamp = re.search(rb"Software Info:\n\0(\d\d:\d\d:\d\d)\0([A-Z][a-z]{2} [ \d]\d \d{4})\0"
                      rb"  Compile Date/Time : %s %s\n\0", image)
    if stamp:
        fields.update(time=stamp.span(1), date=stamp.span(2))
    return fields


def compare(first, second, fields):
    require(len(first) == len(second), "LENGTH", f"{len(first)} vs {len(second)}")
    changes = collections.defaultdict(list)
    for i, (a, b) in enumerate(zip(first, second)):
        if a != b:
            key = next((name for name, (start, end) in fields.items() if start <= i < end), None)
            require(key, "DIFFERENCE", f"offset {i}")
            changes[key].append(i)
    return dict(changes)


def registers(symbols, window, board):
    gpio, restore = {"s3": ("60004000", "40001c38"), "s2": ("3f404000", "4001a8c0")}[board]
    for name, address in (("GPIO", gpio), ("_xtos_set_intlevel", restore)):
        require(re.search(r"^" + address + r"\s+g\s+\*ABS\*\s+00000000\s+" + name + "$", symbols, re.M),
                "ADDRESS", name)
    literals = [line for line in window.splitlines() if "l32r" in line]
    require(len(literals) == 1 and f"({gpio} <GPIO>)" in literals[0], "LITERAL", "GPIO register block")


def shell_entry(symbols, setup, mode):
    # The core calls serialEventRun even in sketches without event handlers.
    # A linked handler could consume bytes before the polling owner sees them.
    require(not re.search(r"\b(?:serialEvent\d*|USBSerialEvent|HWCDCSerialEvent)\(", symbols),
            "UART", "competing serial event handler")
    argument = 1 if mode == "multi" else 0
    require(re.search(rf"\bmovi\.n\s+a10, {argument}\n[^\n]*\bcall8\s+\w+ "
                      r"<_ZN13onewireeeprom7example10beginShellEb>", setup), "ENTRY", mode)


def inspect(directory, core, board, mode, revision, attempt):
    name = f"{board}-{mode}"
    out = directory / f"{name}-{attempt}"
    log = read(out.with_suffix(".log"))
    binary, elf, link = (out / ("firmware." + ext) for ext in ("bin", "elf", "map"))
    require("1 succeeded" in log and "esptool v5.3.0" in log and
            not re.search(r"unknown (?:kconfig|symbol)|unrecognized (?:symbol|option)|ignored assignment", log, re.I),
            "BUILD", name)
    for pkg, version in PINS.items():
        require(f"{pkg} @ {version}" in log, "PIN", f"{name} {pkg}")
    files = selection(json.loads(read(directory / "config.json")), name)
    entries = json.loads(read(directory / (name + ".json")))
    mapping = read(link)
    outputs = providers(directory, core, name, files, entries, log, mapping)
    dependencies(directory, out, core, name, entries)
    for path in outputs.values():
        require((out / path).is_file(), "OBJECT", path)
    tool = core / "packages/toolchain-xtensa-esp-elf/bin" / f"xtensa-esp32{board}-elf-"
    dump = str(tool) + "objdump"
    compiler = capture(str(tool) + "g++", "--version").splitlines()[0]
    require("14.2.0" in compiler, "COMPILER", compiler)
    symbols = capture(dump, "-htC", elf)
    (out / "symbols.txt").write_text(symbols, encoding="utf-8")
    transport = capture(dump, "-ftC", out / outputs["Transport.cpp"])
    (out / "transport.txt").write_text(transport, encoding="utf-8")
    inspect_transport(transport, True)
    image = binary.read_bytes()
    require(revision.encode() + b"\0" in image, "REVISION", name)
    for symbol in ("sourceRevision", "version"):
        require(symbols.count(f"onewireeeprom::{symbol}(") == 1, "SYMBOL", symbol)
    for symbol in ("setup", "loop"):
        require(len(re.findall(r"^\w+\s+g\s+F\s+\S+\s+\w+\s+" + symbol + r"\(\)$", symbols, re.M)) == 1,
                "SYMBOL", symbol)
    stack = capture(dump, "-d", "--disassemble=_Z27getArduinoLoopTaskStackSizev", elf)
    (out / "stack.txt").write_text(stack, encoding="utf-8")
    require(re.search(r"movi\.n\s+a2, 1\n[^\n]+slli\s+a2, a2, 14\n[^\n]+retw\.n", stack),
            "STACK", name)
    require(("onewireeeprom::idf::" in symbols) == (mode != "core"), "SYMBOL", name)
    if mode in ENTRY:
        inspect_example(symbols, "configureArduino")
        setup = capture(dump, "-d", "--disassemble=_Z5setupv", elf)
        (out / "setup.txt").write_text(setup, encoding="utf-8")
        shell_entry(symbols, setup, mode)
        for forbidden in ("uart_driver_install", "HardwareSerial::begin(", "example::configureBoard("):
            require(forbidden not in symbols, "UART", forbidden)
        for symbol in ("beginShell", "pollShell"):
            require("onewireeeprom::example::" + symbol + "(" in symbols, "SYMBOL", symbol)
    if mode != "core":
        for symbol in ("begin", "acquire", "unlock", "quarantine", "recover", "reset", "read", "write",
                       "wait", "arm", "disarm", "finalSlot", "complete"):
            require("onewireeeprom::idf::Master::" + symbol + "(" in symbols, "SYMBOL", symbol)
        require(re.search(r"\.iram1\.\d+\s+0x\w+\s+0x\w+\s+.*Gpio.cpp.o\s+0x\w+\s+owe_gpio_window\b",
                          mapping), "MAP", name)
        gpio = out / outputs["Gpio.cpp"]
        obj = capture(dump, "-tdr", "--special-syms", gpio)
        relocs = capture(dump, "-r", gpio)
        window = instructions(dump, elf, symbols)
        (out / "gpio.txt").write_text(obj + relocs + window, encoding="utf-8")
        inspect_gpio(obj, relocs, symbols, window, False, True)
        registers(symbols, window, board)
    sizes = size_record(symbols)
    record = dict(board=BOARDS[board], mode=mode, attempt=attempt, revision=revision, compiler=compiler,
                  stack=16384, **sizes, image_bytes=len(image), image=digest(binary), elf=digest(elf), map=digest(link))
    return record, image, metadata(image, record["elf"])


def pack_adapter(root, output):
    """Separate overlay retaining the common implementation's relative paths."""
    import platformio
    from platformio.package.pack import PackagePacker

    require(platformio.__version__ == "6.1.19", "PIN", platformio.__version__)
    members = {"LICENSE", "backends/esp32/arduino/library.json",
               "backends/esp32/idf/include/OneWireIdf.h",
               "backends/esp32/arduino/src/Master.cpp", "backends/esp32/arduino/src/Gpio.cpp",
               "backends/esp32/common/Master.inc", "backends/esp32/common/Gpio.inc"}
    dirty = output / "dirty"
    copy_members(root, dirty, members)
    (dirty / "backends/esp32/arduino/src/untracked.cpp").write_text("excluded\n", encoding="ascii")
    (dirty / "private.txt").write_text("excluded\n", encoding="ascii")
    archive = output / "arduino.tar.gz"
    PackagePacker(str(dirty)).create_tarball(str(dirty), str(archive), {"export": {"include": sorted(members)}})
    identity = verify_archive(root, archive, output / "unpacked", members)
    (output / "identity.json").write_text(json.dumps(identity, indent=2), encoding="utf-8")


def check_inputs(package, directory, from_git):
    root = directory / "OneWireEEPROM"
    packed = package / "client/OneWireEEPROM"
    for name in sorted(CONSUMER_FILES):
        expected = (packed / name).read_bytes()
        if from_git and name == REVISION:
            expected = (ROOT / REVISION).read_bytes()
        path = root / name
        require(path.resolve() == path and path.read_bytes() == expected, "SOURCE", name)
    for path, source in ((directory / "platformio.ini", root / "examples/arduino/platformio.ini"),
                         (directory / "client/main.cpp", ROOT / "tests/arduino_client/main.cpp")):
        require(path.read_bytes() == source.read_bytes(), "SOURCE", path)
    candidate = json.loads(read(package / "archive-identity.json"))["candidate"]
    if candidate:
        client = "tests/arduino_client/main.cpp"
        require((directory / "client/main.cpp").read_bytes() == git(ROOT, "cat-file", "blob", candidate + ":" + client),
                "SOURCE", client)


def inspect_board(package, directory, core, board, candidate, from_git=False):
    check_inputs(package, directory, from_git)
    sdk = toolchain(core, board)
    header = sdk / "qio_qspi/include/sdkconfig.h"
    configuration(read(header), board)
    records = []
    baseline = {}
    for mode in (["optin"] if from_git else MODES):
        name = f"{board}-{mode}"
        results = []
        for attempt in (1, 2):
            revision = "unverified" if from_git else candidate
            record, image, fields = inspect(directory, core, board, mode, revision, attempt)
            destination = directory / f"{name}-{attempt}"
            for source in (header, sdk / "sdkconfig", sdk / "versions.txt", sdk / "dependencies.lock"):
                shutil.copyfile(source, destination / source.name)
            record.update(setup="arduino-" + name, origin="git" if from_git else "archive",
                          candidate=candidate, platform="55.03.311", arduino="3.3.11", idf="5.5.5 b774170ff46",
                          profiles="1/2/3/4", sdkconfig=digest(header), dependencies=digest(sdk / "dependencies.lock"),
                          ini=digest(directory / "platformio.ini"))
            if mode == "core":
                baseline = record.copy()
            for field in ("text", "rodata", "data", "bss", "image_bytes"):
                record["delta_" + field] = record[field] - baseline[field] if baseline else ""
            records.append(record)
            results.append((image, fields))
        (a, first), (b, second) = results
        require(first == second, "FIELDS", name)
        offsets = compare(a, b, first)
        (directory / f"{name}-offsets.json").write_text(json.dumps(offsets, indent=2), encoding="utf-8")
        for record in records[-2:]:
            record["differences"] = " ".join(
                f"{key}=" + ",".join(str(i) for i in indices) for key, indices in offsets.items())
        print(f"PASS {name} {records[-1]['origin']}, two links, differences {list(offsets)}", flush=True)
    with (directory / f"{board}.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=records[0], lineterminator="\n")
        writer.writeheader()
        writer.writerows(records)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--board", choices=BOARDS, required=True)
    parser.add_argument("--jobs", type=int, default=8, help="parallel PlatformIO jobs (default 8)")
    parser.add_argument("--candidate", required=True, help="full HEAD used to make the package and Git snapshot")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio")).resolve()
    toolchain(core, args.board)
    package = args.archive.resolve()
    identity = json.loads(read(package / "archive-identity.json"))
    require(identity["candidate"] == args.candidate, "CANDIDATE", args.candidate)
    check_extracted_candidate(package, verify_candidate(ROOT, args.candidate), args.candidate)
    output = args.output.resolve()
    output.mkdir(parents=True)
    pack_adapter(package / "client/OneWireEEPROM", output / "adapter")
    for from_git in (False, True):
        directory = output / ("git" if from_git else "packed")
        project(package, directory, args.candidate if from_git else None)
        check_inputs(package, directory, from_git)
        build(directory, args.board, ["optin"] if from_git else MODES, args.jobs)
        inspect_board(package, directory, core, args.board, args.candidate, from_git)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, OSError, subprocess.SubprocessError) as error:
        sys.exit(f"ERROR: {error}")
