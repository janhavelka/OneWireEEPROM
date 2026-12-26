# Native test provenance

The native suites exercise CRC and ROM helpers and provisional result
accounting and transport callbacks. They open no hardware and do not simulate a memory chip.

The [transport_contract client](test_transport.cpp) supplies bounded
callback observations. Its literal triplets follow the
[master comparison](../docs/prompts/ENGINEERING.md#master-conformance).
Power cases use the [first-profile windows](../docs/first-profile-evidence.md#final-slot-and-power)
for a standard DS2431 A2 row and an original DS24B33 page. Other
durations, including four microseconds per callback, are artificial
accounting inputs. `powerTiming` measures from the synthetic trailing
edge, including a one-tick shortfall across clock wrap. `lostReservation`
checks conflicting lease observations during recovery and release.
`searches` injects one tick of delay before each software slot.
`blocks` checks observed failure positions independently of counts,
backend detail and cleanup.
The tests exercise capability combinations and
failures, without establishing electrical or backend conformance.

The [status_results client](test_status_results.cpp) uses synthetic
observations from the [unit evidence rules](../docs/prompts/EVIDENCE.md).
The edit at offset 7 spans two eight-byte rows. The edit at 35 exposes
the whole page starting at 32. Repeated attempts are separate calls with
fresh slots. The tests supply the phase outcomes and literal counts.
Protocol, identity and timing checks belong to later drivers.

The fixed ROM bytes and CRC-8 prefix values come from Table 1 of Analog Devices'
[CRC application note](https://www.analog.com/en/resources/technical-articles/understanding-and-using-cyclic-redundancy-checks-with-maxim-1wire-and-ibutton-products.html)
([source:ADI-CRC]).
The same source describes the reflected CRC-16 polynomial and complemented-frame
residue 0xB001. The 123456789 check values are fixed polynomial check vectors,
not values computed by the implementation under test.

Tests check every single-bit corruption of the published 64-bit ROM and fixed
CRC-16 frame, incremental seeds at every split, empty buffers, raw versus
complemented CRC and ROM byte order. Assertions use explicit failure reporting so
Release/NDEBUG builds still run every check.

The all-zero ROM test deliberately demonstrates that mathematical CRC validity
does not establish device presence. Future discovery must also validate the
transport observation and supported identity rules.
