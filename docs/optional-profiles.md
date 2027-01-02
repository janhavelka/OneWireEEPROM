# Optional memory profiles

See the [selection table](../README.md#optional-profiles) for build options
and the two required bindings. All addresses below are physical chip
addresses unless a region-relative span is specified. These operations
have host simulation coverage only.

## Standard-speed line limits

| Part and datasheet pages | Pull-up rail (mV) | Temperature (C) | Startup after minimum rail | Idle input (uA), conditions and page | Programming |
| --- | --- | --- | --- | --- | --- |
| [DS2431 pp. 2-4](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=2) | 2800-5250 | -40 to 85 | 2 ms | 6.7 max, IO at VPUP, p. 2 | 800 uA after 5 us offset, 12.5 ms A1 or 10 ms A2 and later. Disabled for unresolved marking |
| [DS24B33 pp. 2-4](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=2) | 2800-5250 | -40 to 85 | 2 ms | 5 max, IO at VPUPMAX, p. 2 | Continuous, 2 mA for 5 ms |
| [DS24B33A pp. 1-4](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=2) | 2800-5250 | -40 to 85 | 2 ms | 30 max, IO at VPUPMAX, p. 2 | Continuous, 2 mA for 6 ms |
| [DS28E07 pp. 1-4](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf#page=2) | 3000-5250 | -40 to 85 | 2 ms | 6.7 max, IO at VPUP, p. 2 | 1.2 mA, 12 ms. Disabled pending maximum standard hold-off |
| [DS2433 pp. 1, 6, 20-21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf#page=20) | 2800-6000 | -40 to 85 | 5 us policy minimum, note 6 uses 5 kOhm | 5 typical, load to ground, p. 20 | 5 ms. Disabled, 500 uA typical only |
| [DS2430A pp. 1, 16-17](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf#page=16) | 2800-5250 | -40 to 85 | Reviewed settling time | 5 max, DATA at VPUP, p. 16 | 500 uA for 10 ms after 5 us offset |
| [DS28EC20 pp. 1, 3-6, 28](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=3) | 3135-3465 or 4000-5250 | 0 to 70 or -40 to 85 respectively | 2 ms | 3.5 max, IO at VPUP, pp. 3 and 5 | 900 uA for 10 ms after 5 us offset |
| [DS28EC20A pp. 1, 3-6, 28](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=5) | 3135-3465 or 4000-5250 | 0 to 70 or -40 to 85 respectively | 2 ms | 30 max, IO at VPUP, pp. 3 and 5 | 900 uA for 10 ms after 5 us offset |
| [DS28E04-100 pp. 2-4](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf#page=2) | 2800-5250 | -40 to 85 | 2 ms policy | 11 max with VCC grounded or 8.25 max with VCC at VPUP, IO at VPUP and A0-A6 open only, p. 2 | 1 mA for 10 ms after 5 us offset |
| [TMF0008 pp. 5-6, 26-27](https://www.ti.com/lit/ds/symlink/tmf0008.pdf#page=5) | 3130-3460 or 4750-5250 | -10 to 85 | 10 ms policy plus verified settling | 14 max, SDQ high at VPUP, idle only, p. 5 | Disabled, 1 ms design value without current maximum |
| [TMF0020 pp. 5-6, 26-27](https://www.ti.com/lit/ds/symlink/tmf0020.pdf#page=5) | 3130-3460 or 4750-5250 | -10 to 85 | 10 ms policy plus verified settling | 14 max, SDQ high at VPUP, idle only, p. 5 | Disabled, 1 ms design value without current maximum |
| [TMF0064 pp. 5-6, 26-27](https://www.ti.com/lit/ds/symlink/tmf0064.pdf#page=5) | 3130-3460 or 4750-5250 | -10 to 85 | 10 ms policy plus verified settling | 14 max, SDQ high at VPUP, idle only, p. 5 | Disabled, 1 ms design value without current maximum |
| [DS2502 pp. 13, 21-22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf#page=21) | 2800-6000 | -40 to 85 | 2 ms policy | 5 typical, load to ground, p. 21 | Read only, no programming pulse |
| [DS2505 pp. 15, 23-24](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf#page=23) | 3000-6000 | -40 to 85 | 2 ms policy | 5 typical, load to ground, p. 23 | Read only, no programming pulse |
| [DS2506 pp. 14, 24-25](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf#page=24) | 2800-6000 | -40 to 85 | 2 ms policy | 5 typical, load to ground, p. 24 | Read only, no programming pulse |
| [DS28E54 pp. 3-5, 11](https://www.analog.com/media/en/technical-documentation/data-sheets/ds28e54.pdf#page=3) | 2800-5250 | -40 to 85 | 2 ms | 20 max, IO at VPUP, p. 3 | Continuous, 1.2 mA for 10 ms |
| [DS2432 pp. 7, 14-15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf#page=14) | 2800-5250 | -40 to 85 | 2 ms policy | 5 typical, load to ground, p. 14 | ROM only, no memory commands |
| [GX2431 V7.3 pp. 21-23](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf#page=21) | 2500-5500 | -55 to 125 | 2 ms policy | Owner bound required, 1 max only at 70 C under notes 6-7 | Disabled pending GXCAS clarification |
| [GXE00 V2.0 pp. 19, 22-23](https://doc.chipmall.com/datasheet/rev_2503080505_gxcas-gxe00_c50598354.pdf#page=22) | 2800-5250 | -40 to 85 | Reviewed settling time | 15 max, DATA at VPUP, p. 22 | Read only, no copy or lock |
| [GX2505 V2.0 pp. 19-24](https://cdn.semikey.com/upload/pdfs/35/ce/35cea9ab91da2951abe9b85aea1de186.pdf#page=23) | 3000-6000 | -40 to 85 | 2 ms policy | 5 typical, load to ground, p. 23 | Read only, no programming pulse |

Before inventory, point `LineEnvelope::population` at a `LinePopulation`
with one `LinePart{ProfileId, count}` per distinct exact profile. Include
the target and every silent peer. Keep both records and the array alive
and immutable until unbound. Requalify and change configuration on any
change. An unknown, uncompiled, repeated or zero-count entry fails.
The original parts, DS24B33A, DS28E07 and DS2430A retain the earlier
owner-reviewed contract with a null population. All other registered
targets require an explicit population, including a lone DS2433.

Each bound `Driver` counts as one position. `Driver::bind` refuses more
drivers of an exact profile than its declared `LinePart::count`. End the
old driver before binding a replacement at the same position. With a null
population, the second driver must fit the rules for a shared line below:
extended recovery, a presence window of at least 285 us and, for different
parts, at least 480 us reset high. With a copy circuit, `peerUa` must also
cover the published idle maxima of the other bound parts. This includes the
original DS2431 and DS24B33. Silent peers stay the owner's duty.

The current column covers the line input after charging. TI excludes
digital activity and memory access. Each limit applies within the listed
temperature and supply band. DS2505 has a 2.8-6 V DC table, but the
read policy below requires at least 3 V.

For DS2433, DS2432, DS2502, DS2505, DS2506 and GX2505 the maximum column is
empty. See also [ADI's DS2433 migration note, item 4](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html).
Whenever `Profile::idleNa` is zero, supply `LinePart::idleUa` as a
reviewed positive upper bound per position, rounded up to whole uA.
This includes DS28E04-100 because the pin wiring matters. For example,
three positions with a synthetic 8 uA bound contribute 24 uA. A missing
bound invalidates the declared line even for discovery. Leave `idleUa`
zero for parts with a published profile maximum. Rebuild all clients
for the shared `LinePart` layout.

Declare a single rail including excursions, temperature range, available
current and pull-up with tolerance. The whole line must fit each part's
table and the selected `OperatingWindow`. For example, an EC and TI pair
at low voltage needs 3135-3460 mV and 0 to 70 C. The standard line check
uses 300-2200 ohms including tolerance. An exclusively add-only line
allows up to 5 kOhm under the short-line policy. For DS2502/5/6, DS2432, DS2433
and all GXCAS parts, at the highest rail and smallest resistance, the current at
400 mV low must stay within the 4 mA test point. A 500 ohm TI line
cannot meet this condition in either TI band. At 5.25 V it needs at least
1213 ohm, which leaves almost no margin for a 2 mA DS24B33 copy through the
resistor alone. DS28E07 has an absolute maximum of 10 mA. A declared line
must stay within it even at 0 V, so 5.25 V needs at least 525 ohm including
tolerance. With a null population the owner checks this. The copy circuit must give the
same maximum resistance rounded up to milliohms. Include overshoot and
droop within the declared rail. Budget `peerUa` for all other positions,
rounding the total up once. Include charging and board loads separately.
Idle current alone cannot establish communication or startup margins.
Set `startupVerified` only after reviewing the fully populated route.
Set `insertionControlled` for copies only with exclusion or isolation.

For a switched supply, a declared `activationUs` must be positive and
cover the circuit's worst edge (`edge.maxNs`). The bus rejects a
contradiction before callbacks, even for discovery. Leave the time
unset if unknown. Reads can proceed but copies require a known bound.

### Recovery on a shared line

The standard-speed floor is 5 us above threshold after each slot.
With two or more positions, including repeated parts and silent peers,
apply the strictest `Profile::multidropRecovery` on the line. An extension
means **more than 5 us**. The owner must determine how much extra time
the loaded line needs. Check `beforeResetNs` and the total slot too.

`LineEnvelope::slot` includes recovery. Several sheets allow longer idle
time between slots, but the envelope has no separate field for it. With
DS2432, DS2433, DS2502, DS2505, DS2506, GX2431 or GX2505 on the line the
library therefore refuses slots above 120 us in total. DS2433 and the
add-only parts also refuse exactly 120 us and a write-one low of exactly
15 us, as in their write figures. DS2432 and DS2433 require a reset low
below 960 us. Every part needs a read initiation of at least 5 us, as
for DS2431.

| Parts | Datasheet pages (links above) | Rule with multiple positions |
| --- | --- | --- |
| DS2431, all markings | 2, 17 | Extend or use active pull-up |
| DS24B33, DS24B33A | 2, 20 | Extend or use active pull-up |
| DS28E07 | 2, 18 | Extend or use active pull-up |
| DS2430A | 14, 16 | Extend or use active pull-up |
| DS28EC20, DS28EC20A | 3, 5, 24 | Extend or use active pull-up |
| DS28E04-100 | 2, 29 | Extend or use active pull-up |
| DS28E54 | 3, 5 note 10, 13 | Extend or use active pull-up |
| DS2432 | 14, 15 note 10 | Extend even with active pull-up. Only single-device recovery is specified |
| DS2433 | 20-21 | Keep the library floor. The sheet gives 1 us |
| DS2502, DS2505, DS2506 | 21, 23, 24 respectively | Keep the library floor. Each sheet gives 1 us |
| TMF0008, TMF0020, TMF0064 | 5-6 each | Keep the library floor. The resistor limit assumes six devices at minimum recovery |
| GXE00 | 19 | Extend or use active pull-up |
| GX2431 | 16-17, 22 | Keep the library floor. The sheet gives 5 us and no separate multidrop rule |
| GX2505 | 23 | Keep the library floor. The sheet gives 1 us |

## Optional DS28E07

Enable ID 8 with CMake `-DONEWIRE_EEPROM_PROFILE_DS28E07=ON`, the ESP-IDF
OneWireEEPROM menu or PlatformIO `build_flags = -DONEWIRE_EEPROM_PROFILE_DS28E07=1`.
Rebuild all clients together. Set both `BusConfig::selection` and
`Config::selection` to `clientSelection` before binding. An omitted selection
always expects the four original IDs, even with the option enabled.
Keep the default off for the original two parts. Declare `ProfileId::Ds28e07`
from owner records and use a reviewed 3.0 to 5.25 V standard-speed window.
Use the same ordinary read and control inspection calls as for DS2431.
The four 32-byte pages end at 007Fh. Corroboration reads each complete
eight-byte row twice. Inspect 0080h through 0087h separately.
The native [`ds28e07` plan](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/bench-runner.md)
checks both queries and ordinary reads with a simulated owner for ID 8.

[ADI Rev 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf)
pp. 8 and 13 conflict with Fig. 7b. A reserved read at 00FFh returns
`UnsupportedProfile` with zero valid bytes. Discard any supplied value.
The standard-speed maximum hold-off required by note 20 is missing.
No copies, protection changes or overdrive traffic are enabled.

## Optional 512-byte EEPROMs

Choose an exact part from owner records. Set either or both CMake options
to `ON`, select the corresponding ESP-IDF menu entries or define the same
names as `1` in PlatformIO build flags. Both default off. Rebuild all
clients and pass `clientSelection` to both binds. Changing the part for
a bound ROM requires fresh provenance.

| Option | Profile | Standard-speed operations |
| --- | --- | --- |
| `ONEWIRE_EEPROM_PROFILE_DS2433` | `ProfileId::Ds2433` (9) | Raw and corroborated reads |
| `ONEWIRE_EEPROM_PROFILE_DS24B33A` | `ProfileId::Ds24b33A` (6) | Raw and corroborated reads, verified ordinary edits with continuous power |

Use `Driver::read` on ordinary bytes 0-511. Allow 64 workspace bytes
for paired reads and grant every touched 32-byte page. A read changes
the target address and can also replace scratchpad contents on DS24B33A.
Discard prior staging. For DS2433 reads, declare the population and
a reviewed positive `LinePart::idleUa` for each DS2433 position.
DS2433 has no guaranteed maximum programming
current in the [October 2010 table](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf#page=20).
The driver refuses every DS2433 edit.

The native [observation plans](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/bench-runner.md)
`ds2433` and `ds24b33a` exercise paired reads on simulated port 1 with
a DS2431 A2+ peer. Both fixtures are read-only, including when DS24B33A
edits are compiled. Neither supplies a firmware route.

For [DS24B33A Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4)
wait at least 2 ms after the new part reaches 2.8 V. Review charging
separately. Prevent insertion during programming or demonstrate isolation.
On disturbance advance the line configuration, withdraw existing approval
and restart `poweredUs` for the whole bus. Finish any active hold and safe
release. Keep the exposed page uncertain.

Use the four-argument `Driver::write` for DS24B33A. Grant whole pages and
budget a 6 ms interval at up to 2 mA per changed page. Switched assist
is unavailable. Neither optional part supports `recoverPage`. Preserve
any uncertain result and never replay a copy automatically.

## Optional DS2430A

Enable ID 10 with CMake `-DONEWIRE_EEPROM_PROFILE_DS2430A=ON`, the ESP-IDF
menu or PlatformIO `build_flags = -DONEWIRE_EEPROM_PROFILE_DS2430A=1`.
Pass `clientSelection` to both binds and declare `ProfileId::Ds2430a` from
owner records. This standard-speed profile has host simulation coverage only.

For lock status alone, request `MemoryOp::ReadLock` on
`{RegionKind::Lock, {0, 1}}` with span `{0, 1}`. Call `Driver::readLock`
with a matching grant. `Ds2430aRead::lockAcquisitions` counts the status
frames with completed target checks, including on failure. Only use
`statusByte` after `status()` succeeds. Rebuild clients and library together
for this appended field.

Use ordinary `Driver::read` with `{RegionKind::Ordinary, {0, 32}}`.
Even a short F0 read replaces the entire EEPROM scratchpad. Corroboration
requires 64 scratch bytes. Use the four-argument `Driver::write` for an
`Edit`. A one-byte change needs a grant for all 32 bytes and one copy,
96 scratch bytes and one unit record. Supply all 32 expected bytes if
the edit depends on an earlier observation. Size calls with `planMemory`.

For a read-only capture, plan `MemoryOp::Capture` on
`{RegionKind::Otp, {0, 8}}` with span `{0, 8}`. Grant that operation over
the register with `additional` set to `{RegionKind::Lock, {0, 1}}`.
Give `driver.captureDs2430a(job, request, grant, eeprom)` a separate
`Corroborate` grant for the entire EEPROM at the same source. Check
`status()` before using `bytes`, `memory` or `origin`. An unlocked
register returns **volatile scratchpad bytes**. See the
[application register guide](irreversible-operations.md#ds2430a-application-register)
for separate reads and permanent provisioning.

## Optional DS28EC20 and DS28EC20A

Select `ONEWIRE_EEPROM_PROFILE_DS28EC20` (ID 11) or
`ONEWIRE_EEPROM_PROFILE_DS28EC20A` (ID 12) independently, using the
same build settings as DS28E07. Pass `clientSelection` to both binds.
Declare the exact part and provenance. Family 43h also includes TMF0020
and GX28EC20. Neither is authorized by these options.
These are portable core calls. The bundled ESP32 board descriptor
cannot declare this population yet, so binding either variant on
that backend fails. The [native runner](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/bench-runner.md)
offers separate `ds28ec20` and `ds28ec20a` simulations. On each,
`protection` and `lock` call `Driver::readBlockControls` for the whole
32-byte register page. They report the ten block modes and two lock
states only after successful comparison and cleanup. No setter is exposed.

Use standard speed at 4–5.25 V and −40 to 85 °C or at 3.135–3.465 V and 0 to
70 °C. Count both variants in `LineEnvelope`, including silent peers.
Set `startupVerified` only after bounding initial charging, rise,
recovery and pull-up tolerances for the whole line. Start `poweredUs`
when the supply reaches the selected minimum. Allow at least 2 ms
before even a reset. Require controlled insertion or isolation during
copies. On a disturbance retire the connection and configuration, restart
the clock and keep any active hold through safe release.

Use `Read` for raw F0 data in 0000h–09FFh. `Corroborate` returns slices
from fresh complete A5 pages with `ReadIntegrity::PageCrc`. For an edit
at 255 of length two, grant bytes 224–287, the separate control page
0A00h–0A1Fh, two copies and `protectionScope = {{0, 512}, {}}`.
The block range may cover more ordinary blocks. The separate lock range
is empty because the register page covers both locks. Use `planMemory` for storage and
timing. Both blocks must be open before staging.
See [block protection](irreversible-operations.md#ds28ec20-block-protection)
and [ADI Rev 10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf)
pp. 1, 3–6, 9–17, 25 and 28. Simulation only.

### EC programming and locks

Rev 10 p. 4 notes 19-20 and p. 6 notes 18-19 guarantee residual voltage
within the respective supply and pull-up tables. Count from the final E/S
rising edge, cover the 5 us maximum offset and hold for the full 10 ms.
Keep the loss at 900 uA plus peers, charging and board current, including
path resistance, fixed drops and droop, within the single-device loss
at 900 uA through 2.2 kOhm. The circuit still needs a guaranteed loaded
floor. For example, 3300 mV through 1 kOhm with no other losses leaves
2400 mV. ADI gives no universal numeric programming floor.

Rev 10 pp. 9-12 describe ten controls at 0A00h-0A09h. A 55h control
protects its block against changes but permits refreshing unchanged data.
AAh sets EPROM mode. Either value makes that control permanent.
At 0A1Eh either value prevents further copies to write-protected blocks,
including refresh. Open and EPROM blocks are unaffected. At 0A1Fh either
value freezes the whole register page, including user bytes 0A0Ah-0A1Dh.
The driver refuses new block protection with either lock set.

The only offered control change is permanent 55h block protection.
Setting either lock and editing user bytes need separate permits and
verification of the entire register image. EPROM mode needs a dedicated
add-only programming and wear policy. Refresh would need authority for
a deliberate same-image copy that ordinary edits skip. These operations
have no such provisioning contracts here.

## Optional TI SDQ FRAM

Choose each part independently. For example, use
`-DONEWIRE_EEPROM_PROFILE_TMF0020=ON` in CMake, the corresponding ESP-IDF
menu item or `-DONEWIRE_EEPROM_PROFILE_TMF0020=1` in PlatformIO. Substitute
TMF0008 or TMF0064 as needed. All default off. Rebuild the library and all
clients for the appended line, plan and grant fields. Pass `clientSelection`
to both binds and declare the exact part from owner records.

| TI part and ProfileId | ID | Ordinary bytes | Block controls | Block lock |
| --- | --- | --- | --- | --- |
| [TMF0008](https://www.ti.com/lit/ds/symlink/tmf0008.pdf) `Tmf0008` | 16 | 960 | 03C0h through 03C7h | 03CEh |
| [TMF0020](https://www.ti.com/lit/ds/symlink/tmf0020.pdf) `Tmf0020` | 17 | 2560 | 1FA0h through 1FA9h | 1FC0h |
| [TMF0064](https://www.ti.com/lit/ds/symlink/tmf0064.pdf) `Tmf0064` | 18 | 8096 | 1FA0h through 1FBFh | 1FC0h |

Include every TI position in `LineEnvelope::population` before inventory. Require a
500 ohm resistor with at most 1% tolerance, at most 1700 pF of cable,
no added SDQ capacitors, passive pull-up and independently verified
startup without a hard reset. Allow at least 10 ms as policy. TI gives
only a nominal startup time. Use 480 to 550 us resets, -10 to 85 C and
one standard-speed band, 3130 to 3460 or 4750 to 5250 mV. The bundled
ESP32 GPIO board contract cannot declare an SDQ population. Use a
transport that supplies this evidence. Builds without any TI option
reject declared TI routes before inventory.

Use `Driver::read` with `Read` or `Corroborate`. Grant the full touched
32-byte pages and provide 32 workspace bytes. Each fresh A5 frame checks
the command, address and page CRC before returning the requested slice.
For defined status bytes use the same call with `ReadControls`, a
`Control` region, a separate grant and one workspace byte per requested
byte. For example, use region `{RegionKind::Control, {0x1fa9, 1}}`
and span `{0, 1}` for TMF0020 block 9. Two F0 reads must agree.
Use `Boundary::Protection` on ordinary data for block extent.
Discard failed reads. TI section 6.3.2 and Table 6-2 (pp. 9-10) distinguish
a **block control** (55h write protection, AAh EPROM mode) from the
**block lock** (55h or AAh prevents copies to write-protected blocks).
An open block stays open. Either value in the register lock copy-protects
the register page. Either value in the factory byte permanently protects
that byte and the manufacturer ID. The API returns raw status bytes.

| Part | User bytes | Register lock | Factory byte | Manufacturer ID | Excluded gaps and reserved bytes |
| --- | --- | --- | --- | --- | --- |
| TMF0008 | 03C8h-03CDh | 03CFh | 03D0h | 03D1h-03D2h | 03D3h |
| TMF0020 | None | 1FC1h | 1FC2h | 1FC3h-1FC4h | 0A00h-1F9Fh, 1FAAh-1FBFh, 1FC5h |
| TMF0064 | None | 1FC1h | 1FC2h | 1FC3h-1FC4h | 1FC5h |

Keep every status request within a single defined interval.
TI gives no maximum programming current. Writes, protection changes,
overdrive and hard reset are unavailable.

## Optional DS28E04-100

Enable `ONEWIRE_EEPROM_PROFILE_DS28E04` for standard speed, ID 13.
Rebuild all clients and pass `clientSelection` to both binds. See
[Maxim 19-6134 Rev 12/11](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf)
pp. 2–4, 6–13, 20–24 and 30. Host simulation only.

Give the DS28E04 `LinePart` an immutable array of `count` address
records before inventory. Keep it alive through teardown. Supply
the raw ROM, exact identity with provenance, independent wiring evidence
for A0–A6, minimum VPUP in mV and supply mode for each device. For example,
with a synthetic owner record and A0 high, A1–A6 low, on parasite power,

~~~cpp
const ExternalRom device{{0x1c, 1, 2, 3, 4, 5, 6, 0xf5},
                         {ProfileId::Ds28e04, 42}, 1, 2800, false};
const LinePart members[]{{ProfileId::Ds28e04, 1, 20, &device}};
// Assign members and size 1 to the reviewed LinePopulation.
// Attach that population to the port's envelope before binding.
BusConfig setup{port, slots, 1, false, clientSelection};
~~~

The factory CRC assumes 7Fh in byte one. Search and Match use the
unmodified bytes. Undeclared ROMs retain ordinary CRC checking. A missing
target during directed Search ROM or a changed address seen in inventory
retires its claim. Withdraw live authority, advance the connection and
rebind after any wiring change. Keep the pins stable through each call.
Use a reviewed 2.8–5.25 V line with at least 504 µs reset low. Sample
presence at least 67 µs after the line has risen and at most 75 µs after
release. Only above 4.5 V can these minima drop to 480 µs and 64 µs. Allow the owner's settling time and the library's
conservative 2 ms startup wait. Extend recovery beyond 5 us for multiple
devices or provide active pull-up. Set `LinePart::idleUa` to a positive upper
bound per position for the worst actual pin wiring (20 uA is synthetic).
The data sheet specifies input current only for open pins, 11 uA on
parasite power or 8.25 uA with VCC. Include each other position in
`CopyCircuit::peerUa`.

Use ordinary region `{0, 512}`. A raw read uses F0. Corroboration takes
64 workspace bytes and two fresh F0 acquisitions per touched page.
Inspect the separate register page with `readPageControls`, `ReadControls`,
control region `{512, 32}`, span `{0, 32}` and 32 comparison bytes.
Check `read.status()` before using the 16 permissions and copy lock.
Ordinary edits refuse 55h and AAh pages. Page 7 permits identical
refresh of a protected page until copy lock. `protectedRefresh` records
that silicon property only. The driver offers no refresh, permanent
protection change or EPROM emulation request here.

For `Edit`, grant every whole 32-byte page in both `allowed` and
`protectionScope.blocks`, the register page in `additional`, and one
possible copy and result per page. Use `planMemory` for bounds and storage
(32 bytes per page plus 101 workspace bytes). Both scratchpad CRCs,
AAh completion and paired readback are required. Retain every uncertain
page and wear debit. Unknown supply precludes copies. Prove 1 mA and
the loaded voltage floor on IO for 10 ms starting 5 µs after the final
E/S rising edge. This conservative policy also applies with external
power, where `vcc = true` independently guarantees VCC equal to VPUP
under load. Copy does not check VCCP, so the owner must withdraw the
supply declaration and revoke authorization on loss of either guarantee.

Use `estimatePio` then `pio` with a separate matching `PioGrant`. Inspect
`transfer.status()` and `effect`. Never replay an uncertain effect.

- `Conditional` checks one declared ROM with ECh. `NoDevice` gives no
  positive match. A responding device stays `unfiltered` until paired
  status reads establish PORL clear. Bit 3 starts set and forces a
  response regardless of settings. Use ordinary search for inventory.
- `Settings` pairs reads of 0223h–0225h. `WriteMask`, `WritePolarity`
  and `WriteControl` accept two-bit values. `WriteControl` and
  `ClearPorl` require `clearPorl`. The latter preserves CT and PLS.
  Each register write verifies all three fields by paired readback.
- `Samples` takes caller-owned `PioFrame` storage. Only the first block
  includes F5h in its CRC. Discard failed snapshots. `Activity` reads
  the live latches once. `ResetActivity` needs activity mask 3.
- `WriteOutputs` replaces both open-drain latch bits and needs both
  masks set to 3. A one releases a pin. Its live sample can differ
  from the verified latch. `Pulse` takes a nonzero two-bit mask and
  needs permission for all selected outputs and activity latches.
  Only this operation sends memory-level A5h. Supply `continuousVcc`
  through the entire pulse (up to 1 s even after return). Paired VCCP
  checks bracket the command. Confirmation cannot prove the waveform.

## Optional DS28E54

Declare `ProfileId::Ds28e54` from owner provenance. Family 2Dh is
ambiguous. Discovery and initialization use ROM traffic only. There is
no flavor probe at 008Eh. See [ADI Rev 2, Tables 1 and 3](https://www.analog.com/media/en/technical-documentation/data-sheets/ds28e54.pdf#page=8).
Pass `clientSelection` to both binds. Review the population before inventory.

- Use standard speed, 2.8–5.25 V, −40 to +85 °C. Wait at least 2 ms
  from minimum supply. Apply the 11.7 kbit/s maximum on p. 11 as well
  as the pp. 3–5 timing table. This requires at least 85,471 ns
  per slot including uncertainty. The supplied 85 µs GPIO waveform
  cannot serve this profile. With multiple positions extend recovery
  beyond 5 us or use active pull-up.
- Use `Driver::read` with `{RegionKind::Ordinary, {0, 128}}`.
  Both `Read` and `Corroborate` need 16 workspace bytes for a
  nonempty request. Grant all of `plan.extent`. Each aligned
  eight-byte row gets two independently addressed F0 reads.
  Only the requested slice is returned. Discard old staging.
  For control inspection grant `{RegionKind::Control, {128, 8}}`
  separately and call `readControls` with an eight-byte workspace.
  `userWritable` describes silicon permissions only.
- For `Edit` use the `write` overload taking `ControlCheck`. Supply
  the expected control row, current generations and content revision.
  Grant whole rows, the separate control read and one possible copy
  per row. A two-byte edit at 31 needs bytes 24–39, two unit records
  and 45 workspace bytes. Follow [copy and interruption rules](irreversible-operations.md#ds28e54).
- For `Driver::editUserBytes`, request `EditUser` on the control region
  with span `{6, 1}`, `{7, 1}` or `{6, 2}`. Supply a fresh `ProtectionPermit`
  with an exact grant for that eight-byte row and one copy, the current
  generation, matching `expected` controls and explicit approval. Provide
  the slice payload, 29 workspace bytes and one record. Two fresh reads
  must agree, 0084h must be unlocked and 0085h must be 55h. The driver
  preserves all other bytes and verifies the whole row twice after copying.

## Optional DS2432

Use `ProfileId::Ds2432` and `clientSelection` on both binds for
standard-speed ROM checks only. The [manufacturer family table](https://www.analog.com/en/resources/design-notes/1wirereg-extended-network-standard.html)
supplies 33h. Require separate owner provenance and a reviewed line
including the [regular-speed limits and startup](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf#page=14).
The [15.3 kbit/s maximum on p. 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf#page=7)
requires at least 65,360 ns per slot including recovery and uncertainty.
Allow more than 5 us recovery with multiple positions. The 5 us
minimum in note 10 applies to a single device. Capacity and
scratchpad size describe the part. No address map is
enabled. All memory requests return `Err::UnsupportedProfile` before
traffic. See [missing evidence](irreversible-operations.md#ds2432).

## Optional GX2431

Select `ProfileId::Gx2431` only with owner evidence for GXCAS V7.3.
Pass `clientSelection` to both bus and driver bindings. Record the
ordering code, package, lot and applicable revision under a nonzero
`Identity::provenance`. Family 2Dh and the ROM CRC cannot distinguish
these from another 2Dh device. Leave uncertain devices inventory-only.
The [V7.4 extract, pp. 1 and 31](https://www.gxcas.com/uploads/files/202509/GX2431_datasheet_V7.4_20250919171626.pdf)
lists GX2431D-T&R in a 4 × 4 mm DFN-6 at 0.95 mm pitch with ground
on pin 1 and DQ on pin 2. Review that footprint separately from DS2431Q.
The extract cannot establish V7.3 applicability to a supplied lot.
Use the [`gx2431` plan](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/bench-runner.md)
for simulated reads and control inspection on ID 24. The fixture has
copy protection clear and a frozen last user byte. The console reports
copy protection and four page modes only.

Declare every position and supply `LinePart::idleUa`. Verify startup,
rail and signal margins for that population. At standard speed include
timing error in every bound. Reset low is 480–640 µs and high at least
480 µs. A 60–120 µs slot has to contain the longest zero low (60–120 µs),
rise and at least 5 µs recovery. Page 16 counts recovery inside the slot
while Figure 14 on p. 23 draws it outside. The profile applies the
stricter reading to both ends and refuses longer slots.
The sheet asks for a pull-up of about 1 kΩ (p. 10) without a tolerance.
The line check admits 300–2200 Ω within the 4 mA sink limit. Away from
1 kΩ, base the signal margins on your own evidence. Keep the effective write-one low
strictly between 1 and 15 µs to fit the timing diagram.
Sample strictly before 15 µs. See
[V7.3 pp. 16–18 and 21–23](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf#page=16).

Use `Driver::read` with 16 bytes of workspace. Grant each touched
eight-byte row in full, even for one requested byte. Both `Read` and
`Corroborate` compare two independent F0h reads per row in 0000h–007Fh.
Use `Driver::readControls` for the separate pair at 0080h–0087h.
The four page modes, copy lock and factory selector describe the observed
state only. A 55h selector denotes user bytes and AAh a manufacturer ID.
Table 1 marks 0087h read-only once set to 55h or AAh. In either case
`userWritable` is false even with user bytes and an open copy lock.
No reserved reads, edits, refresh, provisioning or overdrive traffic.
[V7.3 pp. 7 and 13](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf#page=7)
disagree on protected copies. The programming clock origin and guaranteed
hold current at 3.3 V also remain unresolved (Q016–Q017).

## Optional add-only memory

Select DS2502 (ID 19), DS2505 (20) or DS2506 (21) by documented provenance.
Use `clientSelection` in both binds. Family 0Bh also occurs on GX2505.
Without an exact declaration use ROM inventory only.

| Part and read specification | Data pages of 32 bytes | Device-end supply | Implemented AA status addresses (hex) |
| --- | --- | --- | --- |
| [DS2502 Rev 3/15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf) pp. 5-11, 21-22 | 4 | 2.8-6.0 V | 00-07, links at 01-04 |
| [DS2505 071107](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf) pp. 5-12, 21-24 | 64 | 3.0-6.0 V | 000-007, 020-027, 040-047, 100-13F |
| [DS2506 062100](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf) pp. 4-12, 22-25 | 256 | 2.8-6.0 V | 000-01F, 020-03F, 040-05F, 100-1FF |

Declare both voltage extrema under load and temperature (-40 to +85 C)
in the exact participant's `OperatingWindow`. Use a reviewed standard-speed
line with at least 480 us reset high. DS2502 can communicate from 2.5 V
but cannot guarantee EPROM data there. DS2505 p. 24 note 2 warns of
incorrect first bytes below 3.0 V. This route excludes that range pending
independent validation of the TA2 workaround and CRC coverage. DS2506
overdrive timing is limited to -40 to +70 C and is outside this interface.
No EPROM write, protection change or programming pulse is available.
Unprogrammed ordinary memory is FFh (DS2502 p. 11, DS2505/6 p. 12).
Status reads leave `erasedByte` unset. DS2502 status 07h is factory zero.
Observed FFh alone establishes no history or permission to initialize.

Use `planMemory` for authority, worst-case job limits and scratch space.
Keep request, grant, output, workspace and any trace disjoint through cleanup.
Each acquisition checks the target before and after a fresh Match and sends
the opcode, low address and high address. No continuation frame is reused.

- `Driver::read` with `Read` reads physical F0 bytes. A partial stream
  needs one scratch byte per requested byte for a second matching
  acquisition. A stream through memory end verifies the final CRC instead.
  DS2502 checks the header CRC-8 first and a separate data CRC-8 at end.
  The other parts check the combined inverted CRC-16 at end.
- `Corroborate` reads whole physical pages with 32 bytes of scratch.
  DS2502 C3 checks header and data CRC-8 separately. A5 on DS2505/6
  checks command, address and redirect together, then the data alone.
  Neither operation follows a redirect.
- `ReadControls` with `RegionKind::Control` reads one aligned eight-byte
  AA page without scratch. DS2502 checks both CRC-8 fields and the final
  factory zero. The other parts check one inverted CRC-16 over header
  and status. All CRC-16 fields arrive low byte first. Inspect
  `Profile::eprom` for the data locks, link locks, usage flags and links.

### Explicit TMEX view

Use `Driver::readTmex` only with `MemoryOp::ReadTmex`. Give the operation
a page-aligned data partition, a relative logical span and a total
`hopLimit` from 1 to 256, including terminal pages. Grant the entire
partition and inspect the planned `additional` status region and
`protectionScope.lock` before authorizing both. Supply 40 scratch bytes.
For example, to read the first logical page of a DS2505, given an initialized
driver, its source, an admitted job and owner approval for these ranges:

~~~cpp
MemoryRequest q{source, MemoryOp::ReadTmex, {RegionKind::Ordinary, {0, 2048}}, {0, 32}};
q.hopLimit = 8;
MemoryGrant grant{source, q.operation, q.region, Region{RegionKind::Control, {0x100, 64}}};
grant.protectionScope.lock = {0x20, 8};
TmexTrace trace{};
std::uint8_t data[32]{}, work[40]{};
auto read = driver.readTmex(job, q, grant, {data, 32, work, 40}, trace);
~~~

Each visit checks the AA link, its lock where present and the physical
payload. A5 must agree with AA. FFh ends a chain. Otherwise the destination
is the one's complement of the full byte. A cleared lock bit protects a
link. Treat all other links, including DS2502 links, as mutable.
Usage flags and file-system decisions belong to the caller.

Each repeated AA frame must match its first observation, including
neighboring links and lock bits. For each page the trace retains
`TmexHop::dataSum` and `TmexHop::dataCrc`. Clearing any set bit lowers
the sum, even when the CRC-16 stays the same. The CRC-16 detects
rearranged bytes that keep the sum. The driver also compares previously
returned bytes directly. A change outside those bytes escapes only if it
sets and clears bits while keeping both values, which add-only programming
cannot produce. The caller's trace grows by 1312 bytes on the
host (1024 for both values and 288 for status frames). Scratch stays at
40 bytes and no extra traffic is needed. A contradiction returns
`ConflictingReads` at the affected status byte or data page with the prior
checked prefix intact.

Inspect `read.status()` before publication. The requested coordinates
are logical, `extent` covers possible destinations and `trace.hops`
records checked physical visits. On traversal failure inspect
`read.result.validPrefix`, `failed`, `trace.page`, `statusSpace` and
`address`. For a bad link, the address identifies its status byte and
status detail gives the attempted destination. A cycle returns Protocol,
a destination outside the partition OutOfRange and exhaustion of the
visit limit BufferTooSmall. These three content errors leave raw reads
available when transport and cleanup succeed. Keep the trace with the
same result, source and generation. Discard failed snapshots.
Host simulation only.

## Optional GXCAS reads

Declare the part, package and applicable document from owner records.
Pass `clientSelection` to both binds and declare every position in
`LinePopulation`. Use only standard speed. A shared family byte gives
no evidence of manufacturer. The following limits come from distributor
copies of the GXCAS sheets. Host tests establish simulated behavior only.

- **GXE00** (ID 25, April 2023 V2.0, family 14h). Use `Driver::read`
  with `{RegionKind::Ordinary, {0, 32}}`. A raw F0 reloads the entire
  scratchpad, even for one byte. Discard prior staging. There is no
  data CRC. For `Corroborate` grant the full page and supply 64 workspace
  bytes for two independent reads. Reads stop before wrap. Use the
  narrower p. 22 supply table, slots of at least 65,360 ns including
  error (15.3 kbit/s), and more than 5 us recovery with multiple
  positions on a passive line. Verify settling before traffic.
  Leave `idleUa` zero. The separate application register, lock and
  EEPROM programming are unavailable. V2.1 requires its own review.
  The native `gxe00` [observation plan](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/bench-runner.md)
  checks a paired read on a simulated line with a DS2431 A2+ peer.
  No firmware route is provided.
- **GX2505** (ID 28, July 2022 V2.0, family 0Bh). Use the
  [add-only read calls](#optional-add-only-memory) with 64 pages,
  status bytes 000-007h, 020-027h, 040-047h and links 100-13Fh.
  Partial F0 uses two independent reads. Terminal F0 and each aligned
  AA page check an inverted CRC-16. A5 checks header and link together,
  then the complete page separately. Only `readTmex` follows links.
  Supply a reviewed positive `idleUa`. Allow 480 us reset high or more,
  slots below 120 us and write-one lows below 15 us. Below 3 V even
  the first byte can be wrong (p. 24 note 2). No low-voltage workaround.
  Never apply DS2505 programming voltage. The GXCAS sheet reports
  +8.0 V as the absolute maximum on any pin. Neither part has a
  programming route.

## Optional DS28E05

Use a native checkout with `ONEWIRE_EEPROM_BUILD_TESTS=ON`,
`ONEWIRE_EEPROM_OVERDRIVE=ON` and `ONEWIRE_EEPROM_PROFILE_DS28E05=ON`.
Configuration rejects a missing speed dependency. The installed library,
PlatformIO and ESP-IDF have no fast backend integration yet. Pass
`clientSelection` to both binds. The selection string lists ID 14 after
the standard baseline in registry order. Its `compiledPart` mode is Overdrive.

[Maxim DS28E05 Rev 3, February 2017, pp. 2-3, 11, 15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf#page=2)
requires a dedicated overdrive-only line. Declare the entire population,
including silent loads. This implementation accepts the stage 45 simulated
3.3 V setup, with at least 2 ms startup, 300-1500 ohms including tolerance,
4 mA sink at 400 mV, 20 uA maximum idle per chip, 13 us minimum slot and
5 us minimum recovery. Extend recovery on multidrop and justify the loaded
resistor. Account for all peers during programming. Require continuous
power at 400 uA for the target and at least 1.69 V at the chip from the
last Release rise through 16 ms. Switched assist lacks a published handoff
bound (OWE-Q023). Neither the low-voltage table nor hardware is qualified.

Use `ProfileId::Ds28e05` with exact provenance. Each reservation enters
overdrive before the first reset and parks the controller without emitting
a standard reset. Both changes advance the master generation. Use fresh
settings for the next operation. Reinitialize after a separate bus search
or passive probe, which also changes the master generation. Cancellation
finishes the current pair, parks the controller and releases the bus.
Any earlier bus failure or a failed transition keeps the reservation and
requires `Driver::recover`. Never replay an uncertain segment.

- **Data** (Rev 3 pp. 6-10). Use ordinary region `{0,112}`. Read Memory
  sends F0h, a seven-bit address and zero. Corroboration uses two fresh
  reads per aligned pair. For an edit, grant every touched pair, one
  possible attempt per pair, control access to `{112,16}` in `additional`
  and the complete affected 16-byte pages in `protectionScope.blocks`.
  Use `planMemory` for storage and bounds. Editing bytes 15 and 16 risks
  bytes 14-17, needs two records and 52 workspace bytes. Closed pages,
  including EPROM emulation, stop the entire edit after inspection.
- **Programming** (Rev 3 pp. 8-9). Each changed pair uses a fresh selection,
  55h, the page/segment parameter, fixed FFh, two data bytes and their echo.
  Only then send the distinct FFh Release. The chip checks the parameter
  internally. There is no separate acknowledgement and an all-ones echo
  can also come from an idle line. Require AAh completion and two fresh
  matching reads of both bytes. Treat 33h as protection denial and keep
  the attempt charged. Keep earlier verified progress on any failure.
- **Inspection** (Rev 3 pp. 6-7). Request `ReadControls` over the entire
  administrative page with `readDs28e05Admin` and a separate 16-byte
  workspace. Check `read.status()`. The alternate ROM must match.
  Factory word C3A9h identifies user bytes and 3C56h identifies a
  manufacturer ID. Other values remain unknown. Both fields are read-only
  here. Page nibbles are open at zero, emulated at Ah and protected
  otherwise. Every nonzero setting is permanent.
- **Permanent operations** (Rev 3 pp. 7-9). Set a nonzero owner content
  revision. Use the same control region but request one byte at relative
  offset `page / 2` with `ProtectPage`, `protectionPage = page` and
  `permanentlyProtectPage`. Only an open nibble can become 1. Preserve
  the other three nibbles. As a separate final step, use `LockCopies`
  at offset 3 with `permanentlyLockCopies`, code 1, no refresh mask and
  explicit finalization. This freezes all four protection bytes, leaving
  the permissions of open pages unchanged. For either operation supply a
  fresh `ProtectionPermit` with the current master generation, expected
  first eight administrative bytes, explicit authorization and one copy.
  Grant exactly the aligned control pair, the full administrative read
  and the planned `protectionScope` (affected page, or all pages and
  the four frozen bytes for lock). Supply no payload. Setting emulation,
  writing through emulation and editing factory-selected bytes are outside
  this API.
