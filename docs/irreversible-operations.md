# Irreversible operations

**Simulation only.** A permanent setting survives reset and power loss.
Never replay an uncertain operation. Keep these calls out of startup,
discovery, routine writes, recovery and unattended command handlers.
No real part, supply or board is qualified here.

## DS28EC20 block protection

**Permanent, simulation only.** For either exact Rev 10 variant,
[`permanentlyProtectBlock`](../include/OneWireEEPROM/Driver.h) sets
one block control to 55h. This removes ordinary write access to 256 bytes.
See [ADI Rev 10, pp. 9–12 and 17](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=9)
[source:DS28EC20]. The whole 32-byte register page is exposed to copying.

1. Use `readBlockControls` with `ReadControls` on 0A00h–0A1Fh. Require
   success before using the paired raw image, ten permissions or either
   lock. Keep the same source, nonzero content revision and generation.
2. For block i (0–9) use `ProtectBlock` at offset i of that control
   region, length one. Grant exactly the register page, the additional
   ordinary region starting at 256 × i of length 256, one copy and
   `protectionScope = {{256 * i, 256}, {}}`. Set `BlockProtection::permanent` and authorize
   a fresh `ProtectionPermit`. Supply the 32 expected bytes in
   `MemoryStorage::expected`, with no payload.
3. Check both the write result and cleanup. An equal skip incurs no
   copy. A changed image, EPROM mode or either lock prevents a new
   setting. Never retry an uncertain copy. Reinspect the entire page
   and reassess the affected permissions before any new decision.

No register lock, block copy lock, EPROM conversion, protected refresh
or general register writing is exposed.

## DS2431

Use only the original DS2431, known A1 or A2+ package marking, standard
speed. The source throughout is [Maxim DS2431, 19-4675 Rev 16, May 2021](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)
[source:DS2431]. Figure 5 and pp. 7–9 define the regions and controls.
The family byte 2Dh cannot establish exact identity or package marking.
Firmware must assure one unique or isolated full ROM on the intended
route. A connector indicator is optional. Without one, track attachment
changes in firmware and withhold authority whenever continuity is in doubt.

## Choose a single effect

All addresses below are hexadecimal chip bytes. Use `MemoryRequest`
with a span relative to its region. The complete control region is
`{RegionKind::Control, {128, 8}}`. For example, span `{1, 1}` selects
0081h. Every control edit exposes the entire 0080h–0087h programming row.
Never access the reserved 0088h–008Fh row.

| Page | Data | Control |
| --- | --- | --- |
| 0 | 0000–001F | 0080 |
| 1 | 0020–003F | 0081 |
| 2 | 0040–005F | 0082 |
| 3 | 0060–007F | 0083 |

| Driver call and intent | Required state and effect, Rev 16 |
| --- | --- |
| `editUserBytes` with `EditUser` | Fig. 5, pp. 7–8. Select one or both of 0086h and 0087h. Grant exactly the register row and one copy, with no additional region or block scope. Factory byte 0085h must be 55h and copies unlocked. AAh fixes both as manufacturer ID. Preserve 0085h and every other byte, including frozen controls. Even a user value of 55h or AAh changes no permission. |
| `permanentlyProtectPage` with `PageProtection` and `ProtectPage` | Fig. 5, pp. 7–8. Set one open page control to 55h. This freezes that byte and protects all 32 data bytes. Finish data first. Silicon allows identical refresh until copy lock. The library provides no refresh operation. |
| `prepareEmulation` with `Prepare` | P. 8. Destructively program an open page to FFh. This costs four copies and changes no permission. Independent approval is required even on an apparently empty part. |
| `permanentlyActivateEmulation` with `EmulationActivation` and `Activate` | Fig. 5, pp. 7–9. After D027 below, set only the selected open control to AAh, freezing it and limiting the page to one-way edits. No implicit preparation. |
| `editEmulated` with `EditEmulated` | Pp. 8–9, 12. Supply the desired bytes within one active page. The device loads old AND input. Any 0-to-1 request anywhere refuses the entire edit. Each cleared bit is permanent. Expose every touched eight-byte row, including neighbors. No high-voltage EPROM pulse is involved. |
| `permanentlyLockCopies` with `CopyLock` and `LockCopies` | Fig. 5, pp. 7–8. Set only 0084h to the approved 55h or AAh. Either permanently blocks copies to 0080h–008Fh and identical refresh of all 55h pages. Open data remains writable and emulated data retains its AND behavior. No further page settings or user edits are possible. |

## Authorization and order

