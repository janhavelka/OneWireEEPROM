# Prompt 3 — Pin DS2431 and original DS24B33 protocol evidence

| Field | Value |
| --- | --- |
| Stage | 3 |
| Status | COMPLETE |
| Revision | 3ee065f52ba94a5d284d421245006d27e76441ef |
| Outputs | `first-profile-evidence` |
| Checks | PASS |

## Evidence

2026-12-22, initial base and local origin/main at
`7b90b15871b74ec6d76f78444ef5fcbec94db046`. AgentCore
owns synchronization and Git writes. No alternative input.
Rechecked [stage 1](prompt_1.md) at the input below. Its
`ecosystem-core-audit` [walkthroughs](../peer-api.md#1-wire-acceptance-walkthroughs)
and tests/test_crc_rom.cpp match HEAD. The matrix SHA-256 still matches
the independent retests (`b279283eb95f2fc3efd5e72ce09bc4f3817728a4755b7b80be1535f124f72fd3`).
Since then public header documentation and the example guide changed,
the packed client added the 0xBB3D case and architecture clarified
cancellation and the optional pulse boundary. Retain the reviewed
shared-lease, targeting and uncertain-copy cases.

The checkpoint adds [first-profile-evidence](../first-profile-evidence.md),
updates the [source register](../references/sources.json), registers
the document in scripts/check_repository.py REQUIRED and in
scripts/test_check_promptset.py check_exports, and updates this report,
the index and progress. No consumer file or export changed.

Read ADI's complete online Rev 16 and Rev 6 PDFs and product listings.
Binary download was unavailable. Python 3.12.10 hashlib.sha256 and
PyMuPDF 1.27.2.2 verified complete local manufacturer PDFs (27 and 24
nonempty pages), matching title, edition and cited tables. Two DS2431
copies matched byte for byte. DS24B33 matched the registered archive
digest. No private paths, PDF copies or claims of live binary equality.

### Local verification

Windows, Git 2.52.0.windows.1. Each command ran separately. The default
Python 3.12.10 hit WinError 5 creating the host runner's temporary results
under sandbox permissions. The same unmodified suite passed with installed
Python 3.11.5. Use that interpreter for the two commands marked below.

| Check | Result |
| --- | --- |
| `python scripts/check_promptset.py --next` and `python scripts/check_promptset.py` | PASS, 65 stages, candidate 3 before work and 4 after |
| `python scripts/test_check_promptset.py` (3.11.5) | PASS, host runner, checkout, package membership and bytes, source guards and 258 prompt cases. Includes omission and leakage of the evidence file |
| `python scripts/check_doxygen.py` (3.11.5) | PASS, Doxygen 1.13.2, three headers, five declarations, both links and six negative cases |
| `python scripts/check_repository.py` | PASS, links, source register and separate checkout/export inventories. Verified both PDF hashes separately outside the checkout |
| `git diff --check` and `git diff --cached --check` | PASS, nothing staged. Also checked new Markdown files for whitespace |

No native, consumer or package changes. No native build or CLI pack
required here. Remote native, native-debug, sanitizer, package and
doxygen jobs NOT RUN under D052. Lead verification on the exact pushed
commit remains open. Cleanup approval was unavailable for this run's
ignored build/doxygen output and failed build-promptset fixture.

### Checkpoint verification on 2026-12-22

The revision above contains the entire stage 3 change. The follow-up
diff updates only this report and its index. Recomputed the stage 1
matrix hash and the four-file review fingerprint below. Both matched,
so both independent retests still apply. Rechecked ADI's published
revisions, timing notes, staging boundaries and search algorithm.
Retained the previous binary hash checks for the unchanged sources.

An independent Python calculation from the literal blocks reproduced
both ROMs, 128 search choices, the data and control merges, all 17
CRC-16 frames and the earlier 8CAD failure. Checked reset recovery,
programming windows and voltage loss at both example loads. The
acquisition and exposure counts agree with the profile contract.

The checkout Doxygen check stopped at `DOC_OUTPUT` because the earlier
output was still present. Reran `python scripts/check_doxygen.py` with
Python 3.11.5 in a fresh byte-checked copy of all 142 tracked files
under build. Doxygen 1.13.2 passed the same coverage and negative cases.
Cleanup approval for this ignored copy was unavailable.

## Review

At initial intake there was no stage 3 report or review. Manufacturer revisions
checked against the product listings and PDF histories.

Two concurrent independent read-only reviews covered the initial base plus the
four changed inputs above (excluding progress, index and this report).
Fingerprint each by hashing the concatenation in sorted path order of
UTF-8 repository-relative path with forward slashes, one NUL and raw
SHA-256 of file bytes. Initial SHA-256
`10fccafc59b40f3172a9e15dd4502936889cd9c793e56f086685d024169a718c`.
After corrections both reviewers independently rechecked affected cases
on `fb406e1022d6c5bc0c4c8ea99ab5913fd5cea8e729bbca3fc88a3fa97c96c45d`.

- **Manufacturer evidence.** Reproduced reset, slot, rise, recovery,
  power and load bounds and checked the two editions. Confirmed in the
  Rev 6 table cells that the 100k A-variant row has no separate temperature
  and the 1 µs recovery row has no speed qualifier. Removed both inferred
  qualifiers. Documented the Fig. 7b direction discrepancy against pp. 9–10,
  22 and distinguished AN187 VERIFY from stage 11 early abort. Recheck passed.
- **Vectors and callers.** Rebuilt both edit sequences, bit triplets,
  partial writes at 30 and 31, control transformations, preparation,
  activation and both recovery outcomes. Reproduced a transcription
  error in the 0030 FF row. Raw 6D03 sent as 6D 03 gave residue 8CAD.
  Corrected to FC 92 and confirmed B001. Made neighbor grant, expected
  image refusal and failed release accounting explicit. Recheck passed.

Reread the [full prompt](../prompts/3_first-profile-evidence.md) and
integrated changes. A separate polynomial long-division pass over the
documented blocks confirmed both ROMs, 64 choices per search, merges and
all 17 inverted CRC-16 frames including the failing E/S fixture. Checked
6/4 ordinary acquisitions, 18 for preparation, 6 for activation and
4/8 for recovery. No remaining review disagreement.

## Next action

Stage 4 audits the foundations. Hand literal expectations to 7, 9–12,
16–20 and 22–24 for independent host tests. Retain Q018 (short D CRC),
Q022 (legacy B timing) and Q023 (zero-offset switched power) under the
[silicon gates](../open-questions.md#silicon-questions). No physical
measurements, SDK tests, implementation or qualification claimed.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"1": "b89d9b8885a65f57c9edd350bd861c6b89c61c7b"},
  "reopened": null,
  "evidence": [
    {"reference": "Reviewed stage 1 peer-api.md and CRC/ROM handoff", "result": "PASS"},
    {"reference": "Two complete PDF hashes, edition checks and docs/first-profile-evidence.md", "result": "PASS"},
    {"reference": "Two independent reviews and focused retests on fb406e10, 17 CRC frames", "result": "PASS"},
    {"reference": "Checkout, export, 258 prompt cases, Doxygen and whitespace checks", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
