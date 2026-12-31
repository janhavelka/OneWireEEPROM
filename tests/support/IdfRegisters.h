// SPDX-License-Identifier: MIT
#pragma once

// Host-only register model for the synchronous Gpio.cpp boundary.
#ifndef OWE_TEST_ARDUINO
#define CONFIG_PM_ENABLE 1
#define CONFIG_IDF_TARGET_ESP32S3 1
#define CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ 160
#endif
#define IRAM_ATTR
#define FORCE_INLINE_ATTR inline
using gpio_num_t = int;
using esp_pm_lock_handle_t = void*;
constexpr int ESP_OK = 0, GPIO_NUM_MAX = CONFIG_IDF_TARGET_ESP32S3 ? 49 : 47;
// S2 and S3 soc_caps.h exclude GPIO22..25. Only S2 restricts 46 to input.
constexpr bool GPIO_IS_VALID_GPIO(int pin) {
    return pin >= 0 && pin < GPIO_NUM_MAX && (pin < 22 || pin > 25);
}
constexpr bool GPIO_IS_VALID_OUTPUT_GPIO(int pin) {
    return GPIO_IS_VALID_GPIO(pin) && (CONFIG_IDF_TARGET_ESP32S3 || pin != 46);
}
inline int GPIO;
struct Pad {
    unsigned reads{}, writes{}, low{}, high{}, lowCheck{}, firstSample{}, sampleDelay{}, zeroUntil{};
    bool released{true}, hint{}, samplePending{}, sampleLow{}, failedDrive{}, lostIdle{};
};
struct RegisterModel {
    int mhz{CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ}, acquire{}, release{}, locks{}, depth{};
    unsigned counter{}, stallAt{~0u}, reads{}, writes{}, masked{}, restored{};
    unsigned jumpAt{~0u}, acquires{}, releases{};
    bool failed{};
    Pad pads[GPIO_NUM_MAX]{};
};
inline RegisterModel regs;

inline int esp_pm_lock_acquire(void*) {
    ++regs.acquires;
    if (!regs.acquire) ++regs.locks;
    return regs.acquire;
}
inline int esp_pm_lock_release(void*) {
    ++regs.releases;
    if (!regs.release) --regs.locks;
    return regs.release;
}
inline int esp_clk_cpu_freq() { return regs.mhz * 1000000; }
inline bool gpio_get_level(int pin) {
    if (!GPIO_IS_VALID_GPIO(pin)) {
        regs.failed = true;
        return false;
    }
    return regs.pads[pin].hint;
}
inline unsigned portSET_INTERRUPT_MASK_FROM_ISR() {
    ++regs.masked;
    return static_cast<unsigned>(regs.depth++);
}
inline void portCLEAR_INTERRUPT_MASK_FROM_ISR(unsigned level) {
    ++regs.restored;
    if (--regs.depth != static_cast<int>(level)) regs.failed = true;
}
inline unsigned esp_cpu_get_cycle_count() {
    if (regs.jumpAt != ~0u && regs.counter == regs.jumpAt) regs.counter += 2 * CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
    if (regs.stallAt == ~0u || regs.counter != regs.stallAt) ++regs.counter;
    return regs.counter;
}
inline bool gpio_ll_get_level(const int*, unsigned pin) {
    if (regs.depth != 1 || pin >= GPIO_NUM_MAX || !GPIO_IS_VALID_GPIO(static_cast<int>(pin))) {
        regs.failed = true;
        return false;
    }
    auto& pad = regs.pads[pin];
    ++regs.reads;
    ++pad.reads;
    if (!pad.released) {
        pad.lowCheck = regs.counter;
        return pad.failedDrive;
    }
    if (pad.samplePending) {
        pad.samplePending = false;
        regs.counter += pad.sampleDelay;
        pad.firstSample = regs.counter;
        if (pad.sampleLow || pad.firstSample - pad.low < pad.zeroUntil) return false;
    }
    return !pad.lostIdle || !pad.writes;
}
inline void gpio_ll_set_level(int*, unsigned pin, int level) {
    if (regs.depth != 1 || pin >= GPIO_NUM_MAX || !GPIO_IS_VALID_OUTPUT_GPIO(static_cast<int>(pin))) {
        regs.failed = true;
        return;
    }
    auto& pad = regs.pads[pin];
    ++regs.writes;
    ++pad.writes;
    pad.released = level != 0;
    pad.samplePending = pad.released;
    (level ? pad.high : pad.low) = regs.counter;
}
