// SPDX-License-Identifier: MIT
#include "TestLine.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr int master = 1, other = 2;
constexpr Line route{&master, 1, 7};

template<class Edit>
bool refused(Edit change) {
    auto sheet = syntheticWorksheet(route);
    change(sheet);
    return !validateWorksheet(sheet);
}

void setup() {
    CHECK(validateWorksheet(syntheticWorksheet(route)));
    CHECK(refused([](auto& w) { w.line.master = &other; }));
    CHECK(refused([](auto& w) { ++w.line.channel; }));
    CHECK(refused([](auto& w) { ++w.line.configuration; }));
    CHECK(refused([](auto& w) { w.id = 0; }));
    CHECK(refused([](auto& w) { w.qualification = 0; }));
    CHECK(refused([](auto& w) { w.masterModel.approved = 0; }));
    CHECK(refused([](auto& w) { ++w.revision.actual; }));
    CHECK(refused([](auto& w) { w.approvedSpeed.reset(); }));
    CHECK(refused([](auto& w) { w.approvedSpeed = w.speed = WireSpeed::Overdrive; }));
    CHECK(refused([](auto& w) { w.approvedApu.reset(); }));
    CHECK(refused([](auto& w) { w.apu = true; }));
    CHECK(refused([](auto& w) { ++w.pullup.actual; }));
    CHECK(refused([](auto& w) { w.startupUa.qualification = 0; }));
    CHECK(refused([](auto& w) { w.otherUa.source = 0; })); // Even explicit zero needs evidence.
    CHECK(refused([](auto& w) { ++w.voltageMv.maximum; }));
    CHECK(refused([](auto& w) { w.resistorOhm.range.uncertainty = 11; })); // 10 + 11 > 20.
    CHECK(refused([](auto& w) { w.temperatureMilliKelvin.tolerance = UINT32_MAX; }));
}

void load() {
    CHECK(refused([](auto& w) { ++w.topology.actual; }));
    CHECK(refused([](auto& w) { w.branches[1] = w.branches[0]; }));
    CHECK(refused([](auto& w) { ++w.branches[0]->stubMm.maximum; }));
    CHECK(refused([](auto& w) { w.groups[1] = w.groups[0]; }));
    CHECK(refused([](auto& w) { ++w.groups[0]->count.actual; }));
    CHECK(refused([](auto& w) { ++w.groups[0]->power.actual; }));
    CHECK(refused([](auto& w) { w.groups[0]->branch = {2, 2}; }));
    CHECK(refused([](auto& w) { w.groups[0]->part = {}; }));
    CHECK(refused([](auto& w) { ++w.cablePf.maximum; })); // Same length.
    CHECK(refused([](auto& w) { w.pfPerM.maximum = w.pfPerM.ceiling = 51; }));
    CHECK(refused([](auto& w) { w.probesPf.maximum = w.probesPf.ceiling = 11; }));
    CHECK(refused([](auto& w) { w.pinsPf.maximum = w.pinsPf.ceiling = UINT32_MAX; }));
    CHECK(refused([](auto& w) { w.otherUa.maximum = w.otherUa.ceiling = 1; }));
    CHECK(refused([](auto& w) { w.startupUa.maximum = w.startupUa.ceiling = 501; }));

    const auto one = syntheticWorksheet(route);
    auto two = syntheticWorksheet(route, 9, 17);
    const auto checked = validateWorksheet(two);
    CHECK(checked && checked->population == 2 && checked->participants[0].id == 9 &&
          checked->participants[1].id == 17 && checked->participants[1].count == 1);
    two.maxPeers = 1;
    CHECK(!validateWorksheet(two));
    two.maxPeers = 2;
    two.branches[0]->maxPeers = 1;
    CHECK(!validateWorksheet(two));
    two.branches[0]->maxPeers = 2;
    const auto qualified = two.resistorOhm;
    two.resistorOhm = one.resistorOhm;
    CHECK(!validateWorksheet(two));
    two.resistorOhm = qualified;
    two.recoveryNs = one.recoveryNs;
    CHECK(!validateWorksheet(two));
}

void timing() {
    auto sheet = syntheticWorksheet(route, 2, 0, 3300, 1000, 10000);
    sheet.voltageMv = {3290, 3310, 5, 2, 3283, 3317, 4, 5};
    const auto checked = validateWorksheet(sheet);
    CHECK(checked && checked->electrical.minimumMv == 3283 && checked->electrical.maximumMv == 3317 &&
          checked->riseNs == 1000 && checked->errorNs == 1000 &&
          checked->recoveryNs == 5000 && checked->beforeResetNs == 10000 &&
          checked->startupUs == 2000 && checked->tickUs == 1);
    // Both releases need 5000 ns above the last receiver threshold.
    CHECK(refused([](auto& w) { w.masterRiseNs.maximum = w.masterRiseNs.ceiling = 1001; }));
    CHECK(refused([](auto& w) {
        auto& rise = w.groups[0]->riseNs;
        rise.maximum = rise.ceiling = 1001;
    }));
    CHECK(refused([](auto& w) { w.slotIdleNs.minimum = w.slotIdleNs.floor = 5999; }));
    CHECK(refused([](auto& w) { w.resetIdleNs.minimum = w.resetIdleNs.floor = 5999; }));
    CHECK(refused([](auto& w) { w.errorNs.maximum = w.errorNs.ceiling = 1; }));
    CHECK(refused([](auto& w) { w.sampleMarginNs = w.otherUa; }));
    CHECK(refused([](auto& w) { w.startupUs = w.otherUa; }));
    CHECK(refused([](auto& w) { w.fallNs = w.otherUa; }));
    CHECK(refused([](auto& w) { w.releaseNs = w.otherUa; }));
}

void revisions() {
    WorksheetOwner owner;
    auto sheet = syntheticWorksheet(route);
    CHECK(!owner.current(route) && owner.update(sheet, nominal, {ds2431}));
    const auto* limits = owner.current(route);
    CHECK(limits && limits->id == 7 && limits->valid() && limits == owner.current(route));
    CHECK(!owner.current({&other, 1, 7}) && !owner.current({&master, 0, 7}));
    ++sheet.resistorOhm.range.maximum; // Still in range, but a new configuration.
    CHECK(validateWorksheet(sheet));
    CHECK(!owner.update(sheet, nominal, {ds2431}) && !owner.current(route));
    ++sheet.line.configuration;
    ++sheet.approved.configuration;
    CHECK(owner.update(sheet, nominal, {ds2431}) && owner.current(sheet.line) && !owner.current(route));
    auto changed = nominal;
    changed.slotNs = 80000;
    CHECK(!owner.update(sheet, changed, {ds2431}) && !owner.current(sheet.line));
    ++sheet.line.configuration;
    ++sheet.approved.configuration;
    CHECK(owner.update(sheet, changed, {ds2431}));
    CHECK(owner.current(sheet.line) && owner.current(sheet.line)->slot.minNs == 80000);
    ++sheet.line.configuration;
    ++sheet.approved.configuration;
    sheet.approvedGroups = 0;
    CHECK(!owner.update(sheet, nominal, {ds2431}) && !owner.current(sheet.line));
    CHECK(!owner.update(syntheticWorksheet(route), nominal, {ds2431}) && !owner.current(route));
}
} // namespace

int main() {
    setup();
    load();
    timing();
    revisions();
    return failures ? 1 : 0;
}
