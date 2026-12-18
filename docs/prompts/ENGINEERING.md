# Driver behavior to preserve

- Require one explicit serialized owner per physical bus. A session covers
  reset, presence, ROM selection, memory command, verification, any powered
  interval and cleanup. Resolve nested owner claims before touching the line.
  Give independent buses independent state.
- Use bounded time, checked conversions and a remaining budget through callbacks.
  Define clock wrap and stopped-clock detection. No hidden task, global bus,
  allocation requirement, automatic retry or library-chosen pins.
- Keep a line fault, device absence, bus-wide presence, ROM integrity and
  exact-device identification distinct. Treat Search ROM discrepancies as bit
  choices. Send and receive in documented wire order. A successful Match ROM
  transmission alone cannot attest to the selected part.
- Preflight the entire requested range, all touched units, permissions, protection,
  power availability and deadline. Merge unchanged bytes at the real unit size.
  Verify scratchpad bytes, address, flags, authorization and applicable CRC before
  copy. Use the documented algorithm for other programming mechanisms.
- Keep the final slot and power transition under backend timing control. A caller
  cancellation cannot release the bus or programming power during an admitted
  hold. Report unknown completion and failed cleanup separately. Confirm readback
  before counting verified bytes. Never automatically replay a possible
  mutation. Preserve the original outcome. A [confirmed EPROM mismatch](SILICON.md#verify-mismatch)
  or [interrupted DS24B33 copy](../device-profile-contract.md#interrupted-copy-recovery)
  has its own bounded operation with fresh evidence, authority and accounting.
  Neither is an ordinary retry or a side effect of reconnecting.
- Distinguish ordinary storage, protection, OTP, secrets, PIO and add-only memory.
  Route irreversible actions through dedicated operations with separate authority.
  Keep image layouts, calibration, authentication policy and application scheduling
  outside the chip library.

Review [transport design](../architecture.md), the [exact profile
contract](../device-profile-contract.md) and [ownership](../consumer-integration.md).

## Transfer evidence

Use one time budget across contention, I/O, powered intervals and cleanup.
Authorize and report [whole units at risk](EVIDENCE.md#mutation-evidence-by-physical-unit)
separately from caller bytes. Apply the [read counts](EVIDENCE.md#read-integrity-and-preservation)
before preservation, skip or verification. A skipped equal ordinary unit
consumes no programming cycle. Never skip required preparation or recovery
on equality. A callback error and a successful byte count
cannot establish success together. Require the exact profile’s completion and
readback evidence. Keep an unreadable target, an idle-high line, a known blank
part and a genuinely erased ordinary region distinct.

Record the source and uncertainty of a blank-state test. An unsupported erased
value or incomplete image cannot authorize initialization. The application owns
the durable backup, power-loss marker, authorization and any explicit recovery.
Reconcile an uncertain result only after fresh identity and state checks.
Use the [profile reference](SILICON.md) for per-chip exceptions.
