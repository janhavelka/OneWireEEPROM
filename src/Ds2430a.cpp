// SPDX-License-Identifier: MIT
#include "Ds2430a.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS2430A
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#ifdef OWE_DS2430A
#include "OneWireEEPROM/Driver.h"
#include "Session.h"
#include <algorithm>

namespace onewireeeprom {
namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid DS2430A extent");
constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "Unsupported DS2430A operation");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale DS2430A source");
constexpr auto denied = Status::Error(Err::Protected, "Application lock refused");
constexpr auto conflict = Status::Error(Err::ConflictingReads, "DS2430A observations differ");
constexpr auto mismatch = Status::Error(Err::VerifyMismatch, "DS2430A persistent state differs");

bool sameJob(const BusRequest& job, const MemoryRequest& request) noexcept {
    return same(job.binding, request.source.binding) && job.connection == request.source.connection &&
           job.lease.has_value() == request.borrowed;
}

// Preserve physical counts and the first cause per region even if a
// different region, a generation check or terminal cleanup prevents publication.
void account(ReadResult& part, Transfer before, Transfer after, Status status) noexcept {
    if (!status.ok()) {
        part.failed = Range{0, part.requested};
        part.transfer.primary = status;
        part.transfer.phase = after.phase;
        part.transfer.index = after.index;
    }
    part.transfer.addBytes(after.txBytes - before.txBytes, after.rxBytes - before.rxBytes);
}
} // namespace

// Rev 3/26 pp. 12-14, 16. The common intersection also checks presence,
// recovery, read sample, slot length and effective maximum low widths.
bool fitsDs2430a(const LineEnvelope& e) noexcept {
    return e.speed == WireSpeed::Standard && e.resetLow.maxNs <= 960000 &&
           e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000;
}

Status applicationFootprint(const MemoryRequest& request, MemoryPlan& plan) noexcept {
    const auto op = request.operation;
    const bool lockOnly = op == MemoryOp::ReadLock;
    if (plan.profile->id != ProfileId::Ds2430a ||
        (!lockOnly && op != MemoryOp::ReadApplication && op != MemoryOp::Capture &&
         op != MemoryOp::CopyAndLock)) return unsupported;
    const auto target = lockOnly ? ds2430aLock : ds2430aRegister;
    if (request.region.kind != target.kind) return unsupported;
    if (plan.physical.offset || plan.physical.length != target.physical.length) return invalid;
    plan.extent = target.physical;
    plan.first = {plan.extent, plan.extent.length, plan.extent};
    plan.risk = Range{};
    plan.acquisitions = lockOnly ? 2u : op == MemoryOp::Capture ? 6u : 4u;
    if (!lockOnly) plan.additional = ds2430aLock;
    if (op == MemoryOp::CopyAndLock) {
        plan.risk = plan.extent;
        plan.acquisitions = 8;
        plan.copies = 1;
        plan.copy = plan.profile->copy;
        plan.protection = Protection::Unknown;
        if (!plan.copy) return unsupported;
    }
    return Status::Ok();
}

// ADI Fig. 6 pp. 5-8. Stage a whole image and inspect it directly.
// Neither command returns CRC, address or E/S. No intervening Search or F0.
Status Session::stageDs2430a(RomId rom, bool application, const std::uint8_t* intended,
                             Selection& selection, std::size_t& accepted) noexcept {
    const std::uint8_t write[]{static_cast<std::uint8_t>(application ? 0x99 : 0x0f), 0};
    const std::uint8_t read[]{static_cast<std::uint8_t>(application ? 0xc3 : 0xaa), 0};
    const auto width = application ? 8u : 32u;
    auto status = checkTarget(rom);
    if (status.ok()) status = selectRom(rom, selection);
    if (status.ok()) status = transferSelected(selection, write, nullptr, sizeof write);
    if (!status.ok()) return status;
    const auto before = call.result_.txBytes;
    status = transferSelected(selection, intended, nullptr, width);
    const auto sent = call.result_.txBytes - before;
    if (!call.result_.txOverflow && sent <= width) accepted = sent;
    if (status.ok()) status = reselectRom(selection);
    if (status.ok()) status = transferSelected(selection, read, nullptr, sizeof read);
    if (!status.ok()) return status;
    std::uint8_t echo[32]{};
    for (unsigned i = 0; i < width; ++i) echo[i] = static_cast<std::uint8_t>(~intended[i]);
    status = receiveScratchpad(selection, echo, width);
    if (!status.ok()) return status;
    if (!std::equal(echo, echo + width, intended))
        return call.fail(Status::Error(Err::Protocol, "DS2430A scratchpad differs"));
    return Status::Ok();
}

