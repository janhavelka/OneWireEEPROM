#!/usr/bin/env python3
"""Generate the public API, check its inventory and exercise strict warnings."""

from pathlib import Path
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET

from check_package import CONSUMER_FILES
from check_promptset import require, workspace
from test_check_promptset import must_fail

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = Path("build/doxygen")
VERSION = "1.13.2"
IDF_HEADER = "backends/esp32/idf/include/OneWireIdf.h"
IDF_STRUCTS = {
    "Bypass": "pin circuit supply safe reserve cancel trigger drain",
    "Board": ("data detect detectHigh context owner clock errorNs riseNs recoveryNs startupUs "
              "configuration envelopeId frequencyLock bypass"),
    "Observation": "sample idle timely",
    "Platform": "cleanupRequired begin end pulse detect supportsBypass",
    "Master": "Master Master operator= begin end transport connector resetBudgetUs",
}
IDF_PRIVATE = ("board_ platform_ state_ envelope_ port_ active_ cleanup_ ticket_ armedAt_ self snapshot now "
               "quarantine acquire unlock recover reset read write wait arm disarm finalSlot complete "
               "route owns pulse")
STRUCTS = {
    "Status": "code detail msg ok is Ok Error",
    "Range": "offset length",
    "Transfer": "primary cleanup phase index txBytes rxBytes txOverflow rxOverflow addBytes status",
    "ReadResult": "requested validPrefix transfer failed recordChunk status",
    "Mismatch": "offset expected actual",
    "UnitResult": ("physical compare skipped stagedBytes write attempt copy verify mismatch "
                   "recordAttempt recordReadback"),
    "WriteResult": ("request risk transfer accepted completed verified skipped possibleCopies "
                    "confirmedCopies failed uncertain mismatch wear status"),
}
ENUMS = {
    "Err": ("Ok InvalidArgument OutOfRange BufferTooSmall NoDevice LineFault Transport Protocol "
            "Crc ConflictingReads UnsupportedProfile StaleBinding Timeout Cancelled Busy Protected "
            "PowerUnavailable StalePreimage VerifyMismatch Uncertain"),
    "ProtocolPhase": "None Reset Select Read Compare Stage Copy Verify Cleanup",
    "AttemptKind": "Ordinary Correction Recovery Restoration Preparation Protection UserBytes Emulated KeyedEdit ApplicationLock",
    "CopyState": "Unsent Possible Confirmed",
}
TRANSPORT = {
    "Deadline": "startUs budgetUs",
    "OwnerState": "connection configuration cancelled authorized envelopeId poweredUs exclusiveRom",
    "Line": "master channel configuration",
    "TimingWindow": "minNs maxNs",
    "LinePart": "id count idleUa external",
    "LinePopulation": ("parts size minimumMv maximumMv minimumC maximumC availableUa pullupOhm tolerancePpm "
                       "cablePf noAddedCapacitor startupVerified insertionControlled"),
    "LineEnvelope": ("line id speed apu tickUs startupUs riseNs recoveryNs beforeResetNs resetHighNs "
                     "singleTiming resetLow presenceDelay presenceWidth presenceSample writeZero "
                     "writeOne readLow readSample slot presenceEndNs population valid"),
    "MasterState": "identity generation lease route speed apu assist reserved invalidate",
    "Triplet": "first complement direction",
    "Reply": ("status phase count copy sample bits heldUs index idleNs beforeResetNs resetHighNs resetLow "
              "presenceDelay presenceWidth armId floorUs safeUs"),
    "Dispatch": "line lease phase remainingUs limitUs envelope circuit supply armId",
    "CopyRequirement": "loadUa floorMv ceilingMv offsetUs holdUs speed residualProof",
    "CopyCircuit": ("line envelopeId speed guaranteed switched sourceMinMv sourceMaxMv sourceUa "
                    "peerUa chargingUa boardUa sourceMilliOhm switchMilliOhm loopMilliOhm "
                    "pullupMilliOhm fixedMv droopMv overshootMv floorMv ceilingMv edge armUs "
                    "timerErrorUs settleUs releaseUs handoffLimitUs"),
    "CopySupply": "availableUa minimumMv maximumMv activationUs capacityUs speed",
    "Transport": ("line context ownerContext owner master nowUs tickUs callbackUs upstreamUs acquire "
                  "unlock quarantine recover reset readBit writeBit wait maxTxBytes maxRxBytes "
                  "writeBlock readBlock triplet search shared select overdrive speed activePullup apu "
                  "switched autonomous supply arm disarm finalSlot complete envelope circuit"),
    "Occupancy": "totalUs longestUs",
    "TransportBounds": "jobUs blockingUs wire master cpu upstream power",
    "TransportPlan": "calls gapUs commands waitUs copy borrowed recovery",
    "TransportCall": ("TransportCall TransportCall operator= open open reset readBit writeBit readBlock "
                      "writeBlock triplet setSpeed setApu wait poweredBit effect finish"),
}
BUS = {
    "Claim": "bus epoch serial index",
    "ClaimSlot": "ClaimSlot ClaimSlot operator=",
    "ExternalRom": "rom identity pins minimumMv vcc",
    "BusConfig": "transport slots capacity apu selection",
    "BusBinding": "bus epoch",
    "BorrowedLease": "key binding connection generation deadline",
    "BusRequest": "binding connection deadline limits lease",
    "RomObservation": "rom status",
    "SearchCursor": ("binding connection generation speed command filter rom discrepancies lastDiscrepancy "
                     "lastFamilyDiscrepancy lastDevice rejected"),
    "SearchResult": "transfer stored valid complete canResume",
    "Bus": "Bus Bus operator= bind binding estimateSearch search checkTarget recover end",
}
PROFILE = {
    "ProfileId": ("Unknown Ds2431A1 Ds2431A2Plus Ds2431Unmarked Ds24b33 Ds2431Automotive "
                  "Ds24b33A Ds24b33Unresolved Ds28e07 Ds2433 Ds2430a Ds28ec20 Ds28ec20A Ds28e04 Ds28e05 Tmf0008 Tmf0020 Tmf0064 Ds2502 Ds2505 Ds2506 Ds28e54 Ds2432 Gx2431 Gxe00 Gx2505"),
    "Identity": "profile provenance",
    "Manufacturer": "MaximIntegrated AnalogDevices TexasInstruments Gxcas",
    "AddressOrder": "Ta1Ta2 Single",
    "FrameCrc": "None Inverted16 Split8 Split16",
    "ReadEffect": "Preserve OverwriteTargetAndScratchpad OverwriteTarget ReloadScratchpad InvalidateCopy BadSequence",
    "CopyOrigin": "LastEsRise LastEsRisePlusReh LastLowZero LastKeyRisePlusReh AuthorizationEnd None ReleaseRise",
    "MemoryCommands": ("readEffect origin scratchpadCrc endingMask fixedZeroMask addressOrder memoryCrc "
                       "copyCrc completion"),
    "MultidropRecovery": "Standard ExtendPassive ExtendAlways",
    "Profile": ("id manufacturer documentRevision family capacity pageBytes scratchpadBytes minimumCopyBytes "
                "unitBytes controls commands copy overdriveOffsetUs startupUs minimumC maximumC minimumMv "
                "maximumMv erasedByte readImplemented writeImplemented idleNa timing supplyTable residual checkRegisters externalAddress protectionBlockBytes pairedReads pageProvisioning userByteEdit lastUserByteLocks protectedRefresh minimumSlotNs eprom requiresPopulation multidropRecovery maximumPullupOhm sinkMa ratedSinkMa copyLockBytes"),
    "CompiledPart": "variants count mode",
    "ProfileSelection": "ids mode optional matches",
    "ScratchpadFrame": "endingOffset writeCrc fullUnit",
}
MEMORY = {
    "RegionKind": "Ordinary Control Otp Reserved Lock",
    "Region": "kind physical",
    "Boundary": "Page Scratchpad Programming Protection",
    "Unit": "physical alignment slice",
    "MemoryOp": "Read Corroborate ReadControls Edit Prepare Activate Recover ProtectPage LockCopies EditUser EditEmulated ReadLock ReadApplication Capture CopyAndLock ProtectBlock ReadTmex",
    "OperatingWindow": "envelopeId participant minimumMv maximumMv minimumC maximumC",
    "MemorySource": "binding route connection rom identity window content",
    "ReadBuffer": "data capacity workspace workspaceBytes",
    "ReadOrigin": "Unknown Targeted",
    "ReadIntegrity": "None Corroborated PageCrc",
    "ReadWorkspace": "data capacity",
    "MemoryRead": "result source physical extent generation acquisitions origin integrity erasedByte status",
    "MemoryVerify": "read mismatch status",
    "Protection": "Unknown NoControls Open Protected Emulated Locked",
    "UserField": "Unknown UserBytes ManufacturerId",
    "ControlCheck": "source generation expected ordinary",
    "BlockControls": "read raw blocks blockLock registerLock status",
    "BlockProtection": "request permanent",
    "ControlRead": "read raw pages copyLocked field userWritable ordinary editStatus status refreshPossible",
    "ControlObservation": "source region state",
    "MemoryRequest": "source operation region span borrowed gapUs hopLimit protectionPage",
    "BlockScope": "blocks lock",
    "MemoryPlan": ("profile physical extent first risk additional protection acquisitions copies workspaceBytes "
                   "records recordAlignment commandsPerCall copy bounds regionKind recoveryBytes protectionScope"),
    "MemoryGrant": "source operation allowed additional copies protectionScope",
    "Trigger": "physical charged skipped",
    "MemoryStorage": "payload payloadBytes workspace workspaceBytes records count expected expectedBytes",
    "InterruptedPage": "id source generation original edit backup intended backupVerified interrupted reserved",
    "RecoveryPermit": "grant interruption requestId resultAck reservationAck continuity authorized",
    "PageRecovery": "PageRecovery PageRecovery operator= mismatch",
    "Preparation": "source page rows transfer verified generation controls",
    "ProtectionPermit": "ProtectionPermit ProtectionPermit operator= grant generation expected authorized pageRevision",
    "PageProtection": "request permanent",
    "EmulationActivation": "request preparation permanent",
    "CopyLock": "request code refreshPages finalized",
    "ProtectionOutcome": "Stopped AlreadyApplied Indeterminate Mismatch Verified",
    "ProtectionResult": "write additional copyLock refreshPages outcome",
    "PreparedPage": "result evidence",
}
EPROM = {
    "EpromMap": "pageLocks redirectLocks usage redirects",
    "TmexHop": "logical physical redirect writeProtected dataSum dataCrc",
    "TmexTrace": "hops count page address statusSpace links locks",
}
DS2430A = {
    "ApplicationOrigin": "Unknown Volatile Persistent",
    "Ds2430aRead": "source generation transfer lock application eeprom statusByte origin bytes memory lockAcquisitions status",
    "ApplicationPermit": ("ApplicationPermit ApplicationPermit operator= grant generation revision expected "
                          "intended authorized"),
    "ApplicationResult": "write unit lock statusByte",
}
DS28E05 = {"Ds28e05Admin": "read raw pages copyLocked field rom"}
DS28E04 = {
    "PageControls": "read raw pages copyLocked",
    "PioOp": ("None Conditional Settings Activity Samples WriteOutputs Pulse ResetActivity "
              "WriteMask WritePolarity WriteControl ClearPorl"),
    "PioFrame": "samples",
    "PioRequest": "operation value frames count",
    "PioGrant": "source operation outputs activity clearPorl continuousVcc",
    "PioEffect": "Unsent Possible Confirmed",
    "PioResult": ("transfer effect outputs activity writtenRegister checkedFrames sample mask "
                  "polarity control responded unfiltered"),
}
CONFIG = {"Config": "rom identity window unique offlineThreshold selection"}
DRIVER = {
    "DriverState": "Uninit Ready Degraded Offline",
    "SettingsSnapshot": ("available config epoch configuration connection generation initialized present state "
                         "lastStatus lastError consecutiveFailures totalFailures totalSuccess totalAbsences "
                         "lastOkUs lastErrorUs"),
    "Driver": ("Driver Driver operator= bind estimateCheck initialize begin probe recover checkAccess read readTmex write write recoverPage readControls readBlockControls permanentlyProtectBlock readPageControls readDs28e05Admin estimatePio pio end "
               "prepareEmulation permanentlyActivateEmulation permanentlyProtectPage permanentlyLockCopies editUserBytes editEmulated "
               "readOnce readByte readValue verify verifyOnce crc32 update writeVerify writeOnce writeByte updateByte "
               "fill fillVerify writeValue readLock readApplication captureDs2430a copyAndLock "
               "isBound isCurrent isInitialized isOnline state lastStatus lastError getSettings"),
}
PRIVATE_BUS = {
    "ClaimSlot": "Bus Session bus_ owner_ rom_ serial_ profile_",
    "Bus": "Session BusTest config_ epoch_ serial_ selection_ active_ key_ replace",
}
TRANSPORT_ENUMS = {"WireSpeed": "Standard Overdrive", "Assist": "Off Armed Active Uncertain"}
# Doxygen 1.13.2 includes private sections in XML even with EXTRACT_PRIVATE=NO.
# Check their visibility separately so moving a member cannot enlarge the API.
PRIVATE_CALL = ("Session port_ plan_ job_ call_ request_ result_ connection_ generation_ requiredRom_ "
                "authorized_ liveRevision_ expectedRevision_ speed_ apu_ "
                "acquired_ unsafe_ sourceLost_ finished_ busy_ opened_ dispatched_ lastUs_ intervalUs_ releaseUs_ powerUs_ "
                "effect_ sent_ copiesLeft_ armIds_ armCount_ completing_ cancelled_ fail "
                "ownerStatus configured checkpoint checkSession budget prepare clockStatus command block slot transferSlots "
                "searchBit cleanup quarantine")


