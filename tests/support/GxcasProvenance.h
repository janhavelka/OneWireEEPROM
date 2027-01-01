// SPDX-License-Identifier: MIT
#pragma once
#include <array>

namespace {
// Same-ROM correction tests only. Address zero, short F0 on both
// families. Only a correction to ADI DS2430A can stage and copy.
// ADI 19-5236 Rev 3/26 Fig. 6, GXE00 V2.0 Fig. 6 and the first
// partial F0 in GX2505 V2.0 and DS2505 071107.
struct CorrectionChip {
    bool single, writable;
    std::array<unsigned, 32> data{}, scratch{};
    unsigned incoming{}, opcode{}, copies{};

    static bool slot(void* context, unsigned bit, bool high) {
        auto& self = *static_cast<CorrectionChip*>(context);
        const auto mask = 1u << (bit % 8);
        if (bit % 8 == 0) self.incoming = 0;
        if (high) self.incoming |= mask;
        if (bit == 7) {
            self.opcode = self.incoming;
            if (self.opcode == 0xf0) self.scratch = self.data;
            else CHECK(self.writable && (self.opcode == 0x0f || self.opcode == 0xaa || self.opcode == 0x55));
        }
        if (bit == 15 && self.opcode == 0x55) {
            CHECK(self.incoming == 0xa5);
            self.data = self.scratch;
            ++self.copies;
        } else if (bit == 15 || (!self.single && bit == 23)) {
            CHECK(!self.incoming);
        }
        const unsigned header = self.single ? 2u : 3u;
        if (bit / 8 < header) return high;
        const unsigned address = bit / 8 - header;
        if (address >= self.scratch.size()) {
            CHECK(false);
            return false;
        }
        if (self.opcode == 0x0f) {
            if (bit % 8 == 7) self.scratch[address] = self.incoming;
            return high;
        }
        CHECK(high && (self.opcode == 0xf0 || self.opcode == 0xaa));
        return (self.scratch[address] & mask) != 0;
    }
};
} // namespace