1. Bind and initialize the exact simulated target. Inspect the complete
   row with `readControls`. Compare it to trusted owner history, including
   the factory byte, all four controls, both user bytes and the copy lock.
   Stop on unknown factory values, ambiguity, lost history or drift.
2. Finish ordinary data and user settings. Verify each affected row.
   Protect individual pages or prepare and activate emulation as needed.
   Only 55h and AAh freeze a page control. Neither can replace the other.
3. For each operation size a fresh job with `planMemory`. Admit its full
   deadline, power, workspace and record count. Use disjoint caller
   storage with immutable input bytes only for the two edits. Keep
   backup, wear budget and a durable pending decision in firmware.
4. Issue a new `ProtectionPermit` with the exact `MemoryGrant`, master
   generation, eight approved `expected` bytes and explicit `authorized`
   flag. Include a nonzero owner content revision in the source.
   Keep the permit and its inputs stable through cleanup. Grant the
   exact physical rows in `plan.extent` as `grant.allowed.physical` and
   budget all copies. A broader partition cannot identify the intended
   preparation page or emulated rows. For data operations also grant
   the control read. For page protection and activation grant
   exactly the affected page as `additional` and set `permanent` explicitly.
   Firmware must keep its live authority valid for this exact effect.
5. Apply the final copy lock **last**. Reconcile every user byte, page
   setting and protected data value against the intended final image.
   Set `finalized` only after that review. Supply the exact `code` and
   `refreshPages` mask, one bit per 55h page with bit zero for page zero.
   The result reports the mask and the full `copyLock` permission range
   separately from the eight programmed bytes.

## D027 preparation and activation

Reserve a fresh nonzero page revision for the preparation batch. Use the
same value in `source.content` and a live owner counter referenced by
`pageRevision`. Serialize all writers. Every possible subsequent mutation
of this page, including through another driver, must advance that shared
counter **before** dispatch. Never roll it back or reuse a value. Invalidate
the evidence on interruption, replacement, uncertainty or a lost counter.
If this cannot be enforced, do not enable emulation.

Keep the counter address stable through cleanup. Serialize every update
with the driver. The driver checks the live counter through the last
authorization slot and release. Loss before dispatch stops the copy and
disarms any unused programming assist. After possible dispatch the driver
still completes the power interval and reports the exposed row as uncertain.

In the page 1 simulation the preparation grant covers 0020h–003Fh,
four copies and the control read. After two control reads and two reads
of each full row, program 0020h, 0028h, 0030h and 0038h in order.
Even equal rows must be copied. Retain the successful `PreparedPage`
evidence with master generation, binding, revision, controls, ordered
attempts, completion, whole-row readbacks and cleanup. An ordinary
write, equal skip or factory-looking FFh page supplies no such proof.

Activation needs a second grant for one copy of 0080h–0087h and the
permission change on 0020h–003Fh. Supply the unchanged page evidence.
Under the new lease recheck both register reads and two new 32-byte
reads of the page, including 003Fh. Only then may 0081h change to AAh.
Swapped, repeated or missing records, changed generations, a changed
second read, or modifying and returning the page to FFh all disqualify it.

## Verification and uncertainty

Each call checks the full register preimage twice under one reservation.
Each data row also needs two preimages before any staging. For every
copy, verify the aligned eight-byte scratchpad, returned address, E/S 07h,
both CRCs and the full intended image. Recheck authority before dispatch.
Use the marking-specific powered final slot through safe release, then
require AAh completion and two fresh matching full-row readbacks.
See Rev 16 pp. 3–4 notes 19–21, Figs. 7a–b and pp. 12, 19–22.

Inspect `ProtectionResult::write`, its status, cleanup, risk and each
`UnitResult`. Retain verified progress and debit `wear()` even on failure.

- `AlreadyApplied` means the matching preimage confirmed the requested
  state with zero copies. A stale expected row still fails. Observing
  active emulation says nothing about how it was prepared.
- `Verified` requires programming, matching evidence and successful cleanup.
- `Mismatch` means the fresh reads agreed on an unexpected image.
- `Indeterminate` can follow power loss, missing completion or conflicting
  verification. Treat the affected row and permissions as possibly changed.
- `Stopped` includes admission, staging and cleanup failures. Preserve any
  completed prefix. Never infer rollback from a failed status.

A permit is spent before session entry. After any uncertain attempt,
quarantine the decision in firmware, inspect afresh under separate
authority and retain the original result. Recovery cannot resolve it.
Creating another permit or rebooting must never be an automatic retry.

## Refusal tests in the checkout

