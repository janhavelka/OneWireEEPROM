// SPDX-License-Identifier: MIT
#pragma once

// Private read extensions for Memory.cpp. Each acquisition still goes through
// the ordinary session, target checks, Match, compare and terminal cleanup.
#include "Eprom.h"
#if OWE_EPROM
#include "OneWireEEPROM/Memory.h"
#include "OneWireEEPROM/Crc.h"
#include "Session.h"
#include <algorithm>

namespace onewireeeprom {

inline bool endsEprom(const Profile& p, Range extent) noexcept {
    return extent.offset <= p.capacity && extent.length == p.capacity - extent.offset;
}

inline Status epromFootprint(const MemoryRequest& q, MemoryPlan& plan) noexcept {
    const auto& p = *plan.profile;
    const auto& map = *p.eprom;
    const auto op = q.operation;
    const auto bytes = plan.physical;
    if (!supportsOperation(p, op) || (op == MemoryOp::ReadControls) != (q.region.kind == RegionKind::Control))
        return Status::Error(Err::UnsupportedProfile, "Unsupported EPROM operation");
    plan.extent = bytes;
    plan.risk = Range{};
    if (op == MemoryOp::ReadControls) {
        if (bytes.length != 8 || bytes.offset % 8)
            return Status::Error(Err::InvalidArgument, "Expected one aligned status page");
        plan.first = {bytes, 8, bytes};
        plan.acquisitions = 1;
        return Status::Ok();
    }
    const auto status = nextUnit(p, q.region, q.span.offset, bytes.length, Boundary::Page, plan.first);
    if (!status.ok() || !bytes.length) return status;
    if (op == MemoryOp::Read) {
        plan.acquisitions = endsEprom(p, bytes) ? 1u : 2u;
        if (plan.acquisitions == 2) plan.workspaceBytes = bytes.length;
        return status;
    }
    const auto first = plan.first.physical.offset;
    const auto pages = 1 + (bytes.offset - first + bytes.length - 1) / p.pageBytes;
    plan.extent = {first, pages * p.pageBytes};
    plan.acquisitions = pages;
    plan.workspaceBytes = p.pageBytes;
    if (op == MemoryOp::ReadTmex) {
        if (q.region.physical.offset % p.pageBytes || q.region.physical.length % p.pageBytes ||
            q.hopLimit < pages || q.hopLimit > 256)
            return Status::Error(Err::InvalidArgument, "Invalid TMEX partition or visit limit");
        plan.extent = q.region.physical; // Any authorized destination in this partition.
        plan.additional = Region{RegionKind::Control, map.redirectLocks.length ? map.redirects : Range{0, 8}};
        plan.protectionScope.lock = map.redirectLocks;
        plan.acquisitions = q.hopLimit * (map.redirectLocks.length ? 3u : 2u);
        plan.workspaceBytes += 8;
    } else if (first < q.region.physical.offset ||
               first + plan.extent.length > q.region.physical.offset + q.region.physical.length) {
        return Status::Error(Err::Protected, "Page outside EPROM partition");
    }
    return status;
}

// Charge the same split payload, unsplit CRC fields and fresh ROM checks as execution.
template<class Read, class Rx>
std::uint32_t epromCommands(const MemoryRequest& q, const MemoryPlan& plan, Read read, Rx rx) noexcept {
    const bool small = plan.profile->commands.memoryCrc == FrameCrc::Split8;
    if (q.operation == MemoryOp::Read) {
        const auto count = static_cast<std::uint32_t>(plan.acquisitions);
        return count * (read(plan.extent.length) + (small ? rx(1) : 0u)) +
               (count == 1 ? rx(small ? 1u : 2u) : 0u);
    }
    const auto aa = read(8) + (small ? 2 * rx(1) : rx(2));
    if (q.operation == MemoryOp::ReadControls) return aa;
    const auto page = read(32) + (small ? 2 * rx(1) : rx(1) + 2 * rx(2));
    if (q.operation == MemoryOp::ReadTmex)
        return q.hopLimit * (page + (plan.profile->eprom->redirectLocks.length ? 2u : 1u) * aa);
    return static_cast<std::uint32_t>(plan.acquisitions) * page;
}

inline Status checkEpromFrame(const Profile& p, MemoryOp op, Range extent) noexcept {
    const bool status = op == MemoryOp::ReadControls;
    const Region region{status ? RegionKind::Control : RegionKind::Ordinary, extent};
    Range checked{};
    const auto valid = checkRange(p, region, 0, extent.length, checked);
    if (!valid.ok()) return valid;
    const auto width = status ? 8u : p.pageBytes;
    if (op != MemoryOp::Read && (extent.length != width || extent.offset % width))
        return Status::Error(Err::InvalidArgument, "Misaligned EPROM frame");
    return Status::Ok();
}

inline Status Session::readEpromFrame(const Profile& p, Selection selection, Range extent,
                                     std::uint8_t* bytes) noexcept {
    const bool small = p.commands.memoryCrc == FrameCrc::Split8;
    const bool stream = epromOp == MemoryOp::Read;
    const bool aa = epromOp == MemoryOp::ReadControls;
    const std::uint8_t opcode = stream ? 0xf0 : aa ? 0xaa : small ? 0xc3 : 0xa5;
    const std::uint8_t header[]{opcode, static_cast<std::uint8_t>(extent.offset),
                               static_cast<std::uint8_t>(extent.offset >> 8)};
    auto status = readHeader(selection, header, sizeof header);
    if (!status.ok()) return status;
    const auto check8 = [&](std::uint8_t raw, const char* message) {
        auto wire = static_cast<std::uint8_t>(~raw);
        auto result = transferSelected(selection, nullptr, &wire, 1);
        if (!result.ok() || wire == raw) return result;
        call.request_.phase = ProtocolPhase::Read;
        return call.fail(Status::Error(Err::Crc, message));
    };
    // DS2502 pp. 10-11. The header CRC is mandatory even on a partial F0.
    // DS2505/6 pp. 7, 11-12. First A5 binds the redirect to opcode and TA.
    if (small) {
        status = check8(crc8(header, sizeof header), "EPROM header CRC");
    } else if (!stream && !aa) {
        status = transferSelected(selection, nullptr, &epromRedirect, 1);
        if (status.ok())
            status = receiveCrc(selection, crc16(&epromRedirect, 1, crc16(header, sizeof header)),
                                "EPROM redirection CRC", false);
    }
    if (status.ok()) status = readBytes(selection, extent, bytes);
    if (!status.ok() || (stream && !endsEprom(p, extent))) return status;
    if (small) {
        status = check8(crc8(bytes, extent.length), "EPROM payload CRC");
        if (status.ok() && aa && bytes[7] != 0)
            return call.fail(Status::Error(Err::Protocol, "Invalid factory status byte"));
        return status;
    }
    // A5 restarts the accumulator after the redirect CRC. First AA and
    // terminal F0 include both address bytes. No continuation is accepted.
    const std::uint16_t seed = stream || aa ? crc16(header, sizeof header) : 0;
    return receiveCrc(selection, crc16(bytes, extent.length, seed), "EPROM payload CRC", false);
}

// Decode one validated link. Never mask a destination down to capacity.
// The trace itself is the bounded visited set for the current logical page.
inline Status followTmex(const Profile& p, Range partition, TmexTrace& trace,
                         std::size_t start, std::uint8_t redirect) noexcept {
    const auto next = static_cast<std::uint8_t>(~redirect);
    Range target{};
    const auto address = next * p.pageBytes;
    if (address < partition.offset ||
        !checkRange(p, {RegionKind::Ordinary, partition}, address - partition.offset, p.pageBytes, target).ok())
        return Status::Error(Err::OutOfRange, "TMEX destination outside partition", next);
    for (auto i = start; i < trace.count; ++i)
        if (trace.hops[i].physical == next)
            return Status::Error(Err::Protocol, "TMEX redirection cycle", next);
    trace.page = next;
    return Status::Ok();
}

inline Status readTmexPage(Session& session, const MemoryPlan& plan, MemoryRead& read,
                           Range logical, std::uint8_t* bytes, TmexTrace& trace,
                           std::size_t& expectedRx) noexcept {
    const auto& p = *plan.profile;
    const auto& map = *p.eprom;
    const auto start = trace.count;
    const auto logicalPage = static_cast<std::uint8_t>(logical.offset / p.pageBytes);
    trace.page = logicalPage;
    const bool locks = map.redirectLocks.length != 0;
    // recordChunk requires a complete slice budget even when the first
    // acquisition fails or earlier chains have consumed the visit limit.
    const auto visitRx = (locks ? 20u : 10u) + (p.commands.memoryCrc == FrameCrc::Split8 ? 34u : 37u);
    expectedRx = visitRx;
    const auto limit = plan.acquisitions / (locks ? 3u : 2u);
    auto* statusBytes = bytes + p.pageBytes;
    const auto statusPage = [&](std::size_t address) {
        trace.statusSpace = true;
        trace.address = address;
        session.epromOp = MemoryOp::ReadControls;
        return session.readEvidence(p, read, {address - address % 8, 8}, statusBytes, nullptr);
    };
    while (trace.count < limit) {
        const auto link = map.redirects.offset + trace.page;
        auto status = statusPage(link);
        if (!status.ok()) return status;
        const auto redirect = statusBytes[link % 8];
        bool protectedLink = false;
        if (locks) {
            const auto lock = map.redirectLocks.offset + trace.page / 8;
            status = statusPage(lock);
            if (!status.ok()) return status;
            protectedLink = !(statusBytes[lock % 8] & (1u << (trace.page % 8)));
        }
        trace.address = trace.page * p.pageBytes;
        trace.statusSpace = false;
        session.epromOp = MemoryOp::Corroborate;
        status = session.readEvidence(p, read, {trace.address, p.pageBytes}, bytes, nullptr);
        if (!status.ok()) return status;
        trace.statusSpace = true;
        trace.address = link;
        if (p.commands.memoryCrc == FrameCrc::Split16 && session.epromRedirect != redirect)
            return Status::Error(Err::ConflictingReads, "AA and A5 redirections differ");
        trace.hops[trace.count++] = {logicalPage, static_cast<std::uint8_t>(trace.page), redirect, protectedLink};
        if (redirect == 0xff) return Status::Ok();
        status = followTmex(p, plan.extent, trace, start, redirect);
        if (!status.ok()) return status;
        expectedRx += visitRx;
    }
    trace.address = trace.page * p.pageBytes;
    trace.statusSpace = false;
    return Status::Error(Err::BufferTooSmall, "TMEX visit limit exhausted");
}

inline Status readEpromSlice(Session& session, const MemoryPlan& plan, MemoryRead& read,
                              MemoryOp op, Range extent, ReadBuffer buffer, TmexTrace* trace,
                              std::size_t& expectedRx) noexcept {
    const auto& p = *plan.profile;
    const bool small = p.commands.memoryCrc == FrameCrc::Split8;
    session.epromOp = op;
    if (op == MemoryOp::ReadTmex) {
        return readTmexPage(session, plan, read, extent, buffer.workspace, *trace, expectedRx);
    }
    if (op == MemoryOp::Read) {
        expectedRx = plan.acquisitions * (extent.length + (small ? 1u : 0u));
        if (endsEprom(p, extent)) expectedRx += small ? 1u : 2u;
        return session.readEvidence(p, read, extent, buffer.data, buffer.workspace);
    }
    const bool aa = op == MemoryOp::ReadControls;
    expectedRx = extent.length + (aa || small ? 2u : 5u);
    return session.readEvidence(p, read, extent, aa ? buffer.data : buffer.workspace, nullptr);
}

} // namespace onewireeeprom
#endif
