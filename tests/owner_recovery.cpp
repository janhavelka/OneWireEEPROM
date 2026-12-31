// SPDX-License-Identifier: MIT
#include "Recovery.h"
#include "OwnerFake.h"

#include <algorithm>
#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;
using namespace onewireeeprom::example;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

constexpr std::uint32_t window = 100000000;
constexpr Windows limits{window, window, window, 4, window};

struct Fixture : OwnerFake {
    Port& port{ports[1]};
    Ds24b33Image& image{pages[0]};
    InterruptedPage original{};
    RecoveryRecord durable{};
    unsigned saves{}, failAt{}, lostAckAt{}, interrupted{}, approvals{};
    bool interruptSecond{}, denySecond{}, corruptSecond{}, late{}, readable{true};

    static void event(void* context, const Event& e) {
        auto& f = *static_cast<Fixture*>(context);
        if (e.op == Op::Final) {
            const auto copies = f.image.copies;
            if (copies == 1 || (copies == 3 && f.interruptSecond))
                f.first.faults[0] = {e.sequence + 1, Fault::Interrupted};
            if (copies > 1) {
                CHECK(f.durable.interruption == 70 && f.durable.reserved == copies - 1);
                CHECK(!f.durable.attempts[copies - 2].outcome);
            }
        }
        if (e.powerLostAt) {
            CHECK(e.op == Op::Complete && e.end >= f.first.safeAt());
            ++f.interrupted;
        }
    }

    // Explicit, separately authorized D028 recovery under the disputed
    // reservation. Re-admit this fake line only after a safe release.
    void restore(const BorrowedLease& lease) {
        TransportBounds check{};
        CHECK(port.driver->estimateCheck(true, true, check).ok());
        CHECK(port.driver->recover({lease.binding, lease.connection, lease.deadline, check, lease}).status().ok());
        CHECK(!first.powered() && time.us >= first.safeAt());
        unsafe[0] = false;
        CHECK(port.release(lease).ok());
    }

    explicit Fixture(bool torn = false) {
        first.trace.observe = event;
        first.trace.observer = this;
        original.id = 70;
        original.generation = port.generation;
        original.source = port.source;
        original.edit = {39, 1};
        for (std::size_t n = 0; n < 32; ++n)
            image.bytes[32 + n] = original.backup[n] = static_cast<std::uint8_t>(n);
        original.intended = original.backup;
        original.intended[7] = 0xa5;
        if (torn) {
            image.nextStored = original.backup;
            (*image.nextStored)[31] = 0xfe; // Damaged neighbor, outside the edit.
        }
        const Deadline deadline{port.now(), window};
        BorrowedLease lease{};
        const auto admission = port.reserve(deadline, lease);
        CHECK(admission.primary.ok() && !admission.rollback);
        const MemoryRequest request{port.source, MemoryOp::Edit, port.region, original.edit, true};
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        const MemoryGrant grant{port.source, MemoryOp::Edit, port.region, {}, 1};
        std::array<std::uint8_t, 101> scratch{};
        const MemoryStorage storage{original.intended.data() + 7, 1, scratch.data(), scratch.size(),
                                    &original.original, 1, original.backup.data(), 32};
        pending = true;
        const auto initial = port.driver->writeOnce({lease.binding, lease.connection, deadline, plan.bounds, lease},
                                                    request, grant, storage);
        CHECK(initial.status().is(Err::Transport) && initial.possibleCopies == 1 && initial.uncertain);
        CHECK(initial.uncertain->offset == 32 && initial.uncertain->length == 32 && interrupted == 1);
        CHECK(original.original.copy == CopyState::Possible && !image.completions);
        original.interrupted = original.backupVerified = true;
        restore(lease);
        CHECK(image.copies == 1 && image.stages == 1);
    }

    static bool load(void* context, const InterruptedPage& prior, RecoveryRecord& record) noexcept {
        auto& f = *static_cast<Fixture*>(context);
        if (!f.readable || !f.pending || prior.id != 70 || prior.intended != f.original.intended ||
            prior.backup != f.original.backup || prior.original.physical.offset != 32) return false;
        record = f.durable;
        f.time.advance(5);
        return true;
    }

