#!/usr/bin/env python3
"""Build and inspect extracted ESP-IDF clients. Never invokes a device tool.

Detect accidental settings drift in pinned SDK builds. Assumes a trusted build system.
"""
import argparse
import collections
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

from check_package import CONSUMER_FILES, check_extracted_candidate, verify_candidate

ROOT = Path(__file__).resolve().parents[1]
CHECKOUT = tuple(ROOT / d for d in ("include", "src", "backends", "examples", "tests"))
TICK_OPTIONS = ("FREERTOS_TICK_SUPPORT_", "FREERTOS_SYSTICK_USES_", "FREERTOS_CORETIMER_")
PINS = {"6.0.1": "8c19b156084a0753687347cca1f5355782893533",
        "6.1.1": "051e4c4eb20346e043cdd47bc388fde75ff8af63"}
CLOCKS = {"esp32s3": 160, "esp32s2": 160, "esp32p4": 400, "esp32s31": 320}
CLIENTS = ("direct", "shared", "absent", "optin", "custom")
CORE = "Bus Crc Driver Memory Profile RomId Search Transport Types Version".split()
ADAPTER = ["Master", "Gpio"]
CONSOLE = ["Console", "Protocol", "Job"]


def require(condition, code, detail):
    if not condition:
        raise ValueError(f"[IDF_{code}] {detail}")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def capture(*args):
    return subprocess.check_output(args, text=True, encoding="utf-8", errors="replace")


def verify_sdk(sdk, target):
    idf = Path(os.environ["IDF_PATH"]).resolve()
    require(sdk != "6.0.1" or target != "esp32s31", "TARGET", target)
    require(capture("git", "-C", idf, "rev-parse", "HEAD").strip() == PINS[sdk], "SDK", idf)
    require(not capture("git", "-C", idf, "status", "--porcelain", "--untracked-files=no",
                        "--ignore-submodules=none"), "SDK", "modified tracked SDK inputs")
    for line in capture("git", "-C", idf, "ls-tree", "-r", "HEAD").splitlines():
        if line.startswith("160000 "):
            entry, path = line.split("\t")
            require((idf / path / ".git").exists() and
                    capture("git", "-C", idf / path, "rev-parse", "HEAD").strip() == entry.split()[2],
                    "SDK", f"missing or wrong submodule {path}")
    return idf


def configuration(cfg, target, pm):
    expected = {"IDF_TARGET": target, "PM_ENABLE": pm, "APP_REPRODUCIBLE_BUILD": True,
                "ESP_DEFAULT_CPU_FREQ_MHZ": CLOCKS[target], "FREERTOS_HZ": 1000,
                "ESP_MAIN_TASK_STACK_SIZE": 16384, "COMPILER_OPTIMIZATION_PERF": True,
                "ESP_MAIN_TASK_AFFINITY": 0, "ESP_MAIN_TASK_AFFINITY_CPU0": True,
                "GPIO_CTRL_FUNC_IN_IRAM": True, "ESP_TIMER_INTERRUPT_LEVEL": 1,
                "ESP_TIMER_IN_IRAM": True, "ESP_CONSOLE_UART_NUM": 0,
                "ESP_CONSOLE_UART_DEFAULT": True, "LOG_DEFAULT_LEVEL_NONE": True}
    if target == "esp32s2":
        expected.update(FREERTOS_SYSTICK_USES_CCOUNT=True, FREERTOS_CORETIMER_0=True)
    else:
        expected.update(ESP_CONSOLE_SECONDARY_NONE=True, FREERTOS_SYSTICK_USES_SYSTIMER=True,
                        FREERTOS_CORETIMER_SYSTIMER_LVL1=True)
    if target in ("esp32p4", "esp32s31"):
        expected["HAL_GPIO_USE_ROM_IMPL"] = False
        expected["SOC_INT_CLIC_SUPPORTED"] = True
    if target == "esp32p4":
        expected["ESP32P4_SELECTS_REV_LESS_V3"] = False
    support = "FREERTOS_TICK_SUPPORT_" + ("CORETIMER" if target == "esp32s2" else "SYSTIMER")
    if support in cfg:
        expected[support] = True
    for key, value in expected.items():
        require(cfg.get(key) == value, "CONFIG", f"{key} expected {value}, got {cfg.get(key)}")
    for key, enabled in cfg.items():
        if enabled and key.startswith(TICK_OPTIONS):
            require(key in expected, "CONFIG", f"{target} conflicting CONFIG_{key}")
    return expected