Run the registered `ds2431_protection` host test with the simulated
responder. In `tests/test_ds2431_protection.cpp`, `continuity`,
`otherWriter` and `interrupted` require zero register attempts after
invalid preparation. `liveRevision` checks the dispatch boundary and
cleanup on both lease modes. `settings` checks factory-protected bytes, conflicting
page controls and the final lock. `oneWay` refuses an impossible bit in
the last row before staging the first. `admission` checks identity,
intent and scope. `faults` and `isolation` check lost power, conflicting
readbacks, consumed permits and the absence of implicit transitions.
Keep this guide and those tests current with each new permanent operation.

## DS2430A application register

Use exact DS2430A provenance and one unique or isolated ROM at standard speed.
[ADI 19-5236 Rev 3/26 pp. 5-6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf#page=5)
[source:DS2430A] separates the whole 32-byte EEPROM from the eight-byte
one-time register. Ordinary edits never address the register or change its lock.

1. For status alone, request and grant `ReadLock` over `Lock` byte zero.
   `Driver::readLock` corroborates two 66h commands with key 00h.
   For `readApplication` use `ReadApplication` on all eight `Otp` bytes
   with the additional `Lock` byte grant. Two C3h reads between status
   samples establish the origin. FFh means volatile scratchpad, which can
   change on power loss. FCh means permanent data. Discard failed reads.
   See [Fig. 6 pp. 7-8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf#page=7).
2. Stop on lost history, unresolved prior dispatch, ambiguous identity or
   any change of source. Durably reserve one attempt before issuing an
   `ApplicationPermit`. Set `expected` from the unlocked read, `generation`
   from its master generation and `revision` to the live nonzero content
   counter. Set `intended` to all eight permanent bytes. Grant `CopyAndLock`
   independently for exactly that register, its lock and one copy. Set
   `authorized` only with explicit permanent approval. Keep the permit and
   request immutable except for revocation. No CLI operation issues a permit.
3. Plan that request with `planMemory`. Call `driver.copyAndLock(job, request, permit)`
   once. The driver consumes the permit before opening, repeats the entire
   unlocked observation, stages 99h at zero, checks C3h directly and sends
   5Ah with its own A5h key. Even equal volatile bytes require a real copy.
   No search or ordinary read interrupts staging.
4. [Pages 16-17, notes 18-19](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf#page=16)
   require budgeting 500 microamps at a 2.8 V floor. Both copies use
   10 ms starting 5 microseconds after the last key slot rises. Include
   rise, timing error and safe release. Neither command sends a completion
   byte. Require matching FCh samples and two matching full persistent reads.
   Target checks cannot detect a disconnect invisible to the master and owner.

Keep `ApplicationResult::write`, `unit` and the affected `lock`. A stable
mismatch charges a possible copy without claiming completion. Missing hold,
participation or readback evidence after a possible key leaves **all eight
bytes and the lock uncertain**. Keep the debit and refuse further provisioning
even after restart or recovery. A newly constructed permit cannot establish
safe history. Only known-unsent dispatch rules out exposure.
See [simulated traces and faults](https://github.com/janhavelka/OneWireEEPROM/blob/main/tests/test_ds2430a.cpp).

## DS28E54

[Rev 2 pp. 8–10, 19–28](https://www.analog.com/media/en/technical-documentation/data-sheets/ds28e54.pdf#page=8)
separates [legacy access](optional-profiles.md#optional-ds28e54)
from security operations. On pages 0–3 reject edits to write-protected
or emulated pages. On page 4, only 0080h–0087h have a legacy route.
Tables 1, 3, 9 and 13 allow a separate `EditUser` copy of this row.
Use `editUserBytes` to change 0086h, 0087h or both with a fresh
`ProtectionPermit` for exactly the row and one copy. Both preimage
reads must match the expected row. Reject either lock code (55h or
AAh) at 0084h and any factory code other than 55h at 0085h. Preserve
all other bytes, including any frozen page controls. Verify the
entire row, even when changing just one byte.

No route changes protection or locks, reads protected regions,
provisions secrets or uses authentication, disable or counter commands.
Legacy commands can work even on a disabled device. Their success
establishes no security state.

Require current authority and matching controls before staging.
Verify both scratchpad CRCs, address, E/S and all eight bytes.
Budget 1.2 mA for Copy alone and hold continuous power for 10 ms
after authorization, with rise and timer margins. The 1.71 V VSPU
floor on pp. 4–5 is below the driver's stricter operating-window
floor of at least 2.8 V. No switched handoff limit is documented.
The general 3.5 mA SPU figure grants no security capability.
Require AAh completion and two matching full-row readbacks. After
possible dispatch, retain wear and the whole uncertain row on lost
evidence. Preserve cleanup failure separately and keep the lease on
unsafe release. Never replay a copy.

## DS2432

The [September 2012 abridged sheet pp. 2, 4–6, 13–15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf#page=2)
omits the full map, memory command flow and CRC details. Even an
ordinary read is unavailable. Never stage, copy, provision secrets,
authenticate, set protection or lock. ROM participation confers
no memory authority.

For either part keep any sensitive material with the caller, outside
requests, traces and diagnostics. Future protected operations require
separate authorization bound to current identity and generations,
per-operation power evidence, independent known-answer vectors and
permitted documentation (full DS2432 sheet or DS28E54 Security
User’s Guide). Treat an interrupted external provisioning operation
as unresolved until independently reconciled. The [synthetic tests](https://github.com/janhavelka/OneWireEEPROM/blob/main/tests/test_authenticated_memory.cpp)
exercise refusal, preservation, verification and interrupted legacy copies.

## Add-only EPROM programming is simulation-only

The installed driver offers physical reads only for these parts, with
optional TMEX interpretation. No master, timed EEPROM copy assist,
console command or build option supplies programming voltage. This
includes the DS2480B candidate. The following limits explain the
refusals in the [host tests](https://github.com/janhavelka/OneWireEEPROM/blob/main/tests/test_eprom_program.cpp).
They confer no hardware permission.

| Source | Data, status and redirection | Programming disposition |
| --- | --- | --- |
| [DS2502 Rev 3/15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf) [source:DS2502] pp. 5–6, 10–13, 17, 20–22 | Four 32-byte pages. Status 00h low bits 0–3 permanently protect the corresponding physical pages when cleared. Preserve the upper TMEX usage bits. Links occupy 01–04h. Refuse reserved 05–06h and factory 07h. | Simulation only. Width 480–5000 µs. Note 12 limits the sum at each physical address to 5000 µs. |
| [DS2505 071107](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf) [source:DS2505] pp. 5–7, 12–14, 18–19, 21, 23–24 | 64 pages. Eight bytes each of active-low page locks, independent link locks and usage at 000h, 020h and 040h. Links 100–13Fh. | Disabled under Q019 and Q020. ADI gives a 480 µs minimum. Maximum pulse width and cumulative exposure are missing. |
| [DS2506 062100](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf) [source:DS2506] pp. 4–7, 12–13, 20, 22, 24–25 | 256 pages. The three bitmaps at the same origins are each 32 bytes. Links 100–1FFh. Usage grants no permission. | Disabled under Q020. The 480 µs minimum supplies neither maximum. Require both bounds from ADI for this part. |
| [GX2505 V2.0 extract](https://www.gxcas.com/uploads/files/202509/GX2505_datasheet_V2.0_20250919172433.pdf) [source:GX2505] p. 1 and July 2022 V2.0 distributor copy [source:GX2505-V20-MIRROR] pp. 4–6, 16, 18–19, 21, 23–24 | Reported 64 pages, separate eight-byte page locks, link locks and usage at 000h, 020h and 040h, links 100–13Fh. | Disabled under Q019. The reported 7–8 V range conflicts with 12 V diagram labels. Require an authenticated full GXCAS sheet, resolved waveform and both exposure limits. Never share a voltage path with DS2505 despite family 0Bh. |

For the ADI editions above, the programming envelope is 11.5–12 V,
at least 10 mA available at the device and −40 to +50 °C. Both edges
must fit 0.5–5 µs. The diagrams require both delays strictly above
5 µs even though the tables list 5 µs. Apply uncertainty against admission.
`limits` and `refusals` check these gates independently. The simulation
requires a dedicated, isolated single participant. Unknown loads,
uncontrolled insertion, source ambiguity and speed writes are refused.

Under D035, data, page locks and redirection have separate grants.
Physical bytes can only lose ones. A link is a software convention
with FFh terminal and other values encoding the complemented page.
`statusMap` limits the DS2502 model to one page lock or a first link to
a distinct terminal page 1–3. No chain edits or automatic usage updates.
`preflight` checks the entire request, including protection, before any
change. Equal bytes use no exposure.

The caller retains worst-case time by physical device, data or status
space and address. A pending reservation survives simulated restart.
Only proven non-dispatch releases it. Lost history or an unbounded
duration bars further programming. `interruptions`, `restart` and
`wireFaults` check the debit, quarantine and verified prefix.
`mismatch` compares the verify byte with fresh CRC-checked physical
data and controls, independent of redirection or stream advancement.
A lost required one permanently excludes correction. Contradictions
and uncertain outcomes require reconciliation. Only a confirmed missing
clear can receive one separately authorized correction at the original
byte within its remaining budget. The failed record stands.
