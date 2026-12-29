// SPDX-License-Identifier: MIT
#include "Owner.h"

#include "esp_heap_caps.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/uart_ll.h"

#include <algorithm>

namespace onewireeeprom::example {
__attribute__((weak)) bool configureBoard(Setup&) { return false; }
namespace {
Owner owner;

bool heap(void*, HeapStats& stats) {
    constexpr auto caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    multi_heap_info_t info{};
    heap_caps_get_info(&info, caps);
    if (!info.total_free_bytes && !info.total_allocated_bytes) return false;
    stats = {"internal8", info.total_free_bytes, info.minimum_free_bytes, info.largest_free_block};
    return true;
}

std::size_t drain(void*, const char* data, std::size_t count) {
    auto* uart = UART_LL_GET_HW(0);
    const auto length = std::min<std::size_t>(count, uart_ll_get_txfifo_len(uart));
    if (length) uart_ll_write_txfifo(uart, reinterpret_cast<const std::uint8_t*>(data), length);
    return length;
}

void run() {
    // The distributed image has no selected pins or wire authority.
    const bool configured = configureBoard(owner.setup);
    if (configured && !owner.start(idf::gpioPlatform()).ok()) return;
    const auto boot = configured ? owner.setup.boot : static_cast<std::uint64_t>(esp_random()) + 1;
    const auto session = configured ? owner.setup.session : boot;
    static Console console({version(), sourceRevision(), boot, session, "idf-" CONFIG_IDF_TARGET},
                           owner.hooks(heap));
    console.setRxObservable(true);
    auto* uart = UART_LL_GET_HW(0);
    const auto now = [configured] {
        return configured ? Owner::clock(&owner) : static_cast<std::uint32_t>(esp_timer_get_time());
    };
    for (;;) {
        constexpr auto loss = UART_RXFIFO_OVF_INT_RAW_M | UART_FRM_ERR_INT_RAW_M | UART_PARITY_ERR_INT_RAW_M;
        for (unsigned i = 0; i < 64 && uart_ll_get_rxfifo_len(uart); ++i) {
            std::uint8_t b{};
            uart_ll_read_rxfifo(uart, &b, 1);
            if (uart_ll_get_intraw_mask(uart) & loss) {
                uart_ll_clr_intsts_mask(uart, loss);
                console.receiveLoss();
            }
            console.feed(b, now());
        }
        console.poll(now());
        console.drain(drain, nullptr, now());
        vTaskDelay(1);
    }
}
} // namespace
} // namespace onewireeeprom::example

extern "C" void app_main() { onewireeeprom::example::run(); }
