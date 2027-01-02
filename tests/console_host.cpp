// SPDX-License-Identifier: MIT
#include "CampaignFake.h"

#include <cstdio>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {
std::size_t write(void*, const char* data, std::size_t size) {
    return std::fwrite(data, 1, size, stdout);
}
}

int main(int argc, char** argv) {
    using namespace onewireeeprom::example;
    Style style = Style::Machine;
    const Command* fixturePlan{};
    std::uint64_t sequence{};
    const bool campaign = argc >= 2 && std::string_view(argv[1]) == "--campaign";
    using onewireeeprom::ProfileId;
    auto part = ProfileId::Ds24b33;
    if (campaign && argc == 3) {
        const std::string_view name(argv[2]);
        if (name == "ds2430a") part = ProfileId::Ds2430a;
        else if (name == "ds2433") part = ProfileId::Ds2433;
        else if (name == "ds24b33a") part = ProfileId::Ds24b33A;
        else if (name == "ds28e07") part = ProfileId::Ds28e07;
        else if (name == "ds28ec20") part = ProfileId::Ds28ec20;
        else if (name == "ds28ec20a") part = ProfileId::Ds28ec20A;
        else if (name == "gx2431") part = ProfileId::Gx2431;
        else if (name == "gxe00") part = ProfileId::Gxe00;
        else return 2;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--plain") style = Style::Plain;
    else if (argc == 2 && std::string_view(argv[1]) == "--ansi") style = Style::Ansi;
    else if (argc == 4 && std::string_view(argv[1]) == "--fake-plan") {
        fixturePlan = findCommand(argv[2]);
        if (!fixturePlan || fixturePlan->risk != Risk::Maintenance || !number(argv[3], sequence)) return 2;
    } else if (argc != 1 && !(campaign && (argc == 2 || argc == 3))) return 2;
#ifdef _WIN32
    if (style == Style::Machine && _setmode(_fileno(stdin), _O_BINARY) == -1) return 1;
#endif
#ifdef ONEWIRE_TEST_PACKED
    onewireeeprom::test::CampaignFake fixture(style, part, onewireeeprom::sourceRevision(), onewireeeprom::version());
#else
    onewireeeprom::test::CampaignFake fixture(style, part);
#endif
    if (campaign) fixture.startCampaign();
    if (!fixture.ready) return 1;
    if (fixturePlan && !fixture.prepareDemo(fixturePlan->id, sequence)) return 2;
    bool start = true;
    for (int byte = std::getchar(); byte != EOF; byte = std::getchar()) {
        if (fixture.campaign && start && byte == '@') {
            char setup[256]{};
            if (!std::fgets(setup, sizeof setup, stdin) || !fixture.configure(setup)) return 2;
            continue;
        }
        start = byte == '\n';
        fixture.console.feed(static_cast<std::uint8_t>(byte), fixture.time.caller);
        if (byte != '\n') continue;
        // Native simulation only. Firmware calls poll from its owner loop
        // and provides its own finite scheduling cadence.
        const auto& job = fixture.console.job();
        for (std::size_t tick = 0; tick < MaxJobUnits && job.state() == Job::State::Active; ++tick) {
            const auto prior = job.result().steps;
            fixture.time.advance(std::max(1000u, job.waitUs(fixture.time.caller)));
            fixture.console.poll(fixture.time.caller);
            if (job.result().steps == prior) break; // Manual polling or a terminal refusal.
        }
        // A terminal record can be larger than one drain and can arrive
        // on the final tick. Flush it before waiting for another line.
        while (const auto queued = fixture.console.stats().queued) {
            fixture.console.drain(write, nullptr, fixture.time.caller);
            if (fixture.console.stats().queued >= queued) return 1;
        }
        if (fixture.campaign) fixture.report();
        if (std::fflush(stdout)) return 1;
    }
    fixture.console.disconnect(fixture.time.caller);
    return std::ferror(stdin) ? 1 : 0;
}
