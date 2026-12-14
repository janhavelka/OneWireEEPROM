# Standards and conformance

Review date: 2026-12-14.

The expanded [TEDS standards catalogue](teds-standards-catalog.md) records the
published family, ISO adoptions, companion standards, active projects and source
acquisition gates. The [memory-budget note](teds-memory-budget.md) separates
public field-count calculations from normative validity and physical mapping.

This repository starts with portable CRC/ROM foundations. Chip I/O, TEDS codecs
and physical TEDS qualification are not implemented. No standards certification
or complete device support is claimed.

## Source register

The entries below establish the development scope. Public summaries and tutorials
were reviewed; the full licensed normative standards were **not available for
this review**. Exact applicable requirements remain to be extracted from those
texts before making a conformance claim.

| Source | Verified publication context | Planned relevance |
| --- | --- | --- |
| [IEEE 1451.4-2004](https://standards.ieee.org/ieee/1451.4/2168/) | IEEE lists Inactive-Reserved status; inactivated in 2021 | Established compact mixed-mode TEDS baseline |
| [ISO/IEC/IEEE 21451-4:2010](https://www.iso.org/standard/54368.html) | ISO lists the edition as current after confirmation in 2022 | Corresponding mixed-mode scope; normative comparison required |
| [P1451.4 revision approval](https://standards.ieee.org/about/sasb/sba/28may2025/) | Revision PAR approved on 28 May 2025 | Monitor future published editions; a PAR is not a finished standard |
| [IEEE 1451.0-2024](https://standards.ieee.org/ieee/1451.0/11001/) | Active; published 26 June 2024; supersedes 2007 | Separate common-function TEDS dialect and edition |
| [ISO/IEC/IEEE 21450:2010](https://www.iso.org/standard/54356.html) | ISO lists confirmation in 2022; [IEEE describes the adoption of 1451.0-2007](https://standards.ieee.org/ieee/21450/4883/) | Earlier common-function format baseline |
| [IEEE 1451.2-1997](https://standards.ieee.org/ieee/1451.2/2165/) | Inactive-Reserved; catalogue describes its TEDS and digital interface | Legacy format investigation |
| [IEEE 1451.5-2007](https://standards.ieee.org/ieee/1451.5/3299/) | Inactive-Reserved; includes radio-specific TEDS | Interface-specific extension investigation |
| [IEEE 1451.7 project and historical editions](https://standards.ieee.org/ieee/1451.7/11450/) | Catalogue distinguishes the revision project and RFID-related published standards | Versioned RFID TEDS investigation |

This register is a starting inventory, not an assertion that every IEEE 1451
member is interchangeable or supported. New formats require their own source
review. A published standard's administrative status and deployed-reader
interoperability are different facts.

## Evidence required for each claim

| Evidence level | Required record |
| --- | --- |
| Planned | Exact feature, source and remaining questions |
| Implemented | Reviewed code and explicit API behavior |
| Host verified | Independent fixtures, malformed/boundary cases and reproducible test result |
| Target built | Exact compiler, SDK, configuration and build result |
| Hardware qualified | Exact silicon, board, supply, temperature scope, bus conditions and measured result |
| Independently interoperable | Reader/tool identity, firmware version, image and reproducible exchange result |
| Standards conformance claim | Named edition, applicable requirements, exclusions and evidence for each claimed feature |

Successful builds, matching results from our own encoder/decoder and compatible
chip commands do not establish complete transducer compliance. The
[IEEE registration FAQ](https://standards.ieee.org/faqs/regauth/) explicitly
separates its development tools from certification.

Create a requirement matrix before implementing each format. Record the edition,
clause or table reference, original interpretation, relevant code, independent
fixture and verification result. Leave missing evidence visible. Do not invent
clause numbers from tutorials.

## Qualification boundaries

Test logical data and physical transfer independently. The TEDS layer requires
bit-exact independent vectors, selectors, units/ranges, capacity limits, unknown
extensions and invalid/truncated input coverage. The chip layer requires command
traces, CRC handling, page/scratchpad boundaries, protected regions and uncertain
programming outcomes. Physical qualification additionally covers timing,
programming power, cable conditions, disconnects and recovery.

Consumer firmware remains responsible for sensor association, valid calibration
admission, safe application boundaries and permissions. A valid TEDS image does
not prove that its calibration applies to the connected sensor.

The [IEEE manufacturer-ID guidance](https://standards.ieee.org/products-programs/regauth/manid/)
requires a unique assigned manufacturer ID for compliant transducers. It is
distinct from the memory node's unique registration number. Production examples
must not invent a manufacturer assignment or use another manufacturer's identity.

## References, licenses and independent tools

Link normative sources; do not redistribute restricted standards, proprietary
reader files or unlicensed template collections. The repository's MIT license
applies to its original code and documentation, not referenced publications.
Any imported implementation, schema or fixture requires an exact revision,
verified redistribution terms and preserved notices.

IEEE's 1451.0-2024 page links an [official schema project](https://opensource.ieee.org/1451/1451.0-schema/).
Its files and revision were not retrieved during this review; it is not an
adopted dependency. [NIST describes the IEEE 1451 Playground](https://www.nist.gov/news-events/news/2024/12/nist-and-university-researchers-present-online-tool-support-ieee-standards)
as a resource for exploring and validating 1451.0-2024 TEDS and messages. It is a
candidate independent comparison resource, subject to version and license review.
