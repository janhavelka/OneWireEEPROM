// SPDX-License-Identifier: MIT
#include "Ds24b33Fixture.h"
#include "TestSession.h"

namespace {
struct Fixture : PageLine {
    using PageLine::PageLine;
    BusTest session;
    PreparedPages prepared{};
    StagedPage staged{};
    Selection selection{};
    Fields fields{};
    bool opened{};

    std::uint32_t begin() {
        MemoryPlan plan{};
        // Use the ordinary edit estimate for the largest permitted sequence
        // here. The test session reserves no copy or power dispatch.
        const MemoryRequest budget{request.source, MemoryOp::Edit, memory, request.span};
        CHECK(planMemory(budget, plan).ok());
        TransportPlan wirePlan{};
        wirePlan.commands = plan.commandsPerCall;
        TransportBounds bounds{};
        CHECK(estimate(port, wirePlan, bounds).ok());
        CHECK(session.openSession(bus, {bus.binding(), 1, {time.caller, bounds.jobUs}, bounds},
                                  wirePlan, target, 1).ok());
        opened = true;
        return bounds.blockingUs;
    }

    Status prepare() {
        return session.preparePages(request, grant, input.data(), input.size(), prepared);
    }
    Status stage(Range page) { return session.stagePage(prepared, page, staged); }
    Status take(Range page) { return session.takeStagedPage(staged, page, selection, fields); }

    void reject(Range page) {
        const auto before = trace.total;
        CHECK(!take(page).ok() && fields == Fields{});
        CHECK(trace.total == before);
    }

    const Event& event(std::size_t index) const { return trace.events[index - trace.skip]; }

    void finish() {
        session.finishSession();
        opened = false;
    }

