// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#include "TestSession.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <new>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

using Row = std::array<std::uint8_t, 8>;
using Fields = std::array<std::uint8_t, 3>;
constexpr RomId target{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr Region memory{RegionKind::Ordinary, {0, 128}};
constexpr Region registers{RegionKind::Control, {128, 8}};
constexpr Row open{0, 0, 0, 0, 0, 0x55, 0, 0};
constexpr std::size_t acquisition = 66 + 2 + 2 + 66;
constexpr std::size_t firstData = 2 + 66 + 2 + 1;
constexpr std::size_t firstPreimage = firstData + 2 * acquisition;
constexpr std::size_t secondPreimage = firstPreimage + acquisition;
constexpr std::size_t stageSearch = 2 + 4 * acquisition;
constexpr std::size_t writeHeader = stageSearch + 66 + 2;
constexpr std::size_t readFields = writeHeader + 6;

struct Vector {
    std::size_t start, done;
    std::uint8_t address;
    Row row;
    std::array<std::uint8_t, 2> writeCrc, readCrc;
};

// Rev 16 pp. 19–21. Preimage 00..07 except the all-FF case.
// CRCs derived offline using a separate bit-by-bit A001 recurrence.
constexpr Vector vectors[]{
    {0, 0, 0, {0x9a, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07}, {0x40, 0x89}, {0xcd, 0x74}},
    {1, 0, 0, {0x00, 0x9a, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07}, {0xe3, 0x53}, {0x6e, 0xae}},
    {2, 0, 0, {0x00, 0x01, 0x9a, 0x03, 0x04, 0x05, 0x06, 0x07}, {0xd5, 0x82}, {0x58, 0x7f}},
    {3, 0, 0, {0x00, 0x01, 0x02, 0x9a, 0x04, 0x05, 0x06, 0x07}, {0xd5, 0x86}, {0x58, 0x7b}},
    {4, 0, 0, {0x00, 0x01, 0x02, 0x03, 0x9a, 0x05, 0x06, 0x07}, {0xe6, 0x72}, {0x6b, 0x8f}},
    {5, 0, 0, {0x00, 0x01, 0x02, 0x03, 0x04, 0x9a, 0x06, 0x07}, {0xf9, 0xb4}, {0x74, 0x49}},
    {6, 0, 0, {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x9a, 0x07}, {0xa0, 0x9a}, {0x2d, 0x67}},
    {7, 0, 0, {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x9a}, {0x08, 0x33}, {0x85, 0xce}},
    {127, 0, 120, {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x9a}, {0x8b, 0xf2}, {0x05, 0x6f}},
    {31, 0, 24, {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x9a}, {0x88, 0x4c}, {0xfb, 0x6e}},
    {31, 1, 32, {0x6b, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07}, {0x8f, 0x6b}, {0xa8, 0x3c}},
    {0, 0, 0, {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, {0x8e, 0x6f}, {0x03, 0x92}},
};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    ClaimSlot slot;
    Bus bus;
    BusTest session;
    ReadImage image{};
    ScratchpadReply reply{};
    MemoryRequest request{};
    MemoryGrant grant{};
    ControlCheck history{};
    PreparedRows prepared{};
    StagedRow staged{};
    Selection selection{};
    Fields fields{};
    std::array<std::uint8_t, 2> input{0x9a, 0x6b};
    std::size_t done{};
    std::uint32_t callUs{};
    bool opened{};

    explicit Fixture(const Vector& vector = vectors[0]) : done(vector.done) {
        circuit.switched = false;
        circuit.sourceUa = 2500;
        circuit.peerUa = 800;
        circuit.sourceMinMv = 3400;
        circuit.sourceMaxMv = 5250;
        circuit.releaseUs = 12520;
        line = copyLine(circuit, false);
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{2500, 2800, 5250, 0, 12510};
        port.callbackUs = 50000;
        image.controls = open;
        for (std::size_t index = 0; index < image.bytes.size(); ++index)
            image.bytes[index] = static_cast<std::uint8_t>(index % 8);
        if (vector.row[0] == 0xff) {
            input[0] = 0xff;
            image.bytes.fill(0xff);
        }
        setReply(vector);
        wire.devices[0] = {target, true};
        wire.devices[0].image = &image;
        wire.devices[0].scratchpad = &reply;
        wire.devices[1] = {{0x23, 1, 2, 3, 4, 5, 6, 0x28}, true};
        wire.owner.exclusiveRom = target;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());

        constexpr auto id = ProfileId::Ds2431A2Plus;
        const MemorySource source{bus.binding(), port.line, 1, target, {id, 19},
                                  {7, id, 2800, 5250, -40, 85}, 27};
        const auto count = vector.start == 31 ? 2u : 1u;
        request = {source, MemoryOp::Edit, memory, {vector.start, count}};
        grant = {source, MemoryOp::Edit, memory, registers, count};
        history = {source, 1, open, request.span};
        trace.skip = stageSearch + (count == 2 ? 2 * acquisition : 0);
    }

    void setReply(const Vector& vector) {
        reply.writeCrc = vector.writeCrc;
        reply.readFrame[0] = vector.address;
        reply.readFrame[2] = 7;
        std::copy(vector.row.begin(), vector.row.end(), reply.readFrame.begin() + 3);
        std::copy(vector.readCrc.begin(), vector.readCrc.end(), reply.readFrame.begin() + 11);
    }

    void begin() {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        TransportPlan wirePlan{};
        wirePlan.commands = plan.commandsPerCall;
        TransportBounds cost{};
        CHECK(estimate(port, wirePlan, cost).ok());
        callUs = cost.blockingUs;
        CHECK(session.openSession(bus, {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds},
                                  wirePlan, target, history.generation).ok());
        opened = true;
    }

    Status prepare() {
        return session.prepareOrdinary(request, grant, history, input.data(), input.size(), prepared);
    }

    Status stageRow(std::size_t address) { return session.stageOrdinary(prepared, {address, 8}, staged); }

    Status stage() {
        const auto status = prepare();
        return status.ok() ? stageRow((request.span.offset + done) / 8 * 8) : status;
    }

    Status take(std::size_t address) { return session.takeStagedRow(staged, {address, 8}, selection, fields); }

    const Event& event(std::size_t index) const { return trace.events[index - trace.skip]; }

    ~Fixture() {
        if (opened) session.finishSession();
        CHECK(!upstream.lease && !bridge.powered() && !bridge.armed());
        CHECK(bus.end().ok());
    }
};