Status verifyKeyedCopy(UnitResult& record, const std::uint8_t* intended,
                       const std::uint8_t* actual, bool persistent) noexcept {
    if (!persistent || !std::equal(actual, actual + record.physical.length, intended)) {
        record.verify = mismatch;
        return mismatch;
    }
    const auto status = record.recordAttempt(*record.attempt, CopyState::Confirmed);
    return status.ok() ? record.recordReadback(intended, actual, record.physical.length) : status;
}

// Two status samples bracket the complete observation. Each individual
// frame needs a new targeted pass on both sides, even for an FF response.
Status Session::readDs2430a(const Profile& profile, Ds2430aRead& result, bool application,
                            bool eeprom, const std::uint8_t* expected) noexcept {
    const auto rom = result.source.rom;
    result.lock.requested = 1;
    if (application) result.application.requested = 8;
    if (eeprom) result.eeprom.requested = 32;
    const auto acquire = [&](std::uint8_t opcode, std::uint8_t* data, ReadResult& part) {
        const auto before = progress();
        Selection selection{};
        const std::uint8_t header[]{opcode, 0}; // 66 key or C3 address
        auto status = checkTarget(rom);
        if (status.ok()) status = selectRom(rom, selection);
        if (status.ok()) status = readPayload(selection, header, sizeof header, {0, part.requested}, data);
        if (status.ok()) status = confirmTarget(selection);
        if (status.ok() && opcode == 0x66) ++result.lockAcquisitions;
        if (status.ok() && opcode == 0x66 && *data != 0xff && *data != 0xfc) {
            call.request_.phase = ProtocolPhase::Read;
            status = call.fail(Status::Error(Err::Protocol, "Undocumented DS2430A status", *data));
        }
        account(part, before, progress(), status);
        return status;
    };
    const auto disagree = [&](ReadResult& part) {
        call.request_.phase = ProtocolPhase::Compare;
        const auto status = call.fail(conflict);
        account(part, progress(), progress(), status);
        return status;
    };

    std::uint8_t first{}, last{};
    auto status = acquire(0x66, &first, result.lock);
    if (!status.ok()) return status;
    if (application) {
        auto& bytes = result.bytes;
        std::array<std::uint8_t, 8> second{};
        if (expected)
            for (std::size_t i = 0; i < bytes.size(); ++i) bytes[i] = static_cast<std::uint8_t>(~expected[i]);
        status = acquire(0xc3, bytes.data(), result.application);
        if (!status.ok()) return status;
        for (std::size_t i = 0; i < bytes.size(); ++i) second[i] = static_cast<std::uint8_t>(~bytes[i]);
        status = acquire(0xc3, second.data(), result.application);
        if (!status.ok()) return status;
        if (bytes != second) return disagree(result.application);
    }
    if (eeprom) {
        MemoryRead read{};
        read.source = result.source;
        std::array<std::uint8_t, 32> second{};
        const auto before = progress();
        status = readEvidence(profile, read, {0, 32}, result.memory.data(), second.data());
        account(result.eeprom, before, progress(), status);
        if (!status.ok()) return status;
    }
    status = acquire(0x66, &last, result.lock);
    if (!status.ok()) return status;
    if (first != last) return disagree(result.lock);
    result.statusByte = first;
    if (application) result.origin = first == 0xfc ? ApplicationOrigin::Persistent : ApplicationOrigin::Volatile;
    return Status::Ok();
}

Ds2430aRead Driver::inspectDs2430a(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                  MemoryOp operation, const MemoryGrant* eeprom) noexcept {
    Ds2430aRead result{};
    result.source = request.source;
    MemoryPlan plan{};
    auto status = request.operation == operation ? planMemory(request, plan) : unsupported;
    if (status.ok()) status = checkBinding(result.source);
    if (status.ok() && !sameJob(job, request)) status = stale;
    if (status.ok()) status = checkApplicationScope(request, plan, grant, eeprom);
    if (!status.ok()) {
        result.transfer.primary = status;
        return result;
    }
    Guard guard(busy_);
    Session session;
    TransportPlan wire{};
    wire.commands = plan.commandsPerCall;
    status = session.openSession(*claim_.bus, job, wire, result.source.rom, settings_.generation);
    const auto entry = session.stamp();
    result.generation = entry.generation;
    if (status.ok() && !isCurrent(result.source, entry.generation)) status = stale;
    if (status.ok()) status = session.readDs2430a(*plan.profile, result, operation != MemoryOp::ReadLock, eeprom != nullptr);
    result.transfer = session.finishSession(status);
    session.track(settings_, entry);
    if (result.transfer.status().ok()) {
        result.lock.validPrefix = result.lock.requested;
        result.application.validPrefix = result.application.requested;
        result.eeprom.validPrefix = result.eeprom.requested;
    } else {
        result.statusByte.reset();
        result.origin = ApplicationOrigin::Unknown;
        result.bytes = {};
        result.memory = {};
    }
    return result;
}

