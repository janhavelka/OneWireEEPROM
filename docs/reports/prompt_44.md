# Prompt 44 — Audit conventional EEPROM extensions against the original profiles

| Field | Value |
| --- | --- |
| Stage | 44 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `audit-conventional` |
| Checks | PASS |

## Evidence

2027-01-01. All four extensions [40](prompt_40.md), [41](prompt_41.md),
[42](prompt_42.md) and [43](prompt_43.md) are delivered, none retired.
Two independent reviews ran at `cd430c6` and, after each correction, at
`da58e0b` and `a603833`. The [lead checks](prompt_40.md#acceptance) ran
on `ab221ee`. All chips, lines and supplies are simulated.

**Expected sequences.** Scope 1 rebuilt the last-byte read, staging,
trigger and hold of every profile from the data sheets and decoded the
bits on the simulated wire with its own CRC.

| Part | Trigger | Hold | Completion |
| --- | --- | --- | --- |
| DS2430A | 55 A5, lock 5A A5 | 10005 us | Reset, then full readback |
| DS24B33A, DS24B33 | 55 TA1 TA2 1F | 6000, 5000 us | AA, then full readback |
| DS2431 A1, A2+ | 55 TA1 TA2 07 | 12505, 10005 us | AA, then full readback |
| DS28EC20, DS28EC20A | 55 TA1 TA2 1F | 10005 us | AA, then A5 page with CRC |
| DS2433, DS28E07, unmarked DS2431 | none, edits refused | | |

These holds exclude the line rise, which the driver adds.

**Two original profiles.** With the default options 624,559 wire events
of DS2431 and DS24B33 calls equal those of `a29dd84`. The comparison
was repeated at `0900480`, because DS28E05 later changed shared code.
The compiled library is the same at `ab221ee`.
One behavior changed on purpose, also for these two parts. Without a declared
population, a second bound driver proves a second position. It now
needs more than 5 us recovery or an active pull-up, a presence window
of at least 285 us, 480 us reset high for two different parts and a
peer current that covers the other part. One bound driver keeps the
single-device limits. See `ClaimedLine` in `src/Bus.cpp` and
`claimedPositions` in `tests/test_population.cpp`.

**Failures that must be noticed.** The supply reviewer changed the code
in a private copy. A hold 1 us short, a write across a region, a stale
scratchpad and a grant too small each failed a
named test, except the hold of DS28EC20. That test exists now.
A single flipped bit in a preserved neighbor stopped DS2430A, DS24B33A
and both DS28EC20 parts before staging. A new connection during the
hold left one possible copy, reported its whole unit as uncertain and
made the same call fail without a further bit on the wire.

## Review

**Scope 1, source and requirements.** Ten profile variants, command
traces, same-family substitution and one changed declaration at a time.
**Scope 2, implementation and consumer.** Address limits and bookkeeping
in one session, programming time and interruption in a second. Every
valid start and end pair was checked, 1,482
transfers were cut short, and the package client and console were linked
against 16 mismatched builds in both directions.

| Finding | Disposition |
| --- | --- |
| DS2433 accepted exactly 120 us slots and 15 us write-one lows | Fixed in `da58e0b`, strict ends in `tests/test_family23.cpp` |
| DS2433 had no sink current limit | Fixed in `da58e0b`, 4 mA at 400 mV |
| DS28EC20 and DS28EC20A hid that protected blocks accept an identical refresh | Fixed in `da58e0b`, `protectedRefresh` |
| More bound drivers than declared positions | Fixed in `da58e0b`, second claim refused |
| Two bound drivers without a population kept single-device timing (both scopes) | Fixed in `a603833`, see above |
| DS28E07 line could exceed its 10 mA absolute maximum | Fixed in `a603833`, `ratedSinkMa` |
| No test for the DS28EC20 hold | Fixed in `de77005`, also for DS28E04. Both fail 1 us short |
| A client built with an optional part that leaves out both selections runs on a default library | No change. [D037](../decisions.md) and the README define an omitted selection as the four original parts. Optional parts are still refused. Shipped clients pass `clientSelection` and refused all 16 mismatches |

**Limits that remain.** ROM and traffic cannot reveal a chip swapped for
a sibling of the same family while every owner record stays the same.
A declared DS24B33A over a real DS2433 would be programmed. The
[profile contract](../device-profile-contract.md) therefore requires a
truthful owner record, and a known change must withdraw it. DS2433,
DS28E07 and unmarked DS2431 copies stay disabled for the missing maxima
listed in [device support](../device-support.md). No signal margin,
endurance or temperature was measured.

Reread the prompt against the corrected tree. The re-reviews closed all
findings above. No difference between the two scopes is open.

## Next action

54 takes the 19 accepted rows after the integrations 64 and 65. Repeat
both scopes if a listed row changes. Hosted CI is deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "40": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "41": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "42": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2027-01-01 scope 1, command traces, substitutions and single-field changes of ten variants at cd430c6, da58e0b and a603833", "result": "PASS"},
    {"reference": "2027-01-01 scope 2, address and count model, 1482 interrupted transfers, default event streams equal to a29dd84 at a603833", "result": "PASS"},
    {"reference": "2027-01-01 scope 2, programming time, neighbor and connection changes with code mutations at a603833", "result": "PASS"},
    {"reference": "Corrections da58e0b, a603833 and de77005 with regression tests, hold tests fail on a hold 1 us short", "result": "PASS"},
    {"reference": "2027-01-01 lead repeat of the default event comparison with a29dd84 at 0900480, 624559 events equal", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "40:ds2430a.rev326/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/lock-status": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/application-read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/capture": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/copy-and-lock": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "41:ds2433.1010/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "41:ds24b33a.rev6/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "41:ds24b33a.rev6/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "42:ds28e07.rev7/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "42:ds28e07.rev7/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20.rev10/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20.rev10/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20.rev10/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20.rev10/protect-block": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/protect-block": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null,
  "accepted": [
    "40:ds2430a.rev326/read",
    "40:ds2430a.rev326/program",
    "40:ds2430a.rev326/lock-status",
    "40:ds2430a.rev326/application-read",
    "40:ds2430a.rev326/capture",
    "40:ds2430a.rev326/copy-and-lock",
    "41:ds2433.1010/read",
    "41:ds24b33a.rev6/read",
    "41:ds24b33a.rev6/program",
    "42:ds28e07.rev7/read",
    "42:ds28e07.rev7/controls",
    "43:ds28ec20.rev10/read",
    "43:ds28ec20.rev10/controls",
    "43:ds28ec20.rev10/program",
    "43:ds28ec20.rev10/protect-block",
    "43:ds28ec20a.rev10/read",
    "43:ds28ec20a.rev10/controls",
    "43:ds28ec20a.rev10/program",
    "43:ds28ec20a.rev10/protect-block"
  ]
}
~~~
