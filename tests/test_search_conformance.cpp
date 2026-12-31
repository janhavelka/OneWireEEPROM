// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/Bus.h>
#include "support/TestLine.h"

#include <array>
#include <cstdio>

namespace {
using namespace onewireeeprom;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// docs/first-profile-evidence.md, Selection and search vectors (AN187 v1.1).
// The only fork is bit 2. FIRST takes D, NEXT takes B.
constexpr RomId D{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId B{0x23, 1, 2, 3, 4, 5, 6, 0x28};
constexpr auto interrupted = Status::Error(Err::Transport, "Direction interrupted", -31);
constexpr std::uint32_t start = UINT32_MAX - 1000, bound = 1200;

enum class Stop { None, Lost, Interrupted };
enum class Op { Acquire, Reset, Write, Read, Block, Triplet, Unlock };
struct Step {
    Op op;
    std::uint32_t us;
    bool argument;
    Reply reply;
};

// A fixed list of replies, independent of the master's choices. No responders
// or bridge model. Synthetic times use the 75 us slots in test::searchLine.
struct Replay {
    std::array<Step, 2 * 201 + 2> steps{};
    std::size_t count{}, used{};
    std::optional<Op> unexpected{};
    Line line{this, 0, 1};
    MasterState state{this, 1, nullptr, line, WireSpeed::Standard, false, Assist::Off};
    LineEnvelope envelope{};
    std::uint32_t now{start}, budget{}, lastWireBudget{}, unlockBudget{};

    Reply& expect(Op op, std::uint32_t us, std::size_t completed = 0, bool argument = false) {
        auto phase = ProtocolPhase::Select;
        if (op == Op::Reset) phase = ProtocolPhase::Reset;
        if (op == Op::Unlock) phase = ProtocolPhase::Cleanup;
        if (op == Op::Block) phase = ProtocolPhase::Stage;
        auto& step = steps.at(count++);
        step = {op, us, argument, {Status::Ok(), phase, completed}};
        if (op != Op::Acquire && op != Op::Unlock) step.reply.idleNs = 5000;
        return step.reply;
    }

    void pass(const Transport& port, const RomId& rom, bool targeted, Stop stop) {
        auto& reset = expect(Op::Reset, 1100);
        reset.sample = true;
        reset.beforeResetNs = 5000;
        reset.resetHighNs = 480000;
        if (port.maxTxBytes) expect(Op::Block, 600, 1);
        else for (unsigned i = 0; i < 8; ++i) expect(Op::Write, 75, 1, i >= 4); // F0h

        for (unsigned i = 0; i < 64; ++i) {
            const bool bit = (rom[i / 8] & (1u << (i % 8))) != 0;
            const bool lost = i == 2 && stop == Stop::Lost;
            const bool fault = i == 1 && stop == Stop::Interrupted;
            const bool first = lost || (i != 1 && bit);
            const bool second = lost || (i != 1 && !bit);
            if (port.triplet) {
                // NEXT follows the first two bits. VERIFY requests the whole ROM.
                const bool preference = targeted ? bit : rom == B && i < 2;
                auto& r = expect(Op::Triplet, 225, fault ? 2 : 3, preference);
                if (!fault) r.bits = Triplet{first, second, lost || bit};
            } else {
                expect(Op::Read, 75, 1).sample = first;
                expect(Op::Read, 75, 1).sample = second;
                if (!lost) expect(Op::Write, 75, fault ? 0 : 1, bit);
            }
            if (lost) return; // Bridge already clocked 111, software stops at 11.
            if (fault) {
                auto& r = steps[count - 1].reply;
                r.status = interrupted;
                r.index = r.count; // Two samples in a triplet or zero completed write slots.
                return;
            }
        }
    }

    Reply next(const Dispatch& d, Op op, bool argument = false) {
        if (used == count || steps[used].op != op) {
            unexpected = op;
            return {Status::Error(Err::Protocol, "Unexpected callback"), d.phase};
        }
        const auto& step = steps[used++];
        CHECK(d.phase == step.reply.phase && argument == step.argument);
        CHECK(d.remainingUs == budget - (now - start) && d.limitUs == bound);
        CHECK(d.lease && test::sameRoute(line, d.line) && d.envelope == &envelope);
        if (op == Op::Acquire) {
            CHECK(!state.lease && !state.reserved);
            state.lease = d.lease;
            state.reserved = d.line;
        }
        CHECK(state.lease == d.lease && state.reserved && state.assist == Assist::Off);
        if (op == Op::Unlock) {
            unlockBudget = d.remainingUs;
            state.lease = nullptr;
            state.reserved.reset();
        } else if (op != Op::Acquire) {
            lastWireBudget = d.remainingUs;
        }
        now += step.us;
        return step.reply;
    }

    static Replay& get(void* p) { return *static_cast<Replay*>(p); }

    template<Op op>
    static Reply control(void* p, const Dispatch& d) { return get(p).next(d, op); }

    template<Op op>
    static Reply bitControl(void* p, const Dispatch& d, bool bit) { return get(p).next(d, op, bit); }

    Transport descriptor(bool block, bool triplet) {
        Transport t{};
        t.line = line;
        envelope = test::searchLine(t);
        t.envelope = &envelope;
        t.context = t.ownerContext = this;
        t.tickUs = 1;
        t.callbackUs = bound;
        t.nowUs = [](void* p) { return get(p).now; };
        t.master = [](void* p) { return get(p).state; };
        t.owner = [](void* p) { return OwnerState{1, 1, false, true, get(p).envelope.id, UINT32_MAX}; };
        t.acquire = control<Op::Acquire>;
        t.unlock = control<Op::Unlock>;
        t.reset = control<Op::Reset>;
        t.readBit = control<Op::Read>;
        t.writeBit = bitControl<Op::Write>;
        t.recover = [](void*, const Dispatch&) { CHECK(false); return Reply{}; };
        t.wait = [](void*, const Dispatch&, std::uint32_t) { CHECK(false); return Reply{}; };
        t.quarantine = [](void*) { CHECK(false); };
        if (block) {
            t.maxTxBytes = 1;
            t.writeBlock = [](void* p, const Dispatch& d, const std::uint8_t* tx, std::size_t n) {
                CHECK(tx && n == 1 && tx[0] == 0xf0);
                return get(p).next(d, Op::Block);
            };
        }
        t.triplet = triplet;
        if (triplet) t.search = bitControl<Op::Triplet>;
        return t;
    }
};

struct Outcome {
    Transfer transfer;
    std::uint32_t lastWireBudget, unlockBudget;
};

Outcome run(bool block, bool triplet, Stop stop, const RomId* target = nullptr) {
    Replay replay;
    const auto port = replay.descriptor(block, triplet);
    const auto passes = !target && stop == Stop::None ? 2u : 1u;
    replay.expect(Op::Acquire, 10);
    replay.pass(port, target ? *target : D, target != nullptr, stop);
    if (passes == 2) replay.pass(port, B, false, stop);
    replay.expect(Op::Unlock, 10);

    Bus bus;
    CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
    TransportBounds limits{};
    CHECK(bus.estimateSearch(passes, false, limits).ok());
    const auto commands = 1u + (block ? 1u : 8u) + (triplet ? 64u : 192u);
    replay.budget = (2 + commands * passes) * bound;
    CHECK(limits.jobUs == replay.budget);
    const BusRequest request{bus.binding(), 1, {start, replay.budget}, limits};
    Transfer result{};
    if (target) {
        result = bus.checkTarget(request, *target);
    } else {
        SearchCursor cursor{};
        RomObservation found[2]{};
        const auto scan = bus.search(request, cursor, found, passes);
        result = scan.transfer;
        CHECK(!scan.canResume);
        if (stop == Stop::None) {
            CHECK(scan.complete && scan.stored == 2 && scan.valid == 2);
            CHECK(found[0].rom == D && found[1].rom == B);
            CHECK(cursor.lastDevice && cursor.rom == B && cursor.discrepancies == 2);
            CHECK(!cursor.lastDiscrepancy && !cursor.lastFamilyDiscrepancy);
        } else {
            CHECK(!scan.complete && !scan.stored && !scan.valid && !cursor.binding.bus);
        }
    }
    CHECK(replay.used == replay.count && !replay.unexpected);
    CHECK(result.txBytes == passes && !result.rxBytes && result.cleanup && result.cleanup->ok());
    CHECK(!replay.state.lease && !replay.state.reserved && bus.end().ok());
    if (stop == Stop::Interrupted) {
        CHECK(result.primary.is(Err::Transport) && result.primary.detail == interrupted.detail);
        CHECK(result.index == (triplet ? 2u : 0u));
    } else {
        CHECK(result.status().is(stop == Stop::Lost ? Err::NoDevice : Err::Ok));
    }
    if (stop != Stop::None) {
        CHECK(result.phase == ProtocolPhase::Select);
        CHECK(replay.lastWireBudget == replay.unlockBudget + (triplet ? 225u : 75u));
    }
    return {result, replay.lastWireBudget, replay.unlockBudget};
}

// Mutate the callback order under a live key, then try to release it twice.
void rejectExtras() {
    Replay replay;
    const auto port = replay.descriptor(false, false);
    replay.expect(Op::Acquire, 10);
    replay.expect(Op::Unlock, 10);
    replay.budget = 2 * bound;
    const char key{};
    Dispatch d{port.line, &key, ProtocolPhase::Select, replay.budget, bound, port.envelope};
    CHECK(port.acquire(port.context, d).status.ok());
    d.remainingUs -= 10;
    CHECK(port.writeBit(port.context, d, true).status.is(Err::Protocol));
    CHECK(replay.unexpected == Op::Write && replay.used == 1 && replay.state.lease == &key);
    d.phase = ProtocolPhase::Cleanup;
    CHECK(port.unlock(port.context, d).status.ok());
    CHECK(port.unlock(port.context, d).status.is(Err::Protocol));
    CHECK(replay.unexpected == Op::Unlock && replay.used == 2 && !replay.state.lease);
}
} // namespace

int main() {
    rejectExtras();
    for (bool block : {false, true}) for (bool triplet : {false, true}) {
        run(block, triplet, Stop::None);
        run(block, triplet, Stop::None, &D);
        run(block, triplet, Stop::None, &B);
        for (auto stop : {Stop::Lost, Stop::Interrupted}) {
            const auto scan = run(block, triplet, stop);
            const auto probe = run(block, triplet, stop, &D);
            CHECK(scan.lastWireBudget == probe.lastWireBudget && scan.unlockBudget == probe.unlockBudget);
            CHECK(scan.transfer.primary.code == probe.transfer.primary.code);
            CHECK(scan.transfer.primary.detail == probe.transfer.primary.detail);
        }
    }
    return failures ? 1 : 0;
}
