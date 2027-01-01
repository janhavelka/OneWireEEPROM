// SPDX-License-Identifier: MIT
#include "FakeBus.h"

#include <algorithm>
#include <iterator>

namespace onewireeeprom::test {
namespace {
constexpr auto busy = Status::Error(Err::Busy, "Resource occupied");
constexpr auto unsafe = Status::Error(Err::PowerUnavailable, "Assist interlock");
constexpr auto failed = Status::Error(Err::Transport, "Injected failure", -7);
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid dispatch");
constexpr auto stale = Status::Error(Err::StaleBinding, "Unverified route");
constexpr auto shorted = Status::Error(Err::LineFault, "Shorted line");

// Independently check the callback table in docs/architecture.md.
ProtocolPhase phaseFor(Op op) {
    switch (op) {
    case Op::Reset: return ProtocolPhase::Reset;
    case Op::Read: return ProtocolPhase::Read;
    case Op::Write: return ProtocolPhase::Stage;
    case Op::Wait: return ProtocolPhase::None;
    case Op::Arm:
    case Op::Final: return ProtocolPhase::Copy;
    case Op::Complete:
    case Op::Disarm:
    case Op::Unlock:
    case Op::Quarantine: return ProtocolPhase::Cleanup;
    default: return ProtocolPhase::Select;
    }
}

bool romBit(const Responder& device) {
    return (device.rom[device.position / 8] & (1u << (device.position % 8))) != 0;
}

bool frozen(std::uint8_t control) {
    return control == 0x55 || control == 0xaa;
}

// Original DS24B33 Rev 6 pp. 8, 12-13. Loading a page changes only
// volatile storage. There is no documented successor to page 15.
void loadPage(Ds24b33Image& image, unsigned page) {
    image.staged = false;
    if (page >= 16) {
        image.loadedPage.reset();
        return;
    }
    image.loadedPage = page;
    std::copy_n(image.bytes.data() + page * 32, 32, image.scratchpad.data());
}

// Rev 6 Figs. 7a and 13. Feed the original wire bits before masking TA.
void feedWriteBit(Ds24b33Image& image, unsigned bit) {
    const auto feedback = (image.writeCrc ^ bit) & 1u;
    image.writeCrc = (image.writeCrc >> 1) ^ (feedback * 0xa001u);
}

void startPageWrite(Ds24b33Image& image, unsigned header) {
    image.target = (header >> 8) & 511u;
    image.loadedPage.reset();
    image.staged = false;
    image.scratchStatus = image.target % 32;
    image.incoming = image.writeCrc = 0;
    ++image.stages;
    for (unsigned bit = 0; bit < 24; ++bit) feedWriteBit(image, header >> bit);
}

// Independent bit-serial responder for Rev 16 pp. 7–12 and 19–21.
// The write CRC sees input bits. Read Scratchpad sees the loaded image.
void scratchCrc(CopyScript& script, unsigned count) {
    auto& frame = script.live.readFrame;
    unsigned crc = 0;
    const auto feed = [&](unsigned byte) {
        for (unsigned bit = 0; bit < 8; ++bit) {
            const auto carry = (crc ^ (byte >> bit)) & 1u;
            crc = (crc >> 1) ^ (carry * 0xa001u);
        }
    };
    feed(0x0f);
    feed(frame[0]);
    feed(frame[1]);
    for (unsigned i = 0; i < count; ++i) feed(script.incoming[i]);
    script.live.writeCrc = {static_cast<std::uint8_t>(~crc), static_cast<std::uint8_t>(~crc >> 8)};
    crc = 0;
    feed(0xaa);
    for (unsigned i = 0; i < 3 + count; ++i) feed(frame[i]);
    frame[3 + count] = static_cast<std::uint8_t>(~crc);
    frame[4 + count] = static_cast<std::uint8_t>(~crc >> 8);
}

void loadScratchpad(CopyScript& script, const ReadImage& image, unsigned address, unsigned i) {
    auto& frame = script.live.readFrame;
    const auto& c = image.controls;
    const auto offset = address % 8 + i;
    auto value = script.incoming[i];
    if (address + i < 128) {
        if (c[address / 32] == 0x55) value = image.bytes[address + i];
        if (c[address / 32] == 0xaa) value &= image.bytes[address + i];
    } else if (address + i < 136) {
        if ((offset < 5 && frozen(c[offset])) || offset == 5 || (offset > 5 && c[5] != 0x55))
            value = c[offset];
    }
    frame[3 + i] = value;
    frame[2] = static_cast<std::uint8_t>(offset | (i == 7 ? 0u : 0x20u));
    scratchCrc(script, i + 1);
    if (i != 7 || address > 128) return;
    const bool recorded = script.copies < script.replies.size();
    script.staged = script.modelProtection || recorded;
    if (!recorded) return; // Only the literal fixture needs a queued reply.
    auto& reply = script.replies[script.copies];
    if (script.modelProtection) {
        reply.scratchpad = script.live; // Preserve the pre-copy trace, including its CRC.
        std::copy_n(frame.begin() + 3, 8, reply.stored.begin());
    } else {
        script.live = reply.scratchpad; // Explicit fixture responses, including injected faults.
    }
}

void idleIfUnmatched(Wire& wire) {
    if (wire.mode != Wire::Mode::Match && wire.mode != Wire::Mode::Selected &&
        wire.mode != Wire::Mode::ReadHeader && wire.mode != Wire::Mode::ReadMemory &&
        wire.mode != Wire::Mode::WriteScratchpad && wire.mode != Wire::Mode::WriteCrc &&
        wire.mode != Wire::Mode::ReadScratchpad && wire.mode != Wire::Mode::Authorization &&
        wire.mode != Wire::Mode::Completion) return;
    for (const auto& device : wire.devices)
        if (device.present && device.participating) return;
    wire.mode = Wire::Mode::Idle;
}

bool matches(const std::optional<Line>& actual, const Line& line) {
    return actual && actual->master == line.master && actual->channel == line.channel &&
           actual->configuration == line.configuration;
}

std::uint32_t ceilUs(std::uint32_t ns) {
    return ns / 1000 + (ns % 1000 != 0 ? 1u : 0u);
}

// Timed callbacks finish with the GPIO released. Model the interval
// independently of the caller clock and of the upstream reservation.
std::uint64_t wireTime(Event& e, const Wire& wire, const LineEnvelope& line) {
    const bool reset = e.op == Op::Reset;
    const bool early = e.fault == Fault::EarlyReturn;
    const auto tick = line.tickUs * 1000ULL;
    const auto idle = early && !reset ? 0u : line.recoveryNs;
    if (!wire.shorted && e.fault != Fault::LostRelease) e.reply.idleNs = idle;
    if (reset) {
        const auto low = wire.resetPulse.value_or(line.resetLow);
        const auto high = line.resetHighNs - (early ? std::min<std::uint64_t>(tick, line.resetHighNs) : 0);
        e.reply.resetHighNs = static_cast<std::uint32_t>(high);
        e.reply.beforeResetNs = line.beforeResetNs - (e.fault == Fault::ShortRecovery ? 1u : 0u);
        if (wire.measurePulses && e.fault != Fault::Fail && !wire.shorted) e.reply.resetLow = low;
        // Include rise from the end of presence to the start of final idle.
        const auto ns = std::uint64_t{line.beforeResetNs} + low.maxNs + high + line.riseNs;
        return (ns + 999) / 1000;
    }
    const auto slots = e.op == Op::Triplet ? 3ULL :
                       e.op == Op::Read || e.op == Op::Write ? e.requested * 8ULL : 1ULL;
    return (slots * line.slot.maxNs + 999) / 1000;
}
} // namespace

void Wire::clear() {
    mode = Mode::Idle;
    command = slots = 0;
    for (auto& device : devices) {
        device.participating = false;
        device.position = 0;
    }
}

#ifdef OWE_OVERDRIVE_TRACE
bool Wire::reset(TimingWindow low, bool controllerFast) {
#else
bool Wire::reset() {
#endif
    if (mode == Mode::WriteScratchpad && slots % 8) {
        for (auto& device : devices) {
            if (!device.present || !device.participating || !device.ds24b33) continue;
            device.ds24b33->scratchStatus |= 0x20;
            device.ds24b33->staged = false;
        }
    }
    clear();
    mode = Mode::Command;
    bool presence = false;
    for (auto& device : devices) {
#ifdef OWE_OVERDRIVE_TRACE
        if (!device.present) continue;
        // The entire emitted interval must establish a speed. A short
        // reset can preserve overdrive but cannot recover an unknown peer.
        const bool lowVoltageE04 = device.ds28e04 && supplyMv <= 4500;
        const bool shortPulse = low.minNs <= low.maxNs && low.maxNs <= 80000;
        if (!device.fastOnly && !shortPulse) {
            device.fast = false;
            device.speedUnknown = low.minNs > low.maxNs || low.minNs < (lowVoltageE04 ? 504000u : 480000u);
        }
        // A preserved speed alone does not establish a valid reset or
        // a response at the controller's sampling speed.
        if (device.speedUnknown || shortPulse != (device.fastOnly || device.fast) ||
            (shortPulse && low.minNs < (lowVoltageE04 ? 53000u : 48000u)) ||
            controllerFast != shortPulse) continue;
#endif
        device.participating = device.present;
        presence |= device.present;
    }
    return presence;
}

// Each device pulls low independently. No discrepancy stack or ROM enumeration.
bool Wire::slot(bool released) {
    bool high = released;
    if (mode == Mode::ReadRom || (mode == Mode::Search && slots < 2)) {
        for (auto& device : devices) {
            if (!device.present || !device.participating || device.position >= 64) continue;
            const bool bit = romBit(device);
            high &= mode == Mode::Search && slots == 1 ? !bit : bit;
            if (mode == Mode::ReadRom) ++device.position;
        }
        if (mode == Mode::Search) {
            ++slots;
            if (samplesLow) return false;
        }
        return high;
    }
    // Both Search and Match reach memory functions (DS2431 Fig. 9a).
    if (mode == Mode::Selected) {
        bool custom = false;
        for (const auto& device : devices) {
            if (!device.present || !device.participating || !device.selectedSlot) continue;
            high &= device.selectedSlot(device.context, slots, released);
            custom = true;
        }
        if (custom) {
            ++slots;
            return high;
        }
        for (const auto& device : devices) {
            if (device.present && device.participating &&
                (device.image || device.scratchpad || device.ds24b33)) {
                mode = Mode::ReadHeader;
                command = 0;
                break;
            }
        }
    }
    if (mode == Mode::ReadHeader) {
        // DS2431 Rev 16 Fig. 7b and pp. 12, 21. F0, TA1 and TA2 are
        // sent low bit first. The stream has no appended CRC.
        if (released) command |= 1u << slots;
        ++slots;
        if (slots == 8 && command == 0x0f) {
            for (auto& device : devices) {
                if (!device.present || !device.participating || !device.script) continue;
                device.script->staged = false;
                device.scratchpad = nullptr;
            }
        } else if (slots == 8 && command == 0xaa) {
            slots = 0;
            mode = Mode::ReadScratchpad;
        } else if (slots == 8 && command == 0x55) {
            for (auto& device : devices)
                if (device.present && device.participating && device.ds24b33)
                    ++device.ds24b33->copyCommands;
        } else if (slots == 24) {
            if ((command & 0xffu) == 0x0f) {
                for (auto& device : devices) {
                    if (!device.present || !device.participating) continue;
                    if (device.ds24b33) startPageWrite(*device.ds24b33, command);
                    if (!device.script) continue;
                    auto& script = *device.script;
                    ++script.stages;
                    script.incoming.fill(0);
                    script.live = {};
                    auto& frame = script.live.readFrame;
                    frame[0] = static_cast<std::uint8_t>(command >> 8);
                    frame[1] = static_cast<std::uint8_t>(command >> 16);
                    frame[2] = static_cast<std::uint8_t>(0x20 | (frame[0] & 7));
                    // OWE-Q018 fixture assumption for a reset before a
                    // whole byte arrives: one zero byte followed by CRC.
                    scratchCrc(script, 1);
                    device.scratchpad = &script.live;
                }
                slots = 0;
                mode = Mode::WriteScratchpad;
                return high;
            }
            if ((command & 0xffu) == 0x55) {
                mode = Mode::Authorization;
                return high;
            }
            if ((command & 0xffu) != 0xf0) {
                mode = Mode::Idle;
                return high;
            }
            for (auto& device : devices) {
                if (!device.present || !device.participating) continue;
                if (device.ds24b33) {
                    auto& image = *device.ds24b33;
                    ++image.frames;
                    image.target = (command >> 8) & 0x1ffu;
                    if (!image.ds2433) loadPage(image, image.target / 32);
                } else if (device.image) ++device.image->frames;
            }
            slots = 0;
            mode = Mode::ReadMemory;
        }
    } else if (mode == Mode::Authorization) {
        if (released) command |= 1u << slots;
        if (++slots == 32) {
            for (auto& device : devices) {
                if (!device.present || !device.participating) continue;
                if (device.ds24b33) {
                    // Rev 6 Fig. 7b. Match all flags, index with E[4:0].
                    // Model a possible copy even after AA, PF or an F0 reload.
                    auto& image = *device.ds24b33;
                    const auto start = image.target % 32;
                    const auto end = image.scratchStatus & 0x1fu;
                    if (image.target >= image.bytes.size() || end < start ||
                        command != (0x55u | (image.target << 8) | (image.scratchStatus << 24))) continue;
                    const auto& data = image.nextStored ? *image.nextStored : image.scratchpad;
                    std::copy(data.begin() + start, data.begin() + end + 1,
                              image.bytes.begin() + image.target);
                    image.nextStored.reset();
                    image.scratchStatus |= 0x80;
                    image.staged = false;
                    ++image.copies;
                    mode = Mode::Completion;
                    continue;
                }
                if (!device.image || !device.script || !device.scratchpad) continue;
                auto& script = *device.script;
                auto& frame = script.live.readFrame;
                const unsigned address = frame[0];
                if (!script.staged || (!script.modelProtection && script.copies >= script.replies.size()) ||
                    address > 128 || address % 8 || frame[1] || (frame[2] & 0x7f) != 7 ||
                    command != (0x55u | (address << 8) | (unsigned{frame[2]} << 24))) continue;
                auto& controls = device.image->controls;
                if (script.modelProtection && frozen(controls[4]) &&
                    (address == 128 || controls[address / 32] == 0x55)) continue;
                const auto* data = script.modelProtection ? frame.data() + 3 :
                    script.replies[script.copies].stored.data();
                ++script.copies;
                if (address == 128) std::copy_n(data, 8, controls.begin());
                else std::copy_n(data, 8, device.image->bytes.begin() + address);
                frame[2] |= 0x80;
                scratchCrc(script, 8);
                mode = Mode::Completion;
            }
            slots = 0;
            if (mode != Mode::Completion) mode = Mode::Idle;
        }
    } else if (mode == Mode::Completion) {
        for (auto& device : devices) {
            if (!device.present || !device.participating) continue;
            if (device.ds24b33) {
                auto& image = *device.ds24b33;
                high &= (image.completion & (1u << slots)) != 0;
                if (slots == 7) ++image.completions;
                continue;
            }
            if (!device.script || !device.script->copies) continue;
            auto& script = *device.script;
            const auto response = script.copies <= script.replies.size() ?
                script.replies[script.copies - 1].completion : CopyReply{}.completion;
            high &= (response & (1u << slots)) != 0;
            if (slots == 7) ++script.completions;
        }
        if (++slots == 8) slots = 0; // Both parts repeat completion until reset.
    } else if (mode == Mode::WriteScratchpad) {
        bool more = false;
        for (auto& device : devices) {
            if (!device.present || !device.participating) continue;
            if (device.ds24b33) {
                auto& image = *device.ds24b33;
                const auto offset = image.target % 32 + slots / 8;
                if (offset >= 32) continue;
                feedWriteBit(image, released);
                if (released) image.incoming |= 1u << (slots % 8);
                if (slots % 8 == 7) {
                    image.scratchpad[offset] = static_cast<std::uint8_t>(image.incoming);
                    image.incoming = 0;
                    image.scratchStatus = offset;
                    image.staged = true;
                }
                more |= offset < 31 || slots % 8 != 7;
                continue;
            }
            const auto address = command >> 8;
            const auto bits = (8 - address % 8) * 8;
            if (slots >= bits) continue;
            more |= slots + 1 < bits;
            if (!device.script || !device.image) continue;
            if (released) device.script->incoming[slots / 8] |= static_cast<std::uint8_t>(1u << (slots % 8));
            if (slots % 8 == 7) loadScratchpad(*device.script, *device.image, address, slots / 8);
        }
        ++slots;
        if (!more) {
            slots = 0;
            mode = Mode::WriteCrc;
        }
    } else if (mode == Mode::WriteCrc || mode == Mode::ReadScratchpad) {
        const auto bit = slots % 8;
        const auto index = slots / 8;
        bool more = false;
        for (const auto& device : devices) {
            if (!device.present || !device.participating) continue;
            if (device.ds24b33) {
                const auto& image = *device.ds24b33;
                unsigned value = 0xff;
                unsigned end = 2;
                if (mode == Mode::WriteCrc) {
                    if (index < 2) value = ~image.writeCrc >> (index * 8);
                } else {
                    const auto start = image.target % 32;
                    end = 3 + 32 - start;
                    if (index == 0) value = image.target;
                    else if (index == 1) value = image.target >> 8;
                    else if (index == 2) value = image.scratchStatus;
                    else if (index < end) value = image.scratchpad[start + index - 3];
                }
                high &= (value & (1u << bit)) != 0;
                more |= slots + 1 < end * 8;
                continue;
            }
            unsigned end = mode == Mode::WriteCrc ? 2u : 13u;
            // OWE-Q018: only the generated short fixture puts CRC right
            // after the prefix. Allow an explicit reply with a different tail.
            if (mode == Mode::ReadScratchpad && device.script && !device.script->staged &&
                device.scratchpad == &device.script->live) {
                const auto& frame = device.script->live.readFrame;
                end = 6u + (frame[2] & 7u) - (frame[0] & 7u);
            }
            more |= slots + 1 < end * 8;
            if (!device.scratchpad || index >= end) continue;
            const auto& reply = *device.scratchpad;
            const auto value = mode == Mode::WriteCrc ? reply.writeCrc[index] : reply.readFrame[index];
            high &= (value & (1u << bit)) != 0;
        }
        ++slots;
        if (!more) mode = Mode::Idle;
    } else if (mode == Mode::ReadMemory) {
        const auto bit = slots % 8;
        bool more = false;
        for (const auto& device : devices) {
            if (!device.present || !device.participating) continue;
            if (device.ds24b33) {
                auto& image = *device.ds24b33;
                const auto address = image.target + slots / 8;
                if (address >= 512) continue;
                const auto value = image.ds2433 ? image.bytes[address] : image.scratchpad[address % 32];
                high &= (value & (1u << bit)) != 0;
                if (!image.ds2433 && bit == 7 && address % 32 == 31) loadPage(image, address / 32 + 1);
                more |= address < 511;
            } else if (device.image) {
                const auto address = (command >> 8) + slots / 8;
                if (address >= 136) continue;
                const auto& image = *device.image;
                const auto value = address < 128 ? image.bytes[address] : image.controls[address - 128];
                high &= (value & (1u << bit)) != 0;
                more |= address < 135;
            }
        }
        ++slots;
        if (bit == 7 && !more) mode = Mode::Idle;
    } else if (mode == Mode::Command) {
        if (released) command |= 1u << slots;
        if (++slots == 8) {
            switch (command) {
            case 0x33: mode = Mode::ReadRom; break;
            case 0x55: mode = Mode::Match; break;
#ifdef OWE_OVERDRIVE_TRACE
            case 0x69: mode = Mode::Match; break;
            case 0x3c:
                for (auto& device : devices)
                    if (device.participating) device.fast = true;
                mode = Mode::Selected;
                break;
#endif
            case 0xec:
                for (auto& device : devices)
                    if (device.participating)
                        device.participating = device.conditional && device.conditional(device.context);
                mode = Mode::Search;
                break;
            case 0xf0: mode = Mode::Search; break;
            default: mode = Mode::Idle; break;
            }
            slots = 0;
        }
    } else if (mode == Mode::Match || (mode == Mode::Search && slots == 2)) {
        // DS2431 Rev 16 p.14 and DS24B33 Rev 6 p.16, Fig. 9a.
        // Match has the same 64 decisions as Search without the read pairs.
        slots = 0;
        for (auto& device : devices) {
            if (!device.present || !device.participating || device.position >= 64) continue;
            device.participating = romBit(device) == released;
            if (++device.position == 64 && device.participating) mode = Mode::Selected;
#ifdef OWE_OVERDRIVE_TRACE
            // A mismatch does not clear a prior OD flag (DS24B33 Fig.9b).
            if (command == 0x69 && device.position == 64 && device.participating) device.fast = true;
#endif
        }
        idleIfUnmatched(*this);
    }
    return high;
}

void Trace::append(Event e) {
    e.sequence = total++;
    if (e.sequence >= skip && size < capacity && size < events.size()) events[size++] = e;
    if (observe) observe(observer, e);
}

Difference Trace::compare(std::initializer_list<Op> calls) const {
    if (size != total) return Difference::Truncated;
    std::size_t i = 0;
    for (auto op : calls) {
        if (i == size) return op == Op::Unlock ? Difference::MissingRelease : Difference::MissingCall;
        if (events[i].sequence != i) return Difference::Gap;
        if (events[i].op != op) return size > calls.size() ? Difference::ExtraCall : Difference::Order;
        ++i;
    }
    return i == size ? Difference::Match : Difference::ExtraCall;
}

Difference Trace::bit(std::size_t i, bool expected) const {
    if (size != total) return Difference::Truncated;
    if (i >= size) return Difference::MissingCall;
    const auto& e = events[i];
    if (e.sequence != i) return Difference::Gap;
    if (e.op != Op::WriteBit || e.transferred != 1) return Difference::Order;
    return e.data[0] == expected ? Difference::Match : Difference::Bit;
}

FakeBus::FakeBus(Time& time, Upstream& upstream, Power power)
    : time_(time), upstream_(upstream), power_(power) {}

FakeBus::Context& FakeBus::get(void* p) {
    return *static_cast<Context*>(p);
}

Transport FakeBus::port(std::uint32_t channel) {
    Transport t{};
    if (channel >= 2) return t;
    t.context = t.ownerContext = &contexts_[channel];
    t.line = {this, channel, wires[channel].owner.configuration};
    t.tickUs = 1;
    t.callbackUs = 5;
    t.upstreamUs = 4;
    t.owner = [](void* p) {
        auto& c = get(p);
        ++c.bus.trace.owners;
        return c.bus.wires[c.channel].owner;
    };
    t.master = [](void* p) {
        auto& bus = get(p).bus;
        ++bus.trace.snapshots;
        auto state = bus.state_;
        if (bus.nextAssist) {
            state.assist = *bus.nextAssist;
            bus.nextAssist.reset();
        }
        return state;
    };
    t.nowUs = [](void* p) {
        auto& bus = get(p).bus;
        ++bus.trace.clocks;
        if (bus.pause && bus.trace.total == bus.pause->afterEvents && ++bus.pause->samples == 3) {
            bus.time_.advance(bus.pause->resumeUs - bus.time_.caller);
            bus.pause.reset();
        }
        return bus.time_.caller;
    };
    t.quarantine = [](void* p) {
        auto& c = get(p);
        auto& bus = c.bus;
        Event e{};
        e.op = Op::Quarantine;
        e.channel = c.channel;
        e.mode = bus.wires[c.channel].mode;
        e.start = e.end = bus.time_.us;
        e.leaseBefore = e.leaseAfter = bus.state_.lease;
        e.before = bus.state_.assist;
#ifdef OWE_OVERDRIVE_TRACE
        // Skip may already have moved the peers before a failed
        // controller switch. Keep the reservation but retire all evidence.
        bus.invalidate();
#endif
        e.after = bus.state_.assist = Assist::Uncertain;
        e.speed = bus.state_.speed;
        e.apu = bus.state_.apu;
        e.reply = {Status::Ok(), ProtocolPhase::Cleanup};
        bus.trace.append(e);
    };
    t.acquire = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Acquire); };
    t.unlock = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Unlock); };
    t.select = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Select); };
    t.recover = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Recover); };
    t.reset = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Reset); };
    t.readBit = [](void* p, const Dispatch& d) { return invoke(p, d, Op::ReadBit); };
    t.writeBit = [](void* p, const Dispatch& d, bool b) { return invoke(p, d, Op::WriteBit, b); };
    t.wait = [](void* p, const Dispatch& d, std::uint32_t us) { return invoke(p, d, Op::Wait, false, us); };
    t.maxTxBytes = t.maxRxBytes = Event::block;
    t.writeBlock = [](void* p, const Dispatch& d, const std::uint8_t* src, std::size_t n) {
        return invoke(p, d, Op::Write, false, 0, src, nullptr, n);
    };
    t.readBlock = [](void* p, const Dispatch& d, std::uint8_t* dst, std::size_t n) {
        return invoke(p, d, Op::Read, false, 0, nullptr, dst, n);
    };
    t.shared = t.triplet = t.overdrive = t.activePullup = true;
    t.search = [](void* p, const Dispatch& d, bool b) { return invoke(p, d, Op::Triplet, b); };
    t.speed = [](void* p, const Dispatch& d, WireSpeed speed) {
        return invoke(p, d, Op::Speed, speed == WireSpeed::Overdrive);
    };
    t.apu = [](void* p, const Dispatch& d, bool on) { return invoke(p, d, Op::Apu, on); };
    if (power_ != Power::HostOnly) {
        t.switched = power_ == Power::ExternalCutoff;
        t.autonomous = true;
        t.supply = CopySupply{800, 2800, 5250, t.switched ? 5u : 0u, 10005};
        t.arm = [](void* p, const Dispatch& d, bool b, std::uint32_t us) {
            return invoke(p, d, Op::Arm, b, us);
        };
        t.disarm = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Disarm); };
        t.finalSlot = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Final); };
        t.complete = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Complete); };
    }
    return t;
}