// OWE-Q018 leaves short-frame CRC placement open. These are fixture
// alternatives for one complete byte, each with a plausible CRC.
constexpr std::array<std::uint8_t, 13> shortReplies[]{
    {0, 0, 0x20, 0x99, 0x3e, 0x4d, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff},
    {0, 0, 0x20, 0x99, 1, 2, 3, 4, 5, 6, 7, 0x32, 0x90},
};

// DS2431 Rev 16 Figs. 7a and 7b. Exercise the responder without the
// driver's full-row staging and single-byte completion checks.
void scratchpadLifetime() {
    Wire wire{};
    ReadImage image{};
    CopyScript script{};
    script.modelProtection = true;
    auto& device = wire.devices[0];
    device = {target, true};
    device.image = &image;
    device.script = &script;
    const auto byte = [&](unsigned out = 0xff) {
        unsigned value{};
        for (unsigned bit = 0; bit < 8; ++bit)
            value |= unsigned(wire.slot((out >> bit) & 1u)) << bit;
        return value;
    };
    const auto command = [&](unsigned op) {
        CHECK(wire.reset());
        byte(0x55);
        for (auto v : target) byte(v);
        byte(op);
    };
    const auto stage = [&](unsigned address, unsigned count, unsigned value) {
        command(0x0f);
        byte(address); byte(address >> 8);
        for (unsigned i = 0; i < count; ++i) byte(value);
    };
    const auto copy = [&](unsigned es) {
        command(0x55);
        byte(0); byte(0); byte(es);
    };
    for (unsigned bits : {0u, 7u}) {
        stage(0, 0, 0);
        for (unsigned i = 0; i < bits; ++i) wire.slot(true);
        command(0xaa);
        // Fixture assumption only, including the zero byte before any whole byte arrived.
        CHECK(byte() == 0 && byte() == 0 && byte() == 0x20 && byte() == 0);
        CHECK(byte() == 0xfe && byte() == 0x27);
        copy(7);
        CHECK(!script.copies);
        copy(0x20);
        CHECK(!script.copies);
    }
    for (bool fullTail : {false, true}) {
        const auto& frame = shortReplies[fullTail ? 1 : 0];
        stage(0, 8, 0x42);
        stage(0, 1, 0x99);
        command(0xaa);
        // Keep the live TA, PF and received byte. Vary only the reply tail.
        auto alternate = script.live;
        if (fullTail) {
            std::copy(frame.begin() + 4, frame.end(), alternate.readFrame.begin() + 4);
            device.scratchpad = &alternate;
        }
        for (auto expected : frame) CHECK(byte() == expected);
        CHECK(byte() == 0xff);
        for (unsigned es : {7u, 0x20u}) {
            copy(es);
            CHECK(!script.copies && !image.bytes[0] && byte() == 0xff);
        }
        device.scratchpad = &script.live;

        Fixture f;
        f.reply.readFrame = frame;
        f.begin();
        CHECK(f.stage().is(Err::Protocol) && f.trace.total == readFields + 1);
        CHECK(!f.take(0).ok() && f.fields == Fields{});
    }
    for (unsigned address : {0u, 1u, 256u}) {
        stage(0, 8, 0x42);
        stage(address, address ? 8 : 7, 0x11);
        if (!address) wire.slot(true); // Reset in the eighth byte.
        copy(7);
        CHECK(!script.copies && !image.bytes[0]);
    }
    stage(0, 8, 0x33);
    copy(7);
    CHECK(byte() == 0xaa && byte() == 0xaa && byte() == 0xaa);
    CHECK(script.copies == 1 && image.bytes[0] == 0x33);
    command(0xaa);
    CHECK(byte() == 0 && byte() == 0 && byte() == 0x87 && byte() == 0x33);
    for (unsigned i = 1; i < 8; ++i) CHECK(byte() == 0x33);
    CHECK(byte() == 0xc9 && byte() == 0xbb);
    copy(7);
    CHECK(script.copies == 1 && image.bytes[0] == 0x33 && byte() == 0xff);
    stage(0, 8, 0x44);
    copy(7);
    CHECK(script.copies == 2 && image.bytes[0] == 0x44);
}

