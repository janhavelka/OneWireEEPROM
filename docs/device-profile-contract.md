# Device profile contract

[Exact records](../include/OneWireEEPROM/Profile.h) and
[passive planning](../include/OneWireEEPROM/Memory.h) are implemented.
Host tests cover DS2431 data and control reads, ordinary data writes
and [separately authorized changes](irreversible-operations.md).
Original DS24B33 ordinary reads, full-page writes and separate
interrupted copy recovery have host tests. See
[device scope](device-support.md) for candidates and primary sources.

## Exact identity and bounded access

Each profile identifies manufacturer, silicon part/revision, source-document
revision, ROM-family expectations and permitted operations. The 64-bit ROM selects
a device on the bus; its family byte does not prove exact silicon or capacity.
Family `0x2D` spans DS2431, DS28E07 and DS28E54; GXCAS documents it for GX2431/GX2431D
and GX28E07, which is candidate family evidence, not command compatibility. Family `0x23`
includes DS2433, DS24B33 and TMF0008; `0x43` includes DS28EC20 and TMF0020. Family `0x0B`
covers DS2505 and GXCAS GX2505. Apply the [separate voltage and exposure gates](prompts/SILICON.md#add-only-programming)
even with declared identity. Both programming paths remain disabled.

Require a caller-declared exact profile or conclusive documented ROM-only
identification. Until resolved, allow ROM inventory only. Reject
common-subset memory reads as well as writes (OWE-D031).
Discovery must not modify memory, protection, secrets or counters. Do not
infer capacity through writes or assume a universal out-of-range response.

### Standard ROM command policy

The [session](architecture.md#target-participation-and-selection) uses
the following subset of each manufacturer's ROM function flowchart.

| Candidate and flowchart | Search F0h | Match 55h | Read 33h | Skip CCh | Resume A5h |
| --- | --- | --- | --- | --- | --- |
| [DS2431 Rev 16 Fig. 9a–b, pp. 14–15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=14) [source:DS2431] | Probe | Full ROM | Reject | Reject | Reject |
| [Original DS24B33 Rev 6 Fig. 9a–b, pp. 16–17](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=16) [source:DS24B33] | Probe | Full ROM | Reject | Reject | Reject |

Read ROM requires a physically controlled single drop. Counting search
paths cannot prove this, and a wired AND can pass CRC. Skip broadcasts.
Resume depends on the device's RC flag, which can survive reset and
change on another selection. The core retains no RC state and rejects
these shortcuts, overdrive selection and unknown selectors before reset.
No other profile gains an exception by sharing a family byte.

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

## Passive planning

Call `resolveProfile` with the full ROM and a nonzero owner provenance
reference. Keep its immutable record by reference. `knownProfile`
rejects caller-built tables. The [stage 3 tables](first-profile-evidence.md)
give the per-field source for the [records](../src/Profile.cpp).

One owner record for a ROM identifies one exact part. To correct a
declaration, supply fresh provenance and repeat `Driver::begin`. With
optional profiles enabled, a bound driver rejects a different profile
for the same ROM and record with `UnsupportedProfile` before bus traffic.
The owner keeps this history across `end` and driver replacement.

| Fields | DS2431 Rev 16 | Original DS24B33 Rev 6 |
| --- | --- | --- |
| Identity, family, data and registers | pp. 1, 6–9, notes 19–21. Distinguish package A1, A2+ and original with unknown marking. Exclude automotive DS2431-A1 | pp. 1, 7–10, 24. Exclude A and unresolved variants |
| Operating window, startup, pulse limits and programming supply | pp. 2–4, 12, 16–18. Unknown marking withholds programming even with a 12.5 ms timer | pp. 2–4, 10, 14, 18–19. No accelerated timing assumption |
| Address order, scratchpad extent, flags, CRC and completion | pp. 8–12, 19–22. Full aligned rows only under Q018 | pp. 9–13, 20–22. The write CRC depends on ending offset. No Read Scratchpad CRC |
| Read effect and blank evidence | pp. 7, 11–12, 21. Staging survives. Factory bytes undefined | pp. 8, 10–13, 22. Staging overwritten. No erased value guarantee |

The owner supplies the exact participant entry of an immutable line
record, identified by `OperatingWindow::envelopeId`. It covers the
entire allowed population including silent peers. Bind that record to
the Bus epoch, route, backend and configuration generation. Advance the
configuration and replace the record on drift. `fitsProfile` additionally
checks the target's standard timing limits. No search can qualify a
population. Both original parts enable `readImplemented` for ordinary
bytes. Only DS2431 has separate control inspection. The original
[DS2431 A1 and A2+](architecture.md#ordinary-ds2431-writes) and
[DS24B33](architecture.md#original-ds24b33-writes) records enable
`writeImplemented` for standard-speed ordinary edits. `planMemory` checks
`supportsOperation` even for an empty range. At capacity, a supported
empty ordinary read or edit has zero exposure and no wire cost. An
empty edit on the unmarked DS2431 returns `UnsupportedProfile`.

[planMemory](../src/Memory.cpp) returns the caller's chip bytes in
`physical`, the complete primary read extent in `extent` and the mutation
footprint in `risk`. `regionKind` names the requested address space of
these three ranges. An absent risk is indeterminate. An empty risk is
known to expose no programmed bytes. A separate `additional` range
requires its own authority. Never clip a leading or trailing unit.
`nextUnit` advances the region-relative offset by `slice.length` while
returning absolute chip coordinates.

| Operation | Minimum independent acquisitions | Potential copies and other effects |
| --- | --- | --- |
| Read | One exact caller span | None. Raw evidence only |
| Corroborate | Two per whole row or page. Return only caller bytes | None. The partition and grant must cover every acquired byte |
| ReadControls | Two reads of the full DS2431 register row at 0080h | None |
| Edit | Two per full unit before staging, two per changed unit after completion. For DS2431 also two control reads before staging | One per touched row or full page, including every neighbor. Equal skips require paired preimages |
| Prepare | Two control reads and four paired preimages, then paired verification per row | Four data rows, including equal rows |
| Activate | Two register and two full page reads, then two register readbacks | One register copy, plus the page permission change. Separate preparation history and authority |
| ProtectPage | Two register reads and two readbacks | One register copy plus the exact page permission. No data read |
| LockCopies | Two register reads and two readbacks | One register copy. Approve loss of copies to 0080h–008Fh and refresh of each protected page |
| EditUser | Two register reads and two readbacks | One register copy, only the user slice may differ |
| EditEmulated | Two control reads, two preimages per row and two readbacks per changed row | At most one copy per row within one active page. Only clear bits |
| Recover | Two preimages and two verification reads per attempt | Same original DS24B33 page twice at most, including both fresh staging sequences and the owner gap |

The table budgets a changed request. An already-applied permanent
setting needs only the matching register pair. The owner must supply
the current control history even then. Each acquisition includes
two targeted passes and a full Match. Budget a
fresh pass before Write Scratchpad because closing confirmation consumes
participation. Use only reselection between staging, inspection and Copy.
The first eight completion slots must give AAh. Check authorization and
readback independently. For D027 the ordered four-row record includes
18 bracketed reads and four new staging searches. At standard speed that
requires 428 transmitted and 208 received bytes, counting command bytes
but excluding bit triplets and resets. Check the owner content revision
and safe release. An FFh snapshot cannot substitute for this history.

Supply constructed record slots at `recordAlignment` and byte scratch at
`workspaceBytes`. Raw reads use the destination directly. Corroboration
reuses two unit buffers. A control read uses the destination and an
eight-byte comparison buffer. Mutations retain the primary and additional
images once, a comparison buffer for the larger single extent, one
intended unit and five TA, E/S and CRC bytes. Reuse scratch between
recovery attempts. Supply immutable original and intended pages separately
for recovery. Each potential copy needs a distinct result slot.
`recoveryBytes` counts the additional typed objects for D036, including
the retained mismatch in `PageRecovery` and the live continuity counter.
Allow separately for alignment and the two 32-byte payload and expected
buffers. Each call uses the same 101-byte workspace and record array.

`checkGrant` compares the physical scope and operation with the live
owner checks. Pass the count of earlier charged attempts and corroborated
equal skips immediately before each trigger. Only recovery can revisit
a unit. The owner retains the counters and supplies current authority.
This scope check cannot establish safe power at dispatch, chip state or
participation. `ControlObservation` requires matching provenance, scope,
generations and a nonzero content revision. A stale snapshot yields
`Unknown`. Original DS24B33 reports `NoControls`. Always reacquire
required controls under the operation lease before staging.

## DS2431 control inspection

[Rev 16 Fig. 5 and pp. 7-8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)
[source:DS2431] assigns 0080h through 0083h to pages in order.
55h protects data and AAh selects EPROM emulation. Either freezes
that control. All other codes leave the page open. At 0084h either
code blocks register copies and identical refresh of protected data.
Open pages remain open. At 0085h, 55h allows changes to both user
bytes unless copy locked. AAh fixes both as manufacturer ID.
No interpretation of these fields identifies a part.

`Driver::readControls` returns the paired row and a separate
`editStatus`. Under D031 and D034, require a known package marking,
owner lock history matching all eight bytes, matching source and master
generation, and an open page for every touched byte. Reject unknown
factory settings. A read can succeed while the edit check fails.
The snapshot grants no action. Reacquire the row under the actual
operation lease before staging. Keep [D027 history](#first-two-profiles)
independent even for an open page containing only FFh.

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
  Never erase or lock implicitly. Keep an owner record of the four row
  addresses, attempts, completion, readbacks and binding. Reject a
  success with a failure index or missing status text. A failed, missing
  or uncertain row invalidates the preparation. Reject reuse on another
  page, after modification or for a different generation. Recheck controls,
  permissions and the page before staging the distinct register-row edit.

## Interrupted copy recovery

[Original DS24B33 Rev 6, p. 10, Copy Scratchpad note](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10)
describes possible recovery by two consecutive copies of identical data
at the same location after interruption during programming. It calls for
checking the alternating response and reading the updated page. Stop on
joint success. The note calls for repeating Write Scratchpad and Copy
Scratchpad on missing alternation or nonmatching data. Read Memory
overwrites staging (p. 13). OWE-D036 permits a narrower subset because
missing completion evidence leaves the result uncertain.

1. Stop the original operation and retain its uncertain page and wear.
   Neither ordinary update nor bus recovery may resolve it. Require a new
   owner request tied to the interrupted copy, original device, aligned
   address, verified backup and immutable intended **32-byte** image,
   including neighbors. Re-establish safe release, identity, generations
   and exclusive ownership. Corroborate current state and exclude any
   intervening writer. Refuse ambiguous history, a different image, missing
   proof of the original full-page operation or an unresolved revision.
2. Reserve full-page scope and time and wear budgets for **two additional
   copies**, including verification and cleanup. This ceiling is project
   policy. Bind the ceiling to the original interruption in a durable
   caller record. Reserve each attempt before its trigger. A new request,
   reboot or interrupted recovery cannot reset the count or start another
   recovery chain. Refuse missing or stale records. For each attempt recheck authority
   and power, freshly stage the same page at the same address, verify
   CRC, TA, E/S and all bytes, then copy under the original timing rules
   (Rev 6 pp. 3–4, 9–13, 20). Never reuse a token, merge from a damaged
   page or skip on equal data. Permit no unrelated traffic or mutation.
3. Charge each possible trigger separately. After safe hold and release,
   check alternating completion before reset and compare two fresh full
   page reads under the [evidence rules](prompts/EVIDENCE.md#read-integrity-and-preservation).
   Both checks must pass for that attempt. On success stop immediately.
   Only a complete first attempt with the alternating response and two
   matching reads that differ from the intended page may proceed to the
   separately admitted second attempt. Require explicit permission for
   that attempt and unchanged ownership throughout the sequence.
   Return control to the owner after the first synchronous attempt,
   including verification and cleanup. Retain the exclusive lease, original
   deadline and attempt count. Require durable acknowledgement of that
   result and the second reservation before any new staging. Revalidate
   the complete expected page and binding after the wait. Refuse continuation
   on record failure, changed bytes, restart or broken continuity.
   Loss of completion evidence, power, identity, authority, time or read
   integrity stops recovery. Quarantine uncertainty or exhaustion without
   another attempt. Report recovery independently of the original result.

Keep recovery unavailable wherever this precise sequence, identity or
revision applicability cannot be substantiated. Do not generalize it to
other family members.

## Write behavior

Validate ranges and capabilities before bus activity. For every mutation
authorize and report the [whole physical extent](prompts/EVIDENCE.md#mutation-evidence-by-physical-unit)
separately from caller bytes. Use the [profile read counts](prompts/EVIDENCE.md#read-integrity-and-preservation)
for preservation, control decisions, equal skips and verification.
Keep ordinary data writes within ordinary data regions. Preserve unrelated
bytes where the device programs a larger unit than requested. Stage data,
verify scratchpad contents and applicable
address/status/CRC fields, then issue the exact copy authorization sequence.
Verify programmed data by reading it back. Report partial progress and uncertain
completion; a multi-row image update is not atomic.

DS2430A (March 2026 pp. 5–8) requires a separate protocol path with one-byte
addresses, `0x55` copy command with `0xA5` validation key, and a copy of the
entire 32-byte scratchpad. A partial edit must preserve the remaining bytes.
Its 8-byte application register has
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

Require a [line envelope](prompts/SILICON.md#line-envelope) before reset
and apply [copy admission](prompts/SILICON.md#copy-admission) to each unit.
Add-only pulses require the [separate irreversible path](prompts/SILICON.md#add-only-programming).
A strong pull-up is a controlled low-impedance supply during the specified
interval. Its voltage/current capability and activation timing must meet the
selected profile. A normal resistor or arbitrary push-pull GPIO is not evidence
that the programming-power requirement is met.

Use the [per-part limits and timing origins](prompts/SILICON.md#programming-power)
for the selected marking, power mode and speed. Withhold an operation
whose bounds are unresolved.

Use the [shared powered slot](architecture.md#programming-dispatch-and-results)
for the complete E/S byte. Reserve the exact requirement in the session
plan before staging. See the [stage 3 edge windows](first-profile-evidence.md#final-slot-and-power).
Stage 12 tests the transport with synthetic rows and pages. Profile
authorization, completion pattern and verified readback remain separate.

## Deadlines, cancellation and results

Bound retries, buffers and elapsed time. Before starting an irreversible operation,
check that the owner can provide its uninterrupted programming interval. A deadline
or cancellation before the copy command may prevent programming. Once programming
starts, cancellation must not release the bus or remove power prematurely. Finish
the required bounded interval, then verify or report that completion is uncertain.

Distinguish no device, transport failure, bad ROM/transfer CRC, unsupported profile,
invalid range, protection denial, unavailable programming power, verification
mismatch and uncertain/partial write. A timeout is not proof that memory remained
unchanged. Never retry automatically. Explicit recovery requires new
evidence, authority and an applicable profile procedure.

## Qualification requirements

Use independent expected command traces and known CRC vectors. Exercise page/row
boundaries, protected regions, invalid arguments, wrong family/profile assumptions,
partial transfers, readback mismatch and cancellation around the programming
boundary. Follow with measured voltage, timing, power, cable and multidrop tests.
Test each material silicon revision separately. A fake transport verifies software
behavior; it cannot establish electrical compatibility or TEDS conformance.