bool FakeBus::armed() const {
    return state_.assist == Assist::Armed && time_.us - armStart_ < armUs_;
}

bool FakeBus::powered() const {
    // Measure elapsed time from the edge even when the cutoff wraps.
    const auto edge = cutoff_ - interval_;
    return triggered_ && time_.us - edge < interval_;
}

std::uint32_t FakeBus::waitUntilSafe() const {
    const auto elapsed = time_.us - (cutoff_ - interval_);
    const auto total = interval_ + recoveryUs_; // Checked at arm.
    return triggered_ && elapsed < total ? total - static_cast<std::uint32_t>(elapsed) : 0;
}

void FakeBus::invalidate() {
    state_.invalidate();
    for (auto& wire : wires) wire.clear();
    status_ = {};
}

Reply FakeBus::invoke(void* p, const Dispatch& d, Op op, bool argument, std::uint32_t duration,
                      const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) {
    auto& c = get(p);
    auto& bus = c.bus;
    auto& wire = bus.wires[c.channel];
    auto& state = bus.state_;
    Event e{};
    e.op = op;
    e.channel = c.channel;
    e.armId = d.armId;
    e.argument = argument;
    e.duration = duration;
    if (op == Op::Arm) e.unit = wire.unit;
    if (op == Op::Final || op == Op::Complete || op == Op::Disarm) e.unit = bus.unit_;
    e.requested = length;
    e.shorted = wire.shorted;
    e.leaseBefore = state.lease;
    e.before = state.assist;
    e.reply.phase = d.phase;
    std::optional<Err> cause;
    for (const auto& fault : bus.faults) {
        if (fault.event == bus.trace.total && fault.fault != Fault::None) {
            e.fault = fault.fault;
            e.faultIndex = fault.index;
            cause = fault.cause;
            break;
        }
    }
    // Delay delivery to the backend with the host frozen. At acceptance
    // the unused-arm timer and final slot compete for the same reservation.
    if (op == Op::Final && bus.armed() && d.armId == bus.armId_ &&
        (e.fault == Fault::ExpiredArm || e.fault == Fault::ExpiryRace)) {
        const auto left = static_cast<std::uint32_t>(bus.armExpiry() - bus.time_.us);
        bus.time_.advance(e.fault == Fault::ExpiryRace ? left - 1 : left, true);
    }
    e.start = bus.time_.us;
    if (e.fault == Fault::Remove && e.faultIndex < std::size(wire.devices)) {
        auto& device = wire.devices[e.faultIndex];
        device.present = device.participating = false;
        idleIfUnmatched(wire);
    }
    const auto callerStart = bus.time_.caller;
    e.reply.status = bus.execute(e, d, tx, rx);
    if (cause) e.reply.status = Status::Error(*cause, failed.msg, failed.detail);
    e.reply.count = e.transferred;
    if (e.fault == Fault::Excess) ++e.reply.count; // Lie only in the report.
    if (e.fault == Fault::ShortSuccess) e.reply.count = e.faultIndex;
    switch (e.fault) {
    case Fault::WrongPhase: e.reply.phase = ProtocolPhase::Reset; break;
    case Fault::UnexpectedCopy: e.reply.copy = CopyState::Possible; break;
    case Fault::MissingFinal:
        if (op == Op::Final && e.transferred) e.reply = {};
        break;
    case Fault::ShortFinalClock: bus.time_.caller = callerStart + 1; break;
    case Fault::UnexpectedFloor:
        // Zero is required on a continuous supply. Omit that evidence
        // there, report zero on a switch or invent a floor on disarm.
        if (op == Op::Complete && bus.power_ == Power::Continuous) e.reply.floorUs.reset();
        else e.reply.floorUs = 0;
        break;
    case Fault::LateReturn:
        if (op == Op::Unlock) bus.time_.advance(d.limitUs + 1);
        if (op == Op::Final && e.reply.status.ok()) {
            // The slot and autonomous timers are already committed.
            bus.time_.advance(d.remainingUs);
            bus.time_.advance(1);
        }
        break;
    case Fault::LostTrigger:
    case Fault::ExpiryRace:
        if (op == Op::Final && e.transferred) {
            e.reply.count = 0;
            e.reply.status = failed;
        }
        break;
    case Fault::LongSelect:
        if (op == Op::Select && e.reply.status.ok())
            bus.time_.advance(d.limitUs - static_cast<std::uint32_t>(bus.time_.us - e.start));
        break;
    case Fault::Disconnect:
        if (e.faultIndex < std::size(wire.devices)) {
            auto& device = wire.devices[e.faultIndex];
            device.present = device.participating = false;
            idleIfUnmatched(wire);
            ++wire.owner.connection;
        }
        break;
    case Fault::Cancel: wire.owner.cancelled = true; break;
    case Fault::Replace: ++wire.owner.connection; break;
    case Fault::RevisePage: ++wire.pageRevision; break;
    case Fault::Configure: ++wire.owner.configuration; break;
    case Fault::Revoke: wire.owner.authorized = false; break;
    case Fault::WithdrawAssurance: wire.owner.exclusiveRom.reset(); break;
    case Fault::BridgeReset: bus.invalidate(); break;
    case Fault::WrongChannel:
        if (op != Op::Select && state.route) state.route->channel = 1u - e.channel;
        break;
    case Fault::WrongDirection:
        if (e.reply.bits) e.reply.bits->direction = !e.reply.bits->direction;
        break;
    case Fault::BackendFull:
        e.reply.status = Status::Error(Err::BufferTooSmall, "Bridge buffer full", -17);
        e.reply.bits.reset();
        break;
    default: break;
    }
    e.end = bus.time_.us;
    e.mode = wire.mode;
    e.after = state.assist;
    e.leaseAfter = state.lease;
    e.speed = state.speed;
    e.apu = state.apu;
    bus.trace.append(e);
    return e.reply;
}