def expected_declarations():
    headers = {
        "Bus.h": [], "Config.h": [], "Driver.h": [], "Ds2430a.h": [], "Ds28e04.h": [], "Ds28e05.h": [], "Eprom.h": [],
        "Profile.h": ["knownProfile", "resolveProfile", "fitsProfile", "scratchpadFrame",
                      "compiledPart", "matchesSelection", "clientSelection"],
        "Memory.h": ["checkRange", "nextUnit", "planMemory", "checkGrant", "checkStorage",
                     "checkPreparation", "supportsOperation"],
        "MemoryHelpers.h": ["ByteOrder", "ByteOrder::Little", "ByteOrder::Big", "checkSingleUnit",
                            "crc32", "crc32Update", "scalarEncodingSupported", "encodeScalar", "decodeScalar"],
        "Crc.h": ["crc8", "crc16"],
        "Version.h": ["VERSION", "version", "sourceRevision"],
        "SourceRevision.h": ["SOURCE_REVISION"],
        "RomId.h": ["RomId", "familyCode", "romCrcValid"],
        "Status.h": [],
        "Types.h": ["checkUnits", "summarizeWrite"],
        "Transport.h": ["remaining", "Control", "estimate", "OwnerQuery", "MasterQuery",
                        "ClockQuery", "Quarantine", "BitControl", "Delay", "BlockWriter",
                        "BlockReader", "SpeedControl", "ArmCopy", "checkControlReply", "checkOwner"],
    }
    for name, fields in {**STRUCTS, **ENUMS}.items():
        symbols = headers["Status.h" if name in {"Status", "Err"} else "Types.h"]
        symbols.append(name)
        symbols.extend(f"{name}::{field}" for field in fields.split())
        if name in ENUMS:
            symbols.append(f"toString({name})")
    for header, declarations in (("Bus.h", BUS), ("Transport.h", TRANSPORT | TRANSPORT_ENUMS),
                                 ("Profile.h", PROFILE), ("Memory.h", MEMORY),
                                 ("Ds2430a.h", DS2430A), ("Ds28e04.h", DS28E04), ("Ds28e05.h", DS28E05), ("Eprom.h", EPROM), ("Config.h", CONFIG), ("Driver.h", DRIVER)):
        for name, fields in declarations.items():
            headers[header].append(name)
            headers[header].extend(f"{name}::{field}" for field in fields.split())
    adapter = ["gpioPlatform"]
    for kind, fields in (IDF_STRUCTS | {"Pulse": "Reset Read Zero One Idle"}).items():
        adapter.append(kind)
        adapter.extend(f"{kind}::{field}" for field in fields.split())
    return ([("include/OneWireEEPROM/" + header, "onewireeeprom::" + name)
             for header, names in headers.items() for name in names] +
            [(IDF_HEADER, "onewireeeprom::idf::" + name) for name in adapter])


