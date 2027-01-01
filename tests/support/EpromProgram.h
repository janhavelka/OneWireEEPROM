// SPDX-License-Identifier: MIT
#pragma once
#include "EpromPulse.h"

namespace {
constexpr Status denied = Status::Error(Err::Protected, "No irreversible authority");
constexpr Status stale = Status::Error(Err::StaleBinding, "Stale pulse reservation");
constexpr Status uncertain = Status::Error(Err::Uncertain, "Reconciliation required");
constexpr Status noPower = Status::Error(Err::PowerUnavailable, "Missing pulse evidence");

using Controls = std::array<Byte, 8>;
using Image = std::array<Byte, 128>;
enum class Outcome { Open, Pending, MissingClear, PermanentLoss, Unresolved, Spent };

struct Entry {
    unsigned chargedUs{}, reservedUs{};
    Outcome outcome{};
    std::uint64_t id{};
    Byte original{}, intended{}, observed{};
    Controls controls{};

    bool room(unsigned width) const {
        return chargedUs <= 5000 && reservedUs <= 5000 - chargedUs &&
               width <= 5000 - chargedUs - reservedUs;
    }
};

// One serialized, caller-retained record per physical device. A copy of
// this value models the durable image across a simulated process restart.
// No route, binding epoch, connection or TMEX alias creates a new budget.
struct Ledger {
    RomId rom{};
    Identity identity{};
    bool known{};
    std::uint64_t serial{};
    std::array<Entry, 128> data{};
    std::array<Entry, 8> status{};

    Entry& at(Space space, std::size_t address) {
        return space == Space::Data ? data.at(address) : status.at(address);
    }
    bool owns(const MemorySource& s) const {
        return known && rom == s.rom && identity.profile == s.identity.profile &&
               identity.provenance && identity.provenance == s.identity.provenance;
    }
};

// Grants cover the immutable value image and full physical page/status
// inspection. A correction is a new grant for one specific failed attempt.
struct Permit {
    MemorySource source{};
    std::uint64_t generation{}, nextReservation{}, failed{};
    Space space{};
    Range span{};
    Image values{};
    unsigned attempts{};
    Byte original{};
    std::size_t page{}, destination{};
    bool authorized{}, inspect{}, speedWrite{};
};

struct Result {
    Space space{};
    Range caller{};
    std::optional<Range> risk{}, affectedPage{}, destination{}, ambiguous{};
    std::optional<std::size_t> lastVerified{};
    std::size_t verified{}, skipped{};
    Status status{};
    Transfer transfer{};
    std::array<UnitResult, 128> units{};
    std::array<PulseReply, 128> pulses{};
    std::array<std::uint64_t, 128> reservations{};
};

bool subset(Byte value, Byte before) { return (value & before) == value; }

// DS2502 Rev 3/15 pp. 5-6, Fig. 5. Restrict changes to one page
// permission or one new terminal link. No implicit usage bitmap edits.
bool transition(const Permit& p, std::size_t a, Byte before, Byte value, const Controls& c) {
    if (!subset(value, before)) return false;
    if (p.space == Space::Data) return (c[0] & (1u << (a / 32))) != 0;
    if (p.space == Space::Lock)
        return a == 0 && value == (before & ~(1u << p.page));
    if (p.space != Space::Redirect || a != p.page + 1 || p.destination == 0 ||
        p.destination >= 4 || p.destination == p.page || value != 255u - p.destination)
        return false;
    for (unsigned i = 1; i <= 4; ++i)
        if (c[i] != 0xff && !(i == a && c[i] == value)) return false;
    return true;
}

class Program {
    PulseMaster& master;
    Fixture& f;
    Ledger& book;
    const Permit p;
    const Profile* profile;
    Session session;
    Deadline deadline{};
    Controls controls{};
    Image image{};
    unsigned spent{};
    Result& out;

