# Optional memory profiles

See the [selection table](../README.md#optional-profiles) for build options
and the two required bindings. All addresses below are physical chip
addresses unless a region-relative span is specified. These operations
have host simulation coverage only.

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
Discard prior staging. DS2433 has no guaranteed maximum programming
current in the [October 2010 table](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf#page=20).
The driver refuses every DS2433 edit.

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
that backend fails. The console has no block commands.

Use standard speed at 4–5.25 V and −40 to 85 °C or at 3.135–3.465 V and 0 to
70 °C. Count both variants in `LineEnvelope`, including silent peers.
Set `startupLoadReviewed` only after bounding initial charging, rise,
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

Set `LineEnvelope::tmf` for the whole route before inventory. Require a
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
55h marks write protection and AAh marks EPROM mode. Discard failed reads.
TI gives no maximum programming current. Writes, protection changes,
overdrive and hard reset are unavailable.
