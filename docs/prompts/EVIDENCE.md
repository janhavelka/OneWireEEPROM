# Protocol evidence

Start with the [source inventory](../references/sources.json), [reference
policy](../references/README.md) and manufacturer documents linked in
[device protocols](../device-protocol-reference.md). Record the applicable
revision, part and document hash, the exact page, command diagram, timing table,
conditions and exceptions. Preserve the prior revision when an upstream URL changes.

Derive literal traces independently for reset, selection, reads, staging, copy,
power hold, readback and failed cleanup. Annotate byte order, address, bit count,
CRC parameters and coverage. State what a callback can actually observe.
Use the [test provenance](../../tests/README.md) for existing helper vectors.
An implementation and its own simulator can share the same bug.

Separate datasheet guarantees, derived bounds, typical examples and measured
conditions. Missing command documentation restricts only that profile or function.
Never store restricted PDFs, secret values or third-party sensor dumps in Git.

## Read integrity and preservation

Carry the selected ROM, exact profile, session and owner generation from admission to
publication. A successful slot count and a bus-wide presence pulse can coexist with a
missing target. Check targeted participation and owner continuity around a read when
needed to trust its source. Keep operations within one deadline. Do not insert probes
or reads that invalidate an active scratchpad sequence. Software cannot guarantee
detection of a transient disconnect the hardware and owner cannot observe.

OWE-D034 is project policy for preservation, controls, equal-data skips,
reconciliation and post-mutation verification. A raw read can report bytes
and their actual evidence but cannot stand in for these checks. An ordinary
`read` makes one raw acquisition with target checks unless the caller asks
for corroboration. A corroborated read covers whole extents from the table.
Require read authority for that physical extent and report it, or refuse.
Never fall back to a raw read. Return only the requested bytes.

