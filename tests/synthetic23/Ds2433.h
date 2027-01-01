// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

namespace onewireeeprom {
// Test registry only. Assume a fictitious 1 mA maximum and continuous
// supply through the final zero low release and the entire 5 ms interval.
// This neither derives a current rating nor qualifies a switched handoff.
constexpr Profile ds2433 = [] {
    Profile p{ProfileId::Ds2433, Manufacturer::MaximIntegrated, 0, 0x23,
              512, 32, 32, 1, 32, false,
              {ReadEffect::OverwriteTarget, CopyOrigin::LastLowZero, FrameCrc::None, 0x1f, 0x40},
              CopyRequirement{1000, 2800, 6000, 0, 5000}};
    p.startupUs = 5;
    p.maximumMv = 6000;
    p.readImplemented = p.writeImplemented = true;
    return p;
}();
bool fitsDs2433(const LineEnvelope& envelope) noexcept;
} // namespace onewireeeprom