    Status admission() const {
        const auto& s = p.source;
        if (!p.authorized || !p.inspect || p.speedWrite || !book.owns(s)) return denied;
        if (!master.isolated(s.identity.profile) || !master.supply.fits(s.identity.profile, s.route) ||
            master.supply.returnMv < f.line.population->minimumMv ||
            master.supply.returnMv > f.line.population->maximumMv ||
            master.phase != Phase::Idle || f.bridge.inhibited) return noPower;
        if (!profile || !profile->eprom || profile->manufacturer != Manufacturer::MaximIntegrated ||
            profile->documentRevision != 15 || !f.driver.isCurrent(s, p.generation) ||
            !sameSource(s, f.q.source) || f.port.master(f.port.context).generation != p.generation)
            return stale;
        const auto owner = checkOwner(f.wire.owner, {s.route, nullptr, {}, 0, 0, &f.line},
                                      s.connection, s.rom);
        if (!owner.ok()) return owner;
        return checkWindow(f.port, *profile, s.window);
    }

    bool eligible(const Entry& e, Byte value) const {
        if (!p.failed) return e.outcome == Outcome::Open;
        return e.outcome == Outcome::MissingClear && e.id == p.failed &&
               e.original == p.original && e.intended == value;
    }

    Status plan() {
        out.caller = p.span;
        out.space = p.space;
        if (!profile || !profile->eprom) return Status::Error(Err::UnsupportedProfile, "No EPROM");
        Range physical{};
        const Region region{p.space == Space::Data ? RegionKind::Ordinary : RegionKind::Control, p.span};
        const auto checked = checkRange(*profile, region, 0, p.span.length, physical);
        if (!checked.ok()) return checked;
        out.risk = physical;
        const auto pages = profile->capacity / profile->pageBytes;
        if (p.space != Space::Data) {
            if (p.page >= pages || p.span.length != 1) return denied;
            out.affectedPage = Range{p.page * profile->pageBytes, profile->pageBytes};
            if (p.space == Space::Redirect) {
                if (p.destination >= pages) return denied;
                out.destination = Range{p.destination * profile->pageBytes, profile->pageBytes};
            }
            const auto map = *profile->eprom;
            if ((p.space == Space::Lock && p.span.offset != map.pageLocks.offset + p.page / 8) ||
                (p.space == Space::Redirect && p.span.offset != map.redirects.offset + p.page) ||
                (p.space != Space::Lock && p.space != Space::Redirect)) return denied;
        }
        const auto status = admission();
        if (!status.ok()) return status;
        if (!p.span.length || (p.failed && p.span.length != 1) || p.attempts < p.span.length ||
            p.span.length > UINT64_MAX - book.serial || p.nextReservation != book.serial + 1 ||
            p.nextReservation <= master.lastReservation) return denied;
        for (std::size_t i = 0; i < p.span.length; ++i) {
            const auto a = p.span.offset + i;
            const auto& e = book.at(p.space, a);
            if (!eligible(e, p.values[i]) || e.reservedUs || !e.room(master.supply.widthUs.maximum()))
                return denied;
            out.units[i].physical = {a, 1};
        }
        return checkUnits(p.span, out.risk, out.units.data(), p.span.length);
    }

    Status read(Range range, Byte* bytes, MemoryOp op) {
        MemoryRead readback{};
        readback.source = p.source;
        session.epromOp = op;
        return session.readEvidence(*profile, readback, range, bytes, nullptr);
    }

    Status preflight() {
        auto status = read({0, 8}, controls.data(), MemoryOp::ReadControls);
        if (!status.ok()) return status;
        const auto end = p.span.offset + p.span.length;
        if (p.space == Space::Data) {
            for (auto a = p.span.offset / 32 * 32; a < end; a += 32) {
                status = read({a, 32}, image.data() + a, MemoryOp::Corroborate);
                if (!status.ok()) return status;
            }
        }
        for (auto a = p.span.offset; a < end; ++a) {
            const auto before = current(a);
            const auto& e = book.at(p.space, a);
            if (p.failed && (before != e.observed || controls != e.controls)) {
                book.at(p.space, a).outcome = Outcome::Unresolved;
                return Status::Error(Err::StalePreimage, "Correction evidence changed");
            }
            if (!transition(p, a, before, p.values[a - p.span.offset], controls)) return denied;
        }
        return Status::Ok();
    }