def compiler_arguments(command):
    """Split the local compilation database before normalizing path separators."""
    if os.name != "nt":
        return shlex.split(command)
    # A Windows directory's trailing backslash does not escape a space.
    import ctypes
    split = ctypes.windll.shell32.CommandLineToArgvW
    split.argtypes = [ctypes.c_wchar_p, ctypes.POINTER(ctypes.c_int)]
    split.restype = ctypes.POINTER(ctypes.c_wchar_p)
    count = ctypes.c_int()
    argv = split(command, ctypes.byref(count))
    if not argv:
        raise ctypes.WinError()
    try:
        return [arg.replace("\\", "/") for arg in argv[:count.value]]
    finally:
        ctypes.windll.kernel32.LocalFree(argv)


# Observed in the pinned 6.0.1/6.1.1 and pioarduino 55.03.311 databases.
# No driver aliases or pass-throughs. Only -o and the SDK's split -D
# consume a following word. Never treat an operand as an optimization.
SWITCHES = frozenset("""
-Os -O2 -gdwarf-4 -ggdb -std=gnu++26 -std=gnu23 -std=gnu++2a -std=gnu++2b -std=gnu17
-mlongcalls -mdisable-hardware-atomics -mno-cm-popret -mabi=ilp32f -mtune=esp-base
-march=rv32imafc_zicsr_zifencei_zaamo_zalrsc_xesploop_xespv
-march=rv32imafcb_zicsr_zifencei_zaamo_zalrsc_xesploop_xespv
-march=rv32imafcb_zicsr_zifencei_zaamo_zalrsc_zcb_zcmp_zcmt_xesploop_xespv
-fdata-sections -fdiagnostics-color=always -ffunction-sections -fexceptions -fno-exceptions
-fno-builtin-bzero -fno-builtin-memcpy -fno-builtin-memset -fno-inline-functions
-fno-inline-functions-called-once -fno-inline-small-functions -fno-jump-tables -fno-malloc-dce
-fno-rtti -fno-stack-protector -fno-tree-switch-conversion -fstrict-volatile-bitfields
-fuse-cxa-atexit -fzero-init-padding-bits=all -freorder-blocks -fstack-protector
-Wall -Werror -Wextra -Werror=return-type -Wformat-overflow=2 -Wformat-signedness
-Wformat-truncation -Wformat=2 -Wlogical-op -Wmissing-declarations -Wmissing-prototypes
-Wno-enum-conversion -Wno-error=array-bounds -Wno-error=deprecated-declarations -Wno-error=extra
-Wno-error=maybe-uninitialized -Wno-error=uninitialized -Wno-error=unused-but-set-variable
-Wno-error=unused-function -Wno-error=unused-variable -Wno-format-nonliteral
-Wno-missing-field-initializers -Wno-old-style-declaration -Wno-sign-compare
-Wno-strict-prototypes -Wno-unused-parameter -Wno-write-strings -Wshadow -Wvla -Wwrite-strings
""".split())


def reviewed_flags(entry, args, arduino=False):
    """Parse the recorded invocation and return only preprocessing-safe arguments."""
    flags = []
    code = "ARDUINO_FLAGS" if arduino else "IDF_OPT"
    words = iter(args[1:])
    for word in words:
        if word in ("-c", "-MMD"):
            continue
        if word == "-o":
            output = next(words, "")
            if output.endswith((".o", ".obj")) and not output.startswith(("-", "@")):
                continue
        if word == "-D":
            word += next(words, "")
        if word == entry["file"].replace("\\", "/"):
            continue
        if word in SWITCHES or re.fullmatch(r"-D[A-Za-z_]\w*(?:=.*)?|-I.+", word):
            flags.append(word)
        elif not arduino and re.fullmatch(r"-f(?:debug|macro)-prefix-map=.+?=.*", word):
            flags.append(word)
        elif (not arduino and word.startswith("-specs=") and
              entry.get("directory") and Path(word[7:]) == Path(entry["directory"]) / "specs/picolibc.specs"):
            flags.append(word)
        else:
            if word.startswith(("-isystem", "-iquote", "-include", "-imacros", "-idirafter")):
                code = "ARDUINO_INCLUDE" if arduino else "IDF_CHECKOUT"
            elif not arduino and word.startswith("-U"):
                code = "IDF_OPTION"
            raise ValueError(f"[{code}] {entry['file']} unreviewed option or operand {word}")
    return flags