Status FakeBus::execute(Event& e, const Dispatch& d,
                        const std::uint8_t* tx, std::uint8_t* rx) {
    const auto op = e.op;
    const bool stalled = e.fault == Fault::Stall;
    if (!d.lease || d.line.master != this || d.line.channel != e.channel) return invalid;
    if (inhibited) return unsafe;
    // A low observed on the powered line invalidates the guarantee even
    // if a later callback finds it high. Never interrupt the timer.
    if (triggered_ && e.shorted && state_.lease == d.lease && matches(state_.reserved, d.line))
        state_.assist = Assist::Uncertain;
    if (d.phase != phaseFor(op)) return invalid;
    if (op == Op::Final || op == Op::Disarm || op == Op::Complete) {
        if (state_.lease != d.lease || !matches(state_.reserved, d.line)) return busy;
        if (d.armId != armId_) return stale;
        e.reply.armId = armId_;
    }
    // Cleanup can outlive the caller's budget, but every callback must
    // fit its own cap. Refusal leaves the lease and any cutoff intact.
    const bool cleanup = op == Op::Complete || op == Op::Disarm || op == Op::Unlock;
    const auto hold = op == Op::Complete ? waitUntilSafe() : 0u;
    const bool polls = op == Op::Triplet || op == Op::Read || op == Op::Write ||
                       op == Op::ReadBit || op == Op::WriteBit || op == Op::Reset;
    const bool local = op == Op::Acquire || op == Op::Unlock;
    auto& wire = wires[e.channel];
    if (e.requested > Event::block) return invalid;
    const auto wireUs = polls && d.envelope ? wireTime(e, wire, *d.envelope) : 0;
    const auto low = op == Op::Final ? ceilUs(lowNs_) : 0u;
    const auto cost = op == Op::Wait ? e.duration : local ? 1u :
                      polls ? 5u + wireUs : 2ULL + hold + low;
    if (cost > d.limitUs || (!cleanup && cost > d.remainingUs))
        return Status::Error(Err::Timeout, "Callback budget");
    if (op == Op::Acquire) {
        if (state_.lease) return busy;
        time_.advance(1, stalled);
        if (e.fault == Fault::Fail) return failed;
        state_.lease = d.lease;
        state_.reserved = d.line;
        return Status::Ok();
    }
    if (state_.lease != d.lease || !matches(state_.reserved, d.line)) return busy;
    if (op == Op::Complete) {
        if (!triggered_) return unsafe;
        if (e.fault == Fault::Interrupted && powered()) {
            // Lose the device supply mid-hold. The master's reservation
            // and autonomous timer must still run through safe recovery.
            time_.advance(static_cast<std::uint32_t>((cutoff_ - time_.us) / 2), stalled);
            e.powerLostAt = time_.us;
        }
        if (duringHold && powered()) duringHold(executor);
        // Never hold the upstream lease while waiting. The external cutoff
        // has already taken effect if another master advanced past it.
        if (e.fault == Fault::CancelAtCutoff && powered()) {
            time_.advance(static_cast<std::uint32_t>(cutoff_ - time_.us), stalled);
            e.cancelledAt = time_.us;
            wire.owner.cancelled = true;
        }
        time_.advance(waitUntilSafe(), stalled);
        if (e.fault == Fault::ReleaseTimeout) {
            // The physical timer finished. Lose release confirmation
            // while waiting out the remainder of the caller's budget.
            if (d.remainingUs > hold) time_.advance(d.remainingUs - hold);
            state_.assist = Assist::Uncertain;
            return failed;
        }
    } else if (op == Op::Recover) {
        if (waitUntilSafe() || state_.assist == Assist::Armed || state_.assist == Assist::Active)
            return unsafe;
    } else {
        const auto expected = op == Op::Final || op == Op::Disarm ? Assist::Armed : Assist::Off;
        if (state_.assist != expected || triggered_) return unsafe;
    }
    if (op == Op::Unlock) {
        if (state_.speed != WireSpeed::Standard) return unsafe;
        time_.advance(1, stalled);
        if (e.fault == Fault::Fail) return failed;
        state_.lease = nullptr;
        state_.reserved.reset();
        return Status::Ok();
    }
    if (op != Op::Select && op != Op::Recover && op != Op::Complete &&
        !matches(state_.route, d.line)) return stale;
    if (op == Op::Wait) {
        time_.advance(e.duration, stalled);
        return e.fault == Fault::Fail ? failed : Status::Ok();
    }
    if (upstream_.lease) return busy;
    upstream_.lease = this;
    e.upstreamStart = time_.us;
    auto result = e.fault == Fault::Fail ? failed : transfer(e, d, tx, rx);
    e.upstreamUs = std::max(1u, e.pollCount);
    time_.advance(e.upstreamUs, stalled);
    upstream_.lease = nullptr;
    if (wireUs) {
        time_.advance(static_cast<std::uint32_t>(wireUs), stalled);
        if (op == Op::Reset && wire.resetPulse && !wire.measurePulses) {
            // A disturbed pulse without duration evidence has no guarantee.
            e.reply.sample.reset();
            result = Status::Error(Err::LineFault, "Reset duration lost");
        }
        if (e.fault == Fault::Interrupted || e.fault == Fault::LostRelease) {
            // A partial block retains its prefix. A lone interrupted slot
            // may have emitted an edge without completing the bit.
            if (op == Op::ReadBit || op == Op::WriteBit) e.transferred = 0;
            e.reply.sample.reset();
            e.reply.bits.reset();
            wire.shorted = e.fault == Fault::LostRelease;
            result = failed;
        }
        if (op == Op::Reset && wire.measurePulses && e.reply.sample.value_or(false)) {
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_CONFIG_DS28E05
            if (state_.speed == WireSpeed::Overdrive) {
                if (d.envelope && d.envelope->presenceEndNs) {
                    e.reply.presenceDelay = TimingWindow{5000, 5000};
                    e.reply.presenceWidth = TimingWindow{16000, 16000};
                }
            } else {
#endif
            e.reply.presenceDelay = wire.delay;
            e.reply.presenceWidth = wire.width;
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_CONFIG_DS28E05
            }
#endif
        }
    }
    time_.advance(1, stalled); // Return to the owner with upstream idle.
    if (op == Op::Arm && result.ok()) armStart_ = time_.us;
    if (op == Op::Final && result.ok()) {
        // The authorized slot consumes the arm at backend acceptance.
        // Put fractional tick padding before the falling threshold.
        // The hold starts at release, exactly at callback return.
        e.lowNs = lowNs_;
        e.duration = low;
        time_.advance(low, stalled);
        e.data[0] = finalBit_;
        e.transferred = 1;
        status_.sbr = wires[e.channel].slot(finalBit_);
        triggered_ = true;
        cutoff_ = time_.us + interval_;
        state_.assist = Assist::Active;
        e.reply.copy = CopyState::Possible;
    }
    return result;
}

