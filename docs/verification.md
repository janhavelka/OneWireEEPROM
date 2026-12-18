# Verification and qualification

## Evidence levels

| Level | Meaning |
| --- | --- |
| Planned | Scope and requirements are recorded. |
| Implemented | Executable code exists for a precisely identified feature. |
| Host verified | Named vectors/failure tests passed on a recorded host/toolchain. |
| Target built | Exact library and SDK/dependency revisions compiled for a named target. |
| Physically qualified | Named board, device variant, power, cable and environmental setup passed measured checks. |
| Independently interoperable | A named external reader/tool and version exchanged specified data successfully. |

One level does not imply the next. CRC checks are communication integrity checks,
not calibration validation, authenticity or standards certification.

## Current evidence

CRC/ROM helpers are implemented. The foundation's actual local results are recorded
in [foundation verification](foundation-verification.md). Device access, TEDS,
embedded target builds and physical interoperability remain unverified. CI results
must be checked for the exact remote commit; workflow presence alone proves nothing.

## Bench authorization

OWE-D022 requires a private owner grant before opening a device or bench.
Bind it to a campaign, board and revision, physical units, wire route, all
participants, firmware, permitted ranges and limits. Name the expiry and
revocation method. Keep the original and bind the local interpretation to
its digest. Publish only a redacted scope, results and non-identifying
reference. Keep grants and unit identifiers out of Git and logs.

- Grant discovery, flashing, observation, ordinary programming, restoration
  and irreversible operations separately. An observation grant never
  permits a test write. Require fresh explicit approval for each permanent
  action, including a change to an EPROM-emulation or lock byte.
- Recheck validity before opening, after any change and before each possible
  mutation. Reuse an unexpired matching grant only within its scope.
  Unknown identity, expired or revoked scope, insufficient budget or a
  replacement blocks new work. Finish mandatory safe release of a hold
  already in progress.
- Record caller and [physical-risk spans](prompts/EVIDENCE.md#mutation-evidence-by-physical-unit)
  separately. Reserve per-unit cycles and authorized scratch ranges for
  the entire physical effect, including preparation, possible recovery and restoration.
  Charge uncertain attempts. Keep a verified backup and record outcomes
  separately. Reconciliation after interruption needs fresh authority.
- Test missing, changed, revoked and exhausted grants with offline fixtures
  before using equipment. No build, successful read or earlier test grants
  permission. Driver bench results cover only the tested setup. TEDS and
  SensorCore qualify their own consumers (OWE-D030).

## Chip test plan

Use an injected fake transport to record reset, selection, commands, bytes,
programming power, time and recovery. Use independently prepared expected traces,
not a fake that merely reproduces the driver logic. Test no presence, collisions,
wrong/ambiguous family, corrupted ROM and command CRCs, bad scratchpad/address/flags,
protection, buffer bounds, unaligned access, page crossings and short transfers.

Inject faults before copy, during copy and after copy. Check known-no-write,
verified-written and uncertain outcomes separately. Test deadline expiry,
cancellation during power hold, readback mismatch, replacement and bus cleanup.
Protection/OTP tests require explicit disposable fixtures and authorization.

Physical qualification records the exact manufacturer/orderable part/revision,
voltage at the chip, pull-up switching/current, temperature assumptions, cable/load,
standard/overdrive timings and startup behavior. Measure worst-case coexistence
with the intended acquisition/control workload. A successful read does not qualify
programming power or retention.

## TEDS test plan

Maintain independent valid and invalid images by standard edition, template and
physical mapping. Test exact sizes, field ranges, byte/bit ordering, checksums,
unknown extensions, truncated data, calibration supplements and lossless raw-image
preservation. An encoder/decoder round trip alone can hide a shared error.

Record external reader manufacturer, model, software/firmware version, standard
edition, chip/profile and exact operation. Class 1/2 physical tests and logical
template tests are separate. A result for one reader/profile does not establish
universal compatibility. See [conformance](standards-and-conformance.md).
