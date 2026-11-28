# Instructions for files under docs/

Cursor may load a nested `AGENTS.md` when files in this folder are in play, so this file is written as instructions first.

- Documents here are records, not specs to improvise from. Never invent facts: mark anything not run as UNVERIFIED and uncompiled C++ as UNVERIFIED-COMPILE.
- Decisions go in `docs/DECISIONS.md` with a date and a reason; defaults chosen without an owner answer carry a warning sign and an undo instruction.
- Human-only steps go in `docs/HUMAN_TODO.md` with the exact command.
- Epic documentation links must end in `?application_version=5.8`.

## Subagent roster and intended models

All five agents in `.cursor/agents/` use `model: inherit` (decision D5). The "intended" column is what the owner wants to select once exact model-ID strings are known. No model ID has been invented, and the actual model each agent ran on has not been observed (UNVERIFIED).

| Subagent | Job | Intended model (from the brief) | Frontmatter now | Writes files |
|---|---|---|---|---|
| `design-reviewer` | Reviews plans and diffs at milestone ends | Claude Fable 5.2, high | `inherit`, `readonly: true` | No |
| `cpp-implementer` | C++, automation tests, Python tools from a precise brief | Claude Sonnet 5.5, high | `inherit`, `readonly: false` | Yes |
| `unreal-operator` | Only agent that uses Unreal MCP; PC only | Claude Sonnet 5.5, high | `inherit`, `readonly: false` | Assets through the editor |
| `verifier` | Re-runs build, tests, solver, PIE after a task is claimed done | Claude Opus 5.5, medium | `inherit`, `readonly: false` | Only `Intermediate/`, `Saved/`, `docs/verification/` |
| `debugger` | Root cause for failures that survive two attempts | Claude Opus 5.5, high | `inherit`, `readonly: false` | Yes, minimal fixes |

Recommended parent model for the next phase: see the top of the latest report and `docs/HUMAN_TODO.md`.

## Smoke test log

| Date | Subagent | Task | Model shown on the task card | Result |
|---|---|---|---|---|
| 28 Nov 2026 | all five | Not run. The cloud environment cannot start Cursor subagents from `.cursor/agents/`; the files are syntax-checked only. | n/a | UNVERIFIED. HUMAN_TODO step 12. |