void literal() {
    for (const auto& vector : vectors) {
        Fixture f(vector);
        f.begin();
        const auto before = f.image.bytes;
        const auto writeHeader = f.trace.skip + 66 + 2;
        const auto readFields = writeHeader + 6;
        const auto expectedReads = vector.start == 31 ? 6u : 4u;
        CHECK(f.stage().ok());
        CHECK(f.trace.total == readFields + 3 && f.image.frames == expectedReads);
        CHECK(f.take(vector.address).ok());
        CHECK((f.fields == Fields{vector.address, 0, 7}));
        CHECK(f.trace.total == readFields + 3);
        CHECK(f.image.bytes == before && f.image.controls == open);
        const auto& header = f.event(writeHeader);
        CHECK(header.op == Op::Write && header.transferred == 3);
        CHECK(header.data[0] == 0x0f && header.data[1] == vector.address && header.data[2] == 0);
        const auto& payload = f.event(writeHeader + 1);
        CHECK(payload.op == Op::Write && payload.transferred == 8);
        CHECK(std::equal(vector.row.begin(), vector.row.end(), payload.data.begin()));
        const auto& wcrc = f.event(writeHeader + 2);
        CHECK(wcrc.op == Op::Read && wcrc.transferred == 2);
        CHECK(std::equal(vector.writeCrc.begin(), vector.writeCrc.end(), wcrc.data.begin()));
        CHECK(f.event(writeHeader + 3).op == Op::Reset);
        for (auto index : {writeHeader - 1, writeHeader + 4}) {
            const auto& match = f.event(index);
            CHECK(match.op == Op::Write && match.transferred == 9 && match.data[0] == 0x55);
            CHECK(std::equal(target.begin(), target.end(), match.data.begin() + 1));
        }
        const auto& command = f.event(writeHeader + 5);
        CHECK(command.op == Op::Write && command.transferred == 1 && command.data[0] == 0xaa);
        const auto& fields = f.event(readFields);
        CHECK(fields.op == Op::Read && fields.transferred == 3);
        CHECK(std::equal(f.fields.begin(), f.fields.end(), fields.data.begin()));
        const auto& echoed = f.event(readFields + 1);
        CHECK(echoed.op == Op::Read && echoed.transferred == 8);
        CHECK(std::equal(vector.row.begin(), vector.row.end(), echoed.data.begin()));
        const auto& rcrc = f.event(readFields + 2);
        CHECK(rcrc.op == Op::Read && rcrc.transferred == 2);
        CHECK(std::equal(vector.readCrc.begin(), vector.readCrc.end(), rcrc.data.begin()));
        if (vector.row[0] == 0xff) {
            const Region page{RegionKind::Ordinary, {0, 32}};
            Preparation history{};
            history.source = f.request.source;
            history.page = page.physical;
            history.verified.fill(0xff);
            history.transfer = f.session.progress();
            CHECK(checkPreparation({f.request.source, MemoryOp::Activate, registers, {0, 1}},
                                   history).is(Err::Protected));
        }
    }
}

