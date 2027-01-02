// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace onewireeeprom::test {
// Independent bit recurrence, Rev 10 Fig. 13. No driver CRC or range helper.
inline unsigned inverted(const std::uint8_t* bytes, unsigned count) {
    unsigned r = 0;
    for (unsigned i = 0; i < count * 8; ++i) {
        const auto bit = (unsigned(bytes[i / 8]) >> (i % 8)) & 1u;
        r = (r >> 1) ^ ((bit ^ (r & 1u)) ? 0xa001u : 0u);
    }
    return r ^ 0xffffu;
}

// Selected-device fixture for aligned copies and first-page evidence.
// The FakeBus owns reset, ROM selection, every wire slot and the power timer.
struct Ds28ec20Chip {
    static void require(bool valid) {
        if (!valid) std::abort();
    }
    std::array<std::uint8_t, 2592> bytes{};
    std::array<std::uint8_t, 38> frame{}, echo{};
    unsigned raw{}, pages{}, stages{}, copies{}, attempts{}, readbacks{};
    unsigned continuation{}, badCrc{}, missingCompletion{}, mismatch{};
    bool bs{true};

    Ds28ec20Chip() {
        for (unsigned i = 0; i < 2560; ++i) bytes[i] = static_cast<std::uint8_t>(i % 32);
        std::fill_n(bytes.begin() + 2560, 32, std::uint8_t{0xff});
    }

    static bool slot(void* context, unsigned at, bool released) {
        return static_cast<Ds28ec20Chip*>(context)->step(at, released);
    }

    void crc(unsigned begin, unsigned end) {
        const auto value = inverted(frame.data() + begin, end - begin);
        frame[end] = static_cast<std::uint8_t>(value);
        frame[end + 1] = static_cast<std::uint8_t>(value >> 8);
    }

    bool step(unsigned at, bool released) {
        if (!at) frame.fill(0);
        const auto i = at / 8;
        const auto bit = at % 8;
        const auto mask = 1u << bit;
        const auto op = frame[0];
        const auto address = unsigned(frame[1]) + 256u * frame[2];
        if (i >= 3 && op == 0xf0) {
            require(address + i - 3 < bytes.size());
            return (bytes[address + i - 3] & mask) != 0;
        }
        require(i < frame.size());
        if (!i || (op != 0xaa && (i < 3 || (op == 0x0f && i < 35) || (op == 0x55 && i == 3)))) {
            if (released) frame[i] |= static_cast<std::uint8_t>(mask);
            if (bit != 7) return released;
            if (!i) {
                require(frame[0] == 0x0f || frame[0] == 0xaa || frame[0] == 0x55 ||
                      frame[0] == 0xf0 || frame[0] == 0xa5);
                if (frame[0] == 0xaa) {
                    ++readbacks;
                    frame = echo;
                    crc(0, 36);
                }
            } else if (i == 2) {
                const auto ta = unsigned(frame[1]) + 256u * frame[2];
                require(ta < bytes.size());
                if (op == 0xf0 || op == 0xa5) bs = true;
                if (op == 0xf0) ++raw;
                if (op == 0xa5) {
                    require(ta < 2560 && ta % 32 == 0);
                    ++pages;
                    std::copy_n(bytes.data() + ta, 32, frame.data() + 3);
                    crc(pages == continuation ? 3u : 0u, 35);
                    if (pages == badCrc) frame[36] ^= 0x80;
                }
                if (op == 0x0f) {
                    require(ta % 32 == 0);
                    ++stages;
                    bs = false;
                }
            } else if (i == 34 && op == 0x0f) {
                crc(0, 35);
                echo[0] = 0xaa;
                echo[1] = frame[1];
                echo[2] = frame[2];
                echo[3] = 0x1f;
                std::copy_n(frame.data() + 3, 32, echo.data() + 4);
            } else if (i == 3 && op == 0x55) {
                ++attempts;
                frame[4] = 0xff;
                require(std::equal(frame.begin() + 1, frame.begin() + 4, echo.begin() + 1));
                if (!bs) {
                    ++copies;
                    std::copy_n(echo.data() + 4, 32, bytes.data() + address);
                    echo[3] |= 0x80;
                    if (copies != missingCompletion) frame[4] = 0xaa;
                    if (copies == mismatch) bytes[address] ^= 1;
                }
            }
            return released;
        }
        return (frame[i] & mask) != 0;
    }
};
} // namespace onewireeeprom::test
