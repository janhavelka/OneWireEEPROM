# 50 — Isolate add-only EPROM programming and test its failure states

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [49](49_eprom-read.md).
Produces: `eprom-program`.
Consumes: `eprom-read`.

## Objective and boundaries

Implement a separately selected irreversible programming capability using only a simulated
programming transport for this stage.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012, OWE-R014

## Source audit

Verify per-part pulse requirements, bus restrictions, status protection, permitted bit
transitions and verification sequences in docs/device-protocol-reference.md and the linked ADI
datasheets.

## Complete implementation work

- Extend `docs/irreversible-operations.md` with the per-part add-only
  data, status and redirection rules, D035 exposure ledger, correction
  limits and disabled operations. Cite the source pages and refusal tests.
  Label all programming simulation-only. Provide no live pulse recipe.

- Define the voltage-specific pulse interface in `tests/support`, apart from
  the [stage 6 descriptor](6_transport-contract.md). Bind it to the physical
  path, profile, address, generation and reservation. Declare VPP range,
  current, temperature, rise and fall, pre-delay, pulse width, bounded
  autonomous shutoff, return to read voltage and verify delay with
  uncertainty. Separate arm, disarm, single trigger, observed return and
  verify-ready states. Report unsent, sent or possibly sent, duration bounds
  and release evidence separately. While armed permit only the reserved
  trigger or disarm. Block traffic and resets across the shared master until
  confirmed disarm or verified safe return and the elapsed verify delay.
- Extend the stage 7 fake for that interface. Use stage 49's
  physical reads. Compare [`recordAttempt`](REUSE.md#portable-core)
  results with the fake's independent pulse trace per byte. Keep the
  pulse sequence and exposure ledger in simulation, outside `writeUnit`
  and `finishPoweredSlot`.
  Model voltage-specific admission, reservation, arm, pre-delay, single
  trigger, pulse, autonomous cutoff on the backend clock, bounded return
  and verify delay as distinct trace events. Confirm disarm on abort.
  No physical implementation, backend advertisement or CLI path.
  All [candidate masters](ENGINEERING.md#master-conformance) stay disabled
  for pulses, including timed copy assist and the DS2480B candidate.

- Require explicit authorization, compatible bus population, an exact target and a dedicated
  programming capability distinct from ordinary strong pull-up. Preflight every requested
  transition against current data and protection. Reject
  `(requested & ~current) != 0` before arming and skip equal bytes.
- Separate data programming from status and redirection changes. Verify each authorized unit
  and retain incomplete or uncertain results without automatic replay.
- In simulation record each physical pulse attempted, its target, the last definitely verified
  byte and any ambiguous outcome. Check identity generation, allowed transitions and power
  capability immediately before every trigger. An unknown bus participant invalidates
  admission.
- Apply an independent per-part status-map review to every control or redirection operation.
  Keep the programming backend out of ordinary transports, discovery and the general CLI.
- Enforce the [per-part pulse table and ledger](SILICON.md#add-only-programming).
  Bind a caller-declared exact part to a dedicated voltage path. Verify
  all participants and loaded supply extrema, current, pulse width,
  temperature, timing and remaining per-address exposure before arming
  and triggering. Refuse missing evidence. Keep DS2505 and GX2505 on
  separate disabled paths under [Q019–Q020](../open-questions.md#silicon-questions).
  Withhold DS2506 too until its own exposure bounds are established.
- Implement the [verify mismatch rule](SILICON.md#verify-mismatch).
  Confirm safe release and the verify delay before the eight verify slots.
  Then stop, reset and reselect the **original**
  physical address. Bypass the optional redirection resolver.
  Compare corroborated state. A required one lost
  permanently forbids correction. Only a confirmed missing clear with
  `(requested & ~current) == 0` permits one separately authorized pulse
  within budget, with fresh command CRC and verification. Never repeat
  on uncertainty. Report caller and physical risk, attempts and duration.

## Verification and exit criteria

Offer a qualifying copy backend without pulse capability, the wrong
voltage path and a stale reservation. Require zero arms and triggers.
Inject abort after arming and failed disarm. Reject a second trigger,
competing channel, copy assist or reset while armed or unsafe. On failed
disarm quarantine the master and preserve possible exposure. Release an
unused reservation only on proof of no trigger. Lose the trigger acknowledgement, stall
the caller and check independent cutoff. For a sent or possibly sent
pulse keep the full worst-case debit across restart. On uncertain trigger
or failed return require uncertainty, no correction and no verified credit.
Check no slot or reset until safe return and the verify delay are proven.
Block further pulses if exposure cannot be bounded.

Use synthetic DS2502 vectors at and just outside both voltage, temperature
and width limits. Test the current minimum and just below it. With 4500 µs
already charged, admit a worst-case 500 µs pulse and refuse 501 µs.
Exercise a lost result across restart, unknown history, an address alias
and a separate status ledger. Reject an out-of-range rise or fall, wrong
CRC and speed write.

Test the [ADI pulse delays](SILICON.md#add-only-programming) independently
for DS2502, DS2505 and DS2506. With the other delay valid, reject `tDP`
and then `tDV` at exactly 5 µs and just below it. Also reject a nominal
delay above 5 µs whose guaranteed minimum falls to 5 µs after timing
uncertainty. Assert no arming or pulse on refusal. With both guaranteed
delays one tick above 5 µs, pass the timing check alone.
Separately lose the actual return-to-read guarantee after a possible
pulse. Assert a retained debit, uncertain result and no verify slots,
reset or correction while the voltage is unsafe.

Prove no inherited 5 ms allowance for DS2505/6. Reject 7–8 V on DS2505,
11.5–12 V on GX2505, mixed 0Bh devices, missing source authentication
and overshoot despite a nominally valid setting. Check each refusal
independently so a disabled profile cannot mask a broken voltage check.

With preimage FFh and requested F0h test F8h (missing clear), E0h (permanent loss),
F0h (no correction), disagreeing reads and an absent target. Trace a
fresh same-address correction only in the first case with independent
authority. Test refused authority, exhausted exposure and a second
mismatch. Reject replay of that failed correction after reboot. With
preimage F4h and request F0h, even matching F8h verify and readback
imply a zero-to-one change. Require uncertainty and no correction.
No pulse may land on the incremented address.

Test a swapped target just before the pulse, one unsupported peer, an apparently successful
trigger with conflicting readback and a failed power release. Require explicit reconciliation
rather than an implicit repeat. Refuse a pulse when the configured supply window lies outside
the declared part's range and when a family-`0x0B` participant's manufacturer is undeclared.

Use host traces for denied transitions, unsupported power, wrong target, cancellation around
the trigger and failed verification. Confirm ordinary writes can never enter this path. Leave
all physical programming unqualified.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `eprom-program` artifacts in `docs/reports/prompt_50.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
