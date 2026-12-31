// SPDX-License-Identifier: MIT
#include "OneWireIdf.h"
#include "driver/gpio.h"
#include "esp_cpu.h"
#include "esp_pm.h"
#include "esp_private/esp_clk.h"
#include "freertos/FreeRTOS.h"
#include "hal/gpio_ll.h"
#include "soc/gpio_struct.h"

namespace onewireeeprom::idf {
namespace {
constexpr unsigned MHz = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
Status closePins(const Board& board) {
#if CONFIG_PM_ENABLE
    const auto rc = esp_pm_lock_release(static_cast<esp_pm_lock_handle_t>(board.frequencyLock));
    if (rc != ESP_OK) return Status::Error(Err::Transport, "PM release", rc);
#else
    (void)board;
#endif
    return Status::Ok();
}

Status openPins(const Board& board) {
    // Mux, output latch high, open drain, input enable, interrupt disable
    // and external pull-up are board-owned preconditions.
    if (board.data >= GPIO_NUM_MAX || board.detect >= GPIO_NUM_MAX ||
        (board.bypass && board.bypass->pin >= GPIO_NUM_MAX) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(board.data) ||
        (board.bypass && !GPIO_IS_VALID_OUTPUT_GPIO(board.bypass->pin)) ||
        (board.detect >= 0 && !GPIO_IS_VALID_GPIO(board.detect)))
        return Status::Error(Err::InvalidArgument, "GPIO number");
#if CONFIG_PM_ENABLE
    if (!board.frequencyLock) return Status::Error(Err::InvalidArgument, "Missing CPU lock");
    const auto rc = esp_pm_lock_acquire(static_cast<esp_pm_lock_handle_t>(board.frequencyLock));
    if (rc != ESP_OK) return Status::Error(Err::Transport, "PM acquire", rc);
#endif
    if (esp_clk_cpu_freq() != static_cast<int>(MHz * 1000000u)) {
        const auto detail = closePins(board).ok() ? 0 : Platform::cleanupRequired;
        return Status::Error(Err::Transport, "CPU clock", detail);
    }
    return Status::Ok();
}

std::optional<bool> detect(const Board& board) {
    return gpio_get_level(static_cast<gpio_num_t>(board.detect)) != 0;
}

FORCE_INLINE_ATTR unsigned cycles() { return esp_cpu_get_cycle_count(); }

FORCE_INLINE_ATTR bool until(unsigned start, unsigned us) {
    const auto target = us * MHz;
    // At least one cycle per observation. Never strand the open drain
    // if a diagnostic or an unsupported CPU stops the counter.
    auto polls = target;
    while (cycles() - start < target) {
        if (!--polls) return false;
    }
    return cycles() - start <= target + MHz;
}

// No call into a driver, scheduler or owner with the line asserted.
// Only scalar arguments cross this boundary. Check the linked disassembly.
extern "C" IRAM_ATTR __attribute__((noinline)) unsigned owe_gpio_window(unsigned pin, unsigned low,
                                                                      unsigned sample, unsigned end) {
    bool timely = true;
    bool high = gpio_ll_get_level(&GPIO, pin);
    if (!high) return 0;
    if (low == 520 || !low) {
        const auto before = cycles();
        timely = until(before, 12);
        if (!gpio_ll_get_level(&GPIO, pin) || !timely) return 0;
    }
    if (!low) return 6;
    const auto start = cycles();
    gpio_ll_set_level(&GPIO, pin, 0);
    // Every driven interval is at least 7 us. Check the pad late in
    // that interval, leaving 3 us before the original release deadline.
    // Finish the full window even if the low pulse cannot be confirmed.
    timely = until(start, low - 3);
    timely &= !gpio_ll_get_level(&GPIO, pin);
    timely &= until(start, low);
    gpio_ll_set_level(&GPIO, pin, 1);
    if (sample) {
        timely &= until(start, sample);
        high = gpio_ll_get_level(&GPIO, pin);
        // Include the pad access itself in the same 1 us overrun guard.
        timely &= cycles() - start <= (sample + 1) * MHz;
    }
    timely &= until(start, end - 10);
    bool idle = gpio_ll_get_level(&GPIO, pin);
    timely &= until(start, end);
    idle &= gpio_ll_get_level(&GPIO, pin);
    return unsigned(high) | (unsigned(idle) << 1) | (unsigned(timely) << 2);
}

Observation pulse(const Board& board, Pulse kind) {
    const bool reset = kind == Pulse::Reset;
    const unsigned low = reset ? 520u : kind == Pulse::Idle ? 0u : kind == Pulse::Zero ? 65u : 7u;
    const unsigned sample = reset ? 590u : kind == Pulse::Read ? 12u : 0u;
    const unsigned pin = static_cast<unsigned>(board.data);
    const auto mask = portSET_INTERRUPT_MASK_FROM_ISR();
    const auto result = owe_gpio_window(pin, low, sample, reset ? 1020u : 85u);
    portCLEAR_INTERRUPT_MASK_FROM_ISR(mask);
    return {bool(result & 1u), bool(result & 2u), bool(result & 4u)};
}
} // namespace

Platform gpioPlatform() {
    Platform result{openPins, closePins, pulse, detect};
#if CONFIG_IDF_TARGET_ESP32S3
    result.supportsBypass = true;
#endif
    return result;
}

} // namespace onewireeeprom::idf
