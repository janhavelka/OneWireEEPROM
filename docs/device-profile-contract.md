# Device profile contract

This is the planned driver contract. It does not declare an implemented memory
API. See [device scope](device-support.md) for candidates and primary sources.

## Exact identity and bounded access

Each profile identifies manufacturer, silicon part/revision, source-document
revision, ROM-family expectations and permitted operations. The 64-bit ROM selects
a device on the bus; its family byte does not prove exact silicon or capacity.
Family `0x2D` spans DS2431, DS28E07 and DS28E54; GXCAS documents it for GX2431/GX2431D
and GX28E07, which is candidate family evidence, not command compatibility. Family `0x23`
includes DS2433, DS24B33 and TMF0008; `0x43` includes DS28EC20 and TMF0020. Family `0x0B`
covers DS2505 and GXCAS GX2505, whose programming voltages differ: GX2505 V2.0 specifies
7–8 V at 10 mA and a +8.0 V absolute maximum on any pin (pp. 4, 23), while DS2505's
recorded 11.5–12 V pulse was not re-verified in the 2026-12-16 audit. No read-only
distinction between them is documented, so a family-`0x0B` part never receives a
programming pulse unless its exact identity is caller-declared and every participant on
the line tolerates the configured voltage.

Require a caller-declared exact profile or a documented identification
operation safe for every candidate. Until resolved, allow ROM inventory
only. Reject common-subset memory reads as well as writes (OWE-D031).
Discovery must not modify memory, protection, secrets or counters. Do not
infer capacity through writes or assume a universal out-of-range response.

## Profile properties

Record these independently:

- Data capacity, logical pages, scratchpad size, programming unit, alignment and
  boundary-crossing rules.
- Address width and byte order; ordinary, configuration, identity, OTP, secret,
  counter and reserved regions; readable and writable ranges.
- Supported ROM and memory commands, arguments, authorization bytes, status flags,
  CRC coverage/inversion and verification sequence.
- Standard/overdrive timing, startup delay, programming duration and power
  requirements, including voltage/temperature/speed restrictions.
- Protection granularity, reversible and irreversible actions, prerequisites and
  behavior after incomplete operations.

The profile maps silicon behavior. It does not interpret TEDS, assign sensor
channels, validate calibration or decide whether a device's lifetime is adequate.

## First two profiles

- **Original DS24B33 (OWE-D026).** The driver chooses a full-page edit
  policy, following [ADI's guidance for unreliable links](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html).
  Preflight every affected 32-byte page, including neighboring bytes,
  authority, wear and time. Obtain a corroborated preimage before staging,
  merge the request and verify the whole page. Require the write CRC,
  returned address, flags, ending offset and staged data. Require both the
  completion pattern and full readback. A shorter transfer ending at
  offset 31 can also return CRC, but is outside the chosen edit path.
  See [Rev 6, pp. 9–10, 20](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10).
- **DS2431 (OWE-D027).** [Rev 16, pp. 7–8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=8)
  requires prior programming to FFh for EPROM emulation. Require a separate
  authorized preparation of all four 8-byte rows with verified copies,
  including equal rows. Bind evidence to the exact page, device and
  generation. Verify all 32 bytes again immediately before the separately
  authorized irreversible transition. Invalidate evidence on intervening
  changes or uncertainty. Without that proof leave the transition disabled.
  Never erase or lock implicitly.

## Write behavior

Validate ranges and capabilities before bus activity. Keep ordinary data writes
within ordinary data regions. Preserve unrelated bytes where the device programs
a larger unit than requested. Stage data, verify scratchpad contents and applicable
address/status/CRC fields, then issue the exact copy authorization sequence.
Verify programmed data by reading it back. Report partial progress and uncertain
completion; a multi-row image update is not atomic.

DS2430A requires a separate protocol path: one-byte addresses, `0x55` copy command
with `0xA5` validation key, and a copy of the entire 32-byte scratchpad. A partial
edit must preserve the remaining bytes. Its 8-byte application register has
separate commands, including irreversible copy-and-lock. This must not be reduced
to the DS2431 address/E/S sequence.

Expose protection, OTP programming, secret provisioning and EPROM programming as
explicit capabilities. They are never side effects of discovery, initialization
or an ordinary write. Reserved regions remain inaccessible to ordinary writes.

## Transport and programming power

The caller owns the physical bus and serialization. A transaction must retain its
bus reservation across ROM selection, scratchpad verification, programming power
and completion. No other client may reset or drive that bus during the operation.
Transport capabilities describe reset/presence, bits/bytes, supported speeds and
controlled programming power; they are not a generic SPI/I2C byte interface.

A strong pull-up is a controlled low-impedance supply during the specified
interval. Its voltage/current capability and activation timing must meet the
selected profile. A normal resistor or arbitrary push-pull GPIO is not evidence
that the programming-power requirement is met.

Programming examples from manufacturer datasheets: DS2431 normally requires up to
10 ms, but its documented old A1 revision requires 12.5 ms; original DS24B33 uses
5 ms and DS24B33A 6 ms; DS28E07 uses 12 ms. DS28E54 distinguishes ordinary copy
programming from security operations with different power/timing requirements.
These differences belong in exact profiles and their test evidence.

## Deadlines, cancellation and results

Bound retries, buffers and elapsed time. Before starting an irreversible operation,
check that the owner can provide its uninterrupted programming interval. A deadline
or cancellation before the copy command may prevent programming. Once programming
starts, cancellation must not release the bus or remove power prematurely. Finish
the required bounded interval, then verify or report that completion is uncertain.

Distinguish no device, transport failure, bad ROM/transfer CRC, unsupported profile,
invalid range, protection denial, unavailable programming power, verification
mismatch and uncertain/partial write. A timeout is not proof that memory remained
unchanged. Recovery must re-read before deciding whether a retry is appropriate.

## Qualification requirements

Use independent expected command traces and known CRC vectors. Exercise page/row
boundaries, protected regions, invalid arguments, wrong family/profile assumptions,
partial transfers, readback mismatch and cancellation around the programming
boundary. Follow with measured voltage, timing, power, cable and multidrop tests.
Test each material silicon revision separately. A fake transport verifies software
behavior; it cannot establish electrical compatibility or TEDS conformance.