def macro_dump(compiler, flags, source, directory):
    """Use GCC's macro table and include trace without creating objects or dependency files."""
    args = [*flags, "-E", "-dM", "-H", source]
    (ROOT / "build").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as temp:
        if os.name == "nt" and len(subprocess.list2cmdline(args)) > 30000:
            # PlatformIO's include list can exceed CreateProcess's command limit.
            response = Path(temp) / "probe.rsp"
            response.write_text("\n".join('"' + f.replace("\\", "\\\\").replace('"', '\\"') + '"'
                                          for f in args), encoding="utf-8")
            args = ["@" + str(response)]
        result = subprocess.run([compiler, *args], cwd=directory, capture_output=True,
                                encoding="utf-8", errors="replace", timeout=60)
    require(result.returncode == 0, "PREPROCESS", f"{source}: {result.stderr[-1000:]}")
    return result.stdout, result.stderr


def verify_macros(jobs, config, size, package=None, tools=(), generated=()):
    """Compare the preprocessed unit with the job's pinned options and SDK settings.

    With a package, also bind every header to its inventory, the exact
    generated files or the SDK and toolchain in tools.
    """
    require(jobs, "MACRO", "no owned sources to verify")
    expected = {"__OPTIMIZE__": "1", "__OPTIMIZE_SIZE__": "1" if size else None,
                "ARDUINO_RUNNING_CORE": None, "ARDUINO_USB_MODE": None, "F_CPU": None,
                "main": None, "ONEWIRE_EEPROM_OVERDRIVE": None, "ONEWIRE_TEST_GPIO": None,
                "ONEWIRE_TEST_ADAPTER": None, "ONEWIRE_TEST_ABSENT": None}
    for key, value in config.items():
        if value is True:
            value = "1"
        elif value is False:
            value = None
        expected["CONFIG_" + key] = str(value) if value is not None else None
    if "ESP_MAIN_TASK_AFFINITY" in config:
        expected["CONFIG_ESP_MAIN_TASK_AFFINITY"] = hex(config["ESP_MAIN_TASK_AFFINITY"])
    if "IDF_TARGET" in config and not size:
        expected["CONFIG_IDF_TARGET"] = json.dumps(config["IDF_TARGET"])

    @lru_cache(maxsize=None)
    def check_header(header):
        path = header.resolve()
        require(not any(path.is_relative_to(d) for d in CHECKOUT), "CHECKOUT", path.as_posix())
        if package and path.is_relative_to(package):
            require(path.relative_to(package).as_posix() in CONSUMER_FILES, "HEADER", path.as_posix())
        elif package:
            require(path in generated or any(path.is_relative_to(d) for d in tools), "HEADER", path.as_posix())

    def check(job):
        entry, compiler, flags, defines = job
        source = entry["file"]
        directory = Path(entry["directory"])
        dump, trace = macro_dump(compiler, flags, source, directory)
        macros = dict(re.findall(r"^#define (\w+) *(.*)$", dump, re.M))
        # Some portable units never include SDK headers. Check their original
        # dump as well as the configuration found on that exact include path.
        if config and "sdkconfig.h" not in trace and "CONFIG_IDF_TARGET" not in macros:
            sdk, headers = macro_dump(compiler, [*flags, "-include", "sdkconfig.h"], source, directory)
            trace += headers
            for key, value in re.findall(r"^#define (CONFIG_\w+) *(.*)$", sdk, re.M):
                macros.setdefault(key, value)
        pins = expected.copy()
        for define in defines:
            key, eq, value = define[2:].partition("=")
            pins[key] = value if eq else "1"
        for key, value in pins.items():
            require(macros.get(key) == value, "MACRO", f"{source} {key} expected {value}, got {macros.get(key)}")
        for key in macros:
            if config and key.startswith("CONFIG_") and key[7:].startswith(TICK_OPTIONS):
                require(key in pins, "MACRO", f"{source} conflicting {key}")
        for header in re.findall(r"^\.+ (.+)$", trace, re.M):
            check_header(directory / header)

    with ThreadPoolExecutor(max_workers=3) as pool:
        list(pool.map(check, jobs))


