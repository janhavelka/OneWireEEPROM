// SPDX-License-Identifier: MIT
#pragma once

#include "Port.h"

namespace onewireeeprom::example::maintenance {

using Image = std::array<std::uint8_t, MaxJobBytes>;
using PageImage = std::array<std::uint8_t, 32>;

enum class Work { Read, Verify, Write, Fill, Update, Pages };
enum class Phase { Ordinary, Temporary, Final };
enum class Match { Neither, Original, Approved };
enum class Save { Pending, Reserve, Outcome, Stop, Close };
enum class Validate { Original, Approved, Temporary, Final, Review };

// Plain identity for storage and copied remote results. No Bus or Driver pointer.
struct Stamp {
    std::uint32_t port{};
    RomId rom{};
    Identity chip{};
    Region region{};
    std::uint64_t epoch{}, connection{}, configuration{}, master{}, content{};
    bool matches(const Stamp&) const noexcept;
};
Stamp stamp(const Port&) noexcept;

struct Request {
    Work work{};
    Range span{}; // Chip-relative, full ordinary region for Pages.
    Image original{}, approved{}; // Complete owner images. Verify compares approved.
    std::uint8_t fill{};
    PageImage temporary{};
    std::array<unsigned, 17> order{}; // Supplied by the adapter, checked here.
    std::size_t pages{};
    std::uint64_t storageProfile{}, edition{};
    bool initializeBlank{}, twoMarkers{}; // Both provisioning paths stay disabled.
};

struct Entry {
    Phase phase{};
    Range physical{}, slice{};
    bool pageEnd{}, reserved{}, returned{};
    UnitResult unit{};
    Status status{};
    std::optional<Status> cleanup{};
};

// Simulation of an atomic owner snapshot. The index plus one is the
// sequential reservation number. Serialize codes and detail, never msg.
struct Journal {
    std::uint64_t id{};
    Stamp target{};
    Request request{};
    std::array<Entry, MaxJobUnits> entries{};
    std::size_t count{}, verified{};
    Status failure{};
    std::optional<Status> cleanup{}, release{};
    Match closed{};
    std::size_t debit() const noexcept;
    bool unresolved() const noexcept;
    // Requires independent proof of interruption and continuity for D036.
    bool interruption(const Port&, std::size_t index, InterruptedPage&) const noexcept;
};

struct Services {
    void* context{};
    // Confirm authority, power and remaining per-address reserves for
    // this plan and index. Check the stored backup after each save.
    bool (*allow)(void*, const Journal&, std::size_t) noexcept{};
    bool (*save)(void*, Save, const Journal&) noexcept{};
    // Compare each image with the corresponding immutable original bytes.
    // Temporary runs on both the proposed page and its actual readback.
    bool (*validate)(void*, Validate, Bytes image, Bytes original) noexcept{};

    bool valid(Validate stage, Bytes image, const Request& request) const noexcept {
        return validate(context, stage, image, {request.original.data(), image.size});
    }
};

struct Schedule {
    Deadline deadline{};
    Windows windows{};
    std::uint32_t pollGapUs{}, saveUs{}, ownerUs{}; // Per gap, durable ack, service call.
    std::size_t copies{};
    std::optional<ControlCheck> history{};
};

struct Report {
    std::uint64_t id{};
    Stamp target{};
    TransportBounds bounds{};
    Protection lock{};
    JobResult job{};
    Status primary{};
    std::optional<Status> release{}, storage{};
    Status status() const noexcept;
};

// Cycle-boundary filter for copied, validated results, also usable remotely.
// The local caller must additionally check the live port before publication.
bool accept(const Report&, std::uint64_t id, const Stamp& current) noexcept;

// Keep this slot stationary, including the images, until take. Reusing an
// ID requires a fresh session. The owner allocates a unique nonzero session.
class Owner {
public:
    explicit Owner(std::uint32_t session) : session_(session) {}
    Status start(const Port&, std::uint32_t sequence, const Request&, Schedule, Services = {}) noexcept;
    Status automatic(const Port&, const Request&, Schedule, Services = {}) noexcept;
    bool poll(std::uint64_t id, unsigned budget = 1) noexcept;
    bool cancel(std::uint64_t id) noexcept;
    bool progress(std::uint64_t id, Report&) const noexcept;
    bool take(std::uint64_t id, Report&) noexcept;
    std::uint64_t id() const noexcept { return active_ ? report_.id : 0; }
    const Image& data() const noexcept { return bytes_; }
    const Journal& record() const noexcept { return log_; }

private:
    Status begin(const Port&, std::uint32_t, const Request&, Schedule, Services) noexcept;
    Status prepare() noexcept;
    Status append(Range, Phase, bool page) noexcept;
    Status limits(const TransportBounds&) noexcept;
    Status inspect() noexcept;
    Status admit() noexcept;
    Status rejectStart(Status) noexcept;
    Status before(std::size_t) noexcept;
    Status live(std::size_t, std::uint64_t) const noexcept;
    Status save(Save) noexcept;
    Status compare(Range, const std::uint8_t*, bool once) noexcept;
    std::uint64_t pageCheckUs(const Entry&) const noexcept;
    Status page(std::size_t) noexcept;
    void finish(Status) noexcept;
    bool editing() const noexcept { return log_.request.work >= Work::Write; }

    std::uint32_t session_, last_{}, generated_{0x7fffffffu}, lastPoll_{};
    bool active_{}, done_{}, held_{}, pending_{}, reserved_{}, cancelled_{};
    Port port_{};
    Schedule schedule_{};
    Services services_{};
    Job job_{};
    JobSpec spec_{};
    BorrowedLease lease_{};
    Journal log_{};
    Report report_{};
    std::array<JobUnit, MaxJobUnits> units_{};
    std::array<UnitResult, MaxJobUnits> results_{};
    std::array<std::uint8_t, 160> scratch_{};
    Image bytes_{};
    std::uint32_t stepUs_{}, tailUs_{}, controlUs_{}, pageUs_{};
};

// load must obtain the authenticated outstanding record for id. The
// owner supplies a new, one-use approval for this exact historical target.
struct Review {
    Services services{};
    bool (*load)(void*, std::uint64_t, Journal&) noexcept{};
    bool (*authorize)(void*, const Journal&, const Stamp&) noexcept{};
};
struct ReviewResult {
    Status primary{};
    std::optional<Status> release{};
    Match match{};
    bool closed{};
    Status status() const noexcept {
        return primary.ok() && release ? *release : primary;
    }
};
ReviewResult reconcile(const Port&, std::uint64_t, Schedule, Review, Journal& loaded) noexcept;

} // namespace onewireeeprom::example::maintenance