def check_public_pages(output):
    xml = output / "xml"
    html = output / "html"
    home = (html / "index.html").read_text(encoding="utf-8")
    headers = sorted(name for name in CONSUMER_FILES if "include" in Path(name).parts)
    files = []
    members = []
    private = []
    linked = set()
    structs = STRUCTS | TRANSPORT | BUS | PROFILE | MEMORY | DS2430A | DS28E04 | DS28E05 | EPROM | CONFIG | DRIVER
    expected_types = {"onewireeeprom::" + s for s in structs} | {"onewireeeprom::idf::" + s for s in IDF_STRUCTS}
    for entry in ET.parse(xml / "index.xml").findall("compound"):
        kind = entry.get("kind")
        if kind == "dir":
            continue
        name = entry.findtext("name")
        require("DOC_COMPOUND", kind in {"file", "page"} or
                (kind == "struct" and name in expected_types) or
                (kind == "namespace" and name in {"onewireeeprom", "onewireeeprom::idf"}),
                f"unexpected public {kind} {name}")
        ref = entry.attrib["refid"]
        node = ET.parse(xml / f"{ref}.xml").find("compounddef")
        source = node.find("location").get("file")
        if kind == "page":
            if (html / f"{ref}.html").is_file() and f'href="{ref}.html"' in home:
                linked.add(source)
            continue
        if kind == "file":
            if "include" not in Path(source).parts:
                continue
            files.append(source)
        if kind == "struct":
            members.append((source, name))
        for member in node.findall("sectiondef/memberdef"):
            symbol = member.findtext("qualifiedname") or member.findtext("name")
            location = member.find("location").get("file")
            if member.get("prot") == "private":
                private.append((location, symbol))
                continue
            if symbol == "onewireeeprom::toString":
                types = ["".join(p.itertext()) for p in member.findall("param/type")]
                symbol += "(" + ",".join(types) + ")"
            members.append((location, symbol))
            for value in member.findall("enumvalue"):
                members.append((location, symbol + "::" + value.findtext("name")))
        require("DOC_DESCRIPTION", node.find("detaileddescription/para") is not None
                or node.find("briefdescription/para") is not None, f"undocumented {ref}")
    expected = expected_declarations()
    require("DOC_HEADERS", sorted(files) == headers, f"expected {headers}, found {files}")
    expected_private = [("include/OneWireEEPROM/Transport.h", "onewireeeprom::TransportCall::" + name)
                        for name in PRIVATE_CALL.split()]
    expected_private.extend(("include/OneWireEEPROM/Transport.h", "onewireeeprom::CopyCircuit::" + name)
                            for name in ("BusTest", "handoffUs_"))
    expected_private.extend(("include/OneWireEEPROM/Bus.h", f"onewireeeprom::{name}::{field}")
                            for name, fields in PRIVATE_BUS.items() for field in fields.split())
    expected_private.extend(("include/OneWireEEPROM/Driver.h", "onewireeeprom::Driver::" + name)
                            for name in ("claim_", "settings_", "busy_", "runRead", "readScalar", "runVerify",
                                         "runWrite", "checkBinding", "check", "inspectDs2430a"))
    expected_private.extend(("include/OneWireEEPROM/Ds2430a.h", "onewireeeprom::ApplicationPermit::" + name)
                            for name in ("Driver", "spent_"))
    expected_private.extend(("include/OneWireEEPROM/Memory.h", "onewireeeprom::ProtectionPermit::" + name)
                            for name in ("Driver", "spent_"))
    expected_private.extend(("include/OneWireEEPROM/Memory.h", "onewireeeprom::InterruptedPage::" + name)
                            for name in ("Driver", "spent_"))
    expected_private.extend(("include/OneWireEEPROM/Memory.h", "onewireeeprom::PageRecovery::" + name)
                            for name in ("Driver Session original_ live_ stopped_ firstId_ selection_ gapUs_ endedUs_ "
                                         "lease_ continuity_ records_ mismatch_ arms_").split())
    expected_private.extend((IDF_HEADER, "onewireeeprom::idf::Master::" + s) for s in IDF_PRIVATE.split())
    require("DOC_PRIVATE", sorted(private) == sorted(expected_private), f"private declarations changed: {private}")
    require("DOC_MEMBERS", sorted(members) == sorted(expected), f"public declarations changed: {members}")
    for page in ("examples/README.md", "SECURITY.md", "docs/irreversible-operations.md", "docs/esp-idf.md",
                 "docs/arduino.md"):
        require("DOC_LINK", page in linked, f"missing generated link to {page}")
    print(f"PASS: {len(headers)} headers, {len(members)} declarations, example, security and protection links")


