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
