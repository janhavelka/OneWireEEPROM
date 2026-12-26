// SPDX-License-Identifier: MIT
// Standalone client. See tests/README.md for the two independent literals.
#include "FakeBus.h"

int main() {
    using namespace onewireeeprom;
    using namespace onewireeeprom::test;
    Time time;
    Upstream upstream;
    FakeBus bus(time, upstream);
    bus.wires[1].devices[0] = {{0x02, 0x1c, 0xb8, 0x01, 0, 0, 0, 0xa2}, true};
    const auto port = bus.port(1);
    const int key = 0;
    TransportPlan plan{1, 0, 3};
    TransportBounds bounds{};
    if (!estimate(port, plan, bounds).ok()) return 1;
    TransportCall call;
    bool present = false;
    const std::uint8_t command = 0x33;
    RomId received{};
    const bool success = call.open(port, plan, bounds, {0, bounds.jobUs}, 1, &key).ok() &&
        call.reset(present).ok() && present && call.writeBlock(&command, 1).ok() &&
        call.readBlock(received.data(), received.size()).ok();
    const auto result = call.finish();
    if (!success || !result.status().ok() || result.txBytes != 1 || result.rxBytes != 8) return 2;
    if (received != RomId{0x02, 0x1c, 0xb8, 0x01, 0, 0, 0, 0xa2}) return 3;
    if (bus.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write,
                           Op::Read, Op::Unlock}) != Difference::Match) return 4;
    const auto& events = bus.trace.events;
    return events[1].selectCode == 0xe1 && events[1].readback == 0xb1 &&
           events[3].data[0] == 0x33 && !events[5].leaseAfter ? 0 : 5;
}
