#!/usr/bin/env python3
"""Offline controls for the PlatformIO compiler, link and image evidence."""
import hashlib
import itertools
import json
import os
from pathlib import Path
import shutil
import struct
import unittest
from unittest.mock import patch

import check_idf
from check_arduino import (BOARDS, CORE, PLATFORM, ROOT, board_settings, check_inputs, compare, configuration,
                           dependencies, instructions, metadata, offline, project, providers, registers,
                           selection, shell_entry)
from check_package import CONSUMER_FILES, check_source_layout, copy_members
from check_promptset import workspace


class ArduinoChecks(unittest.TestCase):
    def test_candidate_client(self):
        with workspace(ROOT) as root:
            package = root / "pack"
            directory = root / "project"
            copy_members(ROOT, package / "client/OneWireEEPROM", CONSUMER_FILES)
            candidate = "a" * 40
            (package / "archive-identity.json").write_text(json.dumps({"candidate": candidate}), encoding="ascii")
            project(package, directory)
            source = "tests/arduino_client/main.cpp"
            with patch("check_arduino.git", return_value=(ROOT / source).read_bytes()) as blob:
                check_inputs(package, directory, False)
                blob.assert_called_once_with(ROOT, "cat-file", "blob", candidate + ":" + source)
                blob.return_value += b"// different client\n"
                with self.assertRaisesRegex(ValueError, "ARDUINO_SOURCE.*arduino_client/main.cpp"):
                    check_inputs(package, directory, False)

    def test_shell_entry(self):
        symbols = "42013d7c  w    F .flash.text 00000048 serialEventRun()\n"
        for mode, value in (("basic", 0), ("multi", 1)):
            setup = (f"4200dbf3: movi.n a10, {value}\n"
                     "4200dbf5: call8 42013aa0 <_ZN13onewireeeprom7example10beginShellEb>\n")
            shell_entry(symbols, setup, mode)
            with self.assertRaisesRegex(ValueError, "ARDUINO_ENTRY.*" + mode):
                shell_entry(symbols, setup.replace(f"a10, {value}", f"a10, {1 - value}"), mode)
            for handler in ("serialEvent", "serialEvent1", "USBSerialEvent", "HWCDCSerialEvent"):
                with self.assertRaisesRegex(ValueError, "ARDUINO_UART.*event"):
                    shell_entry(symbols + handler + "()", setup, mode)

    def test_adapter_registration(self):
        adapter = "backends/esp32/arduino/library.json"
        manifest = json.loads((ROOT / "library.json").read_text(encoding="utf-8"))
        with workspace(ROOT) as root:
            copy_members(ROOT, root, ["CMakeLists.txt", "cmake/OneWireEEPROMSources.cmake", adapter])
            check_source_layout(root, manifest)
            registration = json.loads((root / adapter).read_text(encoding="utf-8"))
            for filters in (["+<Master.cpp>"], ["+<*.cpp>"], ["+<Gpio.cpp>", "+<Master.cpp>", "+<other.cpp>"]):
                registration["build"]["srcFilter"] = filters
                (root / adapter).write_text(json.dumps(registration), encoding="utf-8")
                with self.subTest(filters=filters), self.assertRaisesRegex(ValueError, "PACKAGE_ADAPTER.*" + adapter):
                    check_source_layout(root, manifest)

    def test_environment(self):
        overrides = ("PLATFORMIO_BUILD_FLAGS", "PLATFORMIO_BUILD_SRC_FLAGS", "PLATFORMIO_BUILD_UNFLAGS",
                     "PLATFORMIO_BUILD_SRC_FILTER", "PLATFORMIO_LIB_EXTRA_DIRS", "PLATFORMIO_PACKAGES_DIR")
        with patch.dict(os.environ, {**dict.fromkeys(overrides, "changed"), "PLATFORMIO_CORE_DIR": "core"}):
            env = offline()
        self.assertFalse(set(overrides) & set(env))
        self.assertEqual((env["PLATFORMIO_CORE_DIR"], env["PLATFORMIO_OFFLINE"]), ("core", "1"))

    def test_inheritance(self):
        for board, ident in BOARDS.items():
            name = board + "-basic"
            files = ["OneWireEEPROM/examples/" + path for path in
                     ("common/Job.cpp", "common/Protocol.cpp", "common/Console.cpp",
                      "common/esp32/ArduinoShell.cpp", "01_basic_bringup_cli/main.cpp")]
            env = dict(platform=PLATFORM, board=ident, framework=["arduino"], lib_ldf_mode="off",
                       build_flags=["-DARDUINO_LOOP_STACK_SIZE=16384"],
                       lib_deps=["symlink://OneWireEEPROM", "symlink://OneWireEEPROM/backends/esp32/arduino"],
                       build_src_filter=[" ".join(f"+<{f}>" for f in files)])
            config = {"env:" + name: env}
            self.assertCountEqual(files, selection(config, name))
            for key, value, reason in (
                ("platform", PLATFORM.replace("311", "310"), "ENV"), ("board", "other", "ENV"),
                ("lib_deps", env["lib_deps"][:1], "ENV"), ("build_flags", ["-DCORE_DEBUG_LEVEL=9"], "FLAGS"),
                ("build_src_filter", env["build_src_filter"] + ["+<client/main.cpp>"], "FILTER"),
                ("build_src_filter", ["+<**/*.cpp>"], "FILTER")):
                with self.subTest(key=key), self.assertRaisesRegex(ValueError, "ARDUINO_" + reason + ".*" + name):
                    selection({"env:" + name: {**env, key: value}}, name)

    @unittest.skipUnless(shutil.which("g++"), "host GCC required")
    def test_effective_macros(self):
        with workspace(ROOT) as project:
            core = project / "cache"
            sdk = core / "packages/framework-arduinoespressif32-libs/esp32s3/qio_qspi/include"
            sdk.mkdir(parents=True)
            header = sdk / "sdkconfig.h"
            original = "".join(f"#define CONFIG_{k} {v}\n" for k, v in board_settings("s3").items()
                               if v is not None)
            header.write_text(original, encoding="utf-8")
            files = ["client/main.cpp"]
            rows = []
            for source in [*files, *(f"OneWireEEPROM/src/{key}.cpp" for key in CORE)]:
                path = project / source
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text('#include "sdkconfig.h"\n', encoding="utf-8")
                output = f".pio/build/s3-core/{source}.o"
                command = (f"xtensa-esp32s3-elf-g++ -o {output} -MMD -c -Os -DPLATFORMIO=60119 "
                           "-DARDUINO_RUNNING_CORE=1 -DARDUINO_USB_MODE=1 -DARDUINO_ESP32S3_DEV "
                           f'-DF_CPU=240000000L -DARDUINO_LOOP_STACK_SIZE=16384 "-I{sdk.as_posix()}" {source}')
                rows.append(dict(directory=str(project), file=source, output=output, command=command))
            log = "".join(f"Compiling {e['output']}\n" for e in rows)
            dump = check_idf.macro_dump

            def host(compiler, *args):
                self.assertEqual(compiler, "xtensa-esp32s3-elf-g++")
                return dump("g++", *args)

            with patch("check_idf.macro_dump", host):
                def check():
                    providers(project, core, "s3-core", files, rows, log, log.replace("Compiling ", "LOAD "))

                check()
                for key in ("__OPTIMIZE_SIZE__", "ARDUINO_RUNNING_CORE", "F_CPU", "CONFIG_FREERTOS_HZ"):
                    header.write_text(original + f"#undef/**/{key}\n", encoding="utf-8")
                    with self.subTest(key=key), self.assertRaisesRegex(ValueError, "MACRO.*" + key):
                        check()
            self.assertFalse(list(project.rglob("*.o")) + list(project.rglob("*.d")))

    @patch("check_arduino.verify_macros")  # Structural fixture has no compiler or source files.
    def test_providers(self, verify):
        project = Path("build/fixture").resolve()
        core = project.parent / "cache"
        name = "s3-core"
        flags = (f"xtensa-esp32s3-elf-g++ -Os -DPLATFORMIO=60119 -DF_CPU=240000000L "
                 "-DARDUINO_RUNNING_CORE=1 -DARDUINO_USB_MODE=1 -DARDUINO_ESP32S3_DEV "
                 f"-DARDUINO_LOOP_STACK_SIZE=16384 -I{core.as_posix()}/packages/"
                 "framework-arduinoespressif32-libs/esp32s3/qio_qspi/include ")
        files = ["client/main.cpp"]

        def entry(source):
            path = ".pio/build/s3-core/" + source + ".o"
            return dict(directory=str(project), file=source, output=path,
                        command=flags.replace(" -Os", " -o " + path + " -Os") + source)

        rows = [entry(f"OneWireEEPROM/src/{key}.cpp") for key in CORE] + [entry(files[0])]
        log = "".join(f"Compiling {e['output']}\n" for e in rows)
        link = log.replace("Compiling ", "LOAD ")

        def check(inputs=rows, compilation=log, mapping=link):
            return providers(project, core, name, files, inputs, compilation, mapping)

        self.assertIn("Transport.cpp", check())
        framework = entry("main.cpp")
        source = (core / "packages/framework-arduinoespressif32/cores/esp32/main.cpp").as_posix()
        framework["file"] = source
        framework["output"] = ".pio/build/s3-core/FrameworkArduino/main.cpp.o"
        framework["command"] = flags.replace(" -Os", " -o " + framework["output"] + " -Os") + source
        compiled = log + "Compiling " + framework["output"] + "\n"
        check([*rows, framework], compiled)
        self.assertEqual(len(verify.call_args.args[0]), len(rows))  # Owned units only.
        invalid = ["-Os -O", "-O -Os", "-Os -Os", "-Os\t-O2", '-Os "-O"', "-Os @late.rsp",
                   '-Os "@late.rsp"']
        invalid.extend(("-Os --optimize=0", "-Xassembler -Os", "-Os -Wp,-UF_CPU",
                        "-Os -Wp,-DF_CPU=1", "-Os -Wp,-I../checkout",
                        "-Os -Xpreprocessor -UF_CPU", "-Os --include-directory=../checkout",
                        "-Os --define-macro F_CPU=0", "-Os --undefine-macro=F_CPU"))
        if os.name == "nt":
            invalid.append(r"-Os -Iinclude\ -O0")
        for levels in invalid:
            bad = dict(framework, command=framework["command"].replace("-Os", levels))
            with self.subTest(levels=levels), self.assertRaisesRegex(ValueError, "ARDUINO_FLAGS"):
                check([*rows, bad], compiled)
        for before, after, reason in (
                ("RUNNING_CORE=1", "RUNNING_CORE=0", "FLAGS"),
                (" -Os ", " -Os -UF_CPU ", "FLAGS"),
                (" -Os ", ' -Os "-UF_CPU" ', "FLAGS"),
                (" -Os ", ' -Os "-UARDUINO_RUNNING_CORE" "-DARDUINO_RUNNING_CORE=0" ', "FLAGS"),
                (" -Os ", ' -Os "-DCONFIG_PM_ENABLE=1" ', "FLAGS"),
                (" -Os ", ' -Os "-I../checkout" ', "INCLUDE"),
                (" -Os ", ' -Os "-isystem" "../checkout path" ', "INCLUDE"),
                (" -Os ", ' -Os "-include" ../checkout/config.h ', "INCLUDE"),
                (" -Os ", " -Os -I../checkout ", "INCLUDE"),
                (" -Os ", " -Os -include ../checkout/config.h ", "INCLUDE"),
                (source, "OneWireEEPROM/examples/esp_idf/main/main.cpp", "INPUT")):
            bad = {**framework, "command": framework["command"].replace(before, after)}
            with self.subTest(after=after), self.assertRaisesRegex(ValueError, "ARDUINO_" + reason):
                check([*rows, bad], compiled)
        for bad in ("OneWireEEPROM/examples/esp_idf/main/main.cpp", "other/main.cpp",
                    "OneWireEEPROM/backends/esp32/arduino/src/Master.cpp", "../checkout/src/Bus.cpp"):
            with self.subTest(source=bad), self.assertRaisesRegex(ValueError, "ARDUINO_INPUT.*cpp"):
                check(rows + [entry(bad)])
        for bad, reason in ((rows[:-1], "SOURCES"), (rows + rows[-1:], "SOURCES")):
            with self.assertRaisesRegex(ValueError, "ARDUINO_" + reason + ".*s3-core"):
                check(bad)
        for flag, reason in (("-I../checkout/include", "INCLUDE.*checkout"), ("-O0", "FLAGS.*Bus"),
                             ("-DCONFIG_PM_ENABLE=1", "FLAGS.*Bus"), ("-DONEWIRE_TEST_GPIO", "FLAGS.*Bus")):
            bad = {**rows[0], "command": rows[0]["command"].replace(" -Os ", f" -Os {flag} ")}
            with self.assertRaisesRegex(ValueError, "ARDUINO_" + reason):
                check([bad, *rows[1:]])
        # A profile option on either side alone breaks the shared selection.
        for row, profile in itertools.product((0, -1), ("DS28E07", "DS2433", "DS24B33A", "DS2430A", "DS28E04", "DS28E05", "TMF0064",
                                                        "DS2502", "DS2505", "DS2506", "DS28E54", "DS2432", "GX2431", "GXE00", "GX2505")):
            bad = [*rows]
            bad[row] = {**rows[row], "command": rows[row]["command"].replace(
                " -Os ", f" -Os -DONEWIRE_EEPROM_PROFILE_{profile}=1 ")}
            with self.subTest(row=row, profile=profile), self.assertRaisesRegex(ValueError, "ARDUINO_FLAGS"):
                check(bad)
        with self.assertRaisesRegex(ValueError, "ARDUINO_COMPILE.*s3-core"):
            check(compilation=log.replace("Transport", "Other"))
        for bad, reason in (("LOAD other.o\n", "LINK.*s3-core"), ("LOAD other.a\n", "ARCHIVE.*other"),
                            ("hidden.a(Master.cpp.o)\n", "PROVIDER.*s3-core")):
            with self.assertRaisesRegex(ValueError, "ARDUINO_" + reason):
                check(mapping=link + bad)

    def test_compiler_dependencies(self):
        with workspace(ROOT) as root:
            project = root / "project"
            out = project / "s2-multi-1"
            core = root / "core"
            sdk = core / "packages/framework-arduinoespressif32-libs/esp32s2"
            startup = core / "packages/framework-arduinoespressif32/cores/esp32/main.cpp"
            entries = []

            def add(obj, source, header):
                target = ".pio/build/s2-multi/" + obj + ".cpp.o"
                entries.append(dict(file=source, output=target))
                path = out / (obj + ".cpp.d")
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(f"{target}: {source} \\\n {header}\n", encoding="utf-8")
                return path

            main = add("FrameworkArduino/main", startup.as_posix(), sdk.as_posix() + "/qio_qspi/include/sdkconfig.h")
            directory = "OneWireEEPROM/backends/esp32/arduino/src/"
            gpio = add("lib/Gpio", directory + "Gpio.cpp", directory + "../../common/Gpio.inc")
            add("lib/Master", directory + "Master.cpp", directory + "../../common/Master.inc")
            dependencies(project, out, core, "s2-multi", entries)
            for path, before, after, reason in (
                    (main, "qio_qspi", "wrong", "SDK"),
                    (gpio, "../../common/Gpio.inc", "../../common/Master.inc", "SHARED"),
                    (gpio, directory + "../../common/Gpio.inc", "../checkout/Gpio.inc", "DEPENDENCY"),
                    (gpio, directory + "../../common/Gpio.inc", "OneWireEEPROM/examples/esp_idf/main/Owner.h", "DEPENDENCY"),
                    (gpio, directory + "../../common/Gpio.inc", "", "SHARED")):
                original = path.read_text(encoding="utf-8")
                path.write_text(original.replace(before, after), encoding="utf-8")
                with self.subTest(after=after), self.assertRaisesRegex(ValueError, "ARDUINO_" + reason):
                    dependencies(project, out, core, "s2-multi", entries)
                path.write_text(original, encoding="utf-8")

    def test_configuration(self):
        options = dict(IDF_TARGET='"esp32s3"', IDF_TARGET_ARCH_XTENSA=1, IDF_TARGET_ESP32S3=1,
                       ESP_DEFAULT_CPU_FREQ_MHZ=240, FREERTOS_HZ=1000, COMPILER_OPTIMIZATION_SIZE=1,
                       ESP_TIMER_INTERRUPT_LEVEL=1, ARDUINO_RUNNING_CORE=1, ARDUINO_LOOP_STACK_SIZE=8192,
                       ESP_INTR_IN_IRAM=1, ESP_TIMER_IN_IRAM=1, ESP_CONSOLE_UART_DEFAULT=1,
                       ESP_CONSOLE_UART_NUM=0, ESP_CONSOLE_UART_BAUDRATE=115200, LOG_DEFAULT_LEVEL=1,
                       ARDUHAL_LOG_DEFAULT_LEVEL=1, RMT_OBJ_CACHE_SAFE=1,
                       FREERTOS_TICK_SUPPORT_SYSTIMER=1, FREERTOS_SYSTICK_USES_SYSTIMER=1,
                       FREERTOS_CORETIMER_SYSTIMER_LVL1=1)

        def check(board="s3", **values):
            configuration("".join(f"#define CONFIG_{key} {value}\n" for key, value in values.items()), board)

        check(**options)
        for key in (*options, "PM_ENABLE", "FREERTOS_UNICORE", "RMT_TX_ISR_CACHE_SAFE",
                    "RMT_RX_ISR_CACHE_SAFE", "ARDUINO_ISR_IRAM", "GPIO_CTRL_FUNC_IN_IRAM"):
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "ARDUINO_CONFIG.*CONFIG_" + key):
                check(**{**options, key: 3})
        s2 = dict(options, IDF_TARGET='"esp32s2"', IDF_TARGET_ESP32S2=1, ARDUINO_RUNNING_CORE=0,
                  FREERTOS_UNICORE=1, FREERTOS_TICK_SUPPORT_CORETIMER=1,
                  FREERTOS_SYSTICK_USES_CCOUNT=1, FREERTOS_CORETIMER_0=1)
        for key in ("IDF_TARGET_ESP32S3", "FREERTOS_TICK_SUPPORT_SYSTIMER",
                    "FREERTOS_SYSTICK_USES_SYSTIMER", "FREERTOS_CORETIMER_SYSTIMER_LVL1"):
            del s2[key]
        check("s2", **s2)
        for board, values in (("s2", s2), ("s3", options)):
            header = "".join(f"#define CONFIG_{key} {value}\n" for key, value in values.items())
            for directive in ("#undef CONFIG_FREERTOS_HZ", " # undef\tCONFIG_FREERTOS_HZ",
                              "#undef/**/CONFIG_FREERTOS_HZ",
                              "#define CONFIG_FREERTOS_HZ 1000", "# define CONFIG_PM_ENABLE 1"):
                with self.subTest(board=board, directive=directive), self.assertRaisesRegex(
                        ValueError, "ARDUINO_CONFIG.*CONFIG_"):
                    configuration(header + directive + "\n", board)
        for board, values, selected, other in (
                ("s3", options, "SYSTICK_USES_SYSTIMER", "SYSTICK_USES_CCOUNT"),
                ("s3", options, "CORETIMER_SYSTIMER_LVL1", "CORETIMER_SYSTIMER_LVL3"),
                ("s2", s2, "SYSTICK_USES_CCOUNT", "SYSTICK_USES_SYSTIMER"),
                ("s2", s2, "CORETIMER_0", "CORETIMER_1")):
            bad = {**values, "FREERTOS_" + other: 1}
            for conflict in (True, False):
                if not conflict:
                    del bad["FREERTOS_" + selected]
                with self.subTest(board=board, other=other, conflict=conflict), self.assertRaisesRegex(
                        ValueError, "ARDUINO_CONFIG.*FREERTOS"):
                    check(board, **bad)

    def test_unaligned_jump(self):
        symbol = "1000 g F .iram0.text 11 owe_gpio_window\n"
        start = ("1000: 123456 j 1005 <owe_gpio_window+0x5>\n"
                 "1003: 123456 l32r a0, 42000000\n")
        tail = ("1005: 123456 memw\n1008: 123456 l32i a1, a2, 0\n"
                "100b: 123456 s32i a1, a2, 0\n100e: 1234 retw.n\n")
        with patch("check_arduino.capture", side_effect=[start, tail]):
            self.assertNotIn("42000000", instructions("dump", "app.elf", symbol))
        with patch("check_arduino.capture", side_effect=[start, tail.replace("memw", "call8 helper")]):
            with self.assertRaisesRegex(ValueError, "ARDUINO_OPCODE.*helper"):
                instructions("dump", "app.elf", symbol)
        with patch("check_arduino.capture", return_value=start.replace("1005", "1020")):
            with self.assertRaisesRegex(ValueError, "ARDUINO_BRANCH.*1020"):
                instructions("dump", "app.elf", symbol)

    def test_registers(self):
        for board, address, restore in (("s2", "3f404000", "4001a8c0"), ("s3", "60004000", "40001c38")):
            symbols = (f"{address} g *ABS* 00000000 GPIO\n"
                       f"{restore} g *ABS* 00000000 _xtos_set_intlevel\n")
            code = f"l32r a13, 40374404 <_iram_text_start> ({address} <GPIO>)\n"
            registers(symbols, code, board)
            for name in ("GPIO", "_xtos_set_intlevel"):
                with self.assertRaisesRegex(ValueError, "ARDUINO_ADDRESS.*" + name):
                    registers(symbols.replace(name, "absent"), code, board)
            with self.assertRaisesRegex(ValueError, "ARDUINO_LITERAL.*GPIO"):
                registers(symbols, code + "l32r a1, 42000000\n", board)

    def test_image(self):
        def fixture(elf, second=b"1", other=0):
            data = bytearray(320)
            data[:2] = b"\xe9\x01"
            data[23] = 1
            struct.pack_into("<I", data, 28, 248)
            data[32:36] = b"2T\xcd\xab"
            data[176:208] = elf
            stamp = b"Software Info:\n\00001:02:0" + second + b"\0Jul 20 2026\0  Compile Date/Time : %s %s\n\0"
            data[208:208 + len(stamp)] = stamp
            data[279] = other
            data[287] = 0xef
            for byte in data[32:280]:
                data[287] ^= byte
            data[288:] = hashlib.sha256(data[:288]).digest()
            return data

        a = fixture(bytes(32))
        b = fixture(bytes(range(32)), b"2")
        fields = metadata(a, bytes(32).hex())
        self.assertEqual(metadata(b, bytes(range(32)).hex()), fields)
        self.assertEqual(compare(a, a, fields), {})
        self.assertIn("time", compare(a, b, fields))
        with self.assertRaisesRegex(ValueError, "ARDUINO_DIFFERENCE.*279"):
            compare(a, fixture(bytes(32), other=1), fields)
        with self.assertRaisesRegex(ValueError, "ARDUINO_DESCRIPTOR"):
            metadata(b, bytes(32).hex())
        a[-1] ^= 1
        with self.assertRaisesRegex(ValueError, "ARDUINO_CHECKSUM"):
            metadata(a, bytes(32).hex())


if __name__ == "__main__":
    unittest.main()