    Byte& current(std::size_t a) {
        return p.space == Space::Data ? image[a] : controls[a];
    }

    Status stage(Selection& selection, std::size_t a, Byte value, UnitResult& u) {
        auto status = session.checkTarget(p.source.rom);
        if (status.ok()) status = session.selectRom(p.source.rom, selection);
        const Byte frame[]{static_cast<Byte>(p.space == Space::Data ? 0x0f : 0x55),
                           static_cast<Byte>(a), 0, value};
        const auto expected = crc8(frame, sizeof frame);
        Byte received = static_cast<Byte>(~expected);
        if (status.ok()) status = session.transferSelected(selection, frame, nullptr, sizeof frame);
        if (status.ok()) {
            u.stagedBytes = 1;
            status = session.transferSelected(selection, nullptr, &received, 1);
        }
        if (!status.ok()) return status;
        if (received != expected) return Status::Error(Err::Crc, "Addressed command CRC");
        master.mark(Step::Command);
        return status;
    }

    Status guard(const Ticket& t, const Selection& selection, const Entry& e) {
        const auto& supply = master.supply;
        if (!book.owns(t.source) || book.serial != t.reservation || e.id != t.reservation ||
            e.intended != t.value || e.original != (p.failed ? p.original : t.before) ||
            e.outcome != Outcome::Pending || e.reservedUs != t.debitUs || !e.room(0) ||
            spent > p.attempts || !transition(p, t.address, t.before, t.value, controls) ||
            !session.selected(selection) || !master.live(t)) return stale;
        const auto interval = std::uint64_t{master.ticks(supply.beforeNs)} + master.ticks(supply.afterNs) +
                              master.ticks(supply.riseNs) + master.ticks(supply.fallNs) + t.debitUs;
        // Reserve both fresh frames and cleanup before either transition.
        if (interval + 320ULL * f.port.callbackUs > remaining(deadline, f.time.caller))
            return Status::Error(Err::Timeout, "No verification window");
        return Status::Ok();
    }

    Status verify(const Ticket& t, Selection selection, Entry& e, UnitResult& u) {
        Byte echo = static_cast<Byte>(~t.value);
        master.mark(Step::Verify);
        auto status = session.transferSelected(selection, nullptr, &echo, 1);
        if (!status.ok()) return status;
        master.mark(Step::Readback);
        // The stream has advanced. Start a fresh targeted transaction at
        // the original physical page. Compare all previously seen neighbors.
        const auto a = t.address;
        if (p.space == Space::Data) {
            std::array<Byte, 32> fresh{};
            const auto base = a / 32 * 32;
            status = read({base, 32}, fresh.data(), MemoryOp::Corroborate);
            if (!status.ok()) return status;
            image[a] = echo;
            if (!std::equal(fresh.begin(), fresh.end(), image.data() + base)) return uncertain;
        } else controls[a] = echo;
        Controls fresh{};
        status = read({0, 8}, fresh.data(), MemoryOp::ReadControls);
        if (!status.ok()) return status;
        if (fresh != controls || !subset(echo, t.before) || !book.owns(t.source) ||
            !f.driver.isCurrent(t.source, t.generation) || !sameSource(t.source, f.q.source) ||
            !master.isolated(t.source.identity.profile)) return uncertain;

        CHECK(u.recordAttempt(*u.attempt, CopyState::Confirmed).ok());
        u.write = Status::Ok();
        status = u.recordReadback(&t.value, &echo, 1, p.space == Space::Data);
        e.observed = echo;
        e.controls = controls;
        if (status.ok()) e.outcome = Outcome::Open;
        else if (!subset(t.value, echo)) e.outcome = Outcome::PermanentLoss;
        else e.outcome = p.failed ? Outcome::Spent : Outcome::MissingClear;
        return status;
    }

