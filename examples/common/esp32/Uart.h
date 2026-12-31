// SPDX-License-Identifier: MIT
#pragma once
#include "../Console.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/uart_ll.h"

#include <algorithm>

namespace onewireeeprom::example {
inline bool heap(void*, HeapStats& stats) {
    constexpr auto caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    multi_heap_info_t info{};
    heap_caps_get_info(&info, caps);
    if (!info.total_free_bytes && !info.total_allocated_bytes) return false;
    stats = {"internal8", info.total_free_bytes, info.minimum_free_bytes, info.largest_free_block};
    return true;
}

inline std::size_t drain(void*, const char* data, std::size_t count) {
    auto* uart = UART_LL_GET_HW(0);
    const auto length = std::min<std::size_t>(count, uart_ll_get_txfifo_len(uart));
    if (length) uart_ll_write_txfifo(uart, reinterpret_cast<const std::uint8_t*>(data), length);
    return length;
}

// Only the cooperative scheduling delay uses ticks. Wire budgets use us.
constexpr TickType_t sleepTicks(std::uint32_t us) {
    return static_cast<TickType_t>((std::uint64_t{us} * configTICK_RATE_HZ + 999999) / 1000000);
}

template<class Clock>
void service(Console& console, Clock now) {
    auto* uart = UART_LL_GET_HW(0);
    constexpr auto loss = UART_RXFIFO_OVF_INT_RAW_M | UART_FRM_ERR_INT_RAW_M | UART_PARITY_ERR_INT_RAW_M;
    for (unsigned i = 0; i < 64 && uart_ll_get_rxfifo_len(uart); ++i) {
        std::uint8_t b{};
        uart_ll_read_rxfifo(uart, &b, 1);
        if (const auto errors = uart_ll_get_intraw_mask(uart) & loss) {
            // A sticky flag doesn't locate the bad byte. A lone LF can
            // end the damaged line. With a backlog, don't trust any LF
            // in the batch, even when it spans several service calls.
            uart_ll_clr_intsts_mask(uart, errors);
            const auto backlog = uart_ll_get_rxfifo_len(uart);
            console.receiveLoss(backlog ? 1 + backlog : 0);
        }
        console.feed(b, now());
    }
    console.poll(now(), !uart_ll_get_rxfifo_len(uart));
    console.drain(drain, nullptr, now());
    vTaskDelay(sleepTicks(1000));
}
} // namespace onewireeeprom::example
