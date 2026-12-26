// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/Memory.h>

#include <cstdio>
#include <initializer_list>

namespace {
using namespace onewireeeprom;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// docs/first-profile-evidence.md, D pp. 6–9, B pp. 7–10.
// B exposes an entire page for edits under D026 even at its final byte.
constexpr Region dataD{RegionKind::Ordinary, {0, 128}};
constexpr Region dataB{RegionKind::Ordinary, {0, 512}};
constexpr Region controls{RegionKind::Control, {128, 8}};

bool same(Range a, Range b) {
    return a.offset == b.offset && a.length == b.length;
}

bool same(Unit a, Unit b) {
    return same(a.physical, b.physical) && a.alignment == b.alignment && same(a.slice, b.slice);
}

void walk(const Profile& profile, Region region, Range request, Boundary boundary,
          std::initializer_list<Unit> expected) {
    Range physical{};
    CHECK(checkRange(profile, region, request.offset, request.length, physical).ok());
    CHECK(same(physical, {region.physical.offset + request.offset, request.length}));
    for (const auto& step : expected) {
        Unit unit{};
        CHECK(nextUnit(profile, region, request.offset, request.length, boundary, unit).ok());
        CHECK(same(unit, step));
        request.offset += step.slice.length;
        request.length -= step.slice.length;
    }
    CHECK(request.length == 0);
}

void slices(const Profile& d, const Profile& b) {
    // REUSE.md two-byte edit. Relative request, absolute unit and absolute slice.
    walk(d, dataD, {7, 2}, Boundary::Programming, {
        {{0, 8}, 8, {7, 1}}, {{8, 8}, 8, {8, 1}}
    });
    walk(b, dataB, {7, 2}, Boundary::Programming, {{{0, 32}, 32, {7, 2}}});
    walk(d, dataD, {7, 2}, Boundary::Page, {{{0, 32}, 32, {7, 2}}});
    walk(d, dataD, {31, 2}, Boundary::Scratchpad, {
        {{24, 8}, 8, {31, 1}}, {{32, 8}, 8, {32, 1}}
    });
    walk(b, dataB, {31, 2}, Boundary::Scratchpad, {
        {{0, 32}, 32, {31, 1}}, {{32, 32}, 32, {32, 1}}
    });
    // Reads can stay inside the partition. Edits would expose neighbors on either side.
    const Region partition{RegionKind::Ordinary, {1, 33}};
    walk(d, partition, {0, 1}, Boundary::Programming, {{{0, 8}, 8, {1, 1}}});
    walk(b, partition, {0, 1}, Boundary::Programming, {{{0, 32}, 32, {1, 1}}});
    walk(d, partition, {30, 3}, Boundary::Programming, {
        {{24, 8}, 8, {31, 1}}, {{32, 8}, 8, {32, 2}}
    });
    walk(b, partition, {30, 3}, Boundary::Programming, {
        {{0, 32}, 32, {31, 1}}, {{32, 32}, 32, {32, 2}}
    });
    walk(d, controls, {1, 1}, Boundary::Programming, {{{128, 8}, 8, {129, 1}}});
}

// Enumerate every nonempty ordinary request by walking known hardware boundaries
// in ascending order. Each possible remainder is itself one of these requests.
void allSlices(const Profile& profile, Region data, Boundary boundary, std::size_t width) {
    const auto end = data.physical.length;
    for (std::size_t base = 0; base < end; base += width) {
        for (auto start = base; start < base + width; ++start) {
            std::size_t covered{};
            for (std::size_t length = 1; length <= end - start; ++length) {
                if (start + length <= base + width) ++covered;
                Range range{};
                Unit unit{};
                if (!checkRange(profile, data, start, length, range).ok() || !same(range, {start, length}) ||
                    !nextUnit(profile, data, start, length, boundary, unit).ok() ||
                    !same(unit, {{base, width}, width, {start, covered}})) {
                    std::fprintf(stderr, "Bad slice at %zu for %zu bytes, width %zu\n", start, length, width);
                    ++failures;
                    return;
                }
            }
        }
    }
}

constexpr Unit sentinel{{7, 8}, 9, {10, 11}};

void reject(const Profile& profile, Region region, Range request) {
    auto physical = sentinel.physical;
    CHECK(!checkRange(profile, region, request.offset, request.length, physical).ok());
    CHECK(same(physical, sentinel.physical));
    for (auto boundary : {Boundary::Page, Boundary::Scratchpad, Boundary::Programming}) {
        auto unit = sentinel;
        CHECK(!nextUnit(profile, region, request.offset, request.length, boundary, unit).ok());
        CHECK(same(unit, sentinel));
    }
}

void limits(const Profile& profile, Region region) {
    const auto size = region.physical.length;
    for (auto at : {std::size_t{0}, size - 1, size}) {
        Range physical{};
        CHECK(checkRange(profile, region, at, 0, physical).ok());
        CHECK(same(physical, {region.physical.offset + at, 0}));
        auto unit = sentinel;
        CHECK(nextUnit(profile, region, at, 0, Boundary::Programming, unit).ok());
        CHECK(unit.physical.length == 0 && unit.slice.length == 0);
    }
    reject(profile, region, {size - 1, 2});
    reject(profile, region, {size, 1});
    reject(profile, region, {size + 1, 0});
    reject(profile, region, {SIZE_MAX, 0});
    reject(profile, region, {SIZE_MAX, 2});
    reject(profile, region, {1, SIZE_MAX});
    reject(profile, {RegionKind::Ordinary, {SIZE_MAX, 2}}, {1, 1});
    reject(profile, {RegionKind::Ordinary, {1, SIZE_MAX}}, {0, 1});
    auto unit = sentinel;
    CHECK(!nextUnit(profile, region, 0, 1, static_cast<Boundary>(255), unit).ok());
    CHECK(same(unit, sentinel));
}

void regions(const Profile& d, const Profile& b) {
    // Invalid partitions are rejected even if the caller asks only for valid bytes.
    reject(d, {RegionKind::Ordinary, {1, 128}}, {0, 1});
    reject(b, {RegionKind::Ordinary, {511, 2}}, {0, 1});
    reject(d, {RegionKind::Ordinary, {128, 8}}, {0, 1});
    reject(d, {RegionKind::Control, {127, 8}}, {1, 1});
    reject(d, {RegionKind::Control, {128, 9}}, {0, 1});
    reject(d, {RegionKind::Reserved, {136, 8}}, {6, 1}); // 008Eh
    reject(b, controls, {0, 1});
    for (auto kind : {RegionKind::Otp, RegionKind::Reserved, static_cast<RegionKind>(255)}) {
        reject(d, {kind, {0, 8}}, {0, 1});
        reject(b, {kind, {0, 8}}, {0, 1});
    }
}
} // namespace

int main() {
    const auto* d = resolveProfile({ProfileId::Ds2431A2Plus, 1}, {0x2d, 1, 2, 3, 4, 5, 6, 0x57});
    const auto* b = resolveProfile({ProfileId::Ds24b33, 2}, {0x23, 1, 2, 3, 4, 5, 6, 0x28});
    CHECK(d && b);
    if (!d || !b) return 1;
    slices(*d, *b);
    allSlices(*d, dataD, Boundary::Page, 32);
    allSlices(*b, dataB, Boundary::Page, 32);
    for (const auto boundary : {Boundary::Scratchpad, Boundary::Programming}) {
        allSlices(*d, dataD, boundary, 8);
        allSlices(*b, dataB, boundary, 32);
    }
    limits(*d, dataD);
    limits(*b, dataB);
    limits(*d, controls);
    limits(*d, {RegionKind::Ordinary, {1, 33}});
    limits(*b, {RegionKind::Ordinary, {1, 33}});
    regions(*d, *b);
    return failures ? 1 : 0;
}