1. Require an exact profile (OWE-D031), an [admitted read envelope](SILICON.md#line-envelope), owner
   assurance of a unique ROM or controlled isolation, and one exclusive
   lease. Check the same ROM, profile, route, bus binding epoch, connection
   and configuration generations before and after **each** acquisition and
   again before using it. For each acquisition bracket the read with fresh
   [targeted search participation](11_rom-selection.md) through the complete
   ROM and its profile-specific CRC check. Reset and Match the full ROM
   anew for each acquisition. At overdrive use the [reviewed reset and
   selection sequence](45_overdrive.md) for that profile. Presence, Match transmission, an old
   search or a payload CRC alone cannot establish participation.
2. Use **two** independent acquisitions for bytes without complete integrity
   coverage. Reissue the address and command after a new reset and selection,
   receive a new frame and compare every required byte. No cached response,
   two slices of one stream, scratchpad echo or duplicated buffer counts.
   Use **one** acquisition only for the CRC-protected cases below when the
   documented coverage collectively binds command, address and the entire
   required payload. Start each page as a new first frame. Check each CRC
   separately, including order and inversion. A missing or failed required
   CRC never falls back to duplicate reads.
3. Stop on the first invalid count, transport or CRC fault, inconsistent
   address, data, status, identity, generation or participation, or expired
   budget. No voting or third read. Before a trigger refuse the affected
   operation. Afterwards preserve the attempted extent and uncertainty.
   Report a conclusive readback mismatch distinctly. Require both the
   profile's completion evidence and the fresh comparison for success.
   Matching FFh can be real data, but cannot prove programming history.
4. Finish preimage and control checks before staging. Between staging and
   the trigger allow only the prescribed protocol including scratchpad
   verification and required ROM selections. No participation probe,
   memory read or control refresh. Recheck generations without I/O.
   Discard staging on disturbance. Begin fresh verification only after
   safe release and the prescribed completion check, before yielding the
   lease. Disagreement between observations invalidates the evidence.
   Consistent observations that differ from the intended image establish
   a mismatch. If a completion response is missing, later matching data
   cannot establish success. For a profile with no such response, apply
   its own hold and readback criteria (e.g. [DS2430A](40_ds2430a.md)).
   Only the [explicit recovery](../device-profile-contract.md#interrupted-copy-recovery)
   and [EPROM correction](SILICON.md#verify-mismatch) rules can admit
   further attempts. Independent transactions cannot rule out common
   faults or an invisible replacement.

The table gives the acquisition count **per phase and extent**. The extents
are minimums. One F0 acquisition may cover a longer contiguous range.
For controls include all fields used in the decision and all preserved
fields of any writable unit. Deny a mutation if the necessary evidence
cannot be obtained safely. Page and revision locators refer to the
[manufacturer documents](../device-protocol-reference.md#datasheet-inventory).

| Profile and pages | Required reads and extent |
| --- | --- |
| DS2431 Rev 16 pp. 7–12 | Two F0 reads of each full 8-byte row and of applicable controls. Two full 32-byte page reads for the D027 transition |
| DS24B33 and A Rev 6 pp. 8–13, DS2433 10/10 pp. 6–10 | Two F0 reads of each complete 32-byte page. Original DS24B33 edits always use the full page under D026 |
| DS2430A Mar 2026 pp. 5–8 | Two F0 reads of all 32 bytes. For application state bracket two full eight-byte C3 reads with matching 66 status reads. Unlocked data is volatile. Use only the prescribed scratchpad check during staging |
| DS28E07 Rev 7 pp. 8–13, GX2431 V7.3 pp. 7–13, DS28E54 Rev 2 pp. 23–28 | Two ordinary reads per eight-byte row and applicable controls only in documented regions. No inference about security functions or unavailable revisions |
| DS28EC20/A Rev 10 pp. 14–17, 25 | One fresh A5 frame per full data page with first-page CRC-16, or two F0 reads per page. Two F0 reads of required block controls |
| DS28E05 Rev 3 pp. 7–11, DS28E04-100 Dec 2011 pp. 10–11, 19–20, 30 | Two ordinary reads of the two-byte segment or the affected EEPROM page respectively, plus controls. Live PIO samples and their CRCs cannot verify EEPROM |
| TMF0008 SLVSIV3, TMF0020 SLVSJQ4, TMF0064 SLVSJQ6A pp. 10–11, 15–16, 20–21 | Two F0 reads per data page or one complete first-page A5 frame with verified command, address and page CRC coverage. Two F0 reads for defined status fields only. No terminal status A5 |
| DS2502 Rev 3/15 pp. 10–13, 21–22 | One C3 page with both header and data CRC-8, or one complete AA status frame with both checks. For F0 require header CRC and two independent reads unless the end-of-memory data CRC is also verified. Respect the data voltage floor |
| DS2505 071107 pp. 5, 7–14, 21–24 and DS2506 062100 pp. 5, 7–13, 22–25 | One fresh A5 per physical page with separate redirection and data CRC-16, one AA per implemented eight-byte status page with first-frame CRC-16. For F0 require two independent reads or one through memory end with CRC-16. Check every hop independently and enforce the [per-part voltage gates](49_eprom-read.md) |
| DS2432 abridged Sep 2012 pp. 2, 5–6, DS28E54 security and incomplete GXCAS candidates | No qualifying read until an exact, authoritative command and integrity profile is reviewed. See [source gaps](../open-questions.md) |

## Mutation evidence by physical unit

OWE-D034 applies to every entry point, including helpers, protection,
preparation, correction, recovery and restoration. Before staging, map the
caller span to a checked union of whole physical units in each region.
Round the start down and the exclusive end up to the profile boundaries,
without overflow. Include preserved neighbors, collateral control or lock
effects and every unit the selected recovery or restoration can touch.
Keep disjoint ranges separate and count repeated attempts on one unit.
Zero length exposes nothing. On refusal report an indeterminate extent
as unknown, never as an empty range. An unknown extent, insufficient result storage,
authority, preimage, backup where required or budget for **any** unit
refuses the whole request before the first mutation.

Use the table above and the [region map](../device-protocol-reference.md#memory-regions).
For DS2431 a one-byte edit exposes a row, preparation all four rows,
and activation the register row plus the affected page's permission.
For original DS24B33 expose every touched page even on a one-byte edit.
For DS2430A expose the whole EEPROM or the application register and lock.
For add-only memory charge each actual physical byte and report any
separately affected protection or redirection scope. Record the planned
physical-risk span alongside the caller span even on refusal when calculable.
Report actual attempted, uncertain and verified units separately. Neither
a skip nor an unchanged neighbor reduces the scope needed for admission.
On a multi-unit request complete all required preimage and control
checks before the first staging command. Retain the checked images in
bounded storage under the lease. Stop on any loss of continuity.

For an ordinary edit bound to a backup or prior observation, apply
[D045](../decisions.md#evidence-and-conditional-writes). Pass the immutable
expected unit for that step to the verified path. Compare the full
final preimage before merging, skipping or staging. On drift stop
with no skip or attempt for that unit. Keep prior outcomes and the
backup. Use the last verified state of a repeated unit, including for
separately authorized restoration. A new read cannot silently replace
the expected image.

Before each trigger recheck generation, target, request authorization, available time
and power without disturbing staged state. Retain the observation across any mandatory
hold and recheck identity before trusting the result. A new generation can invalidate
the outcome but cannot shorten the interval.

- Report the requested span, skipped equal spans, staged bytes, physical units attempted,
  confirmed copies, verified caller bytes, preserved neighbors and any uncertain physical
  extent separately. A verified no-op consumes zero program cycles. A one-byte change
  can cause an entire physical unit to be programmed.
- Distinguish a trigger known unsent from one sent or possibly sent. Charge uncertain
  attempts conservatively to the caller's wear budget. Never add a guessed device-wide
  lifetime count. Keep per-unit evidence bounded by caller storage or a declared limit.
- Negative fixtures may hold responses after the failing one. Assert from the
  trace that the driver never requests them.
- Test short, excess and contradictory counts alongside timeout and cleanup faults.
  Invalid or conflicting evidence after a possible copy cannot establish success or
  rollback. Retain the primary failure, cleanup result, last verified progress and
  affected range. Never reinterpret a partially changed image as an atomic operation.
- Recovery starts from fresh observations under explicit owner authority. Respect
  profile-specific recovery rules, bounded attempts and the existing backup. Record a
  new operation independently. A later successful reconciliation cannot retroactively
  verify the earlier uncertain copy.