# Isolate warning tests from changes in the shipped API.
FIXTURE = """/// @file
/// Documentation regression fixture.

/// Example state.
struct Probe {
    /// Number of observations.
    unsigned observations;
};

/// Example result.
enum class Outcome {
    /// Operation completed.
    Finished
};

/// Update the state.
/// @param state State to update.
/// @param amount Increment.
void update(Probe& state, unsigned amount);
"""


def check_inventory_failures(root):
    header = root / "include/OneWireEEPROM/Crc.h"
    original = header.read_text(encoding="utf-8")
    for extra, code, name in (
        ("namespace onewireeeprom {\n/// Public value.\nstruct Foo {};\n}", "DOC_COMPOUND", "onewireeeprom::Foo"),
        ("/// Other operation.\nvoid other();", "DOC_MEMBERS", "other"),
    ):
        header.write_text(original + "\n" + extra + "\n", encoding="utf-8")
        subprocess.run(["doxygen", "Doxyfile"], cwd=root, check=True)
        must_fail(code, check_public_pages, root / OUTPUT, detail=name)
    header.write_text(original, encoding="utf-8")
    header = root / "include/OneWireEEPROM/Types.h"
    original = header.read_text(encoding="utf-8")
    for anchor, extra, name in (
        ("struct Transfer {", "unsigned extra; ///< Extra field.", "Transfer::extra"),
        ("enum class CopyState : std::uint8_t {", "Extra, ///< Extra state.", "CopyState::Extra"),
    ):
        header.write_text(original.replace(anchor, anchor + "\n    " + extra), encoding="utf-8")
        subprocess.run(["doxygen", "Doxyfile"], cwd=root, check=True)
        must_fail("DOC_MEMBERS", check_public_pages, root / OUTPUT, detail=name)
    header.write_text(original, encoding="utf-8")
    header = root / "include/OneWireEEPROM/Transport.h"
    original = header.read_text(encoding="utf-8")
    header.write_text(original.replace("port_{}", "unexpected_{}"), encoding="utf-8")
    subprocess.run(["doxygen", "Doxyfile"], cwd=root, check=True)
    must_fail("DOC_PRIVATE", check_public_pages, root / OUTPUT, detail="TransportCall::unexpected_")
    header.write_text(original, encoding="utf-8")
    home = root / "README.md"
    markdown = home.read_text(encoding="utf-8")
    home.write_text(markdown.replace("[offline example](examples/README.md)", "offline example"),
                    encoding="utf-8")
    subprocess.run(["doxygen", "Doxyfile"], cwd=root, check=True)
    must_fail("DOC_LINK", check_public_pages, root / OUTPUT, detail="examples/README.md")
    home.write_text(markdown, encoding="utf-8")
    print("PASS: unexpected type, function, public and private fields, enum value and missing example link rejected")


