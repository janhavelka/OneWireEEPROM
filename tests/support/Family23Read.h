// SPDX-License-Identifier: MIT
#pragma once

#include "FakeBus.h"
#include <OneWireEEPROM/Profile.h>

namespace onewireeeprom::test {

// Distinct pages expose a preimage taken at the wrong address. Page 1
// retains the literal 00..1F vector from stage 3.
inline std::uint8_t family23Byte(std::size_t address) {
    return static_cast<std::uint8_t>((address % 32) ^ (address / 32) ^ 1u);
}

inline void attachFamily23(Wire& wire, Ds24b33Image& image, ProfileId part, RomId target, RomId peer) {
    image.ds2433 = part == ProfileId::Ds2433;
    for (std::size_t i = 0; i < image.bytes.size(); ++i) image.bytes[i] = family23Byte(i);
    wire.devices[0] = {target, true};
    wire.devices[0].ds24b33 = &image;
    wire.devices[1] = {peer, true};
}

} // namespace onewireeeprom::test
