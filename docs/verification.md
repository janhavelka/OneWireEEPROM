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

See [foundation verification](foundation-verification.md) for CRC/ROM helpers
and [stage 5](reports/prompt_5.md) for result accounting.
[Stage 6](reports/prompt_6.md) covers synthetic transport callbacks.
[Stage 7](reports/prompt_7.md) adds a native bus and bridge simulator.
[Stage 8](reports/prompt_8.md) exercises Bus lifecycle on that simulator.
[Stage 9](reports/prompt_9.md) tests route admission, reset and ordered
transfers on the host. [Stage 10](reports/prompt_10.md) exercises
bounded ROM inventory and interrupted traversal.
[Stage 11](reports/prompt_11.md) tests targeted search, full Match ROM,
stale selections and owner assurance on simulated wires.
[Stage 12](reports/prompt_12.md) exercises programming admission,
independent timer bounds and power recovery on the host.
[Stage 13](reports/prompt_13.md) audits those paths against the
[master comparison and native conformance cases](master-conformance.md).
[Stage 14](reports/prompt_14.md) tests exact profile records, physical
slices, authority and operation bounds without memory commands.
[Stage 15](reports/prompt_15.md) exercises Driver claims, passive snapshots,
targeted checks, owner refusals and recovery with three lease arrangements.
[Stage 16](reports/prompt_16.md) checks ordinary DS2431 read traces,
prefix validity and paired acquisitions against synthetic responders.
[Stage 17](reports/prompt_17.md) checks paired control reads, protection
decisions and stale lock history on the host.
[Stage 18](reports/prompt_18.md) checks aligned DS2431 scratchpad frames.
[Stage 19](reports/prompt_19.md) tests ordinary multi-row writes,
power failures and paired verification on the simulator.
[Stage 20](reports/prompt_20.md) exercises the permanent transitions,
preparation history, emulated edits and no-replay rules in simulation.
[Stage 21](reports/prompt_21.md) audits those paths against Rev 16,
sweeps ordinary spans through the public driver and checks scratchpad
fields, caller storage and uncertain copies on the host.
[Stage 22](reports/prompt_22.md) tests original DS24B33 reads, page
reloads and paired evidence on the simulator.
[Stage 23](reports/prompt_23.md) verifies full-page staging, CRC
coverage, the exact echo length and loss of authorization on faults.
The staging suite issues no Copy commands.
[Stage 24](reports/prompt_24.md) adds simulator traces for ordinary
DS24B33 edits, E/S 1Fh, completion before reset, full-page verification
and separately authorized recovery. See the [host cases](../tests/README.md#original-ds24b33-writes).
[Stage 25](reports/prompt_25.md) adds a [mixed-line fault sweep](../tests/README.md#mixed-line-faults),
virtual timing checks on two masters and selection checks in the packed
client. The stage report separates local execution from sanitizer coverage.
[Stage 63](reports/prompt_63.md) maps seven masters and their refusals.
[Stage 26](reports/prompt_26.md) checks both profiles, selection at bind,
and the [slot client](../tests/core_client.cpp) against passive bounds.
[Stage 28](reports/prompt_28.md) records independent native builds, the
ordinary and diagnostic fault sweeps, peer coexistence and host resource sizes.
[Stage 31](reports/prompt_31.md) separates ESP-IDF host simulations
and local links from exact candidate and board evidence.
[Stage 32](reports/prompt_32.md) covers the PlatformIO shells and
the bundled SDK separately. [Stage 33](reports/prompt_33.md) covers
offline [campaigns and trace replay](bench-runner.md). Physical reads,
programming, TEDS and external interoperability remain unverified.
Check CI results for the exact remote commit.

## Bench authorization

Use [the offline handoff](prompts/START_HERE.md#one-attended-campaign)
before scheduling the single [HIL campaign](prompts/67_hil.md). The planner
does not authorize an operation or prove a device is present.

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

## Consumer evidence

Run the [stage 35 owner simulation](prompts/35_consumer-handoff.md)
without TEDS. Record the [consumer checklist](consumer-integration.md#release-candidate-checklist)
at 39 and 62. TEDS owns codec and adapter tests, bench firmware and
independent reader comparisons under its [conformance process](standards-and-conformance.md).
Keep these and each product's measurements separate from driver stages 55–59.