Status FakeBus::arm(Event& e, const Dispatch& d) {
    if (d.armId || e.shorted || !e.duration || !d.circuit || !d.supply) return unsafe;
    const auto& c = *d.circuit;
    const auto recovery = std::max(c.settleUs, d.envelope ? ceilUs(d.envelope->recoveryNs) : 0u);
    if (sequence_ == UINT64_MAX || !c.armUs || !c.guaranteed ||
        c.switched != (power_ == Power::ExternalCutoff) ||
        !matches(state_.reserved, c.line) || c.speed != state_.speed ||
        !c.envelopeId || c.envelopeId != wires[e.channel].owner.envelopeId ||
        d.supply->speed != c.speed || !d.supply->activationUs ||
        (!c.switched && *d.supply->activationUs != 0) || e.duration > d.supply->capacityUs ||
        std::uint64_t{e.duration} + c.timerErrorUs + recovery > c.releaseUs) return unsafe;
    if (d.envelope) {
        const auto& line = *d.envelope;
        const auto low = e.argument ? line.writeOne : line.writeZero;
        if (!matches(state_.reserved, line.line) || line.id != c.envelopeId ||
            line.speed != c.speed || low.minNs > low.maxNs || low.minNs <= c.edge.maxNs)
            return unsafe;
        // Model the earliest effective low end with the latest rise.
        // Fall time precedes the receiver threshold and is outside lowNs.
        lowNs_ = low.minNs - c.edge.maxNs;
    } else {
        // Raw callback tests use one tick. Synthetic overdrive vectors use
        // the common full-range write timings of the originals (pp. 2–3).
        lowNs_ = c.speed == WireSpeed::Overdrive && !e.argument ? 6000u : 1000u;
    }
    e.reply.armId = armId_ = ++sequence_;
    // Echo the same stale ticket throughout this power sequence.
    if (e.fault == Fault::ReusedArm) e.reply.armId = armId_ = e.faultIndex;
    armUs_ = c.armUs;
    floorUs_ = *d.supply->activationUs;
    recoveryUs_ = recovery;
    errorUs_ = c.timerErrorUs;
    releaseUs_ = c.releaseUs;
    finalBit_ = e.argument;
    interval_ = e.duration;
    unit_ = wires[e.channel].unit;
    state_.assist = Assist::Armed;
    return Status::Ok();
}

