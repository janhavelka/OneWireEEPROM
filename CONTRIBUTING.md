# Contributing

Read [engineering instructions](AGENTS.md), [decisions](docs/decisions.md) and the
contract affected by a change. Implement original code from linked requirements
and primary sources. Discuss substantive API or dependency changes before making
them implicit in implementation.

Each device contribution identifies exact silicon/revision and source sections,
ordinary and protected regions, command and CRC framing, timing and programming
power. Include meaningful command/failure tests and state physical limits honestly.
Do not treat a shared family byte as a replacement-part guarantee.

Run the README's native build/tests, repository checker and whitespace check.
Record target/physical/interoperability tests only when actually run. Preserve
required third-party notices and keep restricted standards or private firmware out
of this public repository. Original contributions use the repository's MIT terms.
