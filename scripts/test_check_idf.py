#!/usr/bin/env python3
"""Offline negative controls for the ESP-IDF artifact checks."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import unittest
from unittest.mock import patch

from check_idf import (ADAPTER, CORE, ROOT, client_project, configuration, inspect_example, inspect_gpio,
                       inspect_transport, providers, size_record, verify_macros)
from check_promptset import workspace
from check_package import (CONSUMER_FILES, REVISION, SUPPORT_FILES, SUPPORT_IDENTITY,
                           check_extracted_candidate, copy_members, render_revision)

DRIFT = ("--optimize=0", "-Xassembler -Os", "-Xassembler -O2", "-Wp,-Umain", "-Wp,-Dmain=other",
         "-Wp,-I../checkout", "-Xpreprocessor -Umain", "--include-directory=../checkout",
         "--define-macro main=other", "--undefine-macro=main")


def archive(component, sources):
    path = f"esp-idf/{component}/lib{component}.a"
    return f"LOAD {path}\n" + "".join(f"{path}({name}.cpp.obj)\n" for name in sources)


def client(root, option=""):
    project = root.parent / "idf_client"
    return [dict(file=str(project / "main/main.cpp"), command=f"g++ -O2 -Dmain=consumer {option}"),
            dict(file=str(project / "main/entry.cpp"), command=f"g++ -O2 {option}")]


class Artifacts(unittest.TestCase):
    def test_extracted_inventory(self):
        candidate = "1" * 40
        names = (CONSUMER_FILES | SUPPORT_FILES) - {SUPPORT_IDENTITY}
        reviewed = {name: (ROOT / name).read_bytes() for name in names}
        with workspace(ROOT) as output:
            core = output / "client/OneWireEEPROM"
            support = output / "TestSupport"
            copy_members(ROOT, core, CONSUMER_FILES)
            copy_members(ROOT, support, SUPPORT_FILES - {SUPPORT_IDENTITY})
            (core / REVISION).write_bytes(render_revision(candidate).encode("ascii"))
            version = json.loads(reviewed["library.json"])["version"]
            (support / SUPPORT_IDENTITY).write_bytes(
                (f'set(onewire_test_version "{version}")\n'
                 f'set(onewire_test_revision "{candidate}")\n').encode("ascii"))
            check_extracted_candidate(output, reviewed.copy(), candidate)
            for path in (core / "src/OneWireEEPROM/Version.h", support / "tests/support/Version.h"):
                with self.subTest(path=path):
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(reviewed["include/OneWireEEPROM/Version.h"].replace(
                        version.encode("ascii"), b"0.0.4"))
                    with self.assertRaisesRegex(ValueError, "SOURCE_INPUT.*Version.h"):
                        check_extracted_candidate(output, reviewed.copy(), candidate)
                    path.unlink()
                    if path.is_relative_to(core):
                        path.parent.rmdir()

    @unittest.skipUnless(shutil.which("g++"), "host GCC required")
    def test_driver_options(self):
        # Show why scanning raw words cannot establish the effective macros.
        with workspace(ROOT) as build:
            (build / "probe.h").write_text("#define FROM_HEADER 1\n", encoding="ascii")

            def dump(*flags, source=""):
                return subprocess.check_output(["g++", "-E", "-dM", "-x", "c++", "-DF_CPU=1", *flags, "-"],
                                               input=source, cwd=build, text=True, timeout=30)

            self.assertIn("#define __OPTIMIZE_SIZE__ 1", dump("-Os"))
            for args in (("-Os", "--optimize=0"), ("-Xassembler", "-Os")):
                self.assertNotIn("#define __OPTIMIZE__", dump(*args))
            for args in (("-Wp,-UF_CPU",), ("-Xpreprocessor", "-UF_CPU"), ("--undefine-macro=F_CPU",)):
                self.assertNotIn("#define F_CPU", dump(*args))
            for args in (("-Wp,-Dmain=other",), ("--define-macro", "main=other")):
                self.assertIn("#define main other", dump(*args))
            for flag in ("-Wp,-I.", "--include-directory=."):
                self.assertIn("#define FROM_HEADER 1", dump(flag, source="#include <probe.h>\n"))
            self.assertNotIn("#define CONFIG_X", dump(source="#define CONFIG_X 1\n#undef/**/CONFIG_X\n"))

    def test_config(self):
        cfg = dict(IDF_TARGET="esp32s3", PM_ENABLE=True, APP_REPRODUCIBLE_BUILD=True,
                   ESP_DEFAULT_CPU_FREQ_MHZ=160, FREERTOS_HZ=1000, ESP_MAIN_TASK_STACK_SIZE=16384,
                   COMPILER_OPTIMIZATION_PERF=True, GPIO_CTRL_FUNC_IN_IRAM=True,
                   ESP_TIMER_INTERRUPT_LEVEL=1, ESP_CONSOLE_UART_DEFAULT=True, LOG_DEFAULT_LEVEL_NONE=True,
                   ESP_TIMER_IN_IRAM=True, ESP_CONSOLE_UART_NUM=0, ESP_CONSOLE_SECONDARY_NONE=True,
                   ESP_MAIN_TASK_AFFINITY=0, ESP_MAIN_TASK_AFFINITY_CPU0=True,
                   FREERTOS_SYSTICK_USES_SYSTIMER=True, FREERTOS_CORETIMER_SYSTIMER_LVL1=True)
        configuration(cfg, "esp32s3", True)
        for key in cfg:
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "IDF_CONFIG.*" + key):
                configuration({**cfg, key: None}, "esp32s3", True)
        p4 = dict(cfg, IDF_TARGET="esp32p4", ESP_DEFAULT_CPU_FREQ_MHZ=400,
                  HAL_GPIO_USE_ROM_IMPL=False, SOC_INT_CLIC_SUPPORTED=True, ESP32P4_SELECTS_REV_LESS_V3=False)
        configuration(p4, "esp32p4", True)
        s2 = dict(cfg, IDF_TARGET="esp32s2", FREERTOS_SYSTICK_USES_CCOUNT=True, FREERTOS_CORETIMER_0=True)
        for key in ("ESP_CONSOLE_SECONDARY_NONE", "FREERTOS_SYSTICK_USES_SYSTIMER",
                    "FREERTOS_CORETIMER_SYSTIMER_LVL1"):
            del s2[key]
        configuration(s2, "esp32s2", True)
        s31 = dict(cfg, IDF_TARGET="esp32s31", ESP_DEFAULT_CPU_FREQ_MHZ=320,
                   HAL_GPIO_USE_ROM_IMPL=False, SOC_INT_CLIC_SUPPORTED=True)
        for values, key in ((cfg, "FREERTOS_CORETIMER_SYSTIMER_LVL3"), (s31, "FREERTOS_CORETIMER_SYSTIMER_LVL3"),
                            (p4, "FREERTOS_CORETIMER_SYSTIMER_LVL3"), (s2, "FREERTOS_CORETIMER_1")):
            configuration({**values, key: False}, values["IDF_TARGET"], True)
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "IDF_CONFIG"):
                configuration({**values, key: True}, values["IDF_TARGET"], True)
        for key in ("FREERTOS_SYSTICK_USES_CCOUNT", "FREERTOS_CORETIMER_0"):
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "IDF_CONFIG.*" + key):
                configuration({**s2, key: False}, "esp32s2", True)
        for key in ("HAL_GPIO_USE_ROM_IMPL", "SOC_INT_CLIC_SUPPORTED", "ESP32P4_SELECTS_REV_LESS_V3"):
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "IDF_CONFIG.*" + key):
                configuration({**p4, key: not p4[key]}, "esp32p4", True)

    @unittest.skipUnless(shutil.which("g++"), "host GCC required")
    def test_effective_macros(self):
        with self.assertRaisesRegex(ValueError, "IDF_MACRO.*no owned sources"):
            verify_macros([], {}, False)
        with workspace(ROOT) as build:
            root = build / "OneWireEEPROM"
            sources = client(root, "-DONEWIRE_TEST_ABSENT")
            sdk = build / "sdk"
            for entry in sources:
                path = Path(entry["file"])
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text('#include "sdkconfig.h"\n', encoding="utf-8")
                entry.update(directory=str(build), command=entry["command"] +
                             f' "-I{build.as_posix()}/config" -MMD -o {path.stem}.obj -c "{path.as_posix()}"')
            header = build / "config/sdkconfig.h"
            header.parent.mkdir()
            original = "#define CONFIG_FREERTOS_HZ 1000\n"
            header.write_text(original, encoding="utf-8")

            def check():
                providers(sources, archive("main", ["main", "entry"]), root, "absent",
                          {"FREERTOS_HZ": 1000}, sdk, build=build)

            check()
            # Only packed library headers, the SDK and the generated settings may enter an owned unit.
            for name, valid in (("sdk/gpio.h", True), ("OneWireEEPROM/include/OneWireEEPROM/Version.h", True),
                                ("OneWireEEPROM/src/OneWireEEPROM/Version.h", False),
                                ("config/OneWireEEPROM/Version.h", False),
                                ("outside/OneWireEEPROM/Version.h", False), ("sdkconfig.h", False)):
                path = build / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("#pragma once\n", encoding="utf-8")
                header.write_text(original + f'#include "{path.as_posix()}"\n', encoding="utf-8")
                with self.subTest(path=name):
                    if valid:
                        check()
                    else:
                        with self.assertRaisesRegex(ValueError, "IDF_HEADER.*" + path.as_posix()):
                            check()
            # A record cannot move its own directory to approve another configuration.
            other = build / "outside"
            header.write_text(original, encoding="utf-8")
            sources[0]["directory"] = str(other)
            with self.assertRaisesRegex(ValueError, "IDF_DIRECTORY.*main.cpp"):
                check()
            sources[0]["directory"] = str(build)
            check()
            for key in ("__OPTIMIZE__", "ONEWIRE_TEST_ABSENT", "main", "CONFIG_FREERTOS_HZ"):
                header.write_text(original + f"#undef/**/{key}\n", encoding="utf-8")
                with self.subTest(key=key), self.assertRaisesRegex(ValueError, "MACRO.*" + key):
                    check()
            for header_path in ("include/OneWireEEPROM/Status.h", "tests/support/IdfRegisters.h"):
                checkout = (ROOT / header_path).as_posix()
                header.write_text(original + f'#include "{checkout}"\n', encoding="utf-8")
                with self.subTest(path=header_path), self.assertRaisesRegex(ValueError, "CHECKOUT.*" + header_path):
                    check()
            self.assertFalse(list(build.rglob("*.obj")) + list(build.rglob("*.d")))

    @patch("check_idf.verify_macros")  # Synthetic compile and link records.
    def test_provider(self, verify):
        root = Path("build/fixture/OneWireEEPROM").resolve()
        sources = client(root, "-DONEWIRE_TEST_GPIO")
        for name in CORE + ADAPTER:
            path = root / ("src" if name in CORE else "backends/esp32/idf") / (name + ".cpp")
            sources.append(dict(file=str(path), command="g++ -O2"))
        main = archive("main", ["main", "entry"])
        link = archive("OneWireEEPROM", CORE) + archive("idf", ADAPTER) + main
        self.assertTrue(providers(sources, link, root, "optin"))
        self.assertEqual(len(verify.call_args.args[0]), len(sources))
        self.assertEqual(verify.call_args.args[3], root)
        # The SDK and the files it generates are the only other inputs.
        sdk = root.parent / "sdk"
        build = root.parent / "output"
        others = [dict(file=str(path), directory=str(build), command="gcc -O2") for path in
                  (sdk / "main.c", build / "project_elf_src_esp32s3.c", build / "x509_crt_bundle.S")]
        script = "CMakeFiles/owe_client.elf.dir/project_elf_src_esp32s3.c.obj"
        library = (f"LOAD {script}\nLOAD {sdk.as_posix()}/libphy.a\n"
                   "LOAD esp-idf/mbedtls/mbedtls/library/libmbedtls.a\n")
        placed = [dict(entry, directory=str(build)) for entry in sources]

        def check(entries=(), extra="", target="esp32s3"):
            return providers([*placed, *others, *entries], link + library + extra, root, "optin",
                             {"IDF_TARGET": target}, sdk, build=build)

        self.assertTrue(check())
        self.assertEqual(len(verify.call_args.args[0]), len(sources))
        self.assertEqual(verify.call_args.args[5], (build.resolve() / "config/sdkconfig.h",))
        # Generated names count only in the reviewed build and for its target.
        for path in (build / "project_elf_src_esp32unknown.c", build / "project_elf_src_esp32s2.c",
                     build / "sub/x509_crt_bundle.S"):
            with self.subTest(path=path), self.assertRaisesRegex(ValueError, "IDF_SOURCE.*" + path.name):
                check([dict(others[0], file=str(path))])
        with self.assertRaisesRegex(ValueError, "IDF_SOURCE.*project_elf_src_esp32s3"):
            check(target="esp32s2")
        for path in ("project_elf_src_esp32s3.c", "x509_crt_bundle.S"):
            moved = root.parent / "unrelated" / path
            with self.subTest(path=moved), self.assertRaisesRegex(ValueError, "IDF_DIRECTORY.*" + path):
                check([dict(others[0], file=str(moved), directory=str(moved.parent))])
        for extra, name in (("LOAD outside/Master.cpp.obj\n", "outside/Master.cpp.obj"),
                            ("LOAD outside/other.o\n", "outside/other.o"),
                            (f"LOAD {script.replace('s3', 's2')}\n", "esp32s2"),
                            (archive("other", ["src/Master"]), "src/Master.cpp.obj"),
                            (archive("other", ["Master"]).replace(".cpp", ".cc"), "Master.cc.obj")):
            with self.subTest(extra=extra), self.assertRaisesRegex(ValueError, "IDF_MAP.*" + name):
                check(extra=extra)
        for path in (root.parent / "outside/Console.cpp", root.parent / "outside/extra.c", build / "Console.cpp",
                     root / "examples/common/Console.cpp", sdk.parent / "sdk2/main.c"):
            with self.subTest(path=path), self.assertRaisesRegex(ValueError, "IDF_SOURCE.*" + path.name):
                providers([*sources, dict(others[0], file=str(path))], link, root, "optin", sdk=sdk)
        for component in ("OneWireEEPROM", "idf", "main"):
            path = f"esp-idf/{component}/lib{component}.a"
            for moved in (f"outside/lib{component}.a", (sdk / path).as_posix()):
                with self.subTest(path=moved), self.assertRaisesRegex(ValueError, "IDF_MAP.*" + moved):
                    providers(sources, link.replace(path, moved), root, "optin", sdk=sdk)
        for path in ("outside/libextra.a", "esp-idf/../libextra.a"):
            with self.subTest(path=path), self.assertRaisesRegex(ValueError, "IDF_MAP.*" + path):
                providers(sources, link + f"LOAD {path}\n", root, "optin", sdk=sdk)
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*libphy.*Console.cpp"):
            providers(sources, link + library + "libphy.a(Console.cpp.obj)\n", root, "optin", sdk=sdk)
        invalid = ["-O0", "-O", '"-O"', "@late.rsp", '"@late.rsp"']
        invalid.extend(DRIFT)
        if os.name == "nt":
            invalid.append(r"-Iinclude\ -O0")
        for flag in invalid:
            with self.subTest(flag=flag), self.assertRaisesRegex(ValueError, "IDF_OPT.*Gpio.cpp"):
                providers(sources[:-1] + [dict(sources[-1], command=f"g++ -O2 {flag}")], link, root, "optin")
        for flag in ('"-Umain"', '"-Dmain=other"', '"-UONEWIRE_TEST_GPIO"', '"-DONEWIRE_TEST_ABSENT"'):
            bad = dict(sources[0], command=sources[0]["command"] + " " + flag)
            with self.subTest(flag=flag), self.assertRaisesRegex(ValueError, "IDF_OPTION.*main.cpp"):
                providers([bad, *sources[1:]], link, root, "optin")
        for flag in ('"-I../../include"', '"-isystem" "../../src"', '"-include" ../../backends/file.h'):
            bad = dict(sources[0], directory=str(root.parent), command=sources[0]["command"] + " " + flag)
            with self.subTest(flag=flag), self.assertRaisesRegex(ValueError, "IDF_CHECKOUT.*main.cpp"):
                providers([bad, *sources[1:]], link, root, "optin")
        self.assertTrue(providers(sources, (link + link).replace("/", "\\"), root, "optin"))
        absent = client(root, "-DONEWIRE_TEST_ABSENT")
        self.assertFalse(providers(absent, main, root, "absent"))
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*main"):
            providers(absent, "", root, "absent")
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*OneWireEEPROM"):
            providers(absent, link, root, "absent")
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*libOther.*Gpio.cpp"):
            providers(sources, link + "\nlibOther.a(Gpio.cpp.obj)", root, "optin")
        for component in ("OneWireEEPROM", "idf"):
            with self.subTest(component=component), self.assertRaisesRegex(ValueError, "IDF_MAP.*" + component):
                providers(sources, link + f"LOAD other/lib{component}.a\n", root, "optin")
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*second/libidf.*Master.cpp"):
            providers(sources, link + "second/libidf.a(Master.cpp.obj)", root, "optin")
        with self.assertRaisesRegex(ValueError, r"IDF_MAP.*libOther.*Transport\.cpp\.o\)"):
            providers(sources, link + "extra/libOther.a(Transport.cpp.o)", root, "optin")
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*idf"):
            providers(absent, "LOAD extra/libidf.a\n", root, "absent")
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*adapter"):
            providers(absent, "LOAD extra/libadapter.a\n", root, "absent")
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*Gpio.cpp"):
            providers(sources[:-1], link, root, "optin")
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*Bus.cpp"):
            duplicate = dict(file=str(root / "src/Bus.cpp"), command="g++ -O2")
            providers(sources + [duplicate], link, root, "optin")
        with self.assertRaisesRegex(ValueError, "IDF_SOURCE.*Bus.cpp"):
            providers([dict(file="src/Bus.cpp", command="g++ -O2")], link, root, "optin")

    def test_reused_client(self):
        with workspace(ROOT) as directory:
            for name in ("main.cpp", "adapter.cpp"):
                shutil.copyfile(ROOT / "tests/package_client" / name, directory / name)
            source = client_project(directory)
            self.assertEqual(source, client_project(directory))
            for path in (source / "main/main.cpp", source / "main/CMakeLists.txt", directory / "adapter.cpp"):
                original = path.read_bytes()
                path.write_bytes(original + b"\n")
                with self.subTest(path=path), self.assertRaisesRegex(ValueError, "IDF_CLIENT.*" + path.name):
                    client_project(directory)
                self.assertEqual(path.read_bytes(), original + b"\n")
                path.write_bytes(original)

    @patch("check_idf.verify_macros")  # Synthetic compile and link records.
    def test_toolchain_response(self, verify):
        with workspace(ROOT) as build:
            root = build / "OneWireEEPROM"
            response = build / "toolchain/cxxflags"
            response.parent.mkdir()
            sources = client(root, "-DONEWIRE_TEST_ABSENT")
            link = archive("main", ["main", "entry"])
            sources[0].update(directory=str(build), command=sources[0]["command"] + f' @"{response.as_posix()}"')
            response.write_text(f'-mlongcalls\n"-specs={build.as_posix()}/specs/picolibc.specs"\n', encoding="utf-8")
            self.assertFalse(providers(sources, link, root, "absent"))
            # Both P4 SDK pins emit their own ISA in toolchain/cxxflags.
            for isa in ("rv32imafc", "rv32imafcb"):
                response.write_text(f"-march={isa}_zicsr_zifencei_zaamo_zalrsc_xesploop_xespv", encoding="utf-8")
                with self.subTest(isa=isa):
                    self.assertFalse(providers(sources, link, root, "absent"))
            for flag in DRIFT:
                response.write_text(flag, encoding="utf-8")
                with self.subTest(flag=flag), self.assertRaisesRegex(ValueError, "IDF_OPT"):
                    providers(sources, link, root, "absent")
            for flag, code in (('"-O0"', "OPT"), ("@late.rsp", "OPT"), ('"-Umain"', "OPTION"),
                               (f'"-I{ROOT.as_posix()}/include"', "CHECKOUT")):
                response.write_text(flag, encoding="utf-8")
                with self.subTest(flag=flag), self.assertRaisesRegex(ValueError, "IDF_" + code):
                    providers(sources, link, root, "absent")
            response.unlink()
            with self.assertRaisesRegex(ValueError, "IDF_OPT"):
                providers(sources, link, root, "absent")

    @patch("check_idf.verify_macros")  # Synthetic compile and link records.
    def test_consumer(self, verify):
        root = Path("build/fixture/OneWireEEPROM").resolve()
        core = [dict(file=str(root / "src" / (name + ".cpp")), command="g++ -O2") for name in CORE]
        shared = client(root, "-DONEWIRE_TEST_ADAPTER")
        adapter = dict(file=str(root.parent / "idf_client/adapter/adapter.cpp"), command="g++ -O2")
        link = archive("OneWireEEPROM", CORE) + archive("adapter", ["adapter"]) + archive("main", ["main", "entry"])
        self.assertFalse(providers(core + shared + [adapter], link, root, "shared"))
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*adapter.cpp"):
            providers(core + shared, link, root, "shared")
        with self.assertRaisesRegex(ValueError, "IDF_OPTION.*main.cpp"):
            providers(core + client(root) + [adapter], link, root, "shared")
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*main.cpp"):
            providers(core + client(root)[1:], archive("OneWireEEPROM", CORE), root, "direct")
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*entry.cpp"):
            providers(client(root, "-DONEWIRE_TEST_ABSENT")[:1], "", root, "absent")

    @patch("check_idf.verify_macros")  # Synthetic compile and link records.
    def test_core_transport(self, verify):
        root = Path("build/fixture/OneWireEEPROM").resolve()
        entries = [dict(file=str(root / "src" / (name + ".cpp")), command="g++ -O2")
                   for name in CORE] + client(root)
        link = archive("OneWireEEPROM", CORE) + archive("main", ["main", "entry"])
        self.assertFalse(providers(entries, link, root, "direct"))
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*OneWireEEPROM.*Transport.cpp"):
            providers(entries, link.replace("Transport.cpp", "Other.cpp"), root, "direct")
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*Transport.cpp"):
            providers([e for e in entries if not e["file"].endswith("Transport.cpp")], link, root, "direct")

        symbol = "00000000 g     F .text.command 0000047e onewireeeprom::TransportCall::command(Reply)\n"
        for arch, xtensa in (("xtensa", True), ("riscv:rv32", False)):
            header = f"architecture: {arch}, flags 0x00000011:\n"
            inspect_transport(header + symbol, xtensa)
            with self.assertRaisesRegex(ValueError, "IDF_ISA.*Transport.cpp"):
                inspect_transport(header + symbol, not xtensa)
            for bad in ("", symbol.replace(" g ", " l "), symbol.replace("command(", "other(")):
                with self.subTest(arch=arch, bad=bad), self.assertRaisesRegex(
                        ValueError, "IDF_SYMBOL.*TransportCall::command"):
                    inspect_transport(header + bad, xtensa)

    def test_window(self):
        obj = ("0 g F .iram1.0 10 owe_gpio_window\nDisassembly of section .text.pulse:\n"
               "rsil a3, 3\nR_XTENSA_ASM_EXPAND owe_gpio_window\n_xtos_set_intlevel\n"
               "esp_pm_lock_acquire\nesp_pm_lock_release\n")
        symbols = ("1 .iram0.text 100 40370000\n40370020 g F .iram0.text 10 owe_gpio_window\n"
                   "esp_pm_lock_acquire\nesp_pm_lock_release\n")
        code = "40370020 <owe_gpio_window>:\n rsr.ccount a3\n l32r a4, 40370008\n"
        data = ("RELOCATION RECORDS FOR [.iram1.0.literal]:\n0000 R_XTENSA_32 GPIO\n"
                "RELOCATION RECORDS FOR [.text.pulse]:\n0000 R_XTENSA_ASM_EXPAND owe_gpio_window\n"
                "0004 R_XTENSA_ASM_EXPAND _xtos_set_intlevel\n"
                "RELOCATION RECORDS FOR [.text.open]:\n"
                "0008 R_XTENSA_ASM_EXPAND esp_pm_lock_acquire\n"
                "000c R_XTENSA_ASM_EXPAND esp_pm_lock_release\n")
        valid = [obj, data, symbols, code, True, True]
        inspect_gpio(*valid)
        for index, value, diagnostic in (
            (0, "", "OBJECT.*owe_gpio_window"),
            (1, "", "RELOCS.*owe_gpio_window"),
            (0, obj.replace("rsil a3, 3", "rsil a3, 1"), "MASK.*Xtensa"),
            (0, obj.replace("rsil a3, 3", "") + "rsil a3, 3\n", "MASK.*Xtensa"),
            (0, obj + "rsil a5, 1\n", "MASK.*Xtensa"),
            (0, obj.replace(".text.pulse", ".text.other"), "MASK.*Xtensa"),
            (1, data.replace("0004 ", "RELOCATION RECORDS FOR [.text.other]:\n0004 "), "MASK.*_xtos"),
            (1, data.replace("owe_gpio_window", "wrong"), "CALLEE.*owe_gpio_window"),
            (1, data.replace("esp_pm_lock_release", "wrong"), "PM.*release"),
            (0, obj.replace("esp_pm_lock_acquire", ""), "PM.*acquire"),
            (0, obj.replace("esp_pm_lock_release", ""), "PM.*release"),
            (0, obj + "esp_intr_alloc", "ISR.*esp_intr_alloc"),
            (1, data.replace("GPIO", ".flash.rodata"), "DATA.*rodata"),
            (2, symbols.replace("F .iram0", "F .flash"), "SECTION.*owe_gpio_window"),
            (3, code + " call8 helper\n", "CALLEE.*owe_gpio_window"),
            (3, code.replace("40370008", "42000008"), "LITERAL.*42000008"),
            (4, False, "PM.*acquire"),
        ):
            damaged = valid.copy()
            damaged[index] = value
            with self.subTest(diagnostic=diagnostic), self.assertRaisesRegex(ValueError, "IDF_" + diagnostic):
                inspect_gpio(*damaged)

    def test_example(self):
        names = ("Bus::search Bus::checkTarget Driver::runRead Driver::runWrite "
                 "idf::Master::end idf::Master::connector example::Console::feed "
                 "example::Console::drain example::Console::poll example::findCommand "
                 "example::stepJob example::emitResult")
        base = "".join(f"42000000 g F .flash.text 20 onewireeeprom::{n}()\n" for n in names.split())
        hook = "42000030 w F .flash.text 07 onewireeeprom::example::configureBoard(Setup&)\n"
        slot = "42000040 g F .flash.text 98 onewireeeprom::TransportCall::poweredBit(bool)\n"
        helper = "42000050 l F .flash.text 14 onewireeeprom::TransportCall::poweredBit(bool)::{lambda()#1}\n"
        inspect_example(base + hook + slot + helper)
        with self.assertRaisesRegex(ValueError, "IDF_SYMBOL.*poweredBit"):
            inspect_example(base + hook + helper)
        with self.assertRaisesRegex(ValueError, "IDF_SYMBOL.*weak configureBoard"):
            inspect_example(base + hook.replace(" w ", " g ") + slot)
        with self.assertRaisesRegex(ValueError, "IDF_SYMBOL.*stepJob"):
            inspect_example(base.replace("stepJob", "other") + hook + slot)

    def test_riscv(self):
        names = ("xPortSetInterruptMaskFromISR", "owe_gpio_window", "vPortClearInterruptMaskFromISR")
        obj = "0 g F .iram1.0 10 owe_gpio_window\n0 l .iram1.0 0 .L9\n"
        symbols = "".join(f"4ff20000 g F .iram0.text 10 {name}\n" for name in names)
        refs = ("RELOCATION RECORDS FOR [.iram1.0]:\n0000 R_RISCV_BRANCH .L9\n"
                "RELOCATION RECORDS FOR [.text.pulse]:\n" +
                "".join(f"{i * 8:04x} R_RISCV_CALL_PLT {name}\n" for i, name in enumerate(names)))
        code = "4ff20000 <owe_gpio_window>:\n rdcycle a3\n"
        inspect_gpio(obj, refs, symbols, code, False, False)
        early = refs.replace("0008 ", "0004 R_RISCV_CALL_PLT vPortClearInterruptMaskFromISR\n0008 ")
        with self.assertRaisesRegex(ValueError, "IDF_MASK.*vPortClearInterruptMaskFromISR"):
            inspect_gpio(obj, early, symbols, code, False, False)
        for offset in ("0008", "0010"):
            split = refs.replace(offset + " ", f"RELOCATION RECORDS FOR [.text.other]:\n{offset} ")
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, "IDF_MASK.*InterruptMask"):
                inspect_gpio(obj, split, symbols, code, False, False)
        for name in (names[0], names[-1]):
            with self.assertRaisesRegex(ValueError, "IDF_MASK.*" + name):
                inspect_gpio(obj, refs.replace(name, "wrong"), symbols, code, False, False)
            misplaced = symbols.replace(".iram0.text 10 " + name, ".flash.text 10 " + name)
            with self.assertRaisesRegex(ValueError, "IDF_MASK.*" + name):
                inspect_gpio(obj, refs, misplaced, code, False, False)
        with self.assertRaisesRegex(ValueError, "IDF_DATA.*L9"):
            inspect_gpio(obj.replace("l .iram1", "l .flash"), refs, symbols, code, False, False)

    def test_size(self):
        headers = """  0 .iram0.text 0010 0 0 0 2**0
                  CONTENTS, ALLOC, LOAD, READONLY, CODE
  1 .flash.rodata 0020 0 0 0 2**0
                  CONTENTS, ALLOC, LOAD, READONLY, DATA
  2 .dram0.data 0030 0 0 0 2**0
                  CONTENTS, ALLOC, LOAD, DATA
  3 .dram0.bss 0040 0 0 0 2**0
                  ALLOC
  4 .dram0.heap_start 0008 0 0 0 2**0
                  ALLOC
  5 .flash_rodata_dummy 30000 0 0 0 2**0
                  ALLOC
"""
        self.assertEqual(size_record(headers), dict(text=16, rodata=32, data=48, bss=64))
        with self.assertRaisesRegex(ValueError, "IDF_SIZE.*bss"):
            size_record(headers.replace(".dram0.bss", ".noinit"))


if __name__ == "__main__":
    unittest.main()