def idf_arguments(entry, responses):
    """Expand only the generated IDF toolchain files, in argument order."""
    flags = []
    for arg in compiler_arguments(entry["command"]):
        if not arg.startswith("@"):
            flags.append(arg)
            continue
        detail = f"{entry['file']} response file {arg}"
        require(entry.get("directory"), "OPT", detail)
        build = Path(entry["directory"])
        path = build / arg[1:]
        if path not in responses:
            require(path.parent == build / "toolchain" and path.name in ("asmflags", "cflags", "cxxflags")
                    and path.is_file() and path.resolve().parent == build.resolve() / "toolchain", "OPT", detail)
            # GCC reads these files itself, including quotes and escaped whitespace.
            options = shlex.split(path.read_text(encoding="utf-8"))
            require(not any(f.startswith("@") for f in options), "OPT", detail)
            responses[path] = options
        flags.extend(responses[path])
    return flags


def providers(entries, link, root, mode, config=None, sdk=None, toolchain=None, build=None):
    """Bind every source, header and linked object to the package, client, SDK or the exact build outputs."""
    jobs = []
    config = config or {}
    tools = [path for path in (sdk, toolchain) if path]
    # The compile record names its own directory. Trust only the build under review.
    build = build and build.resolve()
    linker = f"project_elf_src_{config.get('IDF_TARGET')}.c"
    generated = (build / linker, build / "x509_crt_bundle.S") if build else ()
    custom = mode == "custom"
    gpio = mode in ("example", "optin", "custom")
    core = mode != "absent"
    sources = {}
    if core:
        sources.update({name: root / "src" / (name + ".cpp") for name in CORE})
    if gpio:
        sources.update({name: root / "backends/esp32/idf" / (name + ".cpp") for name in ADAPTER})
    client = root.parent / "idf_client"
    if mode == "example":
        sources.update({name: root / "examples/common" / (name + ".cpp")
                        for name in CONSOLE})
        sources["main"] = root / "examples/esp_idf/main/main.cpp"
    else:
        sources.update(main=client / "main/main.cpp", entry=client / "main/entry.cpp")
        if mode == "shared":
            sources["adapter"] = client / "adapter/adapter.cpp"
    seen = collections.Counter()
    checked = set()
    responses = {}
    for entry in entries:
        path = Path(entry["file"]).resolve()
        name = path.stem
        require(not build or Path(entry["directory"]).resolve() == build, "DIRECTORY", path)
        args = idf_arguments(entry, responses)
        flags = reviewed_flags(entry, args)
        if sources.get(name) != path:
            # Everything else belongs to the pinned SDK or is generated by it.
            require(path in generated or sdk and path.is_relative_to(sdk), "SOURCE", path)
        else:
            # GCC applies the last optimization level on the command line.
            levels = [flag for flag in flags if flag.startswith("-O")]
            require(levels and levels[-1] == "-O2", "OPT", path)
            defines = []
            require(not any(f.startswith("-DCONFIG_") for f in flags), "OPTION", path)
            if custom:
                options = [f for f in flags if re.match(r"-[DU]ONEWIRE_EEPROM_OVERDRIVE\b", f)]
                require(options == ["-DONEWIRE_EEPROM_OVERDRIVE=0"], "OPTION", path)
                defines.extend(options)
            if mode != "example" and name in ("main", "entry"):
                expected = {"shared": "ADAPTER", "absent": "ABSENT", "optin": "GPIO", "custom": "GPIO"}.get(mode)
                options = [f for f in flags if f.startswith(("-DONEWIRE_TEST_", "-UONEWIRE_TEST_"))]
                require(options == (["-DONEWIRE_TEST_" + expected] if expected else []), "OPTION", path)
                aliases = [f for f in flags if re.match(r"-[DU]main\b", f)]
                require(aliases == (["-Dmain=consumer"] if name == "main" else []), "OPTION", path)
                defines.extend(options + aliases)
            jobs.append((entry, args[0], flags, defines))
            seen[name] += 1
        for directory in CHECKOUT:
            prefix = directory.as_posix()
            require(not any(prefix in f for f in flags), "CHECKOUT", path)
        for include in (f[2:] for f in flags if f.startswith("-I")):
            require(include and not include.startswith("-") and entry.get("directory"), "CHECKOUT", path)
            candidate = Path(entry["directory"]) / include
            if candidate not in checked:
                resolved = candidate.resolve()
                require(not any(resolved.is_relative_to(d) for d in CHECKOUT), "CHECKOUT", path)
                checked.add(candidate)
    for name in sources:
        require(seen[name] == 1, "COUNT", f"{name}.cpp x {seen[name]}")
    # A link group can load the same archive repeatedly. Keep its full
    # path so a second provider with the same basename cannot hide in it.
    link = link.replace("\\", "/")
    loaded = set(re.findall(r"^LOAD +(.+\.a)\s*$", link, re.M))
    members = set(re.findall(r"(?<!\S)(\S+\.a)\(([^()\s]+)\)", link))
    for component, names in (("OneWireEEPROM", CORE if core and not custom else []),
                             ("idf", ADAPTER if gpio and not custom else []),
                             ("board_memory", CORE + ADAPTER if custom else []),
                             ("adapter", ["adapter"] if mode == "shared" else []),
                             ("main", ["main", *(CONSOLE if mode == "example" else ["entry"])])):
        library = f"lib{component}.a"
        expected = f"esp-idf/{component}/{library}"
        paths = {path for path in loaded if path.rsplit("/", 1)[-1] == library}
        require(paths == ({expected} if names else set()), "MAP", f"{component} loads: {sorted(paths)}")
        for name in names:
            member = (expected, f"{name}.cpp.obj")
            require(member in members, "MAP", f"{component} missing {name}.cpp")
            members.remove(member)
    for path, member in sorted(members):
        # An archive member can carry a directory. Its object name still counts.
        require(member.rsplit("/", 1)[-1].split(".")[0] not in
                [*CORE, *ADAPTER, *CONSOLE, "adapter", "main", "entry"], "MAP", f"unexpected {path}({member})")
    # The linker source is the only object outside an archive.
    app = "owe_console" if mode == "example" else "owe_client"
    for path in sorted(set(re.findall(r"^LOAD +(\S.*\.o(?:bj)?)\s*$", link, re.M))):
        require(path == f"CMakeFiles/{app}.elf.dir/{linker}.obj" or
                any(Path(path).resolve().is_relative_to(d) for d in tools), "MAP", f"unexpected object {path}")
    for path in sorted(loaded):
        require(re.fullmatch(r"esp-idf/(?:[\w-]+/)+lib[\w-]+\.a", path) or
                any(Path(path).resolve().is_relative_to(d) for d in tools), "MAP", f"unexpected archive {path}")
    verify_macros(jobs, config, False, root, tools, (build / "config/sdkconfig.h",) if build else ())
    return gpio


