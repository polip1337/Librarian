# Human to-do

Only what an agent cannot do: an Epic or Steam login, hardware the agent does not have, model IDs, GUI-only actions, and decisions that are yours. Everything else from the earlier list (pull, engine version, toolchain, build, tests, clangd, MCP server, packaging) was run on this PC on 29 Nov 2026; evidence is in `docs/evidence/m0/README.md`.

## Steps

| # | Step | Why only you | Record the result in |
|---|---|---|---|
| 1 | Run `GenerateClientConfig Cursor` in the editor's console (or tell the agent the file it wrote). The agent wrote `.cursor/mcp.json` by hand, which works, but the official file name and location are unconfirmed. | GUI console command | `docs/ENGINE_NOTES.md` ("Still open" 1) |
| 2 | Close every Unreal Editor window (Live Coding blocks the editor target build), then tell the agent. It will run `Tools/test.ps1` to verify the new `Shelfwright.Bench.Stats` test. | Your open editor | `docs/evidence/m0/` |
| 3 | Subagent smoke test: give each of the five agents in `.cursor/agents/` a trivial task and read the model on the task card. | Needs the Cursor GUI | Table in `docs/AGENTS.md` |
| 4 | **Send the exact model-ID strings** Cursor accepts in a subagent's `model:` field for Claude Fable 5.2 (high), Claude Sonnet 5.5 (high), Claude Opus 5.5 (medium and high). Agents will not guess them. | Only the Cursor UI shows them | Message to the agent |
| 5 | Run `Tools\run_bench.ps1 -Mode M0c` and `-Mode M0b -Variant B` on a **RTX 2060 / RX 6600 class** machine, and M0c on a **GTX 1080 class** one, if you can borrow them. Without these, Standard and Compat budgets stay provisional (`docs/spikes/M0_RESULTS.md`). | Hardware | `docs/spikes/data/` and `docs/ENGINE_NOTES.md` |
| 6 | Optional, if you want the original game's save folder protected before packaging more: `if (Test-Path "$env:LOCALAPPDATA\Librarian") { Copy-Item -Recurse "$env:LOCALAPPDATA\Librarian" "$env:USERPROFILE\Desktop\Librarian-backup" }`. The packaged test runs here did not change it, but a project named Librarian shares that folder. | Your data | - |

## Decisions that are yours

| Topic | Question | Agent default if you do nothing |
|---|---|---|
| MegaLights versus ray tracing | In 5.8 MegaLights needs hardware ray tracing, but D2 turns ray tracing off for Standard. Keep MegaLights as a High-tier (RTX) option only, or drop it? | High tier only (D-LIGHT-BUDGET) |
| Repository and project name | Rename `Librarian` to `Shelfwright` before the first save code (M6)? Steps are in the git history of this file (28 Nov version). | Keep the name (D-REPO) |
| First Person template content | Epic's template content is in a public repository. Check Epic's terms for redistribution; delete it yourself when ready. | Keep (D-TEMPLATE) |
| Free Fab downloads | Optional: add the free listings in `docs/ASSETS.md` to your Fab library and import into `Content/ThirdParty/Fab/` (local only, never committed). Needs your Epic login. | Not downloaded; procedural and CC0 assets are used |
| Cursor plan and budget | Which plan, and is there a spending cap? | Unknown |
| Epic and Steam logins | Needed only for the Fab downloads and any Steam test. No agent will log in. | Not used |

## Not done, and not waiting on you

- `Shelfwright.Bench.Stats` is compiled but has not been run (step 2 unblocks it).
- M0b: explain or remove the 30 ms first-swap frame (pool warm-up). M0c: Substrate, Nanite plus outlines (E21) and Compat are unmeasured.
- Unreal MCP scene, actor and console tools are registered but have not been called.
- M2 onward has not been started.
