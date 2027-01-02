// SPDX-License-Identifier: MIT
#include "Console.h"

#include <algorithm>
#include <cstring>

namespace onewireeeprom::example {
namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid command");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale console identity");
constexpr auto busy = Status::Error(Err::Busy, "Job or result pending");
constexpr auto denied = Status::Error(Err::Protected, "Owner admission required");
constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "Unsupported exact selection");
constexpr auto unavailable = Status::Error(Err::Protocol, "Observation unavailable");

bool safeToken(const char* text, std::size_t limit = 48) {
    if (!text || !*text) return false;
    for (std::size_t i = 0; text[i]; ++i) {
        const char c = text[i];
        if (i == limit || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                            (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_')) return false;
    }
    return true;
}

bool revisionToken(const char* text) {
    if (!safeToken(text, 40)) return false;
    const std::string_view value(text);
    return value == "unverified" ||
           (value.size() == 40 && value.find_first_not_of("0123456789abcdef") == value.npos);
}

bool offers(const Route& route, MemoryOp operation) {
    return (route.operations & (1u << static_cast<unsigned>(operation))) != 0;
}

std::optional<MemoryOp> profileOperation(const Command& command, const Target* target) {
    if (command.risk == Risk::Maintenance) return MemoryOp::Edit;
    if (command.id == CommandId::Lock && target && target->source.identity.profile == ProfileId::Ds2430a)
        return MemoryOp::ReadLock;
    if (command.id == CommandId::Protection || command.id == CommandId::Lock) return MemoryOp::ReadControls;
    if (command.topic == "read") return MemoryOp::Corroborate;
    return {};
}

bool availableOn(const Target& target, MemoryOp operation, CommandId command = CommandId::Read) {
    const auto* profile = resolveProfile(target.source.identity, target.source.rom);
    return target.route.speed == WireSpeed::Standard && profile &&
           (command != CommandId::Selftest || profile->capacity <= MaxJobBytes) &&
           // Stress promises a comparison. A single CRC frame cannot supply it.
           (command != CommandId::Stress || profile->commands.memoryCrc == FrameCrc::None) &&
           offers(target.route, operation) && supportsOperation(*profile, operation);
}

void add(std::uint64_t& value, std::size_t size = 1) {
    value += std::min<std::uint64_t>(UINT64_MAX - value, size);
}

bool argsNumbers(const Arguments& args, std::size_t start, std::uint64_t* values, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        if (!number(args.values[start + i], values[i])) return false;
    return true;
}

bool validTarget(const Target& target, std::uint32_t port, RomId rom) {
    const auto& route = target.route;
    const auto& source = target.source;
    return route.port == port && source.rom == rom && route.bus && route.bus == source.binding.bus &&
           route.bus->binding().epoch == source.binding.epoch && route.connection == source.connection &&
           route.configuration == source.route.configuration && route.master;
}

void health(Record& out, const SettingsSnapshot& snapshot) {
    out.add(",\"state\":%u,\"last_status\":\"%s\",\"last_error\":\"%s\","
            "\"health_success\":%u,\"health_failures\":%u,\"health_success_percent\":",
            static_cast<unsigned>(snapshot.state), toString(snapshot.lastStatus.code),
            toString(snapshot.lastError.code), unsigned(snapshot.totalSuccess), unsigned(snapshot.totalFailures));
    const auto tracked = static_cast<std::uint64_t>(snapshot.totalSuccess) + snapshot.totalFailures;
    if (!tracked || snapshot.totalSuccess == UINT32_MAX || snapshot.totalFailures == UINT32_MAX)
        out.add("null");
    else out.add("%u", static_cast<unsigned>(100 * static_cast<std::uint64_t>(snapshot.totalSuccess) / tracked));
}

bool exact(const Target& target, const Arguments& args) {
    std::uint64_t tuple[3]{};
    return argsNumbers(args, 0, tuple, 3) && tuple[0] == static_cast<unsigned>(target.source.identity.profile) &&
           tuple[1] == static_cast<unsigned>(target.route.speed) && tuple[2] == target.route.backend &&
           target.route.speed == WireSpeed::Standard && target.driver &&
           resolveProfile(target.source.identity, target.source.rom);
}

bool unhex(std::string_view text, std::uint8_t* result, std::size_t bytes) {
    if (text.size() != bytes * 2) return false;
    for (std::size_t i = 0; i < bytes; ++i) {
        char digits[]{'0', 'x', text[2 * i], text[2 * i + 1]};
        std::uint64_t value{};
        if (!number({digits, sizeof digits}, value, 255)) return false;
        result[i] = static_cast<std::uint8_t>(value);
    }
    return true;
}

void capture(JobResult& out, const MemoryRead& read) {
    out.transfer = read.result.transfer;
    out.countRead(read);
    out.reads = 1;
    out.failed = read.result.failed;
    if (out.failed) out.failed->offset += read.physical.offset;
}

void showHelp(Record& out, Style style, std::string_view filter, const Target* target) {
    const auto* only = findCommand(filter);
    if (filter == "memory") filter = "read";
    const bool machine = style == Style::Machine, ansi = style == Style::Ansi;
    const char* reset = ansi ? "\x1b[0m" : "";
    if (machine) out.add(",\"target_arguments\":\"profile speed backend\",\"commands\":[");
    else out.add("%s=== OneWireEEPROM ===%s\n", ansi ? "\x1b[36m" : "", reset);
    std::size_t count{};
    const auto* entries = catalogue(count);
    bool first = true;
    for (auto section : {"common","routing","read","maintenance","jobs","telemetry"}) {
        if (!filter.empty() && filter != section && (!only || only->topic != section)) continue;
        if (!machine) out.add("%s[%s]%s\n", ansi ? "\x1b[32m" : "", section, reset);
        for (std::size_t i = 0; i < count; ++i) {
            const auto& c = entries[i];
            if (c.topic != section || (only && only != &c)) continue;
            const auto operation = profileOperation(c, target);
            const bool known = target && operation;
            const bool supported = known && availableOn(*target, *operation, c.id);
            if (machine) out.add("%s[\"%s\",\"%.*s\",%u,%u,%u,\"%.*s\",%s]", first ? "" : ",",
                c.name.data(), static_cast<int>(c.alias.size()), c.alias.empty() ? "" : c.alias.data(),
                unsigned(c.minimum), unsigned(c.maximum), static_cast<unsigned>(c.risk),
                static_cast<int>(c.usage.size()), c.usage.empty() ? "" : c.usage.data(),
                known ? supported ? "1" : "0" : "null");
            else out.add("  %-32s %.*s%s\n", c.name.data(), static_cast<int>(c.usage.size()),
                         c.usage.empty() ? "" : c.usage.data(), known && !supported ? " [unavailable]" : "");
            first = false;
        }
    }
    if (machine) out.add("]");
}
} // namespace

Console::Console(BuildIdentity build, Hooks hooks, Style style) : build_(build), hooks_(hooks), style_(style) {
    if (!safeToken(build_.build)) build_.build = "unavailable";
    if (!safeToken(build_.version)) build_.version = "unavailable";
    if (!revisionToken(build_.revision)) build_.revision = "unverified";
}

bool Console::enqueue(const char* data, std::size_t length) {
    if (!stats_.connected || length > tx_.size() - stats_.queued) {
        add(stats_.lost, length);
        return false;
    }
    std::memcpy(tx_.data() + stats_.queued, data, length);
    stats_.queued += length;
    stats_.high = std::max(stats_.high, stats_.queued);
    return true;
}

void Console::drain(WriteSome write, void* context, std::uint32_t now) {
    if (!write || !stats_.connected || !stats_.queued) return;
    const auto budget = std::min<std::size_t>(stats_.queued, 256);
    const auto length = write(context, tx_.data(), budget);
    if (length && length <= budget) {
        add(stats_.tx, length);
        stats_.queued -= length;
        std::memmove(tx_.data(), tx_.data() + length, stats_.queued);
        blocked_ = timeoutReported_ = false;
    } else if (length > budget) {
        add(stats_.truncated);
        add(stats_.lost, stats_.queued);
        stats_.queued = 0;
        blocked_ = timeoutReported_ = false;
    } else {
        if (!blocked_) { blocked_ = true; blockedSince_ = now; }
        else if (!timeoutReported_ && now - blockedSince_ >= 1000000u) {
            add(stats_.timeouts);
            timeoutReported_ = true;
        }
    }
}

void Console::receiveLoss(std::size_t buffered) {
    add(stats_.overflow);
    damagedBytes_ = std::max(damagedBytes_, buffered);
    parser_.discard();
}

void Console::disconnect(std::uint32_t now) {
    add(stats_.lost, stats_.queued);
    stats_.queued = 0;
    stats_.connected = false;
    pausedRequest_ = cancelledRequest_ = 0;
    exhaustion_.reset();
    blocked_ = timeoutReported_ = false;
    parser_.reset();
    damagedBytes_ = 0;
    selected_ = negotiated_ = false;
    if (job_.state() != Job::State::Idle) {
        retired_ = true;
        job_.cancel(job_.id());
        advance(now, false);
        // A new connection cannot receive data authorized in the old session.
        emitted_ = true;
    }
}

void Console::reconnect(std::uint64_t session, std::uint32_t now) {
    if (session <= build_.session) return;
    disconnect(now);
    sequence_ = 0;
    lastSequence_ = 0;
    last_ = {};
    build_.session = session;
    stats_.connected = true;
    terminal();
}

void Console::publish(Request request, Reply reply, const Record* extra) {
    record_.size = 0;
    record_.valid = true;
    const auto fields = extra ? std::string_view(extra->data.data(), extra->size) : std::string_view{};
    if (style_ == Style::Machine) emitResult(record_, build_, request, reply, fields);
    else {
        record_.add("[%llu] %s", static_cast<unsigned long long>(request.sequence), toString(reply.outcome.status().code));
        if (verbose_) record_.add(" tx=%zu rx=%zu", reply.outcome.transfer.txBytes, reply.outcome.transfer.rxBytes);
        if (reply.outcome.crc) record_.add(" crc32=%08x", unsigned(*reply.outcome.crc));
        if (reply.outcome.acquisitions) record_.add(" acquisitions=%zu", reply.outcome.acquisitions);
        if (reply.outcome.confirmed || reply.outcome.possible)
            record_.add(" copies=%zu confirmed/%zu possible", reply.outcome.confirmed, reply.outcome.possible);
        if (reply.outcome.mismatch) record_.add(" mismatch_at=%zu", reply.outcome.mismatch->offset);
        if (reply.outcome.steps || reply.outcome.reads)
            record_.add(" steps=%zu bytes=%zu elapsed_us=%u", reply.outcome.steps, reply.outcome.bytes,
                        unsigned(reply.outcome.elapsedUs));
        if (reply.outcome.backupRetained)
            record_.add(" backup=retained verified=%zu skipped=%zu", reply.outcome.verified, reply.outcome.skipped);
        if (reply.outcome.uncertain)
            record_.add(" uncertain=[%zu,%zu]", reply.outcome.uncertain->offset, reply.outcome.uncertain->length);
        record_.add("\n");
        if (reply.command == CommandId::Version && reply.outcome.status().ok())
            record_.add("%s %s %s\n", build_.build, build_.version, build_.revision);
        if (!fields.empty()) record_.add("%.*s\n", static_cast<int>(fields.size()), fields.data());
        if (reply.data && reply.outcome.status().ok()) { record_.hex(reply.data, reply.dataSize); record_.add("\n"); }
    }
    if (!record_.valid || (extra && !extra->valid)) {
        add(stats_.truncated);
        record_.size = 0;
        record_.valid = true;
        reply.data = nullptr;
        reply.count = 0;
        if (style_ == Style::Machine) emitResult(record_, build_, request, reply, ",\"truncated\":1");
        else record_.add("[%llu] %s (output truncated)\n", static_cast<unsigned long long>(request.sequence),
                         toString(reply.outcome.status().code));
    }
    enqueue(record_.data.data(), record_.size);
}

void Console::feed(std::uint8_t byte, std::uint32_t now) {
    add(stats_.rx);
    if (damagedBytes_) {
        --damagedBytes_;
        parser_.discard();
        return;
    }
    if (!stats_.connected || !build_.session || !build_.boot) return;
    const auto event = parser_.push(byte);
    if (event == LineEvent::Rejected) { add(stats_.rejectedLines); return; }
    if (event != LineEvent::Ready) return;
    terminal(); // Give retained results priority over new requests.
    Arguments args{};
    if (!tokenize(parser_.line(), args)) { add(stats_.rejectedLines); return; }
    Request request{build_.session, sequence_ + 1};
    std::size_t commandIndex{};
    if (style_ == Style::Machine) {
        std::uint64_t protocol{};
        if (args.count < 4 || !number(args.values[0], protocol) ||
            !number(args.values[1], request.session) || !number(args.values[2], request.sequence)) {
            add(stats_.rejectedLines);
            return;
        }
        if (protocol != ConsoleProtocol) {
            if (!available()) { add(stats_.overflow); return; }
            Reply reply{};
            reply.requestAccepted = false;
            reply.outcome.transfer.primary = invalid;
            publish(request, reply);
            return;
        }
        commandIndex = 3;
    }
    const auto* command = findCommand(args.values[commandIndex]);
    Reply reply{};
    if (command) reply.command = command->id;
    const bool handshakeRequest = command && command->id == CommandId::Version && !negotiated_;
    if (!request.sequence || request.sequence <= sequence_ ||
        (request.session != build_.session && !(handshakeRequest && request.session == 0)) ||
        (style_ == Style::Machine && !negotiated_ && !handshakeRequest)) {
        if (!available()) { add(stats_.overflow); return; }
        reply.requestAccepted = false;
        reply.outcome.transfer.primary = stale;
        publish(request, reply);
        return;
    }
    sequence_ = request.sequence;
    request.session = build_.session;
    if (sequence_ == UINT64_MAX) {
        // No sequence remains to control or collect a job. Retire the
        // binding and stop at this safe boundary, before any dispatch.
        negotiated_ = selected_ = false;
        if (job_.cancel(job_.id())) advance(now, false);
        exhaustion_ = reply.command;
        terminal();
        return;
    }
    Arguments operands{};
    operands.count = args.count - commandIndex - 1;
    for (std::size_t i = 0; i < operands.count; ++i) operands.values[i] = args.values[commandIndex + 1 + i];
    if (!available()) {
        // A pause can only precede a cancel. Never step, resume or take
        // without reply capacity. Keep servicing deadlines in poll().
        if (reply.command == CommandId::Job && operands.count == 2 && job_.state() == Job::State::Active) {
            std::uint64_t value{};
            const bool pause = operands.values[0] == "auto" && automatic_ &&
                               number(operands.values[1], value) && !value;
            if ((pause || operands.values[0] == "cancel") && jobControl(operands, now)) {
                (pause ? pausedRequest_ : cancelledRequest_) = sequence_;
                return;
            }
        }
        add(stats_.overflow);
        return;
    }
    if (!command || operands.count < command->minimum || operands.count > command->maximum) {
        reply.requestAccepted = false;
        reply.outcome.transfer.primary = invalid;
        publish(request, reply);
        return;
    }
    dispatch(request, *command, operands, now);
}

bool Console::selected(Target& target) const {
    if (!selected_) return false;
    target = target_;
    Target current{};
    Route route{};
    if (!hooks_.target || !hooks_.target(hooks_.context, target_.route.port, target_.source.rom, current) ||
        !hooks_.route || !hooks_.route(hooks_.context, target_.route.port, route) ||
        !equalRoute(route, current.route) ||
        !validTarget(current, target_.route.port, target_.source.rom)) return false;
    target.route.connector = route.connector;
    const auto& a = target_.source.window;
    const auto& b = current.source.window;
    return a.envelopeId == b.envelopeId && a.participant == b.participant &&
           a.minimumMv == b.minimumMv && a.maximumMv == b.maximumMv &&
           a.minimumC == b.minimumC && a.maximumC == b.maximumC &&
           current.source.route.master == target_.source.route.master &&
           current.source.route.channel == target_.source.route.channel &&
           equalRoute(target_.route, current.route) && current.driver == target_.driver &&
           current.source.binding.epoch == target_.source.binding.epoch &&
           current.source.identity.profile == target_.source.identity.profile &&
           current.source.identity.provenance == target_.source.identity.provenance &&
           current.source.content == target_.source.content &&
           current.ordinary.kind == target_.ordinary.kind &&
           current.ordinary.physical.offset == target_.ordinary.physical.offset &&
           current.ordinary.physical.length == target_.ordinary.physical.length;
}

void Console::handshake(Record& out) const {
    out.add(",\"max_line\":%zu,\"max_job_bytes\":%zu,\"max_units\":%zu,\"limit\":%u,\"ports\":[",
            MaxLine, MaxJobBytes, MaxJobUnits, unsigned(settings_.limit));
    bool first = true;
    for (std::uint32_t index = 0; hooks_.route && index < 8; ++index) {
        Route route{};
        if (!hooks_.route(hooks_.context, index, route) || route.port != index || !route.bus) continue;
        out.add("%s[%u,%u,%u,%u]", first ? "" : ",", unsigned(route.port), unsigned(route.backend), static_cast<unsigned>(route.speed),
                route.operations);
        first = false;
    }
    out.add("],\"profiles\":[");
    first = true;
    for (std::size_t index = 0; const auto* part = compiledPart(index); ++index) {
        for (std::size_t n = 0; n < part->count; ++n) {
            const auto& profile = part->variants[n];
            unsigned mask{};
            for (auto op : {MemoryOp::Read, MemoryOp::Corroborate, MemoryOp::Edit,
                            MemoryOp::ReadControls, MemoryOp::ReadLock})
                if (supportsOperation(profile, op)) mask |= 1u << static_cast<unsigned>(op);
            out.add("%s[%u,%u,%u,%zu,%zu]", first ? "" : ",", static_cast<unsigned>(profile.id),
                    static_cast<unsigned>(part->mode), mask, profile.capacity, profile.unitBytes);
            first = false;
        }
    }
    out.add("]");
}

bool Console::jobControl(const Arguments& args, std::uint32_t now) {
    std::uint64_t value{};
    if (!number(args.values[1], value)) return false;
    if (args.values[0] == "auto" && value <= 1) { automatic_ = value != 0; return true; }
    if (value != job_.id() || !value || retired_) return false;
    if (args.values[0] == "step" && job_.state() == Job::State::Active) {
        advance(now, true);
        return true;
    }
    if (args.values[0] == "cancel" && job_.cancel(value)) {
        advance(now, false);
        return true;
    }
    if (args.values[0] == "take" && emitted_) {
        JobResult result{};
        return job_.take(value, result);
    }
    return false;
}

void Console::terminal() {
    for (auto* sequence : {&pausedRequest_, &cancelledRequest_}) {
        if (!*sequence) continue;
        if (!available()) return;
        Reply ack{};
        ack.command = CommandId::Job;
        ack.target = pending_.target;
        publish({build_.session, *sequence}, ack);
        *sequence = 0;
    }
    if (exhaustion_) {
        if (!available()) return;
        Reply reply{};
        reply.command = *exhaustion_;
        reply.requestAccepted = false;
        reply.outcome.transfer.primary = stale;
        publish({build_.session, UINT64_MAX}, reply);
        exhaustion_.reset();
    }
    if (job_.state() != Job::State::Terminal || !stats_.connected || !available()) return;
    if (!emitted_) {
        pending_.outcome = job_.result();
        if (pending_.outcome.requested) pending_.requested = pending_.outcome.requested;
        if (pending_.outcome.exposed) pending_.exposed = pending_.outcome.exposed;
        pending_.count = pending_.outcome.steps;
        fields_.size = 0;
        fields_.valid = true;
        if (pending_.command == CommandId::Selftest)
            health(fields_, pending_.target.driver->getSettings());
        if (pending_.outcome.status().ok()) {
            const auto bytes = pending_.outcome.bytes;
            if (pending_.command == CommandId::Read) { pending_.data = data_.data(); pending_.dataSize = bytes; }
            if (pending_.command == CommandId::Text) {
                fields_.add(",\"text\":\"");
                for (std::size_t i = 0; i < bytes; ++i) {
                    const auto c = data_[i];
                    if (c < 32 || c > 126 || c == '"' || c == '\\') fields_.add("\\u%04x", unsigned(c));
                    else fields_.add("%c", c);
                }
                fields_.add("\"");
            }
            if (pending_.command == CommandId::Find) {
                const auto* begin = data_.data();
                const auto* end = begin + bytes;
                const auto* found = std::search(begin, end,
                                                expected_.data(), expected_.data() + patternBytes_);
                if (found == end) fields_.add(",\"match\":null");
                else fields_.add(",\"match\":%zu", pending_.requested->offset +
                                 static_cast<std::size_t>(found - begin));
            }
            if (pending_.command == CommandId::Strings) {
                fields_.add(",\"strings\":[");
                bool first = true;
                for (std::size_t n = 0; n < bytes;) {
                    if (data_[n] < 32 || data_[n] > 126) { ++n; continue; }
                    const auto start = n;
                    while (n < bytes && data_[n] >= 32 && data_[n] <= 126) ++n;
                    if (n - start < 4) continue;
                    fields_.add("%s[%zu,%zu]", first ? "" : ",", pending_.requested->offset + start, n - start);
                    first = false;
                }
                fields_.add("]");
            }
        }
        if (groupSteps_) {
            std::size_t complete{};
            while (complete < pending_.outcome.steps && stepEvidence_[complete].status.ok()) ++complete;
            fields_.add(",\"rounds\":%zu", complete / groupSteps_);
        }
        publish(pendingRequest_, pending_, &fields_);
        if (!retired_) {
            last_ = pending_;
            lastSequence_ = pendingRequest_.sequence;
            last_.data = nullptr;
            last_.records = nullptr;
            last_.evidence = nullptr;
            last_.count = 0;
        }
        emitted_ = true;
    }
    if (retired_) {
        JobResult retired{};
        job_.take(job_.id(), retired);
        retired_ = false;
    }
}

void Console::advance(std::uint32_t now, bool dispatch) {
    Target current{};
    const auto binding = selected(current) ? Status::Ok() : stale;
    if (stepJob(job_, job_.id(), now, dispatch, binding) && job_.state() == Job::State::Terminal) {
        add(jobs_);
        if (job_.result().status().ok()) add(successes_);
    }
}

void Console::poll(std::uint32_t now, bool allowDispatch) {
    if (job_.state() == Job::State::Active) advance(now, automatic_ && allowDispatch);
    terminal();
}

Status Console::initializeJob(Request request, const Command& command, const Arguments& args,
                              const Target& target, std::uint32_t now, Reply& reply) {
    if (!exact(target, args)) return unsupported;
    const auto required = profileOperation(command, &target);
    if (!required || !availableOn(target, *required, command.id)) return unsupported;
    if (!target.driver->isCurrent(target.source, target.route.master)) return stale;
    JobSpec spec{};
    spec.id = request.sequence;
    spec.driver = target.driver;
    spec.source = target.source;
    spec.generation = target.route.master;
    spec.region = target.ordinary;
    spec.deadline = {now, settings_.deadlineUs};
    spec.units = units_.data();
    spec.records = records_.data();
    spec.recordCount = records_.size();
    spec.evidence = stepEvidence_.data();
    spec.buffer = {data_.data(), data_.size(), scratch_.data(), scratch_.size()};
    records_.fill({});
    groupSteps_ = 0;
    patternBytes_ = 0;
    const auto* profile = resolveProfile(target.source.identity, target.source.rom);
    if (command.risk == Risk::Maintenance) {
        std::uint64_t ticket[4]{};
        if (!argsNumbers(args, 3, ticket, 4) || !ticket[0] || ticket[1] != target.route.connection ||
            ticket[2] != target.route.configuration || ticket[3] != target.route.master) return denied;
        if (!hooks_.maintenance) return denied;
        // Owner supplies an admitted list, not the request envelope, clocks,
        // buffers or source used by the dispatcher.
        JobSpec approved{};
        const auto permitted = hooks_.maintenance(hooks_.context, {request, command.id, target, ticket[0]},
                                                   approved, units_.data(), units_.size());
        if (!permitted.ok()) return permitted;
        spec.count = approved.count;
        if (!spec.count || spec.count > units_.size()) return invalid;
        spec.raw = approved.raw;
        spec.paired = approved.paired;
        spec.edit = approved.edit;
        spec.controls = approved.controls;
        spec.reservedCopies = approved.reservedCopies;
        spec.backupVerified = approved.backupVerified;
        bool edits = false, probe = false;
        std::size_t remainingBytes = settings_.limit;
        for (std::size_t i = 0; i < spec.count; ++i) {
            if (units_[i].span.length > remainingBytes) return invalid;
            remainingBytes -= units_[i].span.length;
            const auto action = units_[i].action;
            if (action == UnitAction::Probe) {
                if (probe || command.id != CommandId::Mixed) return denied;
                probe = true;
            }
            if (command.id == CommandId::Restore && action != UnitAction::Restore) return denied;
            if (command.id != CommandId::Restore && action == UnitAction::Restore) return denied;
            edits |= action == UnitAction::Edit || action == UnitAction::Restore;
            if (action == UnitAction::Read && !availableOn(target, MemoryOp::Read)) return unsupported;
            if ((action == UnitAction::Verify || action == UnitAction::Corroborate) &&
                !availableOn(target, MemoryOp::Corroborate)) return unsupported;
        }
        if (!edits || (command.id == CommandId::Mixed && !probe)) return denied;
    } else {
        std::uint64_t offset{}, length = profile->capacity, rounds = 1, interval{};
        if (command.id == CommandId::Selftest) {
            if (target.ordinary.physical.offset || target.ordinary.physical.length != length) return denied;
            if (length > settings_.limit) return invalid;
            spec.checksum = true;
        } else if (!number(args.values[3], offset, SIZE_MAX) ||
                   !number(args.values[4], length, settings_.limit) || !length) return invalid;
        if (command.id == CommandId::Watch || command.id == CommandId::Stress) {
            if (!number(args.values[5], rounds, MaxJobUnits) || !rounds ||
                !number(args.values[6], interval, 0x7fffffffu) || !interval ||
                rounds * length > settings_.limit) return invalid;
        }
        const auto span = Range{static_cast<std::size_t>(offset), static_cast<std::size_t>(length)};
        const bool verify = command.id == CommandId::Verify;
        if (verify && !unhex(args.values[5], expected_.data(), span.length)) return invalid;
        if (command.id == CommandId::Find) {
            patternBytes_ = args.values[5].size() / 2;
            if (!patternBytes_ || !unhex(args.values[5], expected_.data(), patternBytes_)) return invalid;
        }
        const auto action = verify ? UnitAction::Verify : UnitAction::Corroborate;
        const MemoryRequest read{target.source, MemoryOp::Corroborate, target.ordinary, span, true};
        MemoryPlan plan{};
        const auto planned = planMemory(read, plan);
        if (!planned.ok()) return planned;
        reply.requested = plan.physical;
        reply.exposed = plan.extent;
        for (std::size_t n = 0; n < span.length;) {
            Unit part{};
            const auto status = nextUnit(*profile, target.ordinary, span.offset + n, span.length - n,
                                         Boundary::Programming, part);
            if (!status.ok() || spec.count == units_.size()) return invalid;
            units_[spec.count++] = {{span.offset + n, part.slice.length}, action,
                                   verify ? Bytes{expected_.data() + n, part.slice.length} : Bytes{}};
            n += part.slice.length;
        }
        groupSteps_ = spec.count;
        if (rounds * groupSteps_ > units_.size() || (command.id == CommandId::Watch && groupSteps_ != 1))
            return invalid;
        while (spec.count < rounds * groupSteps_) {
            units_[spec.count] = units_[spec.count % groupSteps_];
            ++spec.count;
        }
        spec.intervalUs = static_cast<std::uint32_t>(interval);
        if (!hooks_.observe) return denied;
        const auto permitted = hooks_.observe(hooks_.context, request, command.id, target.route, &read, spec.paired);
        if (!permitted.ok()) return permitted;
    }
    const auto admission = job_.start(spec, hooks_.job);
    if (!admission.ok()) {
        reply.outcome.release = admission.release;
        if (admission.release)
            reply.outcome.transfer.cleanup = admission.held ?
                Status::Error(Err::Uncertain, "Reservation retained") : Status::Ok();
        return admission.primary;
    }
    reply.units = units_.data();
    reply.records = records_.data();
    reply.evidence = stepEvidence_.data();
    pending_ = reply;
    pendingRequest_ = request;
    emitted_ = false;
    return Status::Ok();
}

void Console::consoleStats(Record& out) const {
    out.add(",\"console\":[%u,%llu,%llu,", unsigned(stats_.connected),
            static_cast<unsigned long long>(stats_.rx), static_cast<unsigned long long>(stats_.tx));
    if (stats_.rxObservable) out.add("%llu", static_cast<unsigned long long>(stats_.overflow));
    else out.add("null");
    out.add(",%llu,%llu,%llu,%zu,%zu],\"rejected_lines\":%llu", static_cast<unsigned long long>(stats_.lost),
            static_cast<unsigned long long>(stats_.timeouts), static_cast<unsigned long long>(stats_.truncated),
            stats_.queued, stats_.high, static_cast<unsigned long long>(stats_.rejectedLines));
}

Status Console::transfers(Record& out, CommandId command, const Arguments& args) {
    Status status{};
    const bool jobs = command == CommandId::Stats;
    auto& baseline = jobs ? statsBaseline_ : baseline_;
    if (jobs && args.count) {
        if (args.values[0] != "reset") return invalid;
        if (hooks_.campaign && hooks_.campaign(hooks_.context)) return denied;
        jobBase_ = jobs_;
        successBase_ = successes_;
    }
    if (jobs) {
        const auto total = jobs_ - jobBase_, success = successes_ - successBase_;
        if (jobs_ == UINT64_MAX) out.add(",\"jobs\":null");
        else out.add(",\"jobs\":[%llu,%llu,%llu]", static_cast<unsigned long long>(success),
                     static_cast<unsigned long long>(total - success), static_cast<unsigned long long>(total));
    }
    XferStats sample{};
    if (!hooks_.telemetry || !hooks_.telemetry(hooks_.context, sample) || !sample.epoch) {
        out.add(",\"telemetry\":null");
        // A later sample cannot reconstruct counters at a missed reset.
        if (jobs && args.count) baseline.saturated = true;
        if (!jobs && command != CommandId::XferStats) status = unavailable;
        return status;
    }
    if (command == CommandId::XferReset) {
        if (!hooks_.campaign || hooks_.campaign(hooks_.context) || sample.saturated) status = denied;
        else baseline = sample;
        return status;
    }
    if (jobs && args.count) baseline = sample;
    bool valid = !sample.saturated && !baseline.saturated && (!baseline.epoch || baseline.epoch == sample.epoch);
    for (std::size_t i = 0; i < sample.values.size(); ++i)
        valid &= sample.values[i] >= baseline.values[i];
    out.add(",\"counter_epoch\":%llu,\"counter_saturated\":%u,\"telemetry\":",
            static_cast<unsigned long long>(sample.epoch), unsigned(sample.saturated));
    if (!valid) { out.add("null"); if (command == CommandId::XferAssert) status = unavailable; return status; }
    out.add("[");
    for (std::size_t i = 0; i < sample.values.size(); ++i) {
        sample.values[i] -= baseline.values[i];
        out.add("%s%llu", i ? "," : "", static_cast<unsigned long long>(sample.values[i]));
    }
    out.add("]");
    if (command == CommandId::XferAssert) {
        std::uint64_t epoch{};
        std::array<std::uint64_t, 8> expected{};
        if (!number(args.values[0], epoch) || !argsNumbers(args, 1, expected.data(), expected.size()))
            status = invalid;
        else if (epoch != sample.epoch) status = stale;
        else if (expected != sample.values) status = Status::Error(Err::VerifyMismatch, "Counter assertion");
    }
    return status;
}

void Console::dispatch(Request request, const Command& cmd, const Arguments& args, std::uint32_t now) {
    Reply reply{};
    reply.command = cmd.id;
    fields_.size = 0;
    fields_.valid = true;
    auto& out = fields_;
    auto& status = reply.outcome.transfer.primary;
    auto& route = reply.target.route;
    const bool idle = job_.state() == Job::State::Idle;
    // Explicit lookups must not inherit fields from the previous selection.
    const bool isSelected = cmd.id != CommandId::Select && cmd.id != CommandId::Discover && selected(reply.target);
    if (!idle && cmd.risk != Risk::Passive && cmd.id != CommandId::Job) {
        status = busy;
    } else switch (cmd.id) {
    case CommandId::Version: negotiated_ = true; handshake(out); break;
    case CommandId::Profile: handshake(out); break;
    case CommandId::Help:
        showHelp(out, style_, args.count ? args.values[0] : std::string_view{}, isSelected ? &reply.target : nullptr);
        break;
    case CommandId::Last: {
        if (!lastSequence_) {
            out.add(",\"result_sequence\":null");
            status = unavailable;
            break;
        }
        out.add(",\"result_sequence\":%llu", static_cast<unsigned long long>(lastSequence_));
        reply = last_;
        reply.command = cmd.id;
        break;
    }
    case CommandId::Preview: {
        const auto* plan = findCommand(args.values[0]);
        if (!plan || plan->risk != Risk::Maintenance) { status = invalid; break; }
        if (!isSelected) { status = stale; break; }
        std::size_t count{};
        const auto* units = hooks_.preview ?
            hooks_.preview(hooks_.context, reply.target, plan->id, count) : nullptr;
        if (!units || !count || count > MaxJobUnits) { status = unavailable; break; }
        out.add(",\"preview\":\"%s\",\"plan\":[", plan->name.data());
        for (std::size_t i = 0; i < count; ++i)
            out.add("%s[%u,%zu,%zu]", i ? "," : "", static_cast<unsigned>(units[i].action),
                    units[i].span.offset, units[i].span.length);
        out.add("]");
        break;
    }
    case CommandId::Status: case CommandId::Settings: case CommandId::Diag: {
        const auto snapshot = isSelected && reply.target.driver ? reply.target.driver->getSettings() : SettingsSnapshot{};
        health(out, snapshot);
        out.add(",\"bound\":%u,\"initialized\":%u,\"job\":%llu,"
                "\"progress\":%zu,\"deadline_us\":%u,\"limit\":%u,\"offline_threshold\":%u,"
                "\"staged_deadline_us\":%u,\"staged_limit\":%u,\"staged_offline_threshold\":%u",
                unsigned(snapshot.available), unsigned(snapshot.initialized), static_cast<unsigned long long>(job_.id()),
                job_.result().steps, unsigned(settings_.deadlineUs), unsigned(settings_.limit),
                unsigned(snapshot.available ? snapshot.config.offlineThreshold : settings_.offlineThreshold),
                unsigned(staged_.deadlineUs), unsigned(staged_.limit), unsigned(staged_.offlineThreshold));
        if (cmd.id == CommandId::Diag) {
            consoleStats(out);
            status = transfers(out, CommandId::XferStats, args);
        }
        const auto& rom = reply.target.source.rom;
        if (isSelected) {
            out.add(",\"family\":%u,\"serial\":\"", unsigned(rom[0]));
            out.hex(rom.data() + 1, 6);
            out.add("\",\"rom_crc_valid\":%u", unsigned(romCrcValid(rom)));
        }
        if (const auto* p = resolveProfile(reply.target.source.identity, rom)) {
            out.add(",\"geometry\":[%zu,%zu,%zu]", p->capacity, p->pageBytes, p->unitBytes);
            out.add(",\"startup_us\":%u,\"copy_hold_us\":", unsigned(p->startupUs));
            if (p->copy) out.add("%u", unsigned(p->copy->holdUs)); else out.add("null");
        }
        out.add(",\"connector\":");
        if (isSelected && route.connector) out.add("%u", unsigned(*route.connector));
        else out.add("null");
        out.add(",\"observed_present\":");
        if (snapshot.present) out.add("%u", unsigned(*snapshot.present)); else out.add("null");
        break;
    }
    case CommandId::Page: {
        if (!isSelected) { status = stale; break; }
        std::uint64_t offset{};
        if (!number(args.values[0], offset, SIZE_MAX)) { status = invalid; break; }
        const auto& source = reply.target.source;
        const auto* part = resolveProfile(source.identity, source.rom);
        if (!part || reply.target.ordinary.kind != RegionKind::Ordinary) { status = unsupported; break; }
        Unit unit{};
        status = nextUnit(*part, reply.target.ordinary, static_cast<std::size_t>(offset), 1,
                          Boundary::Programming, unit);
        if (status.ok()) {
            const auto within = unit.slice.offset - unit.physical.offset;
            out.add(",\"page\":[%zu,%zu,%zu]", unit.physical.offset, within, unit.physical.length - within);
        }
        break;
    }
    case CommandId::Timeout: {
        if (!isSelected) { status = stale; break; }
        if (!route.callbackUs || !route.ceilingUs) { status = unavailable; break; }
        if (args.count) {
            std::uint64_t value{};
            if (!number(args.values[0], value, route.ceilingUs) || !value) { status = invalid; break; }
            auto proposal = settings_;
            proposal.callbackUs = staged_.callbackUs = static_cast<std::uint32_t>(value);
            status = hooks_.configure ? hooks_.configure(hooks_.context, reply.target, proposal) : denied;
            if (status.ok()) selected_ = false;
        }
        out.add(",\"callback_us\":%u,\"callback_max_us\":%u,\"staged_callback_us\":%u,\"deadline_us\":%u",
                unsigned(args.count && status.ok() ? staged_.callbackUs : route.callbackUs),
                unsigned(route.ceilingUs), unsigned(staged_.callbackUs), unsigned(settings_.deadlineUs));
        break;
    }
    case CommandId::Set: {
        std::uint64_t v[3]{};
        if (!isSelected || !argsNumbers(args, 0, v, 3) || !v[0] || v[0] > 0x7fffffffu ||
            !v[1] || v[1] > MaxJobBytes || !v[2] || v[2] > 255) { status = invalid; break; }
        staged_ = {static_cast<std::uint32_t>(v[0]), static_cast<std::uint16_t>(v[1]), static_cast<std::uint8_t>(v[2])};
        status = hooks_.configure ? hooks_.configure(hooks_.context, reply.target, staged_) : denied;
        if (status.ok()) { settings_ = staged_; selected_ = false; }
        break;
    }
    case CommandId::Select: {
        std::uint64_t port{};
        RomId rom{};
        Route listed{};
        if (!number(args.values[0], port, 7) || !romNumber(args.values[1], rom) || !hooks_.target ||
            !hooks_.route || !hooks_.route(hooks_.context, static_cast<std::uint32_t>(port), listed) ||
            !hooks_.target(hooks_.context, static_cast<std::uint32_t>(port), rom, reply.target) ||
            !validTarget(reply.target, static_cast<std::uint32_t>(port), rom) ||
            !equalRoute(listed, route)) {
            reply.target = {}; // A failed owner lookup may have filled only the route.
            status = invalid;
            break;
        }
        selected_ = true;
        target_ = reply.target;
        break;
    }
    case CommandId::Discover: case CommandId::Probe: case CommandId::Init: case CommandId::Recover: {
        if (cmd.id == CommandId::Discover) {
            std::uint64_t port{};
            if (!number(args.values[0], port, 7) || !hooks_.route ||
                !hooks_.route(hooks_.context, static_cast<std::uint32_t>(port), route) ||
                route.port != port) { route = {}; status = invalid; break; }
        } else if (!isSelected) { status = stale; break; }
        if (route.speed != WireSpeed::Standard) { status = unsupported; break; }
        if (!route.bus || !hooks_.observe) { status = denied; break; }
        if (cmd.id != CommandId::Discover && (!reply.target.driver ||
            !resolveProfile(reply.target.source.identity, reply.target.source.rom))) { status = unsupported; break; }
        route.probeRom.reset();
        if (cmd.id == CommandId::Probe && args.count) {
            RomId rom{};
            if (!romNumber(args.values[0], rom)) { status = invalid; break; }
            route.probeRom = rom;
            out.add(",\"probe_rom\":\"");
            out.hex(rom.data(), rom.size());
            out.add("\"");
        }
        MemoryGrant unused{};
        status = hooks_.observe(hooks_.context, request, cmd.id, route, nullptr, unused);
        if (!status.ok()) break;
        constexpr std::size_t capacity = 8;
        TransportBounds bounds{};
        status = route.probeRom ? route.bus->estimateSearch(1, false, bounds) :
            cmd.id == CommandId::Discover ? route.bus->estimateSearch(capacity, false, bounds) :
            reply.target.driver->estimateCheck(cmd.id == CommandId::Recover, false, bounds);
        if (!status.ok()) break;
        if (!bounds.jobUs || bounds.jobUs > settings_.deadlineUs) { status = Status::Error(Err::Timeout, "Admission"); break; }
        BusRequest call{route.bus->binding(), route.connection, {now, settings_.deadlineUs}, bounds};
        if (cmd.id == CommandId::Discover) {
            SearchCursor cursor{};
            std::array<RomObservation, capacity> found{};
            const auto result = route.bus->search(call, cursor, found.data(), found.size());
            reply.outcome.transfer = result.transfer;
            out.add(",\"complete\":%u,\"resumable\":%u,\"observations\":[",
                    unsigned(result.complete), unsigned(result.canResume));
            for (std::size_t i = 0; i < result.stored; ++i) {
                out.add("%s[\"", i ? "," : "");
                out.hex(found[i].rom.data(), found[i].rom.size());
                out.add("\",\"%s\"]", toString(found[i].status.code));
            }
            out.add("]");
        } else if (cmd.id == CommandId::Recover) {
            selected_ = false;
            if (hooks_.recoveryLease) {
                if (!hooks_.job.release) { status = invalid; break; }
                status = hooks_.recoveryLease(hooks_.context, call);
                if (!status.ok()) break;
            }
            reply.outcome.transfer = reply.target.driver->recover(call);
            if (call.lease) reply.outcome.release = hooks_.job.release(hooks_.job.context, *call.lease).status;
        } else if (cmd.id == CommandId::Init) reply.outcome.transfer = reply.target.driver->initialize(call);
        else {
            reply.outcome.transfer = route.probeRom ? route.bus->checkTarget(call, *route.probeRom) :
                reply.target.driver->probe(call);
            out.add(",\"target_responded\":%u", unsigned(reply.outcome.status().ok()));
        }
        break;
    }
    case CommandId::Shutdown:
        status = isSelected && hooks_.shutdown ? hooks_.shutdown(hooks_.context, route) : denied;
        if (status.ok()) selected_ = false;
        break;
    case CommandId::Crc: case CommandId::Protection: case CommandId::Lock: {
        if (!isSelected) { status = stale; break; }
        if (!exact(reply.target, args)) { status = unsupported; break; }
        const auto* profile = resolveProfile(reply.target.source.identity, reply.target.source.rom);
        const bool crc = cmd.id == CommandId::Crc;
        const auto operation = *profileOperation(cmd, &reply.target);
        if (!availableOn(reply.target, operation)) { status = unsupported; break; }
        std::uint64_t offset{}, length{};
        if (crc && (!number(args.values[3], offset, SIZE_MAX) ||
            !number(args.values[4], length, settings_.limit) || !length)) { status = invalid; break; }
        const bool lock = operation == MemoryOp::ReadLock;
        const bool blocks = profile->id == ProfileId::Ds28ec20 || profile->id == ProfileId::Ds28ec20A;
        const Region control = lock ? Region{RegionKind::Lock, {0, 1}} :
                                      Region{RegionKind::Control, {profile->capacity, blocks ? 32u : 8u}};
        if (!crc && settings_.limit < control.physical.length) { status = invalid; break; }
        const auto& source = reply.target.source;
        if (!reply.target.driver->isCurrent(source, route.master)) { status = stale; break; }
        const MemoryRequest read{source, operation, crc ? reply.target.ordinary : control,
            crc ? Range{static_cast<std::size_t>(offset), static_cast<std::size_t>(length)} :
                  Range{0, control.physical.length}};
        MemoryPlan plan{};
        status = planMemory(read, plan);
        if (!status.ok()) break;
        if (plan.bounds.jobUs > settings_.deadlineUs) { status = Status::Error(Err::Timeout, "Admission"); break; }
        reply.requested = plan.physical;
        reply.exposed = plan.extent;
        MemoryGrant permission{};
        status = hooks_.observe ? hooks_.observe(hooks_.context, request, cmd.id, route, &read, permission) : denied;
        if (!status.ok()) break;
        const BusRequest call{source.binding, source.connection, {now, settings_.deadlineUs}, plan.bounds};
        if (crc) {
            std::uint32_t value{};
            const auto result = reply.target.driver->crc32(call, read, permission, value, {scratch_.data(), scratch_.size()});
            capture(reply.outcome, result);
            if (result.status().ok()) reply.outcome.crc = value;
        } else if (lock) {
            const auto result = reply.target.driver->readLock(call, read, permission);
            auto& outcome = reply.outcome;
            outcome.transfer = result.transfer;
            outcome.failed = result.lock.failed;
            outcome.acquisitions = result.lockAcquisitions;
            outcome.reads = 1;
            out.add(",\"application_locked\":");
            if (result.status().ok()) {
                outcome.bytes = outcome.corroboratedBytes = result.lock.validPrefix;
                out.add("%u", unsigned(result.statusByte == 0xfc));
            } else {
                if (outcome.transfer.status().ok()) status = result.status();
                out.add("null");
            }
        } else if (blocks) {
            std::array<std::uint8_t, 32> scratch{};
            const auto result = reply.target.driver->readBlockControls(call, read, permission, scratch);
            capture(reply.outcome, result.read);
            if (!result.status().ok()) {
                if (result.read.status().ok()) status = result.status();
                out.add(",\"block_locked\":null,\"register_locked\":null");
            } else {
                out.add(",\"block_locked\":%u,\"register_locked\":%u,\"protection\":[",
                        unsigned(result.blockLock), unsigned(result.registerLock));
                for (std::size_t i = 0; i < result.blocks.size(); ++i)
                    out.add("%s%u", i ? "," : "", unsigned(result.blocks[i]));
                out.add("]");
            }
        } else {
            std::array<std::uint8_t, 8> scratch{};
            const auto result = reply.target.driver->readControls(call, read, permission, scratch);
            capture(reply.outcome, result.read);
            if (!result.status().ok() && result.read.status().ok()) status = result.status();
            out.add(",\"copy_locked\":");
            if (!result.status().ok()) out.add("null");
            else out.add("%u,\"protection\":[%u,%u,%u,%u]", unsigned(result.copyLocked),
                         static_cast<unsigned>(result.pages[0]), static_cast<unsigned>(result.pages[1]),
                         static_cast<unsigned>(result.pages[2]), static_cast<unsigned>(result.pages[3]));
        }
        break;
    }
    case CommandId::Job:
        if (!jobControl(args, now)) status = stale;
        break;
    case CommandId::Color: case CommandId::Verbose: {
        std::uint64_t v{};
        if (!number(args.values[0], v, 1)) status = invalid;
        else if (cmd.id == CommandId::Verbose) verbose_ = v != 0;
        else if (style_ != Style::Machine) style_ = v ? Style::Ansi : Style::Plain;
        break;
    }
    case CommandId::Heap: {
        HeapStats heap{};
        if (!hooks_.heap || !hooks_.heap(hooks_.context, heap) || !safeToken(heap.pool))
            out.add(",\"heap\":null");
        else out.add(",\"heap\":[\"%s\",%zu,%zu,%zu]", heap.pool, heap.free, heap.minimum, heap.largest);
        break;
    }
    case CommandId::Console: consoleStats(out); break;
    case CommandId::Stats: case CommandId::XferStats: case CommandId::XferAssert: case CommandId::XferReset:
        status = transfers(out, cmd.id, args);
        break;
    default:
        status = isSelected ? initializeJob(request, cmd, args, reply.target, now, reply) : stale;
        if (status.ok()) return; // Terminal record belongs to the accepted job.
        break;
    }
    if (cmd.risk == Risk::Observe && hooks_.job.now)
        reply.outcome.elapsedUs = hooks_.job.now(hooks_.job.context) - now;
    publish(request, reply, &out);
    if (idle && (cmd.risk == Risk::Observe || cmd.risk == Risk::Maintenance)) {
        last_ = reply;
        lastSequence_ = request.sequence;
    }
    if (cmd.id == CommandId::Job) terminal();
}

} // namespace onewireeeprom::example
