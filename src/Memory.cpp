// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Memory.h"

#include <algorithm>

namespace onewireeeprom {
namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid memory request");
constexpr auto outside = Status::Error(Err::OutOfRange, "Outside memory region");
constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "Unsupported exact profile or operation");
constexpr Range registers{0x80, 8};

bool contains(Range outer, Range inner) noexcept {
    if (inner.offset < outer.offset) return false;
    const auto offset = inner.offset - outer.offset;
    return offset <= outer.length && inner.length <= outer.length - offset;
}
} // namespace

Status checkRange(const Profile& profile, Region region, std::size_t offset,
                  std::size_t length, Range& physical) noexcept {
    if (!knownProfile(profile)) return unsupported;
    Range space{0, profile.capacity};
    if (region.kind == RegionKind::Control && profile.controls) space = registers;
    else if (region.kind != RegionKind::Ordinary) return unsupported;

    const auto part = region.physical;
    if (!contains(space, part) || offset > part.length || length > part.length - offset)
        return outside;
    physical = {part.offset + offset, length};
    return Status::Ok();
}

Status nextUnit(const Profile& profile, Region region, std::size_t offset,
                std::size_t remainingBytes, Boundary boundary, Unit& unit) noexcept {
    Range slice{};
    const auto checked = checkRange(profile, region, offset, remainingBytes, slice);
    if (!checked.ok()) return checked;

    std::size_t width{};
    switch (boundary) {
    case Boundary::Page: width = region.kind == RegionKind::Control ? registers.length : profile.pageBytes; break;
    case Boundary::Scratchpad: width = profile.scratchpadBytes; break;
    case Boundary::Programming: width = profile.unitBytes; break;
    }
    if (!width) return invalid;
    const auto within = slice.offset % width;
    slice.length = std::min(slice.length, width - within);
    unit = slice.length ? Unit{{slice.offset - within, width}, width, slice} : Unit{};
    return Status::Ok();
}

} // namespace onewireeeprom