    Status program(std::size_t i) {
        const auto a = p.span.offset + i;
        const auto before = current(a);
        const auto value = p.values[i];
        auto& u = out.units[i];
        u.compare = Status::Ok();
        if (value == before) {
            u.skipped = true;
            ++out.skipped;
            return Status::Ok();
        }
        Selection selection{};
        auto status = stage(selection, a, value, u);
        if (!status.ok()) return status;
        const auto kind = p.failed ? AttemptKind::Correction :
                          p.space == Space::Data ? AttemptKind::Ordinary : AttemptKind::Protection;
        CHECK(u.recordAttempt(kind, CopyState::Unsent).ok());
        auto& e = book.at(p.space, a);
        const auto previous = e;
        status = admission();
        if (!status.ok()) return status;
        const auto width = master.supply.widthUs.maximum();
        if (!eligible(e, value) || e.reservedUs || !e.room(width) ||
            book.serial != p.nextReservation - 1 + spent || spent >= p.attempts) return denied;

        // Persist Pending (including consumption of the correction) before
        // handing a one-use ticket to the independent pulse master.
        ++spent;
        e.id = ++book.serial;
        e.outcome = Outcome::Pending;
        e.reservedUs = width;
        if (!p.failed) e.original = before;
        e.intended = value;
        out.reservations[i] = e.id;
        const auto state = f.port.master(f.port.context);
        const Ticket t{p.source, state.lease, p.generation, e.id, p.space, a, before, value, width};
        master.mark(Step::Reserve);
        status = guard(t, selection, e);
        if (status.ok() && master.arm(t)) {
            master.preDelay();
            status = guard(t, selection, e);
            if (status.ok() && !master.trigger(t)) status = stale;
            master.disarm(t);
            out.pulses[i] = master.reply;
        } else if (status.ok()) status = stale;

        const auto& pulse = out.pulses[i];
        if (pulse.dispatch == DispatchState::Unsent) {
            // Return only this proven-unused reservation. Changed history
            // cannot be overwritten with a previously valid balance.
            if (e.reservedUs == width && e.chargedUs == previous.chargedUs &&
                e.id == t.reservation && e.outcome == Outcome::Pending) e = previous;
            else book.known = false;
            u.write = status;
            return status;
        }
        CHECK(u.recordAttempt(kind, CopyState::Possible).ok());
        if (e.chargedUs != previous.chargedUs || e.reservedUs != width ||
            e.id != t.reservation || e.outcome != Outcome::Pending) book.known = false;
        e.chargedUs = previous.chargedUs + width;
        e.reservedUs = 0;
        e.outcome = Outcome::Unresolved;
        if (!pulse.bounded) book.known = false;
        if (book.known && pulse.dispatch == DispatchState::Sent && pulse.disarmed && pulse.returned &&
            pulse.waveform && pulse.ready && session.selected(selection)) {
            status = verify(t, selection, e, u);
            if (u.copy == CopyState::Confirmed) return status;
        }
        out.ambiguous = u.physical;
        u.write = uncertain;
        return uncertain;
    }

public:
    Program(PulseMaster& m, Ledger& ledger, const Permit& permit, Result& result)
        : master(m), f(m.f), book(ledger), p(permit),
          profile(resolveProfile(p.source.identity, p.source.rom)), out(result) {}

    void run() {
        out = {};
        out.status = plan();
        if (!out.status.ok()) return;
        master.mark(Step::Admit);
        // One AA and up to four C3 acquisitions, then one search/Match,
        // command, verify byte and at most two acquisitions per byte.
        const TransportPlan work{1, 0, 800u + 400u * static_cast<unsigned>(p.span.length)};
        TransportBounds bounds{};
        out.status = estimate(f.port, work, bounds);
        if (!out.status.ok()) return;
        deadline = {f.time.caller, bounds.jobUs};
        const BusRequest job{p.source.binding, p.source.connection, deadline, bounds};
        auto status = session.openSession(f.bus, job, work, p.source.rom, p.generation);
        if (status.ok()) status = preflight();
        for (std::size_t i = 0; status.ok() && i < p.span.length; ++i) {
            status = program(i);
            if (!status.ok() && !out.units[i].write) out.units[i].write = status;
            if (status.ok()) {
                ++out.verified;
                out.lastVerified = p.span.offset + i;
            }
        }
        out.transfer = session.finishSession(status);
        out.status = out.ambiguous ? uncertain : out.transfer.status();
    }
};
} // namespace
