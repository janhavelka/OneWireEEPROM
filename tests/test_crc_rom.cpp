// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/OneWireEEPROM.h"

#include <array>
#include <cstdio>

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}
} // namespace

int main() {
    using namespace onewireeeprom;
    // Independent published vector: ADI/Maxim application note 27, Table 1.
    const RomId publishedRom{{0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2}};
    const std::array<std::uint8_t, 8> partialCrc{{
        0xBC, 0xAF, 0x1E, 0xDC, 0xF4, 0x15, 0xA2, 0x00}};
    for (std::size_t size = 1; size <= publishedRom.size(); ++size) {
        check(crc8(publishedRom.data(), size) == partialCrc[size - 1],
              "published CRC-8 prefix");
    }
    check(familyCode(publishedRom) == 0x02, "family byte order");
    check(romCrcValid(publishedRom), "published ROM CRC");
    for (std::size_t bit = 0; bit < 64; ++bit) {
        auto corrupted = publishedRom;
        corrupted[bit / 8] ^= static_cast<std::uint8_t>(1u << (bit % 8));
        check(!romCrcValid(corrupted), "detect single-bit ROM corruption");
    }
    check(romCrcValid(RomId{}), "CRC validity alone cannot establish presence");

    const std::uint8_t digits[]{'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    check(crc8(digits, sizeof(digits)) == 0xA1, "CRC-8 check string");
    check(crc16(digits, sizeof(digits)) == 0xBB3D, "raw CRC-16 check string");
    // Fixed complemented CRC, low byte first; AN27 specifies residue 0xB001.
    const std::uint8_t frame[]{'1', '2', '3', '4', '5', '6', '7', '8', '9', 0xC2, 0x44};
    check(crc16(frame, sizeof(frame)) == 0xB001, "complemented CRC-16 residue");
    for (std::size_t bit = 0; bit < sizeof(frame) * 8; ++bit) {
        std::array<std::uint8_t, sizeof(frame)> corrupted{};
        for (std::size_t i = 0; i < sizeof(frame); ++i) corrupted[i] = frame[i];
        corrupted[bit / 8] ^= static_cast<std::uint8_t>(1u << (bit % 8));
        check(crc16(corrupted.data(), corrupted.size()) != 0xB001,
              "detect single-bit frame corruption");
    }
    for (std::size_t split = 0; split <= sizeof(digits); ++split) {
        const auto first8 = crc8(digits, split);
        const auto first16 = crc16(digits, split);
        check(crc8(digits + split, sizeof(digits) - split, first8) == 0xA1,
              "incremental CRC-8 seed");
        check(crc16(digits + split, sizeof(digits) - split, first16) == 0xBB3D,
              "incremental CRC-16 seed");
    }
    check(crc8(nullptr, 0, 0x5A) == 0x5A, "empty CRC-8 preserves seed");
    check(crc16(nullptr, 0, 0x1234) == 0x1234, "empty CRC-16 preserves seed");
    if (failures != 0) return 1;
    std::puts("CRC and ROM tests passed (no hardware exercised).");
    return 0;
}