void crossing() {
    Fixture f(vectors[9]);
    f.begin();
    CHECK(f.prepare().ok() && f.image.frames == 6 && f.trace.total == f.trace.skip);
    CHECK(f.stageRow(24).ok() && f.take(24).ok());
    f.setReply(vectors[10]);
    const auto second = f.trace.total;
    CHECK(f.stageRow(32).ok() && f.take(32).ok());
    CHECK(f.image.frames == 6 && f.trace.total - second == 77);
    CHECK((f.fields == Fields{32, 0, 7}));
    const auto& payload = f.event(second + 66 + 3);
    CHECK(payload.op == Op::Write && payload.transferred == 8);
    CHECK(std::equal(vectors[10].row.begin(), vectors[10].row.end(), payload.data.begin()));
}

void refusals() {
    Fixture f;
    f.begin();
    f.request.source.identity.profile = ProfileId::Ds2431Unmarked;
    CHECK(f.stage().is(Err::UnsupportedProfile) && !f.image.frames && f.trace.total == 2);

    Fixture limited;
    limited.begin();
    limited.grant.allowed.physical.length = 1;
    CHECK(limited.stage().is(Err::Protected) && !limited.image.frames && limited.trace.total == 2);

    Fixture crossing(vectors[9]);
    crossing.begin();
    crossing.history.expected[1] = crossing.image.controls[1] = 0x55;
    CHECK(crossing.stage().is(Err::Protected) && crossing.image.frames == 2);
    CHECK(crossing.trace.total < stageSearch);
}

