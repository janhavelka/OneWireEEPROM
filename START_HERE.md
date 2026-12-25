# Start here

Read [AGENTS.md](AGENTS.md) and the [execution guide](docs/prompts/START_HERE.md).
Run `python3 scripts/check_promptset.py --next`
(`python` on Windows) and compare the candidate with [progress](docs/prompts/PROGRESS.md)
and [reports](docs/reports/index.md). Run one queue per checkout.
In [AgentCore](docs/prompts/START_HERE.md#agentcore) select `docs/prompts`.
After the [standalone Codex runner](docs/prompts/START_HERE.md#standalone-codex-runner)
finishes stage 5 and stops, verify that both the checker and AgentCore
start at [stage 6](docs/prompts/6_transport-contract.md).