Status Session::programApplication(const MemoryRequest& request, const MemoryPlan& plan,
                                   const ApplicationPermit& permit, ApplicationResult& result) noexcept {
    call.authorized_ = &permit.authorized;
    call.liveRevision_ = permit.revision;
    call.expectedRevision_ = request.source.content;
    std::array<std::uint8_t, sizeof(std::uint64_t)> ticket{};
    call.armIds_ = ticket.data();
    auto& unit = result.unit;
    Ds2430aRead state{};
    state.source = request.source;
    auto status = readDs2430a(*plan.profile, state, true, false, permit.expected.data());
    call.request_.phase = ProtocolPhase::Compare;
    if (status.ok() && state.origin != ApplicationOrigin::Volatile) status = denied;
    if (status.ok() && state.bytes != permit.expected)
        status = Status::Error(Err::StalePreimage, "Application scratchpad changed");
    unit.compare = status;
    if (!status.ok()) return call.fail(status);

    // Equality is no skip. Permanent storage and lock are the requested effect.
    const auto intended = permit.intended;
    status = stageAndCopy(request, plan, permit.grant, {plan.extent}, intended.data(), unit,
                          AttemptKind::ApplicationLock);
    unit.write = status;
    if (status.ok()) {
        state = {};
        state.source = request.source;
        status = readDs2430a(*plan.profile, state, true, false, intended.data());
        if (status.ok()) {
            call.request_.phase = ProtocolPhase::Verify;
            result.statusByte = state.statusByte;
            status = verifyKeyedCopy(unit, intended.data(), state.bytes.data(),
                                     state.origin == ApplicationOrigin::Persistent);
        } else {
            unit.verify = status;
            if (call.result_.phase == ProtocolPhase::Read || call.result_.phase == ProtocolPhase::Compare)
                call.result_.phase = ProtocolPhase::Verify;
        }
    }
    call.completing_ = false;
    if (status.ok() && call.cancelled_) status = Status::Error(Err::Cancelled, "Cancelled during application copy");
    return call.fail(status);
}

ApplicationResult Driver::copyAndLock(BusRequest job, const MemoryRequest& request,
                                      ApplicationPermit& permit) noexcept {
    ApplicationResult result{};
    MemoryPlan plan{};
    const auto& source = request.source;
    auto status = request.operation == MemoryOp::CopyAndLock ? planMemory(request, plan) : unsupported;
    if (status.ok()) status = checkBinding(source);
    if (status.ok() && (!sameJob(job, request) || settings_.generation != permit.generation ||
        !source.content || !permit.revision || *permit.revision != source.content)) status = stale;
    if (status.ok()) status = checkApplicationScope(request, plan, permit.grant, nullptr);
    if (status.ok() && (permit.spent_ || !permit.authorized || permit.grant.copies != 1)) status = denied;
    if (!status.ok()) {
        result.write = {request.span, plan.risk, {status}};
        return result;
    }

    permit.spent_ = true;
    result.unit.physical = plan.extent;
    Guard guard(busy_);
    Session session;
    TransportPlan wire{};
    wire.commands = plan.commandsPerCall;
    wire.copy = plan.copy;
    status = session.openSession(*claim_.bus, job, wire, source.rom, permit.generation, plan.copies);
    const auto entry = session.stamp();
    if (status.ok() && !isCurrent(source, entry.generation)) status = stale;
    if (status.ok()) status = session.programApplication(request, plan, permit, result);
    const auto transfer = session.finishSession(status);
    session.track(settings_, entry);
    if (session.sourceLost() && result.statusByte) {
        result.statusByte.reset();
        result.unit.verify = stale;
        result.unit.copy = CopyState::Possible;
    }
    result.write = summarizeWrite(plan.physical, plan.risk, &result.unit, 1, transfer);
    return result;
}
} // namespace onewireeeprom
#endif
