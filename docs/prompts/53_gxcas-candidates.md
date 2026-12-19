# 53 — Evaluate GXE00, GX28E07, GX28EC20 and GX2505 independently

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `gxcas-candidates`.
Consumes: `audit-core`.

## Objective and boundaries

Turn each candidate with adequate documentation into an exact, separately selectable profile.
Preserve unresolved entries as acquisition work.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R013

## Source audit

Start with the GXCAS references in docs/device-protocol-reference.md. Check full documents,
revisions, applicability and redistribution terms in docs/references/sources.json.

## Complete implementation work

- For each complete source, extract the command flow, accessible regions, technology, timing,
  power and exceptional states. Implement only proven operations and independent trace tests
  for that device.
- Add each proven profile to the stage 26 registry. Use the
  [shared memory code](REUSE.md#memory-and-profiles) for `checkRange`
  and `nextUnit` with that part's own region and unit definitions.
  Record missing evidence separately for each part. Never select an ADI
  implementation by name similarity or infer a protocol from a summary.
- Preserve independent read-only work. For overdrive require this exact
  profile's [integration in 64](64_profile-integration.md), [backend
  integration in 65](65_overdrive-integration.md) and [independent review
  in 54](54_audit-extensions.md) before any stage 58 trial. Stage 45 alone
  enables no traffic. [Stage 50](50_eprom-program.md) provides simulation
  only. Keep physical add-only programming disabled.
- Apply [D035](SILICON.md#add-only-programming) and [Q019–Q020](../open-questions.md#silicon-questions).
  Keep both 0Bh paths disabled pending authentication and complete bounds.
  Never share a programming path. Require caller-declared exact identity,
  every participant's voltage tolerance, verified supply extrema, load,
  pulse width, temperature, per-address history and remaining exposure.
  A distributor copy can identify a hazard but cannot enable a pulse.
- Require a documented [corroboration rule and physical extent](EVIDENCE.md)
  per candidate before any mutation. No inference from ADI CRC or geometry.
- Gate any OTP or register-lock capability, such as the 64-bit one-time programmable
  application register in the GXE00 V2.1 summary, behind the separately authorized
  irreversible pattern described in stage 40. Keep the protocol specific
  to the exact GXCAS part and independent of DS2430A code.

## Verification and exit criteria

Test the independent gate checks with synthetic inputs. Refuse an
ambiguous 0Bh memory read, DS2505 under a GX window, a mixed line,
overshoot beyond +8.0 V, unknown temperature or cumulative limit,
exhausted exposure, an unauthenticated sheet and a shared ADI path.
Verify zero pulses, including after a mismatch or stale generation.

Check discovery remains read-only in a mixed population. Include an absent specification, a
supported command with an incompatible power envelope and a mid-operation identity change.
Refuse programming of a declared GX2505 under an ADI voltage window and with a family-`0x0B`
peer whose manufacturer is undeclared.

For each implemented subset verify boundary behavior, wrong-profile rejection, corrupt
responses and interrupted programming where applicable. Ensure undocumented candidates expose
no capabilities and remain absent from supported-device claims.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `gxcas-candidates` artifacts in `docs/reports/prompt_53.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