    static bool save(void* context, const RecoveryRecord& next) noexcept {
        auto& f = *static_cast<Fixture*>(context);
        CHECK(!f.first.armed() && !f.first.powered() && !f.upstream.lease);
        CHECK(f.routes[0].master(f.routes[0].context).lease == &f.keys[0]);
        const auto n = ++f.saves;
        CHECK(n <= 5 && next.interruption == 70 && next.reserved == n / 2);
        CHECK(next.page.offset == 32 && next.page.length == 32 && next.intended == f.original.intended);
        const auto expectedStages = n == 5 && f.corruptSecond ? 2u : 1 + (n - 1) / 2;
        CHECK(f.image.stages == expectedStages);
        if (n >= 2) CHECK(next.attempts[0].request == 71);
        if (n >= 3) CHECK(next.attempts[0].outcome && f.image.completions >= 1);
        if (n >= 4) CHECK(next.attempts[1].request == 72 && next.mismatch);
        if (n == 5) CHECK(next.attempts[1].outcome && f.time.us >= f.first.safeAt());
        f.time.advance(f.late && n == 4 ? 101u : 7u);
        if (n == f.failAt) return false;
        f.durable = next;
        if (n == 4 && f.corruptSecond) f.image.bytes[32] ^= 1;
        return n != f.lostAckAt;
    }

    static std::uint64_t approve(void* context, const RecoveryRecord& plan, std::size_t index) noexcept {
        auto& f = *static_cast<Fixture*>(context);
        CHECK(index == f.approvals / 2 && index < 2 && plan.interruption == 70);
        ++f.approvals;
        f.time.advance(3);
        if (index && f.denySecond) return 0;
        return 71 + index;
    }

    RecoveryOwner owner() {
        return {{port.now(), window}, limits, 100, &revisions[1], this, load, save, approve};
    }

    RecoveryStatus run(bool mismatch = true) {
        if (mismatch) image.nextStored = original.backup;
        return recoverInterrupted(port, original, owner());
    }

    void restart() {
        const auto before = first.trace.total;
        // Keep only the original interruption and the durable appendix.
        saves = approvals = failAt = lostAckAt = 0;
        CHECK(port.busy() && original.original.copy == CopyState::Possible && !original.reserved);
        CHECK(original.original.write && original.original.write->is(Err::Transport));
        CHECK(recoverInterrupted(port, original, owner()).status().is(Err::Protected));
        CHECK(first.trace.total == before && !approvals && !saves && pending);
    }
};

void success() {
    for (bool mismatch : {false, true}) for (bool torn : {false, true}) {
        Fixture f(torn);
        const auto result = f.run(mismatch);
        const auto& d = f.durable;
        CHECK(result.status().ok() && result.saved && f.saves == (mismatch ? 5u : 3u));
        auto expected = torn ? f.original.backup : f.original.intended;
        if (torn) expected[31] = 0xfe;
        CHECK(d.preimage == expected && d.reserved == (mismatch ? 2u : 1u));
        CHECK(d.wear() == d.reserved && f.image.copies == 1 + d.wear());
        CHECK(d.attempts[d.reserved - 1].outcome->verified == 32);
        CHECK(f.image.frames == 4 + 4 * d.reserved && f.image.stages == f.image.copies);
        if (mismatch) {
            CHECK(d.mismatch == f.original.backup && d.attempts[0].unit.copy == CopyState::Confirmed);
            CHECK(d.attempts[0].outcome->status().is(Err::VerifyMismatch));
        }
        CHECK(std::equal(d.intended.begin(), d.intended.end(), f.image.bytes.begin() + 32));
        f.restart();
    }
}

