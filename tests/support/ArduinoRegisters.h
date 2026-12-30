// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

using TickType_t = std::uint32_t;
constexpr unsigned configTICK_RATE_HZ = 1000;
constexpr unsigned UART_RXFIFO_OVF_INT_RAW_M = 1, UART_FRM_ERR_INT_RAW_M = 2, UART_PARITY_ERR_INT_RAW_M = 4;
constexpr unsigned MALLOC_CAP_INTERNAL = 1, MALLOC_CAP_8BIT = 2;
struct multi_heap_info_t {
    unsigned total_free_bytes{}, minimum_free_bytes{}, largest_free_block{}, total_allocated_bytes{};
};

struct SerialModel {
    std::string_view input{};
    std::string output{};
    unsigned room{17}, error{}, calls{}, now{}, delays{};
    multi_heap_info_t info{};
    bool invalid{};
};
inline SerialModel serial;

inline auto* UART_LL_GET_HW(unsigned number) {
    serial.invalid |= number != 0;
    return &serial;
}
inline auto uart_ll_get_rxfifo_len(SerialModel* port) { return port->input.size(); }
inline auto uart_ll_get_txfifo_len(SerialModel* port) { return port->room; }
inline void uart_ll_read_rxfifo(SerialModel* port, std::uint8_t* b, std::size_t n) {
    if (n != 1 || port->input.empty()) { port->invalid = true; return; }
    *b = static_cast<std::uint8_t>(port->input.front());
    port->input.remove_prefix(1);
}
inline unsigned uart_ll_get_intraw_mask(SerialModel* port) { return port->error; }
inline void uart_ll_clr_intsts_mask(SerialModel* port, unsigned mask) { port->error &= ~mask; }
inline void uart_ll_write_txfifo(SerialModel* port, const std::uint8_t* data, std::size_t count) {
    port->invalid |= !count || count > port->room || count > 256;
    port->output.append(reinterpret_cast<const char*>(data), count);
}
inline void heap_caps_get_info(multi_heap_info_t* out, unsigned caps) {
    serial.invalid |= caps != (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    ++serial.calls;
    *out = serial.info;
}
inline unsigned esp_random() { return 0; }
inline unsigned esp_timer_get_time() { return serial.now; }
inline void vTaskDelay(TickType_t ticks) {
    ++serial.delays;
    serial.invalid |= ticks != 1;
}