def check_warnings():
    with workspace(ROOT / "build") as root:
        for name in {"Doxyfile", *CONSUMER_FILES}:
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / name, root / name)
        (root / OUTPUT).mkdir(parents=True)
        check_inventory_failures(root)
        probe = root / "include/Probe.hpp"
        probe.write_text(FIXTURE, encoding="utf-8")
        subprocess.run(["doxygen", "Doxyfile"], cwd=root, check=True)
        for line, diagnostic in (
            ("    /// Number of observations.\n", r"Member observations.*is not documented"),
            ("    /// Operation completed.\n", r"Documentation for enum member 'Outcome::Finished' is missing"),
            ("/// @param amount Increment.\n", r"The following parameter of update.*not documented:\s+parameter 'amount'"),
        ):
            probe.write_text(FIXTURE.replace(line, ""), encoding="utf-8")
            run = subprocess.run(["doxygen", "Doxyfile"], cwd=root, text=True,
                                 stderr=subprocess.STDOUT, stdout=subprocess.PIPE)
            require("DOC_WARNING", run.returncode != 0 and
                    re.search(r"Probe\.hpp:\d+: error: " + diagnostic, run.stdout, re.I | re.S),
                    f"expected {diagnostic}, got {run.stdout}")
    print("PASS: documented control and missing member, enum value and parameter failures")


def main():
    version = subprocess.check_output(["doxygen", "--version"], text=True).strip()
    # Release binaries append the source commit in parentheses.
    require("DOC_VERSION", re.fullmatch(re.escape(VERSION) + r"(?: \([a-f0-9]{40}\))?", version),
            f"expected {VERSION}, got {version}")
    print(f"Doxygen {version}", flush=True)
    output = ROOT / OUTPUT
    output.mkdir(parents=True, exist_ok=True)
    require("DOC_OUTPUT", not any(output.iterdir()), f"use an empty {OUTPUT} directory")
    subprocess.run(["doxygen", "Doxyfile"], cwd=ROOT, check=True)
    check_public_pages(output)
    check_warnings()


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, ET.ParseError, subprocess.CalledProcessError) as error:
        sys.exit(f"ERROR: {error}")
