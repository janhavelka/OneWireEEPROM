// SPDX-License-Identifier: MIT
#include "Console.h"

#include <cstdarg>
#include <cstdio>

namespace onewireeeprom::example {
namespace {
constexpr Command commands[]{
    {CommandId::Help,"help","?","common","[topic|command]",0,1,Risk::Passive},
    {CommandId::Version,"version","ver","common","",0,0,Risk::Passive},
    {CommandId::Status,"status","info progress","common","",0,0,Risk::Passive},
    {CommandId::Diag,"diag","","common","",0,0,Risk::Passive},
    {CommandId::Last,"last","error result","common","",0,0,Risk::Passive},
    {CommandId::Profile,"profile","profiles","common","",0,0,Risk::Passive},
    {CommandId::Discover,"discover","scan","routing","port",1,1,Risk::Observe},
    {CommandId::Select,"select","target","routing","port ROM",2,2,Risk::Control},
    {CommandId::Probe,"probe","ping","routing","[ROM]",0,1,Risk::Observe},
    {CommandId::Init,"init","begin","routing","",0,0,Risk::Observe},
    {CommandId::Recover,"recover","","routing","",0,0,Risk::Observe},
    {CommandId::Shutdown,"shutdown","end","routing","",0,0,Risk::Control},
    {CommandId::Page,"page","","common","offset",1,1,Risk::Passive},
    {CommandId::Timeout,"timeout","","common","[callback_us]",0,1,Risk::Control},
    {CommandId::Stats,"stats","","telemetry","[reset]",0,1,Risk::Control},
    {CommandId::Settings,"settings","get","common","",0,0,Risk::Passive},
    {CommandId::Set,"set","","common","deadline_us max_bytes offline_threshold",3,3,Risk::Control},
    {CommandId::Read,"read","dump","read","target offset length",5,5,Risk::Observe},
    {CommandId::Text,"text","ascii","read","target offset length",5,5,Risk::Observe},
    {CommandId::Find,"find","","read","target offset length hex_pattern",6,6,Risk::Observe},
    {CommandId::Strings,"strings","","read","target offset length",5,5,Risk::Observe},
    {CommandId::Verify,"verify","compare","read","target offset length expected_hex",6,6,Risk::Observe},
    {CommandId::Crc,"crc","crc32","read","target offset length",5,5,Risk::Observe},
    {CommandId::Selftest,"selftest","readall selfcheck","read","target",3,3,Risk::Observe},
    {CommandId::Stress,"stress","read_stress","read","target offset length rounds interval_us",7,7,Risk::Observe},
    {CommandId::Watch,"watch","sample","read","target offset length rounds interval_us",7,7,Risk::Observe},
    {CommandId::Protection,"protection","protect_info","read","target",3,3,Risk::Observe},
    {CommandId::Lock,"lock","lock_info security-locked","read","target",3,3,Risk::Observe},
    {CommandId::Preview,"preview","","maintenance","command",1,1,Risk::Passive},
    {CommandId::Update,"update","write write-page writebyte wverify uverify","maintenance",
     "target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::Fill,"fill","fill_verify fillverify","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::Scratch,"scratch","scratch_test","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::TypedDemo,"typed_demo","typed","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::Suite,"rw_suite","write_verify","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::TransferDemo,"xfer_demo","transfer_demo","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::Mixed,"stress_mix","mixed","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::Benchmark,"randbench","benchmark","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::Restore,"restore","restore_backup","maintenance","target ticket connection config master",7,7,Risk::Maintenance},
    {CommandId::Job,"job","","jobs","auto 0|1 | step|cancel|take id",2,2,Risk::Control},
    {CommandId::XferStats,"xfer_stats","","telemetry","",0,0,Risk::Passive},
    {CommandId::XferAssert,"xfer_assert","","telemetry","epoch calls probes reads copies tx rx failures elapsed_us",9,9,Risk::Passive},
    {CommandId::XferReset,"xfer_reset","","telemetry","",0,0,Risk::Control},
    {CommandId::Console,"console","","telemetry","",0,0,Risk::Passive},
    {CommandId::Heap,"heap","","telemetry","",0,0,Risk::Passive},
    {CommandId::Color,"color","","common","0|1",1,1,Risk::Control},
    {CommandId::Verbose,"verbose","","common","0|1",1,1,Risk::Control},
};

constexpr bool hasAlias(std::string_view aliases, std::string_view name) {
    while (!aliases.empty()) {
        const auto end = aliases.find(' ');
        if (aliases.substr(0, end) == name) return true;
        if (end == aliases.npos) break;
        aliases.remove_prefix(end + 1);
    }
    return false;
}

constexpr bool unambiguous() {
    for (const auto& entry : commands) {
        if (entry.name.empty()) return false;
        for (const auto& other : commands) {
            if (hasAlias(other.alias, entry.name) || (&entry != &other && entry.name == other.name)) return false;
        }
        auto aliases = entry.alias;
        while (!aliases.empty()) {
            const auto end = aliases.find(' ');
            const auto name = aliases.substr(0, end);
            if (name.empty()) return false;
            if (end == aliases.npos) aliases = {};
            else aliases.remove_prefix(end + 1);
            if (hasAlias(aliases, name)) return false;
            for (const auto& other : commands)
                if (&entry != &other && hasAlias(other.alias, name)) return false;
        }
    }
    return true;
}
static_assert(unambiguous());

int digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

void range(Record& out, std::optional<Range> value) {
    if (value) out.add("[%zu,%zu]", value->offset, value->length);
    else out.add("null");
}

void status(Record& out, std::optional<Status> value) {
    if (value) out.add("[\"%s\",%ld]", toString(value->code), static_cast<long>(value->detail));
    else out.add("null");
}
} // namespace

const Command* catalogue(std::size_t& count) { count = std::size(commands); return commands; }

const Command* findCommand(std::string_view name) {
    for (const auto& entry : commands)
        if (entry.name == name || hasAlias(entry.alias, name)) return &entry;
    return nullptr;
}

bool number(std::string_view text, std::uint64_t& output, std::uint64_t max) {
    unsigned base = 10;
    if (text.substr(0, 2) == "0x") { base = 16; text.remove_prefix(2); }
    if (text.empty()) return false;
    std::uint64_t value{};
    for (char c : text) {
        const auto n = digit(c);
        if (n < 0 || static_cast<unsigned>(n) >= base || static_cast<unsigned>(n) > max ||
            value > (max - static_cast<unsigned>(n)) / base) return false;
        value = value * base + static_cast<unsigned>(n);
    }
    output = value;
    return true;
}

bool romNumber(std::string_view text, RomId& result) {
    if (text.size() != 16) return false;
    RomId rom{};
    for (std::size_t i = 0; i < rom.size(); ++i) {
        const auto high = digit(text[2 * i]), low = digit(text[2 * i + 1]);
        if (high < 0 || low < 0) return false;
        rom[i] = static_cast<std::uint8_t>(16 * high + low);
    }
    if (!rom[0] || !romCrcValid(rom)) return false;
    result = rom;
    return true;
}

LineEvent LineParser::push(std::uint8_t byte) {
    if (byte == '\n') {
        ready_ = damaged_ ? 0 : size_;
        const auto result = damaged_ ? LineEvent::Rejected : ready_ ? LineEvent::Ready : LineEvent::Pending;
        size_ = 0;
        damaged_ = cr_ = false;
        return result;
    }
    if (damaged_) return LineEvent::Pending;
    if (cr_ || size_ == data_.size()) discard();
    else if (byte == '\r') cr_ = true;
    else if (byte != '\t' && (byte < 32 || byte > 126)) discard();
    else data_[size_++] = static_cast<char>(byte);
    return LineEvent::Pending;
}

void LineParser::discard() { damaged_ = true; ready_ = size_ = 0; }
void LineParser::reset() { ready_ = size_ = 0; damaged_ = cr_ = false; }

bool tokenize(std::string_view line, Arguments& args) {
    args = {};
    for (;;) {
        const auto start = line.find_first_not_of(" \t");
        if (start == line.npos) return args.count != 0;
        if (args.count == args.values.size()) return false;
        line.remove_prefix(start);
        const auto end = line.find_first_of(" \t");
        args.values[args.count++] = line.substr(0, end);
        if (end == line.npos) return true;
        line.remove_prefix(end);
    }
}

void Record::add(const char* format, ...) {
    if (!valid) return;
    va_list args;
    va_start(args, format);
    const auto length = std::vsnprintf(data.data() + size, data.size() - size, format, args);
    va_end(args);
    if (length < 0 || static_cast<std::size_t>(length) >= data.size() - size) valid = false;
    else size += static_cast<std::size_t>(length);
}

void Record::hex(const std::uint8_t* bytes, std::size_t count) {
    for (std::size_t n = 0; n < count && valid; ++n) add("%02x", static_cast<unsigned>(bytes[n]));
}

void emitResult(Record& out, BuildIdentity build, Request request, const Reply& reply, std::string_view fields) {
    const auto& t = reply.target;
    const auto& r = reply.outcome;
    out.add("{\"protocol\":%u,\"sequence\":%llu,\"session\":%llu,\"boot\":%llu,"
            "\"build\":\"%s\",\"version\":\"%s\",\"source\":\"%s\",\"command\":",
            ConsoleProtocol, static_cast<unsigned long long>(request.sequence),
            static_cast<unsigned long long>(request.session), static_cast<unsigned long long>(build.boot),
            build.build, build.version, build.revision);
    std::size_t count{};
    const auto* entries = catalogue(count);
    auto emitted = false;
    for (std::size_t i = 0; i < count; ++i)
        if (entries[i].id == reply.command) {
            out.add("\"%s\"", entries[i].name.data());
            emitted = true;
            break;
        }
    if (!emitted) out.add("null");
    out.add(",\"request_accepted\":%u,\"port\":%u,\"backend\":%u,\"speed\":%u,\"connection\":%llu,"
            "\"configuration\":%llu,\"master\":%llu,\"epoch\":%llu,\"profile\":%u,\"rom\":",
            unsigned(reply.requestAccepted), unsigned(t.route.port), unsigned(t.route.backend), static_cast<unsigned>(t.route.speed),
            static_cast<unsigned long long>(t.route.connection), static_cast<unsigned long long>(t.route.configuration),
            static_cast<unsigned long long>(t.route.master), static_cast<unsigned long long>(t.source.binding.epoch),
            static_cast<unsigned>(t.source.identity.profile));
    if (t.source.rom[0]) { out.add("\""); out.hex(t.source.rom.data(), t.source.rom.size()); out.add("\""); }
    else out.add("null");
    out.add(",\"status\":\"%s\",\"primary\":", toString(r.status().code));
    status(out, r.transfer.primary);
    out.add(",\"cleanup\":"); status(out, r.transfer.cleanup);
    out.add(",\"release\":"); status(out, r.release);
    out.add(",\"phase\":\"%s\",\"index\":", toString(r.transfer.phase));
    if (r.transfer.index) out.add("%zu", *r.transfer.index); else out.add("null");
    out.add(",\"tx\":%zu,\"rx\":%zu,\"tx_overflow\":%u,\"rx_overflow\":%u,"
            "\"steps\":%zu,\"bytes\":%zu,\"acquisitions\":%zu,\"raw_bytes\":%zu,\"corroborated_bytes\":%zu,"
            "\"reads\":%zu,\"edits\":%zu,\"restores\":%zu,\"elapsed_us\":%u,"
            "\"accepted\":%zu,\"completed\":%zu,\"verified\":%zu,\"skipped\":%zu,"
            "\"confirmed\":%zu,\"possible\":%zu,\"requested\":",
            r.transfer.txBytes, r.transfer.rxBytes, unsigned(r.transfer.txOverflow), unsigned(r.transfer.rxOverflow),
            r.steps, r.bytes, r.acquisitions, r.rawBytes, r.corroboratedBytes, r.reads, r.edits, r.restores, unsigned(r.elapsedUs),
            r.accepted, r.completed, r.verified, r.skipped, r.confirmed, r.possible);
    range(out, reply.requested);
    if (r.pageCrcBytes) out.add(",\"page_crc_bytes\":%zu", r.pageCrcBytes);
    out.add(",\"exposed\":"); range(out, reply.exposed);
    out.add(",\"failed\":"); range(out, r.failed);
    out.add(",\"uncertain\":"); range(out, r.uncertain);
    out.add(",\"mismatch\":");
    if (r.mismatch) out.add("[%zu,%u,%u]", r.mismatch->offset, unsigned(r.mismatch->expected), unsigned(r.mismatch->actual));
    else out.add("null");
    out.add(",\"crc32\":");
    if (r.crc) out.add("\"%08x\"", unsigned(*r.crc)); else out.add("null");
    out.add(",\"edit_status\":"); status(out, r.editOutcome);
    out.add(",\"restore_status\":"); status(out, r.restoreOutcome);
    if (r.probes) out.add(",\"probes\":%zu", r.probes);
    out.add(",\"backup_retained\":%u,\"step_evidence\":[", unsigned(r.backupRetained));
    for (std::size_t i = 0; i < reply.count && reply.evidence; ++i) {
        const auto& step = reply.evidence[i];
        out.add("%s[%u,%u,%zu,%zu,%zu,%u]", i ? "," : "", static_cast<unsigned>(reply.units[i].action),
                unsigned(step.elapsedUs), step.tx, step.rx, step.acquisitions, static_cast<unsigned>(step.status.code));
    }
    out.add("]");
    out.add(",\"units\":[");
    bool first = true;
    for (std::size_t i = 0; i < reply.count && reply.records; ++i) {
        const auto& unit = reply.records[i];
        if (!unit.physical.length) continue;
        out.add("%s[%zu,%zu,\"%s\",%u,%zu,%u]", first ? "" : ",", unit.physical.offset, unit.physical.length,
                toString(unit.copy), static_cast<unsigned>(reply.units[i].action), unit.stagedBytes, unsigned(unit.skipped));
        first = false;
    }
    out.add("],\"data\":");
    if (reply.data && r.status().ok()) {
        out.add("\""); out.hex(reply.data, reply.dataSize); out.add("\"");
    } else out.add("null");
    if (!fields.empty()) out.add("%.*s", static_cast<int>(fields.size()), fields.data());
    out.add("}\n");
}

} // namespace onewireeeprom::example
