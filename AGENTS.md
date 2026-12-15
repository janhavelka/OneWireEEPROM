# OneWireEEPROM engineering instructions

## Scope and evidence

Read README.md, docs/decisions.md and the relevant contracts before editing.
Current user instructions take precedence. OneWireEEPROM is a public, portable
1-Wire memory library. Keep chip access separate from TEDS interpretation and
application policy. Record material decisions with stable IDs.

Distinguish planned capability, implemented code, host verification, target builds,
physical qualification and independent interoperability. A successful build or an
agreement between reviewers is not hardware evidence or standards certification.
Never invent supported devices, electrical limits, normative clauses or test results.

## Implementation boundaries

- Use original C++17 core code. Public headers and core sources must not include
  Arduino, ESP-IDF, FreeRTOS or product-specific types.
- The caller owns hardware, scheduling, physical bus serialization, buffers and
  programming power. No hidden tasks, global bus, logging, heap requirement,
  exceptions or board pin defaults in the portable core.
- Keep 1-Wire reset, search, timing and programming-power semantics explicit.
  Do not disguise this bus as generic SPI/I2C byte transfer.
- Implement exact device profiles. A ROM family code does not identify a unique
  part or establish write compatibility. Uncertain profiles must not enable writes.
- Bound deadlines, retries and memory. Preserve uncertain or partial write results.
  Treat protection/OTP actions separately from ordinary reads and writes.
- TEDS parsing, calibration admission, access permissions and lifetime selection
  belong above the driver. Optional adapters must not create circular dependencies.

## Sources and public distribution

Use manufacturer and standards-body primary sources. Record source URLs, editions,
access limits and the features they support. Public summaries do not replace
normative text. Keep restricted standards, credentials, private firmware and
unlicensed reference copies out of this public repository.

Adopt dependencies only at a reviewed exact revision with license/provenance.
Do not fetch dependencies automatically during builds. Preserve required notices.
The original repository code and documentation use MIT; referenced publications
retain their owners' terms.

## Verification and workflow

Inspect branch/upstream and current changes before editing. Preserve concurrent
work. The lead agent owns Git mutations during delegated work. Commit scoped,
verified changes and synchronize when authorized; never force-push or rewrite
shared history. Tags/releases require explicit publication authorization.

Run `python3 scripts/check_repository.py` and `git diff --check`. Run the relevant
native tests/builds for executable changes. Add target and physical evidence only
when actually available. Do not write dummy tests or weaken checks to pass.

Keep documentation concise, link sources and state remaining material limitations.
Credit human contributors; omit AI co-author trailers, signatures and generated-by
footers. Draft emails; send them only when explicitly instructed.

## Numbered implementation work

Use [START_HERE.md](docs/prompts/START_HERE.md) and [COMMON.md](docs/prompts/COMMON.md)
for numbered stages. Check real evidence before resuming. Run
`python3 scripts/check_promptset.py` and `python3 scripts/test_check_promptset.py`
when changing the plan. Review or preparation alone does not start implementation.