    ~Fixture() {
        if (opened) finish();
        for (std::size_t i = 0; i < image.bytes.size(); ++i) CHECK(image.bytes[i] == original(i));
        CHECK(image.copyCommands == 0 && !upstream.lease && !bridge.powered() && !bridge.armed());
        CHECK(bus.end().ok());
    }
};

// Source-derived literal fixture, independent of the driver's CRC and range helpers.
void send(Wire& wire, std::uint8_t byte) {
    for (unsigned bit = 0; bit < 8; ++bit) wire.slot((byte & (1u << bit)) != 0);
}

std::uint8_t receive(Wire& wire) {
    unsigned byte = 0;
    for (unsigned bit = 0; bit < 8; ++bit)
        if (wire.slot(true)) byte |= 1u << bit;
    return static_cast<std::uint8_t>(byte);
}

void matchTarget(Wire& wire) {
    CHECK(wire.reset());
    send(wire, 0x55);
    for (const auto byte : target) send(wire, byte);
}

void protocolLengths() {
    // Rev 6 pp. 9–11, 20, 22 and stage 3 vectors. The previous tail
    // remains visible even when E=30, and only E=31 clocks a CRC.
    struct Vector { Range span; Fields fields; std::array<std::uint8_t, 2> crc; };
    constexpr Vector vectors[]{
        {{0x3e, 1}, {0x3e, 0, 30}, {}},
        {{0x3e, 2}, {0x3e, 0, 31}, {0x5d, 0x7d}},
        {{0x3f, 1}, {0x3f, 0, 31}, {0x4c, 0xdc}},
    };
    for (const auto& vector : vectors) {
        Fixture f(vector.span);
        const auto* profile = resolveProfile(f.request.source.identity, target);
        CHECK(profile);
        if (!profile) return;
        const auto frame = scratchpadFrame(*profile, vector.span);
        const auto crc = vector.fields[2] == 31 ? FrameCrc::Inverted16 : FrameCrc::None;
        CHECK(frame && !frame->fullUnit && frame->endingOffset == vector.fields[2] && frame->writeCrc == crc);
        f.image.scratchpad.fill(0x99);
        const auto before = f.image.bytes;
        matchTarget(f.wire);
        send(f.wire, 0x0f);
        send(f.wire, vector.fields[0]);
        send(f.wire, 0);
        send(f.wire, vector.span.offset == 0x3f ? 0x5a : 0xa5);
        if (vector.span.length == 2) send(f.wire, 0x5a);
        if (vector.fields[2] == 31) {
            CHECK(f.wire.mode == Wire::Mode::WriteCrc);
            for (const auto byte : vector.crc) CHECK(receive(f.wire) == byte);
            CHECK(f.wire.mode == Wire::Mode::Idle && receive(f.wire) == 0xff);
        } else {
            CHECK(f.wire.mode == Wire::Mode::WriteScratchpad && f.wire.slots == 8);
        }
        matchTarget(f.wire);
        send(f.wire, 0xaa);
        for (const auto byte : vector.fields) CHECK(receive(f.wire) == byte);
        if (vector.span.offset == 0x3e) CHECK(receive(f.wire) == 0xa5);
        CHECK(receive(f.wire) == (vector.fields[2] == 30 ? 0x99 : 0x5a));
        CHECK(f.wire.mode == Wire::Mode::Idle);
        CHECK(receive(f.wire) == 0xff && receive(f.wire) == 0xff);
        CHECK(f.image.bytes == before && f.image.stages == 1);

        f.begin();
        CHECK(f.prepare().ok());
        const auto callbacks = f.trace.total;
        CHECK(f.stage(vector.span).is(Err::InvalidArgument));
        CHECK(f.trace.total == callbacks && f.image.stages == 1);
        f.reject({32, 32});
    }

    // TA is masked in the simulated device while the CRC feeds the supplied bits.
    Fixture f;
    matchTarget(f.wire);
    for (const auto byte : {0x0f, 0x3f, 0x80, 0x5a})
        send(f.wire, static_cast<std::uint8_t>(byte));
    CHECK(receive(f.wire) == 0x2d && receive(f.wire) == 0x1c);
    matchTarget(f.wire);
    send(f.wire, 0xaa);
    CHECK(receive(f.wire) == 0x3f && receive(f.wire) == 0);
    CHECK(receive(f.wire) == 0x1f && receive(f.wire) == 0x5a);

    // A partial byte sets PF and leaves the previous tail untouched.
    f.image.scratchpad.fill(0x99);
    matchTarget(f.wire);
    for (const auto byte : {0x0f, 0x3e, 0x80, 0xa5})
        send(f.wire, static_cast<std::uint8_t>(byte));
    f.wire.slot(false);
    matchTarget(f.wire);
    send(f.wire, 0xaa);
    CHECK(receive(f.wire) == 0x3e && receive(f.wire) == 0);
    CHECK(receive(f.wire) == 0x3e && receive(f.wire) == 0xa5 && receive(f.wire) == 0x99);
    CHECK(!f.image.staged);
}

void edits() {
    const auto test = [](Range span) {
        Fixture f(span);
        f.begin();
        const auto before = f.image.bytes;
        auto expected = before;
        std::copy_n(f.input.begin(), span.length, expected.begin() + static_cast<std::ptrdiff_t>(span.offset));
        const auto first = span.offset / 32 * 32;
        const auto end = (span.offset + span.length + 31) / 32 * 32;
        const auto pages = (end - first) / 32;
        CHECK(f.prepare().ok());
        CHECK(f.image.frames == 2 * pages && f.image.stages == 0);
        auto callbacks = 2 + 2 * pages * acquisition;
        CHECK(f.trace.total == callbacks);
        const auto preimage = f.session.progress();
        CHECK(preimage.rxBytes == 64 * pages && preimage.txBytes == 28 * pages);
        f.trace.size = 0;
        f.trace.skip = callbacks;
        for (auto address = first; address < end; address += 32) {
            CHECK(f.stage({address, 32}).ok());
            const auto headerIndex = callbacks + search + match;
            const auto& header = f.event(headerIndex);
            CHECK(header.op == Op::Write && header.requested == 3 && header.data[0] == 0x0f);
            CHECK(header.data[1] == (address & 0xffu) && header.data[2] == address >> 8);
            const auto& payload = f.event(headerIndex + 1);
            CHECK(payload.op == Op::Write && payload.requested == 32);
            CHECK(std::equal(payload.data.begin(), payload.data.begin() + 32, expected.data() + address));
            const auto& crc = f.event(headerIndex + 2);
            CHECK(crc.op == Op::Read && crc.requested == 2);
            if (span.offset == 0x27 && span.length == 1)
                CHECK(crc.data[0] == 0x9c && crc.data[1] == 0x6f);
            CHECK(f.event(headerIndex + 3).op == Op::Reset);
            CHECK(f.event(headerIndex + 4).op == Op::Write && f.event(headerIndex + 4).requested == 9);
            const auto& read = f.event(headerIndex + 5);
            CHECK(read.op == Op::Write && read.requested == 1 && read.data[0] == 0xaa);
            CHECK(f.event(headerIndex + 6).requested == 3 && f.event(headerIndex + 7).requested == 32);
            CHECK(f.wire.mode == Wire::Mode::Idle && f.wire.slots == 280);
            callbacks = headerIndex + 8;
            CHECK(f.trace.total == callbacks && f.image.frames == 2 * pages);
            CHECK(f.take({address, 32}).ok());
            CHECK(f.fields[0] == (address & 0xffu) && f.fields[1] == address >> 8 && f.fields[2] == 0x1f);
            CHECK(f.trace.total == callbacks);
            CHECK(std::equal(f.image.scratchpad.begin(), f.image.scratchpad.end(), expected.data() + address));
            f.trace.size = 0;
            f.trace.skip = callbacks;
        }
        const auto result = f.session.progress();
        CHECK(result.rxBytes == 101 * pages && result.txBytes == 83 * pages);
        CHECK(f.image.stages == pages && f.image.bytes == before);
    };
    for (std::size_t offset = 0; offset < 32; ++offset) test({32 + offset, 1});
    test({0, 32});
    test({255, 2});
    test({31, 34}); // Two single-byte slices around a complete page.
    test({511, 1});
    test({0, 512});
}

void readSlots() {
    Fixture f({0x27, 1}, true);
    f.begin();
    CHECK(f.prepare().ok());
    const auto before = f.trace.total;
    // Search, two Matches, 0F/TA, data, 16 CRC slots, and AA.
    constexpr auto throughReadCommand = search + 2 * match + 1 + 1 + 16 + 1;
    // Retain the final 256 responses in the bounded trace.
    f.trace.skip = before + throughReadCommand + 24;
    f.trace.size = 0;
    CHECK(f.stage({32, 32}).ok() && f.take({32, 32}).ok());
    CHECK(f.trace.total == before + throughReadCommand + 280);
    CHECK(f.trace.size == 256 && f.wire.mode == Wire::Mode::Idle);
    for (std::size_t i = 0; i < f.trace.size; ++i) CHECK(f.trace.events[i].op == Op::ReadBit);
}

void preflight() {
    {
        Fixture f;
        Driver driver;
        const auto& source = f.request.source;
        const Config config{target, source.identity, source.window, true};
        TransportBounds init{};
        CHECK(f.bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(f.bus, config, {source.binding, 1, {f.time.caller, init.jobUs}, init}).status().ok());
        MemoryPlan plan{};
        CHECK(planMemory(f.request, plan).ok());
        const BusRequest job{source.binding, 1, {f.time.caller, plan.bounds.jobUs}, plan.bounds};
        const auto before = f.trace.total;
        CHECK(driver.write(job, f.request, f.grant, {}, {}).status().is(Err::UnsupportedProfile));
        CHECK(f.trace.total == before && f.image.frames == 0 && f.image.stages == 0);
        CHECK(driver.end().ok());
    }
    for (auto identity : {ProfileId::Unknown, ProfileId::Ds24b33Unresolved, ProfileId::Ds24b33A, ProfileId::Ds2433}) {
        Fixture f;
        f.begin();
        f.request.source.identity.profile = f.grant.source.identity.profile = identity;
        const auto before = f.trace.total;
        CHECK(f.prepare().is(Err::UnsupportedProfile) && f.trace.total == before);
        CHECK(f.session.progress().txBytes == 0 && f.session.progress().rxBytes == 0);
        CHECK(f.image.frames == 0 && f.image.stages == 0);
        f.reject({32, 32});
    }
    for (std::size_t neighbor = 0; neighbor < 32; ++neighbor) {
        Fixture f;
        if (neighbor == 7) continue; // Caller byte.
        f.begin();
        f.grant.allowed.physical = neighbor < 7 ? Range{33 + neighbor, 31 - neighbor}
                                               : Range{32, neighbor};
        CHECK(f.prepare().is(Err::Protected));
        CHECK(f.image.frames == 0 && f.image.stages == 0);
        f.reject({32, 32});
    }
    for (auto span : {Range{0x27, 1}, Range{31, 2}}) {
        Fixture f(span);
        f.begin();
        const auto crossing = span.length == 2;
        f.bridge.faults[0] = {secondPreimage + (crossing ? 2 * acquisition : 0), Fault::Flip, 255};
        CHECK(f.prepare().is(Err::ConflictingReads));
        CHECK(f.image.frames == (crossing ? 4u : 2u) && f.image.stages == 0);
        f.reject({span.offset / 32 * 32, 32});
    }
    for (bool shortGrant : {false, true}) {
        Fixture crossing({31, 2});
        crossing.begin();
        if (shortGrant) crossing.grant.allowed.physical = {0, 63};
        else crossing.grant.copies = 1;
        CHECK(crossing.prepare().is(Err::Protected));
        CHECK(crossing.image.frames == 0 && crossing.image.stages == 0);
        crossing.reject({0, 32});
    }
}

void damagedFrames() {
    struct Fragment { std::size_t event, length; };
    constexpr Fragment fragments[]{
        {writeHeader, 3}, {writeHeader + 1, 32}, {writeHeader + 2, 2},
        {readFields - 1, 1}, {readFields, 3}, {readFields + 1, 32},
    };
    for (const auto fault : {Fault::ShortSuccess, Fault::Partial}) {
        for (const auto& fragment : fragments) {
            for (std::size_t count = 0; count < fragment.length; ++count) {
                Fixture f;
                f.begin();
                CHECK(f.prepare().ok());
                f.bridge.faults[0] = {fragment.event, fault, count};
                const auto expected = fault == Fault::Partial ? Err::Transport : Err::Protocol;
                CHECK(f.stage({32, 32}).is(expected));
                CHECK(f.trace.total == fragment.event + 1);
                f.reject({32, 32});
            }
        }
    }
    for (const auto& fragment : {fragments[2], fragments[4], fragments[5]}) {
        for (std::size_t bit = 0; bit < fragment.length * 8; ++bit) {
            Fixture f({0x1ff, 1});
            f.begin();
            CHECK(f.prepare().ok());
            f.bridge.faults[0] = {fragment.event, Fault::Flip, bit};
            const auto expected = fragment.event == writeHeader + 2 ? Err::Crc : Err::Protocol;
            CHECK(f.stage({480, 32}).is(expected));
            CHECK(f.trace.total == fragment.event + 1);
            f.reject({480, 32});
        }
    }
}

void missingEvidence() {
    // A block backend clocks every slot but fails to store a zero byte.
    // The address, write CRC and final data byte must all be observed.
    constexpr Range page{32, 32};
    for (const auto missing : {Injection{}, Injection{writeHeader + 2, Fault::OmitRx, 0},
                               Injection{writeHeader + 2, Fault::OmitRx, 1},
                               Injection{readFields, Fault::OmitRx, 1},
                               Injection{readFields + 1, Fault::OmitRx, 31}}) {
        const bool crc = missing.fault == Fault::None || missing.event == writeHeader + 2;
        Fixture f(crc ? Range{62, 2} : Range{63, 1});
        // 0F 20 00, 00..1D, A4 4C has inverted CRC 00 00.
        f.input[0] = crc ? 0xa4 : 0;
        f.input[1] = 0x4c;
        f.begin();
        CHECK(f.prepare().ok());
        f.trace.size = 0;
        f.trace.skip = f.trace.total;
        if (missing.fault == Fault::None) {
            CHECK(f.stage(page).ok() && f.take(page).ok());
            const auto& wire = f.event(writeHeader + 2);
            CHECK(wire.data[0] == 0 && wire.data[1] == 0);
            continue;
        }
        f.bridge.faults[0] = missing;
        CHECK(f.stage(page).is(crc ? Err::Crc : Err::Protocol));
        const auto& rx = f.event(missing.event);
        CHECK(rx.op == Op::Read && rx.reply.count == rx.requested && rx.data[missing.index] == 0);
        CHECK(f.trace.total == missing.event + 1);
        f.reject(page);
    }
}

void lifetime() {
    constexpr Range page{32, 32};
    {
        Fixture f;
        const auto limit = f.begin();
        CHECK(f.prepare().ok() && f.stage(page).ok());
        f.time.advance(limit - f.port.callbackUs - f.time.caller);
        CHECK(f.take(page).is(Err::Timeout) && f.fields == Fields{});
        const auto result = f.session.finishSession();
        f.opened = false;
        CHECK(result.primary.is(Err::Timeout) && result.cleanup && result.cleanup->ok());
    }
    for (unsigned situation = 0; situation < 9; ++situation) {
        Fixture f;
        f.begin();
        CHECK(f.prepare().ok() && f.stage(page).ok());
        if (situation == 0) {
            CHECK(f.take(page).ok());
        } else if (situation == 1) {
            const auto* profile = resolveProfile(f.request.source.identity, target);
            Page bytes{};
            MemoryRead read{};
            read.source = f.request.source;
            CHECK(profile && f.session.acquireRead(*profile, read, page, bytes.data()).ok());
            CHECK(!f.image.staged && f.image.frames == 3);
        } else if (situation == 2) {
            f.finish();
        } else if (situation == 3) {
            ++f.wire.owner.connection;
        } else if (situation == 4) {
            f.wire.owner.authorized = false;
        } else if (situation == 5) {
            f.reject({0, 32});
        } else if (situation == 6) {
            // Clocking a fictitious read CRC yields idle ones and
            // disturbs the verified operation despite retaining Match.
            std::uint8_t extra[2]{};
            CHECK(f.session.transferBlock(nullptr, extra, sizeof extra).ok());
            CHECK(extra[0] == 0xff && extra[1] == 0xff);
        } else if (situation == 7) {
            f.wire.owner.cancelled = true;
        } else {
            bool present{};
            CHECK(f.session.resetLine(present).ok() && present);
        }
        f.reject(page);
    }
}
} // namespace

int main() {
    protocolLengths();
    edits();
    readSlots();
    preflight();
    damagedFrames();
    missingEvidence();
    lifetime();
    return failures != 0;
}
