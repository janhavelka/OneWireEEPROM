#!/usr/bin/env python3
"""Offline negative controls for the ESP-IDF artifact checks."""
from pathlib import Path
import unittest

from check_idf import ADAPTER, CORE, configuration, inspect_gpio, providers


class Artifacts(unittest.TestCase):
    def test_config(self):
        cfg = dict(IDF_TARGET="esp32s3", PM_ENABLE=True, APP_REPRODUCIBLE_BUILD=True,
                   ESP_DEFAULT_CPU_FREQ_MHZ=160, FREERTOS_HZ=1000, ESP_MAIN_TASK_STACK_SIZE=16384,
                   COMPILER_OPTIMIZATION_PERF=True, GPIO_CTRL_FUNC_IN_IRAM=True,
                   ESP_TIMER_INTERRUPT_LEVEL=1, ESP_CONSOLE_UART_DEFAULT=True, LOG_DEFAULT_LEVEL_NONE=True,
                   ESP_TIMER_IN_IRAM=True, ESP_CONSOLE_UART_NUM=0, ESP_CONSOLE_SECONDARY_NONE=True)
        configuration(cfg, "esp32s3", True)
        for key in cfg:
            with self.subTest(key=key), self.assertRaisesRegex(ValueError, "IDF_CONFIG.*" + key):
                configuration({**cfg, key: None}, "esp32s3", True)

    def test_provider(self):
        root = Path("build/fixture/OneWireEEPROM").resolve()
        sources = [dict(file=str(root / ("src" if name in CORE else "backends/esp32/idf") / (name + ".cpp")),
                        command="g++ -O2") for name in CORE + ADAPTER]
        link = "libOneWireEEPROM.a(Version.cpp.obj)\nlibidf.a(Gpio.cpp.obj)"
        self.assertTrue(providers(sources, link, root, "optin"))
        self.assertFalse(providers([], "", root, "absent"))
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*OneWireEEPROM"):
            providers([], link, root, "absent")
        with self.assertRaisesRegex(ValueError, "IDF_MAP.*idf"):
            providers(sources, link + "\nlibOther.a(Gpio.cpp.obj)", root, "optin")
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*Gpio.cpp"):
            providers(sources[:-1], link, root, "optin")
        with self.assertRaisesRegex(ValueError, "IDF_COUNT.*Bus.cpp"):
            providers(sources + sources[:1], link, root, "optin")
        with self.assertRaisesRegex(ValueError, "IDF_SOURCE.*Bus.cpp"):
            providers([dict(file="src/Bus.cpp", command="g++ -O2")], link, root, "optin")

    def test_window(self):
        obj = ("0 g F .iram1.0 10 owe_gpio_window\nrsil a3, 3\n_xtos_set_intlevel\n"
               "esp_pm_lock_acquire\nesp_pm_lock_release\n")
        symbols = ("1 .iram0.text 100 40370000\n40370020 g F .iram0.text 10 owe_gpio_window\n"
                   "esp_pm_lock_acquire\nesp_pm_lock_release\n")
        code = "40370020 <owe_gpio_window>:\n rsr.ccount a3\n l32r a4, 40370008\n"
        data = "RELOCATION RECORDS FOR [.iram1.0.literal]:\n0000 R_XTENSA_32 GPIO\n"
        valid = [obj, data, symbols, code, True, True]
        inspect_gpio(*valid)
        for index, value, diagnostic in (
            (0, "", "OBJECT.*owe_gpio_window"),
            (1, "", "RELOCS.*owe_gpio_window"),
            (0, obj.replace("rsil a3, 3", "rsil a3, 1"), "MASK.*Xtensa"),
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


if __name__ == "__main__":
    unittest.main()