void preflightBounds() {
    {
        Fixture f;
        f.begin();
        // An empty plan has no control-row authority, even if the
        // enclosing reservation has enough time for a nonempty edit.
        f.request.span.length = 0;
        f.grant.additional.reset();
        CHECK(f.prepare().is(Err::InvalidArgument));
        CHECK(!f.image.frames && f.trace.total == 2);
    }
    for (auto span : {Range{127, 2}, Range{1, SIZE_MAX}}) {
        Fixture f(vectors[8]);
        f.begin();
        f.history.ordinary = span;
        CHECK(f.prepare().is(Err::OutOfRange));
        CHECK(!f.image.frames && f.trace.total == 2);
    }
    {
        Fixture f;
        f.begin();
        // A one-row reservation can fit both preimages and the first
        // staging sequence, but cannot cover this whole two-row edit.
        f.request.span = f.history.ordinary = {31, 2};
        f.grant.copies = 2;
        CHECK(f.prepare().is(Err::Timeout));
        CHECK(!f.image.frames && f.trace.total == 2);
    }
    {
        Fixture f(vectors[9]);
        f.begin();
        CHECK(f.session.prepareOrdinary(f.request, f.grant, f.history, f.input.data(),
                                        1, f.prepared).is(Err::InvalidArgument));
        CHECK(!f.image.frames && f.trace.total == 2);
    }
    {
        Fixture f;
        f.begin();
        // The command count still fits, but setup and a stall have
        // consumed more than the two callback allowances for opening.
        f.time.advance(2 * f.port.callbackUs + 1);
        CHECK(f.prepare().is(Err::Timeout));
        CHECK(!f.image.frames && f.trace.total == 2);
    }
}

void preimageFaults() {
    for (auto event : {firstPreimage, secondPreimage}) {
        Fixture f;
        f.begin();
        // Both literal scratchpad CRCs would accept the damaged neighbor.
        f.reply.writeCrc = {0x50, 0x49};
        f.reply.readFrame = {0, 0, 7, 0x9a, 0, 2, 3, 4, 5, 6, 7, 0xdd, 0xb4};
        f.bridge.faults[0] = {event, Fault::Flip, 8}; // Untouched neighbor.
        CHECK(f.stage().is(Err::ConflictingReads));
        CHECK(f.trace.total == stageSearch);
        CHECK(!f.take(0).ok() && f.fields == Fields{});
    }
    Fixture missing;
    missing.begin();
    missing.bridge.faults[0] = {secondPreimage, Fault::Partial, 7};
    CHECK(!missing.stage().ok() && missing.trace.total < stageSearch);
    CHECK(!missing.take(0).ok() && missing.fields == Fields{});

    Fixture later(vectors[9]);
    later.begin();
    later.bridge.faults[0] = {firstPreimage + 2 * acquisition, Fault::Flip, 8};
    CHECK(later.stage().is(Err::ConflictingReads));
    CHECK(later.image.frames == 6 && later.trace.total == later.trace.skip);
    CHECK(!later.take(24).ok() && later.fields == Fields{});
}