void persistence() {
    for (bool interrupted : {false, true}) for (bool ack : {false, true}) {
        Fixture f;
        f.interruptSecond = interrupted;
        (ack ? f.lostAckAt : f.failAt) = 5;
        const auto result = f.run();
        CHECK(!result.saved && result.primary.is(interrupted ? Err::Transport : Err::Uncertain));
        CHECK(f.durable.attempts[1].outcome.has_value() == ack && f.durable.wear() == 2);
        CHECK(f.image.stages == 3 && f.image.copies == 3);
        if (interrupted) f.restore(result.lease);
        f.restart();
    }
    // Lose the first mismatch or the second reservation. Lost ACKs leave
    // a durable record. A missing outcome always costs one possible copy.
    for (unsigned phase : {3u, 4u}) for (bool ack : {false, true}) {
        Fixture f;
        (ack ? f.lostAckAt : f.failAt) = phase;
        const auto result = f.run();
        CHECK(result.status().is(Err::Uncertain) && !result.saved && f.saves == phase);
        CHECK(result.last && result.last->outcome && result.last->outcome->status().is(Err::VerifyMismatch));
        CHECK(f.image.stages == 2 && f.image.copies == 2 && f.image.completions == 1);
        CHECK(f.durable.wear() == (phase == 4 && ack ? 2u : 1u));
        CHECK(f.durable.attempts[0].outcome.has_value() == (phase == 4 || ack));
        f.restart();
    }
    for (unsigned phase : {1u, 2u}) {
        Fixture f;
        f.lostAckAt = phase;
        const auto result = f.run();
        CHECK(result.status().is(Err::Uncertain) && !result.saved && !result.last);
        CHECK(f.image.stages == 1 && f.image.copies == 1 && f.durable.wear() == phase - 1);
        f.restart();
    }
}

void secondInterruption() {
    Fixture f;
    f.interruptSecond = true;
    const auto result = f.run();
    CHECK(result.primary.is(Err::Transport) && result.cleanup && !result.cleanup->ok() && f.unsafe[0] && result.saved);
    const auto& d = f.durable;
    CHECK(f.saves == 5 && d.reserved == 2 && d.wear() == 2 && f.interrupted == 2);
    CHECK(d.attempts[0].unit.copy == CopyState::Confirmed && d.attempts[0].outcome->verified == 0);
    CHECK(d.attempts[1].unit.copy == CopyState::Possible && d.attempts[1].outcome->uncertain);
    CHECK(f.image.stages == 3 && f.image.copies == 3 && f.image.completions == 1);
    f.restore(result.lease);
    f.restart();
}

void admissionRollback() {
    Fixture f;
    const auto before = f.first.trace.total;
    f.changeOnAcquire = true;
    f.first.faults[0] = {before + 2, Fault::Fail, 0, Err::Transport};
    const auto result = f.run();
    CHECK(result.primary.is(Err::StaleBinding) && result.status().is(Err::StaleBinding));
    CHECK(result.cleanup && result.cleanup->is(Err::Transport) && result.lease.key == &f.keys[0]);
    CHECK(f.unsafe[0] && f.first.trace.total == before + 4 && !f.saves && !f.approvals);
    CHECK(f.routes[0].master(f.routes[0].context).lease == result.lease.key);
    CHECK(f.routes[0].master(f.routes[0].context).assist == Assist::Uncertain);
}

void boundaries() {
    Fixture f;
    auto owner = f.owner();
    owner.windows.dispatchUs = 1;
    const auto before = f.first.trace.total;
    CHECK(recoverInterrupted(f.port, f.original, owner).status().is(Err::Timeout));
    CHECK(recoverInterrupted(f.ports[2], f.original, f.owner()).status().is(Err::StaleBinding));
    f.readable = false;
    CHECK(f.run().status().is(Err::Protected));
    CHECK(before == f.first.trace.total && !f.second.trace.total);
    f.readable = true;
    f.denySecond = true;
    CHECK(f.run().status().is(Err::Protected) && f.durable.reserved == 1 && f.image.stages == 2);
    f.restart();
    for (bool late : {false, true}) {
        Fixture changed;
        changed.late = late;
        changed.corruptSecond = !late;
        CHECK(changed.run().status().is(late ? Err::Timeout : Err::StalePreimage));
        CHECK(changed.image.stages == 2 && changed.durable.reserved == 2);
        CHECK(changed.durable.wear() == (late ? 2u : 1u));
        changed.restart();
    }
}
} // namespace

int main() {
    admissionRollback();
    success();
    persistence();
    secondInterruption();
    boundaries();
}
