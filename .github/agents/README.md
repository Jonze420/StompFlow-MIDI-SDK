# Specialist Agent Profiles

These role files are portable prompts for coding agents in any LLM environment. They supplement, and never override, repository `AGENTS.md`.

## Profiles
- `architecture.agent.md` — API boundaries, package design, type contracts, and maintainability.
- `platform-adapter.agent.md` — native USB, BLE-MIDI, and Web MIDI adapters.
- `hardware-validation.agent.md` — physical-device test planning, execution records, and evidence quality.
- `integration-release.agent.md` — consumer app adoption, versioning, compatibility, and release coordination.

## Coordination
- Assign one active owner per subsystem/file set.
- Each agent reads `AGENTS.md`, `docs/CROSS-LLM-HANDOFF.md`, and the latest dated log before work.
- Each agent works on a focused branch and reports its base commit.
- No agent may claim physical verification from mocks, simulators, code inspection, or a successful build.
- No agent merges, publishes packages, changes store settings, or modifies consumer repositories without explicit authorization.
- Each completed task adds a dated log entry/file and updates the handoff when needed.