def inspect_transport(obj, xtensa):
    # The direct client can discard unused wire code at link time. Check
    # the compiled core itself on each ABI, before section garbage collection.
    arch = "xtensa" if xtensa else "riscv:rv32"
    require(f"architecture: {arch}," in obj, "ISA", f"Transport.cpp expected {arch}")
    require(re.search(r"^[0-9a-f]+\s+g\s+F\s+\.text\S*\s+[0-9a-f]+\s+"
                      r"onewireeeprom::TransportCall::command\(", obj, re.M),
            "SYMBOL", "TransportCall::command in Transport.cpp")


def inspect_example(symbols, hook="configureBoard"):
    # A local helper such as poweredBit's lambda cannot stand in for its
    # public entry point. The distributed app must retain the weak hook.
    functions = set(re.findall(r"^\w+\s+([gw])\s+F\s+\S+\s+\w+\s+onewireeeprom::([\w:]+)\(",
                               symbols, re.M))
    require(("w", "example::" + hook) in functions, "SYMBOL", "weak " + hook)
    for name in ("Bus::search", "Bus::checkTarget", "Driver::runRead", "Driver::runWrite",
                 "TransportCall::poweredBit", "idf::Master::end", "idf::Master::connector",
                 "example::Console::feed", "example::Console::drain", "example::Console::poll",
                 "example::findCommand", "example::stepJob", "example::emitResult"):
        require(("g", name) in functions, "SYMBOL", name)


