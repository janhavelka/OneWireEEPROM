# Native test provenance

The current tests exercise CRC and ROM helpers only. They open no hardware and do
not implement a simulated memory chip.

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