Status FakeBus::transfer(Event& e, const Dispatch& d, const std::uint8_t* tx, std::uint8_t* rx) {
    auto& wire = wires[e.channel];
    switch (e.op) {
    case Op::Recover:
        if (status_.busy) return busy;
        if (wire.shorted) return shorted;
        triggered_ = false;
        state_.assist = Assist::Off;
        return Status::Ok();
    case Op::Select: {
        // DS2482-800 Rev 6 p.12. Trust the readback, not the requested channel.
        e.selectCode = e.channel ? 0xe1 : 0xf0;
        if (e.fault == Fault::LostChannelReadback) {
            // The command reached the bridge. No reply proves the route
            // or continued configuration, even on a previously used port.
            invalidate();
            return Status::Error(Err::Timeout, "Channel readback timed out");
        }
        const auto selected = e.fault == Fault::WrongChannel ? 1u - e.channel : e.channel;
        e.readback = selected ? 0xb1 : 0xb8;
        if (e.readback != (e.channel ? 0xb1 : 0xb8)) {
            state_.route.reset();
            return stale;
        }
        state_.route = state_.reserved;
        state_.speed = WireSpeed::Standard;
        state_.apu = false;
        return Status::Ok();
    }
    case Op::Speed:
#ifdef OWE_OVERDRIVE_TRACE
        if (d.envelope) ++state_.generation;
#elif ONEWIRE_EEPROM_CONFIG_DS28E05
        if (d.envelope && d.envelope->speed == WireSpeed::Overdrive) ++state_.generation;
#endif
        state_.speed = e.argument ? WireSpeed::Overdrive : WireSpeed::Standard;
        return Status::Ok();
    case Op::Apu:
        state_.apu = e.argument;
        return Status::Ok();
    case Op::Arm: return arm(e, d);
    case Op::Final:
        if (!armed()) return Status::Error(Err::Timeout, "Expired arm");
        return wire.shorted ? unsafe : Status::Ok();
    case Op::Disarm:
    case Op::Complete: {
        if (e.fault == Fault::LostRelease || e.fault == Fault::Interrupted) {
            state_.assist = Assist::Uncertain;
            return failed;
        }
        if (e.op == Op::Disarm) {
            state_.assist = Assist::Off;
            return Status::Ok();
        }
        triggered_ = false;
        if (wire.shorted) return shorted;
        if (state_.assist != Assist::Active) return unsafe;
        state_.assist = Assist::Off;
        e.reply.heldUs = interval_;
        e.reply.floorUs = floorUs_;
        e.reply.safeUs = interval_ + recoveryUs_;
        // Corrupt positive evidence independently of the cutoff.
        // Even when the backend reports OK, retain the interlock.
        switch (e.fault) {
        case Fault::LateActivation:
            if (floorUs_ == UINT32_MAX) e.reply.floorUs.reset();
            else e.reply.floorUs = floorUs_ + 1;
            break;
        case Fault::EarlyRelease:
            e.reply.heldUs = interval_ > errorUs_ ? interval_ - errorUs_ - 1 : 0;
            break;
        case Fault::LateRelease: e.reply.safeUs = releaseUs_ == UINT32_MAX ? 0u : releaseUs_ + 1; break;
        case Fault::StaleCompletion: e.reply.armId = armId_ > 1 ? armId_ - 1 : UINT64_MAX; break;
        default: return Status::Ok();
        }
        state_.assist = Assist::Uncertain;
        return Status::Ok();
    }
    case Op::Reset:
    case Op::Write:
    case Op::Read:
    case Op::WriteBit:
    case Op::ReadBit:
    case Op::Triplet:
        break;
    default: return invalid;
    }

    if (wire.shorted) return shorted;
    status_.busy = true;
    status_.firstUpdated = status_.secondUpdated = false;
    if (e.op == Op::Triplet) {
        // Rev 6 p.15. Register updates precede completion. Even a stale
        // register or a stuck busy bit cannot undo a slot on the wire.
        const bool first = wire.slot(true);
        if (e.fault != Fault::StaleTriplet) {
            status_.sbr = first;
            status_.firstUpdated = true;
        }
        e.polls[e.pollCount++] = status_;
        const bool second = wire.slot(true);
        const bool direction = first == second ? (first || e.argument) : first;
        if (e.fault != Fault::StaleTriplet) {
            status_.tsb = second;
            status_.dir = direction;
            status_.secondUpdated = true;
        }
        e.polls[e.pollCount++] = status_;
        wire.slot(direction);
        e.data[0] = first;
        e.data[1] = second;
        e.data[2] = direction;
        e.transferred = 3;
    } else {
        e.polls[e.pollCount++] = status_;
        if (e.op == Op::Reset) {
#ifdef OWE_OVERDRIVE_TRACE
            const auto low = wire.resetPulse.value_or(d.envelope ? d.envelope->resetLow : TimingWindow{});
            e.reply.sample = wire.reset(low, state_.speed == WireSpeed::Overdrive);
#else
            e.reply.sample = wire.reset();
#endif
        } else if (e.op == Op::ReadBit || e.op == Op::WriteBit) {
            const bool read = e.op == Op::ReadBit;
            status_.sbr = wire.slot(read || e.argument);
            status_.firstUpdated = true;
            if (read) e.reply.sample = status_.sbr;
            e.data[0] = read ? status_.sbr : e.argument;
            e.transferred = 1;
        } else {
            if (!e.requested || e.requested > Event::block || (!tx && !rx)) {
                status_.busy = false;
                return invalid;
            }
            const bool partial = e.fault == Fault::Partial || e.fault == Fault::Interrupted ||
                                 e.fault == Fault::LostRelease;
            const auto count = partial ? std::min(e.faultIndex, e.requested) : e.requested;
            for (std::size_t i = 0; i < count; ++i) {
                if (tx) e.data[i] = tx[i];
                for (unsigned bit = 0; bit < 8; ++bit) {
                    const auto mask = static_cast<std::uint8_t>(1u << bit);
                    bool sample = wire.slot(!tx || (tx[i] & mask) != 0);
                    if (rx && e.fault == Fault::Flip && e.faultIndex == 8 * i + bit) sample = !sample;
                    if (rx && sample) e.data[i] |= mask;
                }
                if (rx && !(e.fault == Fault::OmitRx && i == e.faultIndex)) rx[i] = e.data[i];
            }
            e.transferred = count;
        }
    }
    if (e.fault == Fault::StuckBusy) {
        while (e.pollCount < 4) e.polls[e.pollCount++] = status_;
        e.reply.sample.reset();
        state_.assist = Assist::Uncertain;
        return Status::Error(Err::Timeout, "Busy poll limit");
    }
    status_.busy = false;
    e.polls[e.pollCount++] = status_;
    if (e.op == Op::Triplet) {
        if (!status_.firstUpdated || !status_.secondUpdated)
            return Status::Error(Err::Protocol, "Old triplet");
        e.reply.bits = Triplet{status_.sbr, status_.tsb, status_.dir};
    }
    if (e.transferred < e.requested) {
        e.reply.index = e.transferred;
        return failed;
    }
    return Status::Ok();
}

} // namespace onewireeeprom::test