def inspect_gpio(obj, relocs, symbols, instructions, pm, xtensa):
    # No external helper or data dependency in the cycle window. The only
    # non-local relocation allowed is the SDK's absolute GPIO register block.
    require(re.search(r"\bF\s+\.iram1\.\d+\s+\w+\s+owe_gpio_window$", obj, re.M),
            "OBJECT", "owe_gpio_window")
    require(re.search(r"\bF\s+\.iram0\.text\s+\w+\s+owe_gpio_window$", symbols, re.M),
            "SECTION", "owe_gpio_window")
    area = ""
    call = r"R_XTENSA_ASM_EXPAND" if xtensa else r"R_RISCV_CALL(?:_PLT)?"
    references = collections.defaultdict(list)
    require("RELOCATION RECORDS FOR [.iram1." in relocs, "RELOCS", "owe_gpio_window")
    for line in relocs.splitlines():
        if line.startswith("RELOCATION RECORDS"):
            area = line.split("[")[1].split("]")[0]
        match = re.match(r"^[0-9a-f]+\s+" + call + r"\s+(\w+)", line)
        if match:
            references[area].append(match[1])
        if area.startswith(".iram1.") and re.match(r"^[0-9a-f]+\s+R_", line):
            ref = line.split()[2].split("+")[0]
            local = ref.startswith(".iram1.") or ref in ("GPIO", "*ABS*")
            if not xtensa and ref.startswith(".L"):
                local = bool(re.search(r"\.iram1\.\d+\s+\w+\s+" + re.escape(ref) + "$", obj, re.M))
            require(local, "DATA", ref)
    require("<owe_gpio_window>:" in instructions and
            not re.search(r"\s(?:call\w*|jalr?|j[r])\s", instructions), "CALLEE", "owe_gpio_window")
    require(re.search(r"ccount" if xtensa else r"(?:rdcycle|mcycle|cycle)", instructions),
            "CYCLE", "counter missing")
    # A mask or restore in a different function cannot protect the pulse.
    # The RISC-V compiler can place a branch back to the window after ret.
    callers = [area for area, names in references.items() if "owe_gpio_window" in names]
    require(len(callers) == 1, "CALLEE", "expected one caller of owe_gpio_window")
    pulse = references[callers[0]]
    index = pulse.index("owe_gpio_window")
    restore = "_xtos_set_intlevel" if xtensa else "vPortClearInterruptMaskFromISR"
    require(pulse.count("owe_gpio_window") == 1 and pulse.count(restore) == 1 and
            pulse[index + 1:index + 2] == [restore],
            "MASK", f"expected {restore} after owe_gpio_window")
    if xtensa:
        body = obj.partition(f"Disassembly of section {callers[0]}:")[2].split("Disassembly of section ", 1)[0]
        window = re.search(r"\bR_XTENSA_ASM_EXPAND\s+owe_gpio_window\b", body)
        levels = re.findall(r"\brsil\s+\w+,\s*(\d+)", body)
        require(window and set(levels) == {"3"} and re.search(r"\brsil\b", body[:window.start()]),
                "MASK", "Xtensa interrupt level before window")
        section = re.search(r"\.iram0\.text\s+([0-9a-f]+)\s+([0-9a-f]+)", symbols)
        require(section, "IRAM", "missing IRAM extent")
        size, start = (int(value, 16) for value in section.groups())
        for address in re.findall(r"\bl32r\s+\w+,\s*([0-9a-f]+)", instructions):
            require(start <= int(address, 16) < start + size, "LITERAL", address)
    else:
        for name in ("xPortSetInterruptMaskFromISR", "vPortClearInterruptMaskFromISR"):
            require(name in pulse and re.search(r"\bF\s+\.iram0\.text\s+\w+\s+" + name + "$", symbols, re.M),
                    "MASK", name)
        require("xPortSetInterruptMaskFromISR" in pulse[:index], "MASK", "RISC-V mask before window")
    calls = {name for names in references.values() for name in names}
    for name in ("esp_pm_lock_acquire", "esp_pm_lock_release"):
        require((name in obj) == pm and (name in calls) == pm and (not pm or name in symbols), "PM", name)
    for name in ("esp_intr_alloc", "gpio_install_isr_service", "rmt_new_", "xQueue", "xSemaphore"):
        require(name not in obj, "ISR", name)