void malformed() {
    for (const auto missing : {Injection{readFields, Fault::OmitRx, 0},
                               Injection{readFields + 1, Fault::OmitRx, 0}}) {
        Fixture f(vectors[1]); // Both TA1 and the unchanged first byte are zero.
        f.begin();
        f.bridge.faults[0] = missing;
        CHECK(f.stage().is(missing.event == readFields ? Err::Protocol : Err::Crc));
        CHECK(!f.take(0).ok() && f.fields == Fields{});
    }
    for (std::size_t index = 0; index < 13; ++index) {
        Fixture f;
        f.begin();
        f.reply.readFrame[index] ^= 1;
        CHECK(f.stage().is(index < 3 ? Err::Protocol : Err::Crc));
        CHECK(!f.take(0).ok() && f.fields == Fields{});
    }
    for (auto bit : {2, 3, 4, 5, 6, 7}) {
        Fixture f;
        f.begin();
        f.reply.readFrame[2] ^= static_cast<std::uint8_t>(1u << bit);
        CHECK(f.stage().is(Err::Protocol) && f.trace.total == readFields + 1);
    }
    for (std::size_t index = 0; index < 2; ++index) {
        Fixture f;
        f.begin();
        f.reply.writeCrc[index] ^= 1;
        CHECK(f.stage().is(Err::Crc) && f.trace.total == writeHeader + 3);
    }
    Fixture validCrc;
    validCrc.begin();
    validCrc.reply.readFrame[4] = 0x41; // Changed neighbor, valid CRC.
    validCrc.reply.readFrame[11] = 0x8c;
    validCrc.reply.readFrame[12] = 0xb0;
    CHECK(validCrc.stage().is(Err::Protocol));
    Fixture shortFrame;
    shortFrame.begin();
    // Candidate short CRC over AA TA1 TA2 ES and seven data bytes.
    // Under Q018, an inconsistent ending offset precludes reading that tail.
    shortFrame.reply.readFrame = {0, 0, 6, 0x9a, 1, 2, 3, 4, 5, 6, 0xdc, 0xc0, 0xff};
    CHECK(shortFrame.stage().is(Err::Protocol) && shortFrame.trace.total == readFields + 1);
    CHECK(!shortFrame.take(0).ok() && shortFrame.fields == Fields{});
    for (const auto& part : {Range{writeHeader, 3}, Range{writeHeader + 1, 8}, Range{writeHeader + 2, 2},
                             Range{readFields, 3}, Range{readFields + 1, 8}, Range{readFields + 2, 2}}) {
        for (std::size_t count = 0; count < part.length; ++count) {
            Fixture f;
            f.begin();
            f.bridge.faults[0] = {part.offset, Fault::Partial, count};
            CHECK(!f.stage().ok() && f.trace.total == part.offset + 1);
            CHECK(!f.take(0).ok() && f.fields == Fields{});
        }
    }
}

void lifetime() {
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok());
        const auto before = f.trace.total;
        CHECK(f.session.checkTarget(target).ok() && f.trace.total == before + 66);
        CHECK(f.take(0).is(Err::StaleBinding) && f.fields == Fields{});
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok());
        f.time.advance(f.callUs - f.time.caller);
        CHECK(f.take(0).is(Err::Timeout) && f.fields == Fields{});
        CHECK(f.trace.total == readFields + 3);
        const auto result = f.session.finishSession();
        f.opened = false;
        CHECK(result.primary.is(Err::Timeout) && result.cleanup && result.cleanup->is(Err::Timeout));
        TransportBounds bounds{};
        CHECK(estimate(f.port, {1, 0, 1, 0, {}, false, true}, bounds).ok());
        CHECK(f.bus.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.prepare().ok() && f.session.finishSession().status().ok());
        f.session.~BusTest();
        new (&f.session) BusTest{};
        f.begin();
        const auto before = f.trace.total;
        CHECK(f.stageRow(0).is(Err::StaleBinding) && f.trace.total == before);
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok());
        std::uint8_t sample{};
        CHECK(f.session.transferBlock(nullptr, &sample, 1).ok());
        CHECK(f.take(0).is(Err::StaleBinding) && f.fields == Fields{});
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok());
        f.wire.owner.cancelled = true;
        CHECK(f.take(0).is(Err::Cancelled) && f.fields == Fields{});
        CHECK(f.trace.total == readFields + 3);
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok());
        ++f.wire.owner.connection;
        CHECK(f.take(0).is(Err::StaleBinding) && f.fields == Fields{});
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok() && f.take(0).ok());
        CHECK(f.take(0).is(Err::StaleBinding) && f.fields == Fields{});
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok());
        CHECK(f.take(8).is(Err::StaleBinding) && f.fields == Fields{});
    }
    {
        Fixture f;
        f.begin();
        CHECK(f.stage().ok());
        CHECK(f.session.finishSession().status().ok());
        f.opened = false;
        CHECK(f.take(0).is(Err::StaleBinding) && f.fields == Fields{});
    }
}
} // namespace

int main() {
    scratchpadLifetime();
    literal();
    crossing();
    refusals();
    preflightBounds();
    preimageFaults();
    malformed();
    lifetime();
    return failures ? 1 : 0;
}
