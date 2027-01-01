# Frozen driver campaign

The [stage 33 runner](bench-runner.md) owns every device command, terminal,
backup and wear debit. [Stage 55](bench-protocol.md) owns the electrical
arithmetic and schema 1 captures. Stage 66 adds selection, authorization,
conversion measurements, checkpoints and case 59 reconciliation to
[hil.py](../scripts/hil.py). Only fake adapters have been exercised.
No physical permission, optional part, timing rating or consumer result
follows. Keep all inputs and outputs in a private directory outside Git.

## Offline rehearsal

Python 3.10+ and the default Release console are sufficient. Each path
for a new pin or export must be unused. Drop both `--program` flags for
the read-only default. The native executable must be a trusted compiled
test console. The runner never takes its path from the pin.

~~~powershell
python scripts/hil.py --pin build/pin.json --console build/host/console_host.exe --program
python scripts/hil.py --rehearse build/pin.json --console build/host/console_host.exe --program --evidence build/rehearsal
python scripts/hil.py --audit build/pin.json --evidence build/rehearsal
~~~

For the isolated [package client](distribution.md), select its
`packed_console` in both console arguments. Add `--source` and the full
producer SHA to the pin command. Rerun after changing any image, tool,
review, procedure, workload or threshold. Never edit a pin in place.
The runner hashes its sources, interpreter binary, instructions and each
image. Keep the printed pin digest independently. These hashes detect
drift. They do not authenticate the recorder. Native runs use a verified
private executable copy. Each 56/57 pair shares one console process.
The second case continues the session sequence, binding, health, heap,
progress and telemetry from the last replayed diagnostic. A reset or
reconnect invalidates that continuation.

| Case | Expected rehearsal | Checks |
| --- | --- | --- |
| 56 | One DS2431 A2+ mixed route and one original DS24B33 single route | Discovery matches the complete inventory. Target checks bracket paired reads. Compare the entire baseline, selftest, scheduled units and CRCs, heap, queue, final image and callback counts. No mutation. |
| 57 | Only with explicit selection and matching local read | For each original, exercise a changed unit, partial change, equal update, two-unit crossing and explicit restoration. Recheck the dummy load before the trial and each captured attempt before continuing. |
| 58 | Exclude the hypothetical extension after checking the synthetic review chain | Check the exact backend, integration, speed, operation and image rows. Require a local read row before selecting a write. Neither synthetic row supplies a linked optional command or an observation. |
| 59 | Reopen all delivered originals and match every terminal | Compare the journals, backups, native callback sequences, scopes, original raw records, measured margins, soak, conversions, checkpoints and redacted summaries. Leave the qualification list empty. |

