# TEDS standards catalogue and implementation gates

Review date: **2026-12-14**. This is a source inventory and development plan.
OneWireEEPROM currently implements CRC and ROM-ID helpers. It does not implement
a TEDS codec, memory-chip I/O or a qualified transducer interface. Full licensed
normative standards were not obtained for this catalogue.

The independent [TEDS repository](https://github.com/janhavelka/TEDS) is now the primary home for format and standards work.
See its [maintained standards catalogue](https://github.com/janhavelka/TEDS/blob/main/docs/teds-standards-catalog.md).
This copy retains the original research context for the chip library. The portable
format core uses caller-owned images; optional adapters remain planned. See
[the layer boundary](teds-scope.md) and [consumer integration](consumer-integration.md).

## Reading the inventory

IEEE 1451 covers several interfaces and data formats. The
[IEEE Registration Authority FAQ](https://standards.ieee.org/faqs/regauth/)
explains that family members have their own TEDS representations. In particular,
the compact, template-based 1451.4 representation must not be used as a universal
decoder for 1451.0, wireless or RFID TEDS.

The status labels below describe publications or projects, not library support.
IEEE distinguishes an administratively inactive reserved standard from a
standard withdrawn through a consensus process. A revision can also supersede an
earlier edition. See [IEEE maintenance guidance](https://standards.ieee.org/faqs/maintenance/).
An active Project Authorization Request (PAR) authorizes development; it does not
establish a published standard. ISO confirmation retains an existing edition;
its confirmation year is not a new codec version. See
[ISO systematic-review guidance](https://www.iso.org/files/live/sites/isoorg/files/store/en/PUB100413.pdf).

IEEE and ISO catalogue statuses are recorded separately where they differ. Use
the exact identifier and edition in APIs, fixtures and conformance statements.
A similarly numbered ISO adoption must not silently select the latest IEEE
revision. Exact equivalence and applicable corrections require normative review.

## Published format and interface baselines

The links below lead to official catalogue records and authorized access options.
The short subject descriptions are summaries, not substitutes for the documents.

| Publication | Verified status or date | Relevance to the planned TEDS library |
| --- | --- | --- |
| [IEEE 1451.4-2004](https://standards.ieee.org/ieee/1451.4/2168/) | Published 2004-12-06; Inactive-Reserved since 2021-03-25 | Initial mixed-mode target: compact TEDS, templates and the relationship between digital memory and an analog transducer. Separate image processing from physical-interface qualification. |
| [ISO/IEC/IEEE 21451-4:2010](https://www.iso.org/standard/54368.html) | Current ISO edition, published 2010-05; confirmed 2022-12-15 | Corresponding mixed-mode baseline. Compare the normative text, referenced editions and corrections before treating both identifiers as one implementation claim. |
| [IEEE 1451.0-2024](https://standards.ieee.org/ieee/1451.0/11001/) | Active; published 2024-06-26; supersedes 2007 | Current common-function TEDS, service and communication framework. Create a separate 2024 codec and separately scoped service integration. |
| [IEEE 1451.0-2007](https://standards.ieee.org/ieee/1451.0/3441/) | Published 2007-09-21; catalogue says Inactive-Reserved and superseded by 2024 | Explicit legacy common-function format. Do not silently reinterpret its images as the 2024 edition. |
| [ISO/IEC/IEEE 21450:2010](https://www.iso.org/standard/54356.html) | Current ISO edition, published 2010-05; confirmed 2022-12-15 | Adoption of the 2007 common-function baseline, as identified by the [IEEE adoption record](https://standards.ieee.org/ieee/21450/4883/). Its identifier is 21450, without a part-zero suffix. |
| [IEEE 1451.2-1997](https://standards.ieee.org/ieee/1451.2/2165/) | Published 1998-09-25; Inactive-Reserved since 2021-03-25 | Legacy digital transducer-to-processor interface, TEDS and access protocol. Its format needs independent review and fixtures. |
| [ISO/IEC/IEEE 21451-2:2010](https://www.iso.org/standard/54367.html) | Current ISO edition, published 2010-05; confirmed 2025-11-11 | Corresponding transducer-to-processor baseline. Include it in the legacy format requirement matrix. |
| [IEEE 1451.3-2003](https://standards.ieee.org/ieee/1451.3/2167/) | Published 2004-03-31; Inactive-Withdrawn on 2010-05-02 | Distributed multidrop digital systems and their TEDS. A possible historical interoperability module; withdrawn status must remain visible. |
| [IEEE 1451.5-2007](https://standards.ieee.org/ieee/1451.5/3299/) | Published 2007-10-05; Inactive-Reserved since 2021-03-25 | Wireless transducer interfaces and radio-specific TEDS. Parsing these records is distinct from implementing a radio stack. |
| [IEEE 1451.7-2010](https://standards.ieee.org/ieee/1451.7/4582/) | Published 2010-06-26; Superseded by ISO/IEC/IEEE 21451-7-2011 | Historical RFID transducer formats and commands. Retain the edition for explicit legacy input when justified by fixtures. |
| [ISO/IEC/IEEE 21451-7:2011](https://www.iso.org/standard/55511.html) | Current ISO edition, dated 2011-12; confirmed in 2022. The [IEEE record](https://standards.ieee.org/ieee/21451-7/5236/) reports publication on 2012-02-10 and Inactive-Reserved since 2022-03-24 | RFID transducer TEDS and command mapping. Scope RFID memory and reader adapters independently from the logical codec. Record both catalogue statuses. |

These are not interchangeable byte layouts. The implementation sequence should
start with complete published 1451.4 image semantics and explicit storage
mappings, followed by independently versioned 1451.0 codecs. Legacy and
interface-specific modules can then be added without enlarging the chip driver.
No published ISO counterpart is assumed merely because an IEEE part exists.

## Published companion standards

These publications affect integration or application behavior. Their existence
does not make the entire network or signal-processing implementation a dependency
of an offline TEDS parser.

| Publication | Verified status or date | Planned boundary |
| --- | --- | --- |
| [IEEE 1451.1-1999](https://standards.ieee.org/ieee/1451.1/2164/) | Published 2000-04-18; Inactive-Reserved since 2021-03-25 | The network-capable application processor (NCAP) information/object model. Review for legacy services and common application views. |
| [ISO/IEC/IEEE 21451-1:2010](https://www.iso.org/standard/54357.html) | Current ISO edition, published 2010-05; confirmed 2025-11-11 | Corresponding NCAP model. The [IEEE adoption record](https://standards.ieee.org/ieee/21451-1/4884/) identifies the 1999 source. |
| [IEEE 1451.1.6-2025](https://standards.ieee.org/ieee/1451.1.6/11619/) | Active; approved 2025-06-19; published 2026-02-06 | IEEE 1451 messages over MQTT, including three message-carrier formats and related extensions. This is now a published standard, not merely a pending MQTT project. Add an optional message/service binding when required. |
| [IEEE 21451-001-2017](https://standards.ieee.org/ieee/21451-001/7007/) | Active recommended practice; published 2017-12-20 | Signal treatment for smart transducers. Review relevant metadata and service requirements if signal-processing functionality is added. Do not rename this publication to a presumed IEEE 1451-001 edition. |

## Revision and project watchlist

Drafts and PARs must not be marketed as published-standard support. A project
branch, if useful for experimentation, needs an exact draft identifier and must
remain separate from stable edition identifiers.

| Project | Evidence at review date | Consequence |
| --- | --- | --- |
| P1451.4 | A revision PAR was approved [2025-05-28](https://standards.ieee.org/about/sasb/sba/28may2025/). An earlier PAR was withdrawn in the [February 2025 board record](https://standards.ieee.org/about/sasb/sba/12feb2025/). | Track the newer revision project. Neither event publishes a replacement for the 2004 edition. |
| [P1451.7](https://standards.ieee.org/ieee/1451.7/11450/) | Active PAR approved 2023-11-08, revising the RFID baseline | Monitor future RFID format and service changes. |
| [P1451.5.5](https://standards.ieee.org/ieee/1451.5.5/10611/) | Active PAR approved 2021-05-21; LoRa interface project | Potential future wireless TEDS/service module. |
| [P1451.5.6](https://standards.ieee.org/ieee/1451.5.6/10612/) | Active PAR approved 2021-05-21; Sigfox interface project | Potential future wireless TEDS/service module. |
| [P1451.5.10](https://standards.ieee.org/ieee/1451.5.10/10613/) | Active PAR approved 2021-05-21; NB-IoT interface project | Potential future wireless TEDS/service module. |
| [P1451.9](https://standards.ieee.org/ieee/1451.9/11722/) | Active PAR approved 2024-09-26; catalogue offers a draft for tidal/wind turbine health monitoring | Track wireless TEDS and application-profile requirements. Do not infer publication from a draft purchase link. |
| [P1451.99](https://standards.ieee.org/ieee/1451.99/11634/) | Active PAR approved 2024-05-22; IoT network harmonization using an XMPP-based trusted-area-network approach | Optional future gateway/service integration. This is not a universal EEPROM layout. |

### Historical projects and unresolved status

The following entries prevent older diagrams, presentations or working-group
pages from being mistaken for currently published editions.

| Identifier | Primary evidence | Treatment |
| --- | --- | --- |
| P1451.8 | [IEEE board record, 2021-09-23](https://standards.ieee.org/about/sasb/sba/sep2021/) withdraws the wind-turbine monitoring PAR | Historical project. Do not invent a published 1451.8 edition or assert formal supersession by P1451.9. |
| P21451-002 | The [IEEE IES committee](https://standards-tc.ieee-ies.org/ongoing.html) records expiration and administrative withdrawal in December 2024; see also [board minutes](https://saforms.ieee.org/wp-content/uploads/2025/02/1224sasbmin.pdf) | Historical low-power smart-transducer recommended-practice project; not an obtained normative publication. |
| P1451.6 | The [2004 ANSI Standards Action notice](https://share.ansi.org/Shared%20Documents/Standards%20Action/2004%20PDFs/SAV3516.pdf) identifies a CANopen transducer-interface proposal | This review did not establish a published edition or current active PAR. Keep the status unresolved until a current primary record is found. |
| P21451-1-4 / P1451.1.4 | An [IEEE 2020 presentation](https://standards.ieee.org/wp-content/uploads/import/documents/other/GEPS_09_ICT-Standards-Next-Gen_Oct-2020.pdf) describes the XMPP interface project; an [IEEE IMS report](https://ieee-ims.org/sites/ieeeims/files/2021-06/IEEE_IMS_TC_09_report_10-05-2020.pdf) uses the 1451.1.4 designation | Historical naming evidence only. Current publication and project status were not established in this review. |
| P21451-1-5 / P1451.1.5 | [IEEE approved a PAR in May 2017](https://standards.ieee.org/about/sasb/sba/may2017/) for an SNMP interface; the [IEEE IMS report](https://ieee-ims.org/sites/ieeeims/files/2021-06/IEEE_IMS_TC_09_report_10-05-2020.pdf) uses the shorter family designation | Do not assume a published edition or active status from that historic approval. |

Other numbered proposals shown in old family diagrams need the same publication
check. The verified ISO family inventory is available from the
[responsible ISO committee catalogue](https://www.iso.org/committee/45332/x/catalogue/).
Unresolved entries are research gaps, not evidence that a protocol never existed.

## Public supporting documents

These resources help explain the standards and establish independent checks.
They do not replace the normative clauses, tables, annexes or referenced editions.

| Resource | Purpose and access boundary |
| --- | --- |
| [IEEE TEDS tutorial](https://standards.ieee.org/wp-content/uploads/import/documents/tutorials/teds.pdf) | Public introduction to compact TEDS and sensor/calibration templates. Use it to organize the template inventory; verify exact behavior against the standard. |
| [IEEE TDL tutorial](https://standards.ieee.org/wp-content/uploads/import/documents/tutorials/tdl.pdf) | Public explanation of template syntax, bit mappings, selectors and arrays. It explicitly does not cover every command. A complete TDL implementation needs the normative grammar and semantic rules. |
| [IEEE manufacturer-ID explanation](https://standards.ieee.org/wp-content/uploads/import/documents/tutorials/manid.pdf) and [URN explanation](https://standards.ieee.org/wp-content/uploads/import/documents/tutorials/urn.pdf) | Identity guidance. Transducer manufacturer/model/serial fields and the memory node's unique identity are separate concepts. |
| [IEEE Registration Authority FAQ](https://standards.ieee.org/faqs/regauth/) | Entry point for manufacturer registrations, template resources and developer tooling. The FAQ states that the developer kit does not certify conformance. Verify the destination and license of each downloaded asset. |
| [Official IEEE 1451.0 schema project](https://opensource.ieee.org/1451/1451.0-schema/) | Linked by the 2024 standard catalogue. Review its exact revision, file licenses and relationship to normative text before adopting any schema or generated code. It is not currently a project dependency. |
| [IEEE RFID supplemental download](https://standards.ieee.org/wp-content/uploads/import/download/21451-7-2011_downloads.zip) | Official ancillary material for 21451-7-2011. Contents and normative role still require inspection. The [download terms](https://standards.ieee.org/downloads/) permit personal use and restrict redistribution; a free download is not an open-source license. |
| [NIST description of the IEEE 1451 Playground](https://www.nist.gov/news-events/news/2024/12/nist-and-university-researchers-present-online-tool-support-ieee-standards) | Candidate independent 1451.0-2024 TEDS/message comparison tool. Record its version and tested features before accepting interoperability results. |
| [NI 1451.4 template overview](https://www.ni.com/en/support/documentation/supplemental/06/ieee-1451-4-sensor-templates-overview.html) | Primary vendor guidance for template coverage and legacy interoperability. Its discussion distinguishes published and older draft representations and physical-image checksums. Vendor examples are not normative authority. |

Keep copyrighted standards and restricted supplemental files outside this public
repository. Link to the publisher, record authorized access and write original
implementation notes. Imported schemas, templates, programs or sample images
need a separate redistribution review and preserved notices. The repository MIT
license cannot grant rights to externally authored material.

## Required implementation coverage

The following is the proposed engineering contract for a broad TEDS library. It
defines what must be investigated and evidenced, rather than asserting that all
listed details are already known or implemented.

| Module | Required inventory before implementation |
| --- | --- |
| Edition dispatch | Exact standard identifier, edition, applicable corrections, supported feature profile and explicit treatment of legacy drafts. No detection from EEPROM capacity or ROM family alone. |
| Mixed-mode image codec | Basic identity, packed data primitives, bootstrap/control structure, template identifiers, chaining, user data and all applicable validation/checksum rules. Record physical and virtual representations separately. |
| Template library and TDL | Complete reviewed standard template set, all selectors and alternatives, calibration representations, manufacturer extensions, reserved properties, units and TDL version rules. Explicit bounds for arrays, nesting and output size. |
| Common-function codecs | Separate reviewed 2007 and 2024 requirement sets. Inventory all required and optional TEDS records, field encodings, lengths, checksums, identifiers, units, calibration and extensions from each normative text. |
| Interface-specific codecs | Identify inherited common definitions and additions for legacy digital, wireless and RFID formats. Do not implement them by renaming a 1451.4 structure. |
| Physical storage mapping | Exact logical-to-memory arrangement, node identity/association, checksums, capacity and multi-node rules. Obtain memory geometry and write restrictions from the chip profile. |
| Services and messages | Separate TEDS data processing from read/write commands, discovery, network services, time synchronization and security. Add MQTT, RFID and radio integrations only with their own reviewed requirements. |
| Import, export and conversion | Preserve original bytes, edition and provenance. Distinguish raw physical images, logical images and vendor file containers. Report conversions that lose fields or precision. |

Unknown content must remain recoverable. A decoder cannot guess the length of an
unknown template and safely continue unless its enclosing format supplies that
boundary. Editing a partly understood image must either preserve every affected
field or fail explicitly. Calibration validity for a particular sensor remains
a consumer decision after structural and semantic validation.

The mixed-mode scope includes independently qualified Class 1, Class 2, multiple
memory nodes and offline/virtual operation, as described in
[TEDS scope](teds-scope.md). A codec can be tested without physical hardware;
electrical compatibility needs separate evidence. General 1-Wire chip support
does not establish any of these TEDS conformance claims.

## Acquisition and release gates

1. **Acquire the exact normative baseline.** Use the official catalogue access
   route or an authorized subscription. Record the edition, actual document
   revision and access conditions. Do not substitute an anonymous PDF or a vendor
   tutorial for the standard.
2. **Resolve the reference closure.** Inspect the normative-reference list and
   annex classifications. Obtain the cited editions needed by the selected
   feature profile. Check publisher records for amendments, corrigenda and
   errata. This catalogue cannot enumerate that complete dependency set without
   the full texts; absence from its tables is not evidence that no correction
   exists.
3. **Map requirements to code.** Create an original clause/requirement matrix
   with applicability, interpretation, module, independent fixture and expected
   result. Record open ambiguities and exclusions. Do not invent clause numbers
   from public summaries.
4. **Review external assets.** Pin and inspect template collections, schema
   files, supplementary downloads and comparison tools. Separate normative
   requirements from informative examples and third-party implementation choices.
5. **Verify independently.** Add bit-exact reference images, malformed and
   truncated cases, boundary values, unknown extensions, capacity limits and
   cross-edition rejection. An encoder/decoder round trip alone can reproduce
   the same error in both directions.
6. **Qualify each claimed setup.** For physical access, record exact silicon,
   board, bus/electrical mode and independent-reader results. For network
   services, record the protocol edition, peer and message traces. Report codec,
   transport and complete-device evidence separately.
7. **Publish a bounded support statement.** Name editions, features, platforms,
   unresolved requirements and achieved evidence. Follow the repository's
   [conformance process](standards-and-conformance.md); catalogue coverage and
   successful host tests are not certification.

The initial source register covers the mixed-mode/common-function foundation.
This catalogue expands its scope to legacy formats, ISO adoptions, published
companions and project history. Keep the [source register](references/sources.json),
this catalogue and each implementation's requirement matrix synchronized as
references are acquired and reviewed.
