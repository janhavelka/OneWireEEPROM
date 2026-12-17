# P2 — Complete the silicon, programming-voltage and electrical contracts

Apply the [pre-promptset rules](README.md). Requires: [P1](P1_decisions.md).
Resolves: OWE-A001, A002, A003, A004 (admission and qualification part), A007,
A011 (hard-reset part), A015, A047, A081, A121 and A123, and the open source
interpretations listed below.

## Why

The audit added the silicon facts it could verify to
[SILICON.md](../SILICON.md) and the device documents. What remains needs a
model, not a sentence: a per-profile programming-voltage gate that makes the
`0x0B` collision safe, EPROM pulse accounting, programming-power admission,
the electrical envelope of a line, a testable corroboration rule and recovery
procedures that the manufacturers describe only in prose.

## Read first

[SILICON](../SILICON.md), [ENGINEERING](../ENGINEERING.md),
[EVIDENCE](../EVIDENCE.md), the [profile contract](../../device-profile-contract.md),
the [protocol reference](../../device-protocol-reference.md), stages 3, 9, 12,
16–24, 40–53 and 55–58, the P1 decisions and the manufacturer documents in the
[source register](../../references/sources.json).

## Work

1. **Programming voltage per profile (A001, A002).** Give every add-only
   profile its own voltage window, current, pulse width, cumulative exposure
   limit and programming temperature from its own datasheet. Refuse a pulse
   unless the exact part is caller-declared, every participant on the line is
   known to tolerate the configured voltage, the configured supply window is
   verified and the remaining per-address exposure allows it. GX2505 (family
   `0x0B`, 7.0–8.0 V, +8.0 V absolute maximum) and DS2505 (11.5–12 V class)
   must never share a programming path. Obtain the DS2505 datasheet and an
   authenticated full GX2505 document before enabling either; record what
   cannot be verified. Add the negative tests to stages 50 and 53.
2. **EPROM verify mismatch (A003).** Stop and reselect after a mismatch,
   because the address advances. Allow a separately authorized, bounded
   same-address pulse only after trustworthy readback shows the requested bits
   can still be programmed (`requested & ~current == 0`) and exposure remains.
   An unexpected cleared bit is permanent. Keep ambiguous results uncertain.
   Reconcile the wording with the no-replay rule in ENGINEERING.
3. **Programming-power admission (A004).** From the per-part table in SILICON,
   define how a backend and board declare worst-case supply, source impedance,
   path loss and aggregate load, and how the driver admits or refuses a copy.
   Give stage 57 measurable pass thresholds per part and speed.
4. **Electrical envelope (A047).** Add explicit fields for master, speed,
   population, cable length and capacitance, topology, pull-up source and
   recovery to stage 9's envelope and the stage 55 worksheet. Treat application
   note network lengths as examples. Decline unqualified combinations.
5. **Corroboration rule (A081).** Define per profile which integrity,
   participation and generation evidence makes a read trustworthy enough to
   preserve neighbours, skip equal data or verify a mutation: number of reads,
   independence, what counts as disagreement and when to stop. Never insert
   reads between staging and copy.
6. **DS24B33 interrupted-copy recovery (A121).** Pin the exact manufacturer
   procedure for two same-data copies after an interrupted program. Define a
   separate recovery operation with its own admission, attempt count, fresh
   staging, exposure accounting and final verification, distinct from the
   equal-data skip of ordinary updates. Withhold it until the sequence is
   substantiated.
7. **Physical risk extent (A123).** Make every mutation report and authorize
   its physical-risk span (whole programming units and recovery units)
   separately from the caller span. Apply the same rule to stage 57 scratch
   authorization.
8. Apply [OWE-D026, D027 and D031](../../decisions.md#p1-engineering-decisions)
   across stages 14, 18–25 and associated traces. Keep the original
   DS24B33 full-page edit policy separate from the chip's legal partial
   protocol. Verify DS2431 prior programming and independent authorization.
   Reject ambiguous profile memory commands. Extend these checks to the
   relevant negative tests and update any contradictory decision references.
9. **Open source interpretations.** Record each as an open question with the
   document needed to settle it: DS28E07 `0x00FF` revision byte, TMF terminal
   status framing and the TMF >5 ms hard reset, GX2431 protected-page copy and
   tWR origin, DS2431 Read Scratchpad CRC position, DS24B33 legacy-speed
   threshold. Do not enable dependent behavior until resolved.

## Verify and exit

- Every new statement cites document, revision and page. Repository and
  promptset checks pass.
- Stages 9, 12, 16–24, 40–58 state the new rules and their negative tests.
- The open questions list each unresolved interpretation with its owner.
