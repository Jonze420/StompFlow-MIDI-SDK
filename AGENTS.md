# Agent Instructions — StompFlow MIDI SDK

These instructions apply to every human or AI agent working in this repository, regardless of model, vendor, IDE, or tool.

## Mission
Build a reusable, offline-first MIDI SDK shared by StompFlow, StompFlow Synth / TeensyApp, and Synth2. First hardware target: M-VAVE FM-1 running Groove OS.

The repository also holds the MWAVE app for the FM-1 and StompFlow Synth3 (`apps/stompflow-synth3`), and the packages that give the StompFlow apps (web, iOS, Android) companion support. Read `MEMORY.md` for current facts and decisions.

## Source of truth and change discipline
- GitHub `main` is the version-controlled source of truth.
- Read this file, `README.md`, relevant `docs/*.md`, and the latest `logs/*development-log.md` before making changes.
- Preserve application IDs, release pipelines, and existing architecture. Do not modify consumer app repositories unless explicitly authorized.
- Prefer a focused branch and pull request for substantive changes. Never force-push or rewrite history.
- Do not overwrite files without fetching their current contents and blob SHA first.
- Record meaningful work in a new dated log under `logs/YYYY-MM-DD-development-log.md`; do not silently rewrite historical logs.
- Update the cross-LLM handoff when architecture, blockers, or next steps materially change.

## Evidence discipline
Use these labels consistently:
- **VERIFIED** — reproduced on named physical hardware/platform with test details and evidence.
- **SOURCE** — supported by an identified authoritative source.
- **INFERENCE** — engineering conclusion, not directly reproduced.
- **UNVERIFIED** — plausible or implemented but not yet proven.
- **BLOCKED** — waiting on a named dependency.
- **TODO** — not yet done.

Never convert a TODO, mock, simulator result, successful build, or code inspection into hardware verification. MIDI connectivity is not audio capture. Record device revision, Groove OS version, host device/OS, transport, SDK commit, steps, result, and logs for hardware tests.

## Technical boundaries
- Keep `midi-core` transport-independent.
- Keep USB, BLE-MIDI, and Web MIDI adapters in separate platform packages.
- Device profiles must not invent undocumented CC maps, Program Change semantics, SysEx, parameter feedback, or channel layouts.
- Do not reverse engineer, copy, modify, flash, or redistribute Groove OS firmware. Use supported MIDI and file interchange only.
- Expo Go is not proof of custom native USB/BLE support. Use compatible Expo development builds and verify native module compatibility for the target SDK.
- MIDI carries control/performance messages, not audio. External audio capture is a separate signal path.
- Keep local operation offline-first; no cloud account/backend is required for hardware communication.

## MWAVE and Synth3
- MWAVE is StompFlow's own firmware on the open fm1-base. Groove OS rules above still apply in full: MWAVE contains nothing from it.
- `core/` is shared by the firmware and Synth3. After changing it, run the core, page, link and simulator tests in `apps/stompflow-synth3/README.md`.
- Add parameters only at the end of `core/params.h`, then run `node tools/gen-mwave-params.mjs`.
- Send MWAVE Link messages only to a device that runs MWAVE.
- Do not copy code from the GPL-3.0 repositories CA-72 and DW-303.
- A simulator result is not hardware verification. Do not commit `.fwsc` files.
- Put pictures for a dev log in `docs/images/YYYY-MM-DD/`. Update `MEMORY.md` when a fact or decision changes.

## Required workflow
1. Inspect current branch, status, relevant code, tests, and latest logs.
2. State assumptions and evidence level before implementing uncertain protocol behavior.
3. Make the smallest coherent change.
4. Add/update automated tests for deterministic logic.
5. Run `pnpm install --frozen-lockfile` when a lockfile exists; otherwise document the current install limitation. Run `pnpm typecheck` and `pnpm test`.
6. Report exact commands, outcomes, commit/PR, and any tests not run. Never claim CI passed without a successful GitHub Actions run.
7. Append a dated development log with changed files, evidence labels, blockers, and next actions.

## Cross-LLM handoff format
Every handoff must include:
- Repository and branch/commit inspected.
- Current goal and scope.
- Verified facts vs assumptions.
- Files changed and rationale.
- Commands/tests run and exact outcomes.
- Open questions/blockers.
- Small, ordered next steps.
- Explicitly prohibited actions / guardrails.

## First milestone
Complete the FM-1 hardware test environment and transport discovery without assuming protocol semantics. Establish USB MIDI enumeration, explicit port selection, input/output monitoring, Note On/Off validation, safe disconnect/reconnect, then BLE-MIDI and clock tests. Keep platform-specific implementation separate.

## Agent coordination
- One agent owns a given file or subsystem at a time.
- Agents must fetch latest main before creating a branch and rebase/refresh their work before PR.
- Do not make parallel writes to the same file.
- The integration/release agent does not merge or publish without explicit user authorization.