The switched A2+ vectors use the [stage 55 values](bench-protocol.md).
The page vectors use the continuous 3600–5250 mV, 300 Ω fake supply
from [ConsoleFake](../tests/support/ConsoleFake.h) on both observation
and scratch rows. With 200 mΩ loop, 2000 µA and adverse rounding, the
lower bound is 2999 mV. A switched zero-offset trial still fails
[Q023](open-questions.md#silicon-questions). The native owner is
independent of these synthetic instrument inputs. No switched hardware
is implied. The [power tests](../scripts/test_hil.py) exercise the
[57 limits](prompts/57_hil-programming.md) on both speeds and markings.

## Private preparation for 67

Run `python scripts/hil.py --check-software` and follow
[67](prompts/67_hil.md), including restoration of CI. The attended gate
requires the completed software, CI and review records. Current 36 and
37 verdicts withhold programming. Reconcile the candidate and reviewed
binary under [D050](prompts/VERIFICATION.md#ci-ownership). Retain the
archive identity, complete SDK recipe and operator approvals privately.

After the final driver build **repeat this one pin command**, supplying
one `--image` per distinct reviewed binary. Use `--program` at pinning
and attendance only for a separately authorized programming selection.

~~~text
python scripts/hil.py --pin PRIVATE/pin.json --matrix PRIVATE/rows.json --image PRIVATE/firmware.bin
~~~

Supply an ordered JSON array of 1–32 objects with exactly `case`,
`operation`, `plan`, `sheet`, `schedule` and `expected` (complete).
Choose 56/read, 57/program, 58/read or 58/program. The runner adds 59.
Each row binds the binary through `sheet.firmware_sha256`. Repeat a
configuration at each required corner with distinct owner evidence.
The pin includes the entire selection, command forms, limits, original
worksheets and indexed records. The matrix and terminal files each
have a 4 MiB limit. Command plans retain the 64 KiB limit.

- Use the [plan fields](../scripts/hil_plan.py) with the actual protocol 1
  identity and negotiated masks. Use soak for observations. Program
  requests specify exact unit preimages, actions, ordinary scratch extent,
  ticket, original backup, remaining cycles and independent grant references.
  Case 57 requires a full change, partial change, equal skip, changed
  crossing and explicit restore coverage of every exposed unit. Equal-only
  programming is still a valid lower-level operation. Reserve one restore and
  two possible original DS24B33 recoveries even when unused. This grants
  no recovery. For program-soak supply a separate soak_ref and permission,
  one conditional job per scheduled sample and any restorations last.
  The same grant, deadline, counter and first-error gates apply.
- [hil_reviews.py](../scripts/hil_reviews.py) joins the indexed producers,
  36/37 and 54 accepted sets and the 64/65 inputs. Older builds use the
  packaged rows in the 31/32 CSVs. For new reviewed builds the lead can
  supply `docs/reports/hil-images.json` keyed by accepted backend row.
  Each entry gives row (the exact key), ports (the complete static table),
  review_revision, row_revision, source, image_sha256, build, sdk,
  config_sha256 and power. Published IDF exposes [[0,1,0,7]], Arduino
  basic [[0,2,0,7]] and multi adds [1,2,0,7]. For a later source under
  D050 retain the exact reviewed row except source and image_sha256 and
  add comparison with source_header (reviewed SHA) and rebuilt_sha256.
  The clean comparison rebuild with that header must match the packaged
  ledger digest. Otherwise obtain a new review. Match the IDF sdk column or the
  slash-joined Arduino platform/arduino/idf columns and the exact
  sdkconfig digest. Use null power for reads. For programs identify assist
  (switched or continuous) and require true independent_clock, autonomous,
  final_slot and conditional evidence. A table entry cannot enable an
  absent integration or a command missing from the console. No fallback
  to a family, a different audit or a slower speed.
- Follow the [owner worksheet](bench-protocol.md#owner-worksheet).
  [hil_worksheet.py](../scripts/hil_worksheet.py) defines the closed
  field sets and units, including every branch, permitted load, ROM
  and silent peer. Use identical identity and approved choices, A1 or
  A2+ for DS2431 marking, and independent provenance. Give each physical
  quantity unit, min, max, tolerance, uncertainty, floor, ceiling, source,
  approval and basis. The reviewed endpoints include both errors. Use
  `voltage_mv` for the allowed high range at the receiver. Give both
  population-specific reviews with maximum peers, startup and concurrent
  loads, loaded_pf and release_ns ceilings and source current_limit_ua.
  Supply the ordinary driver_limit_ua separately. Identify the passive
  pull-up or provide the approved assisted rise curve.
  Include the instrument clock validity interval,
  range and uncertainty per channel. Match the derived spans, wear,
  backup digest and copy limits. The [schema tests](../scripts/test_hil_worksheet.py)
  give a complete fake example. Never reuse their values or identifiers.
- Freeze a conversion schedule using the [acquisition fields](../scripts/hil_acquisition.py).
  Give the source and workload references, 2–128 samples, period_us,
  start_us within each period, quiet_us, deadline_us from the scheduled
  start, latency_us, jitter_us, error_us, noise_uv, deviation_uv and
  error_uv. Use positive integers. Allow at least four timing errors for
  jitter and two voltage errors for both noise and deviation. Latency
  must exceed quiet time plus eight timing errors so a positive wire
  interval fits. The earliest feasible loaded set must fit the timeout.
  The first start including error must be at or after submission. Time zero is the idle trigger or
  corresponding command submission. Each conversion reports start_us,
  end_us, value_uv and clipped intervals [begin,end] in µs for wire, mask
  and bridge occupancy during the conversion. Explicit empty lists mean
  no activity. Keep the quiet window clear. Allow zero missed conversions.
  The runner compares loaded samples against the same idle indices, adding
  both errors to deviations and peak-to-peak noise. It checks start jitter,
  strict sample order, spread of latency, latest completion and actual overlap. Synthetic
  values in VECTOR are only boundary-test inputs.

## One attended invocation

The private supervisor supplies a passive object named `owner` in the
operator's own `bench_owner` module on the Python path. Importing it
must have no side effects. Run from the repository root. Without that
injected owner, explicit mode, exact selection and original private
grants the runner refuses before instrument or endpoint access.

~~~text
python -c "import sys; sys.path.insert(0,'scripts'); import hil, bench_owner; sys.exit(hil.main(owner=bench_owner.owner))" --attended PRIVATE/pin.json --image PRIVATE/firmware.bin --grant PRIVATE/pins.json --evidence PRIVATE/new-run
~~~

Keep the private grant index under 64 KiB. It contains `pin` (SHA-256 of
the canonical pinned JSON) and `grants` (one action-to-original-SHA-256
mapping per row before 59). Canonical JSON uses [encode](../scripts/hil_protocol.py).
The scope for index i is SHA-256 of canonical `[pin,i]`, zero based.
[GrantCheck](../scripts/hil_bench.py) reads the original bytes with
action, scope and expires_us on the owner's monotonic clock. Use separate
discover, observe, scratch, restore and soak entries as applicable. Never
include flash or irreversible authority. The owner retains original grant
bytes, physical identities, revocation method and lifetime ledger.

1. Supply `simulated` (boolean), `clock.now()`, `clock.wait(target)` and
   `grant_snapshot(index, actions)`. Atomically return the mapping of
   every requested action to (original bytes, revoked boolean, observed
   scope). Hold that snapshot stable through the trigger. Read the
   monotonic clock only after verifying the files and pending journal.
   Clock reads must be side-effect free.
   The earliest expiry controls. Serialize permission changes with open,
   reservation and the actual trigger. Enforce expiry, loss, replacement
   and cancellation in the owner during waits and at each trigger as well.
   Before any programming campaign reconcile the durable ledger via
   `reconcile_wear(run_id, ledger)`. Use a stable physical unit identifier
   across all corners. For each address confirm remaining cycles and total
   reserved attempts including skips, restores and recovery. Return the
   exact run_id and ledger plus an empty pending list only after reconciling
   past interruptions and charging unresolved attempts. A fresh directory
   cannot reset the lifetime ledger. Keep every reservation durable before
   returning from reserve. Refuse concurrent claims against the same budget.
2. At `checkpoint(index, step, scope)` return true only on explicit
   approval. At identity and wiring reconcile the exact driver unit,
   boot, image, connector, population, load and cable. Confirm isolation,
   supply and temperature corners. For a program row obtain separate
   `review_read(index, result)` approval of the replayed local read.
   Supply `transport(index)` as a closed [Live](../scripts/hil_io.py)
   with the same clock, image verifier and per-step reservation owner.
   The owner installs full expected bytes and persists wear before
   dispatch. The shipped shells supply no general maintenance hook.
3. At baseline collect idle conversions. At armed confirm probe calibration,
   time correlation, far-end DQ and return, current, switch and threshold
   channels. Arm external recording before dispatch. Complete the separate
   nonprogramming load test before any scratch command. Supply
   `instrument(index, kind, binding)` for load, capture and conversion.
   Return raw dictionaries as in [fake_instrument](../scripts/test_hil_worksheet.py)
   and [conversion_fixture](../scripts/hil_acquisition.py), using the
   actual binding digest and measured data. Return the actual instrument
   settings and loss flags with owner captures. Simulators must identify
   themselves and include simulated=true on load, capture and conversion
   records. Retain the private originals. Each binding includes the fresh
   run scope derived from run.json and the row index.
4. Confirm dispatch only with fresh grants and bounded independent
   shutdown. Stop with Ctrl+C, owner cancellation or any failed check.
   Preserve mandatory hold and autonomous cutoff even after loss. Confirm
   `safe_release(index, scope)` independently. Unsafe release keeps the
   route quarantined. Confirm release and replay checkpoints. No automatic
   retry, restore after uncertainty, reconnect, flash or resume.

## Export and review

Keep the original pin and complete private directory. Use
`python scripts/hil.py --audit PRIVATE/pin.json --evidence PRIVATE/new-run`
with the same runner and interpreter, without any supervisor, image
or port. The CLI reports consistent-unverified on a successful audit.
It has no separate approvals. Compare the archived reviews, grant index
digest in run.json and physical ledger independently. A simulated export
retains its synthetic label even with owner-shaped test inputs. Case 59
compares its file inventory against digests collected at acquisition.
Local hashes cannot establish provenance against a forged recorder.
Check each numbered result, steps and journal, raw captures
and conversion files against the frozen inputs. Missing or duplicate
terminals, altered limits and incomplete evidence prevent success.
Rejected and blocked cases stay in results.json. A crash can leave only
a prefix. Preserve the journal and charge every unresolved reservation.
Never start another attempt from those files. Independent reviewers of
[59](prompts/59_audit-hardware.md) still need to decode the originals
and evaluate the equipment, workload and actual measurement scope.
Only redacted dispositions and summaries may leave private storage.