def size_record(headers):
    sizes = dict.fromkeys(("text", "rodata", "data", "bss"), 0)
    # Match the actual allocated sections. Exclude alignment holes,
    # noinit, reserved RTC ranges and dummy address-space mappings.
    for name, count, flags in re.findall(r"^\s*\d+ +(\S+) +([0-9a-f]+) +[^\n]+\n +([^\n]+)", headers, re.M):
        if "ALLOC" not in flags or re.search(r"dummy|noinit|reserved|text_end|heap_start", name):
            continue
        if "CONTENTS" not in flags:
            if not name.endswith(".bss"):
                continue
            category = "bss"
        else:
            category = "text" if "CODE" in flags else "rodata" if "READONLY" in flags or "rodata" in name else "data"
        sizes[category] += int(count, 16)
    require(all(sizes.values()), "SIZE", sizes)
    return sizes


def inspect(build, root, sdk, target, pm, mode, idf, log_name="log"):
    meta = json.loads(read(build / "project_description.json"))
    version = json.loads(read(root / "library.json"))["version"]
    require(meta["target"] == target and meta["project_version"] == version and
            Path(meta["idf_path"]).resolve() == idf, "PROJECT", build)
    cfg = configuration(json.loads(read(build / "config/sdkconfig.json")), target, pm)
    log = read(build / log_name)
    ignored = re.search(r"^.*(?:unknown kconfig|not visible|unrecognized (?:symbol|option)|"
                        r"unknown symbol|ignored assignment).*$", log, re.I | re.M)
    require(not ignored, "CONFIG", ignored[0] if ignored else "")
    elf = build / meta["app_elf"]
    binary = build / meta["app_bin"]
    link = elf.with_suffix(".map")
    commands = json.loads(read(build / "compile_commands.json"))
    xtensa = target in ("esp32s2", "esp32s3")
    prefix = f"xtensa-{target}-elf-" if xtensa else "riscv32-esp-elf-"
    compiler = shutil.which(prefix + "g++")
    require(compiler, "COMPILER", target)
    gpio = providers(commands, read(link), root, mode, cfg, idf, Path(compiler).resolve().parents[1], build)
    dump = prefix + "objdump"
    if not xtensa:
        # Select the actual ISA. The Windows generic dispatcher launches
        # another copy of readelf, which is not available in all build hosts.
        attributes = capture(prefix + "readelf", "-A", elf)
        isa = re.search(r"xespv2p[12]", attributes)
        require(isa, "ISA", target)
        dump = shutil.which(dump + "-" + isa[0]) or dump
    symbols = capture(dump, "-htC", elf)
    (build / "symbols.txt").write_text(symbols, encoding="utf-8")
    selected = mode != "absent"
    for name in ("compiledPart", "sourceRevision", "version"):
        count = symbols.count("onewireeeprom::" + name + "(")
        require(count == int(selected), "SYMBOL", f"{name} x {count}")
    require(("onewireeeprom::idf::" in symbols) == gpio, "SYMBOL", "GPIO backend")
    revision = re.search(r'SOURCE_REVISION\[\] = "(\w+)"', read(root / "include/OneWireEEPROM/SourceRevision.h"))[1]
    if selected:
        require(revision.encode() + b"\0" in binary.read_bytes(), "REVISION", revision)
    if mode == "direct":
        objects = list((build / "esp-idf").rglob("Transport.cpp.obj"))
        require(len(objects) == 1, "OBJECT", f"Transport.cpp: {objects}")
        transport = capture(dump, "-ftC", objects[0])
        (build / "transport.txt").write_text(transport, encoding="utf-8")
        inspect_transport(transport, xtensa)
    if mode == "example":
        inspect_example(symbols)
    if gpio:
        for name in ("Master::begin", "Master::acquire", "Master::unlock", "Master::quarantine",
                     "Master::reset", "Master::write", "Master::read", "Master::recover", "Master::wait",
                     "Master::arm", "Master::disarm", "Master::finalSlot", "Master::complete", "gpioPlatform"):
            require(f"onewireeeprom::idf::{name}(" in symbols, "SYMBOL", name)
        objects = list((build / "esp-idf").rglob("Gpio.cpp.obj"))
        require(len(objects) == 1, "OBJECT", objects)
        obj = capture(dump, "-tdr", "--special-syms", objects[0])
        relocs = capture(dump, "-r", objects[0])
        window = capture(dump, "-d", "--disassemble=owe_gpio_window", elf)
        (build / "gpio.txt").write_text(obj + relocs + window, encoding="utf-8")
        inspect_gpio(obj, relocs, symbols, window, pm, xtensa)
    record = dict(target=target, mode=mode, sdk=PINS[sdk], revision=revision, configuration=cfg,
                  objdump=Path(dump).name, version=version,
                  compiler=capture(prefix + "g++", "--version").splitlines()[0],
                  profiles=[1, 2, 3, 4] if selected else [], size=size_record(symbols),
                  image_bytes=binary.stat().st_size,
                  sha256={p.name: digest(p) for p in (elf, link, binary, Path(meta["config_file"]))})
    (build / "record.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    print("PASS", sdk, target, mode, "pm" if pm else "default", record["image_bytes"], digest(binary))
    return digest(binary)


def client_project(directory):
    # Several configurations reuse this project. Check the actual copies
    # before CMake sees them, including the independent stage 29 consumers.
    template = ROOT / "tests/idf_client"
    source = directory / "idf_client"
    inputs = {path.relative_to(template): path for path in template.rglob("*") if path.is_file()}
    for name in ("main", "adapter"):
        packed = directory / (name + ".cpp")
        require(packed.is_file() and packed.read_bytes() == (ROOT / "tests/package_client" / packed.name).read_bytes(),
                "CLIENT", packed)
        inputs[Path(name) / packed.name] = packed
    create = not source.exists()
    for relative, original in inputs.items():
        path = source / relative
        if create:
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(original, path)
        require(path.is_file() and path.read_bytes() == original.read_bytes(), "CLIENT", path)
    return source


def build_app(root, output, target, pm, mode, generator):
    example = root / "examples/esp_idf"
    source = example
    options = []
    if os.name == "nt" and target in ("esp32p4", "esp32s31"):
        # Both pinned default configurations use PIE 2.2. The generic
        # Windows dispatcher can fail to start readelf during the link.
        dump = shutil.which("riscv32-esp-elf-objdump-xespv2p2")
        require(dump, "ISA", target)
        options.append("-DCMAKE_OBJDUMP:FILEPATH=" + Path(dump).as_posix())
    if mode != "example":
        source = client_project(root.parent)
        options.append("-DMODE=" + mode)
    output.mkdir(parents=True)
    defaults = (example / "sdkconfig.defaults").as_posix()
    if pm:
        (output / "pm").write_text("CONFIG_PM_ENABLE=y\n", encoding="ascii")
        defaults += ";" + (output / "pm").as_posix()
    with (output / "log").open("w", encoding="utf-8") as log:
        for command in (["cmake", "-G", generator, "-S", source, "-B", output, "-DIDF_TARGET=" + target,
                         "-DPYTHON=" + sys.executable, "-DSDKCONFIG=" + (output / "sdkconfig").as_posix(),
                         "-DSDKCONFIG_DEFAULTS=" + defaults, "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON", *options],
                        ["cmake", "--build", output, "--target", "app", "--parallel", "4"]):
            # Never start inside the library. Its relative paths would
            # resolve there and hide a component that no other project can load.
            subprocess.run(command, check=True, stdout=log, stderr=subprocess.STDOUT, cwd=output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--target", choices=CLOCKS, required=True)
    parser.add_argument("--sdk", choices=PINS, required=True)
    parser.add_argument("--generator", default="Ninja")
    parser.add_argument("--candidate")
    args = parser.parse_args()
    os.environ.update(IDF_COMPONENT_MANAGER="0", IDF_SKIP_CHECK_SUBMODULES="1")
    idf = verify_sdk(args.sdk, args.target)
    root = args.archive.resolve() / "client/OneWireEEPROM"
    if args.candidate:
        identity = json.loads(read(args.archive / "archive-identity.json"))
        require(identity["candidate"] == args.candidate, "CANDIDATE", args.candidate)
        check_extracted_candidate(args.archive, verify_candidate(ROOT, args.candidate), args.candidate)
    out = args.out.resolve()

    def run(name, pm=False, mode="example"):
        build_app(root, out / name, args.target, pm, mode, args.generator)
        return inspect(out / name, root, args.sdk, args.target, pm, mode, idf)

    for label, pm in (("default", False), ("pm", True)):
        require(run(label, pm) == run(label + "-repeat", pm), "REPRODUCE", label)
    for mode in CLIENTS if args.target == "esp32s3" else ("direct", "optin"):
        run(mode, mode=mode)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        sys.exit(f"ERROR: {error}")
