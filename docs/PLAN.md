# Shelfwright: project plan (v2)

Status: **v2, 28 Nov 2026.** Revised after the owner's decisions D1 to D8 and after the repository gained the owner's Unreal project. M0 is built (written, not compiled) and the engine-independent part of M1 (generator, validator, solver, tests, CI) is built and passing. Records: `docs/DECISIONS.md`, `docs/ASSUMPTIONS.md`, `docs/ENV.md`, `docs/ENGINE_NOTES.md`, `docs/ASSETS.md`, `docs/HUMAN_TODO.md`.

Written by a cloud agent that can change files in this repository and read public web pages. It had no Unreal Engine install, no engine source and no Windows machine. Every engine class, setting and command named below is therefore a design intent to confirm on the development PC, except where Section 3 marks a claim as verified against an official page. C++ never compiled is marked **UNVERIFIED-COMPILE**.

## What changed and why

| Decision | What changed in this plan | Why |
|---|---|---|
| D1 Engine 5.8.x only | Every Epic link uses `?application_version=5.8`; Unreal MCP set-up re-checked against the 5.8 pages (`docs/ENGINE_NOTES.md`); build scripts refuse a non-5.8 engine. The owner's `.uproject` names its engine by GUID, so the real version is UNVERIFIED. | Epic's default pages now describe 5.9 Preview. |
| D2 Rendering tiers | Section 5.5 rewritten: Standard (RTX 2060 / RX 6600: Nanite, Lumen Lite, Virtual Shadow Maps, no MegaLights, no global hardware ray tracing), High (adds MegaLights), Compat (GTX 1080, decided after a spike). Candle rule added. New milestone **M0c: Lighting and hardware spike**. `r.RayTracing` is now False in `DefaultEngine.ini`. | MegaLights and Lumen need RTX 2000-class hardware (E17, E19). |
| D3 Assets (updated: free only) | FREE assets only: own generated, CC0, or free Fab listings kept local-only. Nothing paid is recommended, listed or acquired. Fab, Megascans and non-CC0 content are never committed; `/Content/ThirdParty/Fab/` is git-ignored; `docs/ASSETS.md`, `Tools/asset_manifest.json` and a licence-guard test (license in {own, CC0, Fab-Standard-Free}, price 0) enforce it. | The repository is public and the Fab licence forbids redistribution (A1). |
| D4 clangd only | `.clangd` and `Tools/gen_compile_commands.ps1` added; no other C++ extension is mentioned anywhere (a test enforces it). | Cursor's C++ support is clangd. |
| D5 Subagents | Five subagents, all `model: inherit`; intended models in `docs/AGENTS.md`; verifier is `readonly: false` but forbidden to change tracked files; orchestration rule 6 rewritten; design-reviewer stays read-only. No model ID invented. | Model IDs are unverified (C3); builds need write access. |
| D6 Exit and endings | Door opens when all 3,072 books are shelved; confirmation if any row is invalid; exit record; endings perfect, passing, fired; achievements and Special Stage unlock defined; spec 2.9 #8, M7, M8 and tests updated. | Removes the contradiction with "You are Fired!". |
| D7 Keystones and pacing | Exactly 26 keystones (4 + 5 + 15 + 2, about 31%); "30 to 35" and "35 to 40 percent" corrected; metric is the median rows at grant over at least 1,000 randomised playouts; windows Sort 5 to 15, Shelf Guide 20 to 45, Insight 37 to 62, Assemble 75 to 125, Auto-Shelving 150 to 250; the seed was retuned by the solver. | The brief's seed missed its own targets (fix 2). |
| D8 Python solver | The solver is Python (`Tools/solver/`, pytest); the engine side keeps only a thin consistency check; six checks and negative tests kept. | One implementation that cloud agents can run. |

Section 3 claims are unchanged unless a row says "v2". Sections 2, 5.1, 5.5, 6.1, 6.3, 6.4, 10, 11, 13 and 14 were rewritten or edited; the rest is as in v1.

### Defaults chosen without an owner answer (⚠, full list with undo steps in `docs/DECISIONS.md`)

- ⚠ Keep the repository and project name `Librarian`; the save-folder collision risk with the original game is in `docs/HUMAN_TODO.md` (back up `%LOCALAPPDATA%\Librarian` before any packaged run).
- ⚠ Keep the owner's GUID `EngineAssociation` and First Person template content untouched.
- ⚠ Insight stays in Z3, Assemble moved to Z2 and Auto-Shelving to Z6 (not Z7 and Z8): the solver showed random play order dilutes later zones.
- ⚠ Unreal MCP plugins are listed in the `.uproject` as optional and editor-only; no MCP-instruction keys were invented.
- ⚠ Steam is behind the environment variable `SHELFWRIGHT_WITH_STEAM=1`.
- ⚠ Substrate stays as the owner set it until M0c measures it.
- ⚠ Free assets only; a local Cursor session on the Windows PC runs PC steps; original wording for all player-facing text.

## 1. How to read this plan

**Where work runs.** Each step and acceptance check carries one of two tags.

- **PC**: needs the user's Windows machine with Unreal Engine 5.8, Visual Studio and a GPU. This covers every build, editor session, Play-In-Editor (PIE) run, automation test, packaging run, performance measurement, Unreal MCP call, `.uasset`/`.umap` change, Fab download and Cursor subagent smoke test.
- **Cloud**: file-only work a cloud agent can do and check by itself: C++ source and config text (written but not compiled), Python tools and their tests, JSON data, the data validator, the progression solver on generated data, and documents.

A milestone is done only when both its Cloud checks and its PC checks have passed and the evidence is in the pull request. Code written in the cloud is "written, not built" until the PC has compiled it.

**Claim status.** Section 3 marks each engine, tooling, Cursor and licence claim from the brief as **Verified** (with a source id from Section 3.5), **Not verified**, or **Differs from brief**.

**Variants.** Section 3 of the brief (Expanded design) is the default product and overrides Section 2 where they conflict. Section 2 is the reference for the Classic variant and for parity tests.

### Findings that change the brief

1. **The repository now holds the owner's Unreal project.** A Blueprint-only First Person template named `Librarian` (commit `3eaa997`) with Git LFS. M0 builds on it instead of starting from an empty repository (Section 2).
2. **MegaLights cannot run on the brief's target GPU.** MegaLights requires hardware ray tracing, which Epic documents for NVIDIA RTX 2000 / AMD RX 6000 and newer. The brief's 60 fps target is a GTX 1080 / RX 5700 XT. Decision D2 moves the baseline to an RTX 2060 / RX 6600 class card with Lumen Lite and no MegaLights (Sections 3.1, 5.5).
3. **UE 5.8 is no longer the newest UE5 line.** Epic shipped UE 5.9 Preview 1 on 9 Nov 2026 and Preview 2 on 19 Nov 2026, with the full release planned for 2027. Epic's documentation now opens the 5.9 pages by default, and several Unreal MCP details in the brief come from the 5.9 page, not the 5.8 one. The plan stays on 5.8.x.
4. **The repository is public, and Fab assets may not be redistributed.** The Fab Standard License allows sharing assets with collaborators through a private repository only. Megascans and other Fab content cannot be committed here while the repository is public.
5. **v2: paid kits removed.** The v1 list of paid Fab library kits is deleted; only free sources are allowed (Section 9).
6. **C++ language support in Cursor uses clangd** (decision D4).
7. **The brief contradicts itself in several places**: the exit door against the "You are Fired!" achievement, the seed keystone placement against its own pacing targets, the keystone count, the read-only verifier that must run builds, a `docs/AGENTS.md` file that Cursor would read as instructions, and the clean-room rule against reusing the original's names. Section 4 lists each with a proposed fix.

## 2. Where the repository is today, and how M0 gets to the target layout

Re-inspected 28 Nov 2026 (about 22:00, Europe/Warsaw). Details and the commands behind them are in `docs/ENV.md`.

| Item | State |
|---|---|
| `origin/main` | `3eaa997` "Initial Unreal project with Git LFS" (owner, 28 Nov 2026 21:23), unrelated to the earlier README-only commit. This branch merged it with `--allow-unrelated-histories` (`2ad6528`). |
| Project | `Librarian.uproject`, Blueprint-only First Person template, `EngineAssociation` is a GUID (registered source or custom build; version UNVERIFIED), 238 LFS-tracked files under `Content/` (about 134 MB) |
| Config | `DefaultEngine.ini` already sets DX12, SM6, Lumen, Virtual Shadow Maps, Substrate, hardware ray tracing on (now off, D2) |
| Visibility | Public |
| This environment | Linux cloud VM: no Unreal, no Windows, no GPU, no PowerShell (7.7.0 downloaded for parse checks) |

There is one path: build on the repository as it is. The v1 fork between an empty repository and a later push no longer exists.

| # | Step | Where | State |
|---|---|---|---|
| 1 | `.gitignore` and `.gitattributes`: owner's rules kept, LFS rules for more types, Fab paths ignored | Cloud | Done |
| 2 | Text skeleton: `docs/`, `AGENTS.md`, `.cursor/rules`, `.cursor/agents`, `Tools/`, `Data/`, scripts, CI | Cloud | Done; scripts parse-checked only |
| 3 | `.uproject` modules and plugins; `Source/Shelfwright`, `Source/ShelfwrightEditor`, two `Target.cs` files; config edits | Cloud writes | Written, UNVERIFIED-COMPILE |
| 4 | Install UE 5.8.x and Visual Studio with the toolset in 5.1; print `Engine/Build/Build.version`; compare the target files with the engine's template `Target.cs` | PC | Open (`docs/HUMAN_TODO.md`) |
| 5 | Generate project files, build `LibrarianEditor Win64 Development`, open the editor | PC | Open |
| 6 | Enable Unreal MCP and All Toolsets, start the server, run `GenerateClientConfig Cursor`, connect, list toolsets | PC | Open |
| 7 | Package an empty map | PC | Open; back up `%LOCALAPPDATA%\Librarian` first |
| 8 | Subagent smoke test, record actual models in `docs/AGENTS.md` | PC | Open |

The original game reportedly saves to `%LOCALAPPDATA%\Librarian\Saved\SaveGames` ([S35], fan guide, not verified). A packaged build of an Unreal project named Librarian would use the same folder. Default ⚠: keep the name for now; the rename command is in `docs/HUMAN_TODO.md` and should be run before the first save code lands in M6.

### Target layout (brief Section 4.2, adapted)

```
/.cursor/rules/   /.cursor/agents/   /AGENTS.md   /.clangd   /.github/workflows/ci.yml
/docs/  PLAN, DECISIONS, ASSUMPTIONS, ENV, ENGINE_NOTES, ASSETS, ASSETS_TODO, AGENTS, HUMAN_TODO, TEST_PLAN, solver/, evidence/, verification/
/Librarian.uproject   /Config/   /Source/Shelfwright/   /Source/ShelfwrightEditor/
/Content/Shelfwright/{Core,Player,Library,Books,Spells,UI,Audio,VFX,Maps,Data}
/Content/ThirdParty/<Vendor>/     CC0 only is committed; /Content/ThirdParty/Fab/ is git-ignored
/Tools/   Python: generator, validator, solver, tests; PowerShell: build, test, package, clangd database
/Data/    JSON, the source of truth, generated
```

`docs/AGENTS.md` follows the owner's D5; it begins with docs-folder instructions because Cursor may read it as one (default D-DOCS-AGENTS).

## 3. Verification of the brief's claims

### 3.1 Engine and tooling

| # | Claim in the brief | Status | What the source says |
|---|---|---|---|
| E1 | UE 5.8 was released on 17 Jun 2026 | Verified [S12] | Release announcement dated 17 Jun 2026. |
| E2 | 5.8 is "the last planned UE5 release" | Differs from brief [S13][S14] | Epic wrote "the last planned major Unreal Engine 5 release on our roadmap" and "may add another official release". UE 5.9 Preview 1 (9 Nov 2026) and Preview 2 (19 Nov 2026) now exist; Epic places the full 5.9 release "next year". 5.8 remains the newest full release. |
| E3 | Use the latest 5.8 patch | Verified in part [S12] | The release thread lists hotfix notes up to 5.8.4. Its date is not verified. |
| E4 | Section 9 links to Epic docs | Differs from brief | The links open, but now show the 5.9 pages. The release-notes link returns an empty page. Appending `?application_version=5.8` to the `en-us` URL gives the 5.8 page. All Epic sources below use that form. |
| E5 | 5.8 targets Visual Studio 2026 (18.x) | Verified [S4][S1] | VS 2026 18.0 or later is recommended; VS 2022 17.14 or later is the minimum. MSVC 14.50 recommended, 14.38 minimum. Windows SDK 10.0.26100 recommended, 10.0.22621.0 minimum. .NET 10.0 for VS 2026. |
| E6 | Toolchain friction between VS 2022 and 2026 | Verified [S15] | Epic staff: use MSVC 14.44 (VS 2022) or 14.50 (VS 2026) with 5.8. MSVC 14.51 removed `<hash_map>`, which breaks a 5.8 engine source build, and the fix will not be hotfixed into 5.8. |
| E7 | Unreal MCP is experimental; enable Unreal MCP and All Toolsets; Toolset Registry enables automatically | Verified [S2] | The plugin's identifier is `ModelContextProtocol`. |
| E8 | Default endpoint `http://127.0.0.1:8000/mcp`, loopback only, no authentication | Verified [S2] | |
| E9 | Tool calls run serially on the game thread; do not overlap calls | Verified [S2] | |
| E10 | Auto Start Server is on by default, under Editor Preferences > Agentic Workflows | Differs from brief [S2][S3] | In 5.8 the setting is under Editor Preferences > General > Model Context Protocol and defaults to **off**. On by default and the "Agentic Workflows" category are 5.9. |
| E11 | `ModelContextProtocol.GenerateClientConfig Cursor` writes the client config | Verified [S2] | Client names are ClaudeCode, Cursor, VSCode, Gemini, Codex, All. The 5.8 page says the file goes to the project root (installed build) or workspace root (source build). The exact file Cursor reads is not stated; check the Output Log. |
| E12 | Project Settings > Agentic Workflows > Model Context Protocol > Instructions, stored in `DefaultGame.ini` | Not verified for 5.8 [S3] | This setting is on the 5.9 page only. v2: no key was written; conventions live in `AGENTS.md` and the rules files. |
| E13 | Split long operations into shorter calls | Not verified for 5.8 [S3] | The advice is on the 5.9 page. It is harmless and kept as a rule. |
| E14 | Unreal MCP is "editor only, never in shipping" | Not verified [S2] | The 5.8 page says two of the plugin's three modules are runtime modules and a cooked build can host a server if code starts it. How to exclude the plugin from shipping targets must be confirmed in the engine on the PC. |
| E15 | A Fab toolset may exist in 5.8's MCP | Not verified [S14] | The 5.8 page does not mention one. Epic announces a "new Fab toolset" for the 5.9 Preview. Assume 5.8 has none and use the manual path. |
| E16 | MegaLights is production-ready in 5.8 | Verified [S1] | |
| E17 | MegaLights for the many candle and lamp lights, at 60 fps on GTX 1080-class hardware | Differs from brief [S7][S6] | "MegaLights requires hardware ray tracing." Hardware ray tracing needs NVIDIA RTX 2000 or AMD RX 6000 series and newer. A GTX 1080 or RX 5700 XT cannot use it. |
| E18 | "Lumen-Lite" as a low-end scalability tier | Verified in part [S1] | The name is Lumen Lite. It is Beta in 5.8, is the Medium setting for Global Illumination and Reflection quality, and is "supported on PC". Whether it runs acceptably on a GTX 1080 is not verified. |
| E19 | Lumen on the target GPU | Not verified; Epic's pages disagree [S5][S6] | Lumen Technical Details: software ray tracing needs a GTX 1070 or higher with Shader Model 6. Hardware and Software Specifications: Lumen GI, Lumen Reflections and MegaLights need an RTX 2000, RX 6000 or Arc A series card. M0b measures it. |
| E20 | Nanite on all opaque props; Virtual Shadow Maps | Verified in part [S8][S5] | Nanite supports Opaque and Masked materials on DirectX 12 with Shader Model 6. |
| E21 | Custom-depth/stencil outlines work with Nanite | Not verified [S8] | Not covered on the page. Test in M0b. |
| E22 | Plugins exist under the names in the brief | Verified in part [S11][S1] | Enhanced Input is enabled by default. 5.8 unified Enhanced Input with Common UI input. The Python Editor Script Plugin embeds Python 3.11.8 and its page carries an Experimental notice. Editor Scripting Utilities, Geometry Script (Beta), Common UI and `OnlineSubsystemSteam` exist. Whether Niagara and MetaSounds need enabling is not verified. |
| E23 | Setting the Source Code Editor to Visual Studio Code generates a `.code-workspace` | Verified [S9] | `GenerateProjectFiles.bat -vscode` does the same without changing the default editor. |
| E24 | `UnrealBuildTool -mode=GenerateClangDatabase ...` produces `compile_commands.json` | Not verified | Not on the 5.8 pages read. Confirm against UnrealBuildTool on the PC. |
| E25 | Header and reflection changes need an editor restart | Differs from brief [S10] | The 5.8 Live Coding page says Object Reinstancing, on by default, handles changes to reflected types. The plan keeps the brief's stricter rule as a safety policy, not as an engine fact. |
| E26 | Automation tests and packaging run from the command line | Verified [S11] | `-ExecCmds="Automation RunTest ...;Quit"` and `RunUAT.bat BuildCookRun`. |
| E27 | Epic's "Lore" version control is acceptable | Verified in part [S16] | Lore is real, open source and pre-1.0. Its Unreal Editor plugin starts with 5.9 Preview 1, so it is not an option on 5.8. Git with LFS stays. |
| E28 | Community MCP server by ChiR24: MIT, UE 5.0–5.8 | Verified [S31] | Repository `ChiR24/Unreal_mcp`, MIT licence; the README states 5.0 to 5.8. Not needed unless Epic's plugin lacks a tool. |

One further 5.8 change affects the rules files: 5.8 adds the `UE_LOGF` macros and says `UE_LOG` "will eventually be deprecated" [S1]. The logging rule will name `UE_LOGF`.

### 3.2 Cursor

| # | Claim in the brief | Status | What the source says |
|---|---|---|---|
| C1 | Subagents are Markdown files with YAML frontmatter in `.cursor/agents/`; fields `name`, `description`, `model`, `readonly`, `is_background`; project files work in the editor, CLI and Cloud Agents | Verified [S17] | Home-folder subagents are not read by the CLI or hosted Cloud Agents. |
| C2 | `model` is `inherit` or a model ID with options in brackets, such as `claude-opus-5[effort=high]` | Verified [S17] | |
| C3 | The IDs `claude-fable-5-2[effort=high]`, `claude-sonnet-5-5[effort=high]`, `claude-opus-5-5[effort=medium]` | Not verified [S17][S18] | v2 (D5): no ID is used. All five subagents are `model: inherit`; the owner supplies exact strings (`docs/HUMAN_TODO.md`). |
| C4 | Clean context, foreground or background, parallel, shared checkout unless isolated in a worktree, one level of nesting, MCP tools inherited | Verified [S17] | Exception: cloud subagents use the team's MCP servers, not the local session's. A cloud agent can never reach Unreal MCP on the PC. |
| C5 | Fallback when the admin blocks a model, the plan lacks it, or a legacy plan has Max Mode off | Verified [S17] | |
| C6 | Prices per million tokens: Fable 5.2 $8/$40, Opus 5.5 $4/$20, Sonnet 5.5 $2/$10, Haiku 5.5 $0.10/$0.50 | Verified [S18] | Haiku 5.5 bills at five times that rate above 100k input tokens. |
| C7 | Third-party models need a plan that allows them; Fable needs data-retention approval under Privacy Mode | Verified [S18] | Claude models are third-party: available on Premium and above, paid from prepaid credit; not on Plus or Free. |
| C8 | `readonly: true` suits the verifier | Differs from brief [S17] | Read-only means "no file edits, no state-changing shell commands"; a build writes to `Binaries/` and `Intermediate/`. v2 (D5): the verifier is `readonly: false` and forbidden to change tracked files. |
| C9 | Rules in `.cursor/rules/*.mdc` and a root `AGENTS.md` | Verified [S19] | Cursor also applies an `AGENTS.md` found in a subfolder to work in that folder. See fix 9 in Section 4.2. |
| C10 | Use clangd as the C++ language server in Cursor | Verified [S20] | Cursor staff recommend clangd. Decision D4: clangd only. |
| C11 | Debug C++ in Cursor | Not verified | Debugging uses Visual Studio or Rider. |

### 3.3 Assets and licences

| # | Claim in the brief | Status | What the source says |
|---|---|---|---|
| A1 | Fab Standard License allows commercial use in any engine | Verified [S22] | It also forbids redistributing an asset on its own, and allows sharing with collaborators "via a private repository". |
| A2 | Megascans became free on Fab from 5 Nov 2026, with AI-training rights | Verified [S23] | Quixel's own post. The "about 23,000 assets" and "listings updated through 12 Nov" figures come from Quixel's announcement as quoted by the press; the Fab seller page did not show listings to an automated reader. Read each listing's licence at download time. |
| A3 | Poly Haven assets are CC0 | Verified [S24] | The site's terms forbid scraping. Its public API is free, needs a unique User-Agent, and asks for a Poly Haven credit when the live API is used [S25]. `Tools/fetch_assets.py` will use the API. |
| A4 | Kenney assets are CC0 | Verified [S26] | |
| A5 | Freesound: filter to CC0 | Verified [S27] | Freesound hosts CC0, CC-BY and CC-BY-NC sounds. Whether downloads can be scripted without a login is not verified. |
| A6 | OpenGameArt: licence per asset | Verified [S28] | |
| A7 | Cinzel, EB Garamond and IM Fell are under the SIL Open Font License | Verified [S29]; not used (v2) | OFL is not an allowed license under D3; the UI font is a Kenney CC0 font or the engine default. |
| A8 | Candidate Fab kits: price, licence tier and 5.8 compatibility unknown | Superseded by D3 | Paid kits were removed. Two free candidates (local only) are in `docs/ASSETS.md`. |
| A9 | Megaplants is a free vegetation library for UE 5.7+ | Not verified | Not needed for an indoor game. |
| A10 | GitHub LFS capacity | Verified [S30] | Not in the brief. GitHub Free includes 10 GiB of LFS storage and 10 GiB of download bandwidth a month. Every changed binary is stored again in full. |

### 3.4 The original game

| # | Claim in the brief | Status | What the source says |
|---|---|---|---|
| G1 | Steam facts: ArtRising, released 30 Apr 2026, 3,072 books, single-player, Steam Cloud, four languages, DirectX 12, recommended GTX 1080 / RX 5700 XT, i7-8700 / Ryzen 5 3600, 16 GB, 2 GB disk; minimum GTX 980 Ti | Verified [S32] | The minimum also lists RX 6500 XT, i7-4790K / Ryzen 5 1500X and 8 GB RAM. The store page names three spells only: Assemble, Insight, Auto-Shelving. |
| G2 | Twelve achievements with the names in Section 2.8 | Verified [S33] | |
| G3 | 400 rows, 31 sections, two floors, 172/228 series, 1,376/1,696 volumes, the section list, keys, controls, settings, build 1.0.13, Recall Stone limit of 20 | Matches fan guides only [S34][S35] | No official source gives these. |
| G4 | Spell unlock hints and cooldowns in Section 2.6 | Matches one fan source [S36] | The brief says two sources; one was found. |
| G5 | Sort "sorts the books you are holding by series" | Fan sources disagree [S34][S35][S36] | The wiki agrees with the brief. Two guides describe Sort as organising "a messy area". The effect stays data-driven. |
| G6 | "database 2026.07.19.1" | Not verified | Not found on the pages read. Nothing depends on it. |

### 3.5 Sources

Epic documentation pages below were read in their 5.8 version at `https://dev.epicgames.com/documentation/en-us/unreal-engine/PAGE?application_version=5.8`.

| Id | Source |
|---|---|
| S1 | Epic docs, `unreal-engine-5-8-release-notes` |
| S2 | Epic docs, `unreal-mcp-in-unreal-editor` (5.8 version) |
| S3 | The same page without the version parameter, which is the 5.9 version the brief's link now opens: https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor |
| S4 | Epic docs, `setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine` |
| S5 | Epic docs, `hardware-and-software-specifications-for-unreal-engine` |
| S6 | Epic docs, `lumen-technical-details-in-unreal-engine` |
| S7 | Epic docs, `megalights-in-unreal-engine` |
| S8 | Epic docs, `nanite-virtualized-geometry-in-unreal-engine` |
| S9 | Epic docs, `setting-up-visual-studio-code-for-unreal-engine` |
| S10 | Epic docs, `using-live-coding-to-recompile-unreal-engine-applications-at-runtime` |
| S11 | Epic docs, `enhanced-input-in-unreal-engine`, `scripting-the-unreal-editor-using-python`, `geometry-scripting-users-guide-in-unreal-engine`, `common-ui-plugin-for-advanced-user-interfaces-in-unreal-engine`, `online-subsystem-steam-interface-in-unreal-engine`, `run-automation-tests-in-unreal-engine`, `build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine` |
| S12 | https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274 |
| S13 | https://www.unrealengine.com/news/unreal-engine-5-8-is-now-available |
| S14 | https://forums.unrealengine.com/t/preview-2-unreal-engine-5-9-preview/2852840 |
| S15 | https://forums.unrealengine.com/t/msvc-removes-hash-map-in-14-51/2743134 |
| S16 | https://github.com/EpicGames/lore and https://epicgames.github.io/lore/tutorials/getting-started-with-lore-for-unreal-editor/ |
| S17 | https://cursor.com/docs/subagents |
| S18 | https://cursor.com/docs/models-and-pricing |
| S19 | https://cursor.com/docs/rules |
| S20 | https://forum.cursor.com/t/the-outline-view-is-empty-how-can-i-display-the-symbols-from-the-source-code-currently-in-the-editor/165239 |
| S22 | https://www.fab.com/eula |
| S23 | https://quixel.com/news/update-megascans-are-going-free-again |
| S24 | https://polyhaven.com/license |
| S25 | https://polyhaven.com/our-api |
| S26 | https://kenney.nl/support |
| S27 | https://freesound.org/help/faq/ |
| S28 | https://opengameart.org/content/faq |
| S29 | `OFL.txt` for `cinzel`, `ebgaramond`, `imfelldoublepica` and `imfellenglish` under https://github.com/google/fonts/tree/main/ofl |
| S30 | https://docs.github.com/en/billing/concepts/product-billing/git-lfs |
| S31 | https://github.com/ChiR24/Unreal_mcp |
| S32 | https://store.steampowered.com/app/4197610/ |
| S33 | https://steamcommunity.com/stats/4197610/achievements |
| S34 | https://gamehowto.com/game/librarian-tidy-up/ |
| S35 | https://librariangame.com/ |
| S36 | https://tidyupthearcanelibrary.wiki/guide/efficiency |

## 4. Problems found in the brief, with proposed fixes

### 4.1 Arithmetic check

| Check | Result |
|---|---|
| Sections: 1A–1N is 14, 2A–2Q is 17, total 31 | Correct |
| Series: 172 + 228 = 400 | Correct |
| Volumes: 1,376 + 1,696 = 3,072 | Correct |
| Books per row: 3,072 / 400 = 7.68; magic group 1,376 / 172 = 8.00; society group 1,696 / 228 = 7.44 | Consistent with "about 7–8" |
| Volume counts in [3, 10] can reach both sums | Feasible, with a tight budget (below) |
| Zone rows: 36 + 40 + 36 + 26 + 34 = 172; 40 + 48 + 48 + 24 + 68 = 228; total 400 | Correct |
| Zone sections: 3 + 3 + 3 + 2 + 3 = 14 magic; 3 + 4 + 4 + 2 + 4 = 17 society; each code appears once | Correct |
| Five vertical levels (−1 to +3) are all used by the ten zones | Correct |
| About 85 bookcases of 3–6 rows for 400 rows (average 4.7) | Feasible, if every section has at least 3 rows |
| Carry capacity: 3 + 3 + 2 = 8 | Correct |
| Twelve achievements listed | Correct |
| Final gate: at least 8 unfinished available rows remain | Correct: 400 − 68 = 332 rows are available outside Z10 and the gate needs 250, leaving 82 |
| Seed keystone table: 12 rows covering 4 minor abilities, 5 spell unlocks, 2 level-ups, 1 utility | Correct |
| Minimum keystones: 4 + 5 + (5 × 3) = 24 | Correct |
| "About 30–35" keystones | **Inconsistent**; resolved by D7: exactly 26 (fix 3) |
| Pacing targets against the seed keystone table | **Inconsistent**; resolved by D7 and the Python solver (fix 2) |

**A constraint the brief does not state.** With every series between 3 and 10 volumes, each group has a fixed "shortfall" from all-tens: 1,720 − 1,376 = 344 for the magic group and 2,280 − 1,696 = 584 for the society group. A 5-volume series spends 5 of that budget and a 3-volume series spends 7. So the magic group can hold at most 68 five-volume series or 49 three-volume series, and the society group at most 83 three-volume series. Every other series must then be close to 10 volumes. The generator must enforce this, and it limits how many "quick" rows exist for early pacing.

### 4.2 Inconsistencies and gaps

Later sections refer to the rows of this table as "fix 1", "fix 2" and so on.

| # | Problem | Proposed fix |
|---|---|---|
| 1 | **Exit door against "You are Fired!".** Section 2.9 item 8 and the M7 acceptance said the door opens only at 400/400 valid rows. The achievement needs the player to leave with all 3,072 books shelved and zero valid rows. | **Resolved by D6.** The door opens when all 3,072 books are shelved; if any row is invalid the player confirms. Exit record `{validRows, shelvedBooks, elapsedSeconds, bUsedMajorMagic}`. Endings: perfect (400 valid), passing, fired (0 valid). You are Fired!: exit with 3,072 shelved and 0 valid. Grand Librarian: on reaching 400 valid. Efficiency: exit with 400 valid in under 3 hours. Anti-Magic: exit with 400 valid and no major magic. Special Stage (Overtime Avoider) unlocks on an exit with 400 valid. No double awards. |
| 2 | **Seed keystones fail the pacing targets.** A reward is claimable at the zone gate plus the rows in its bookcase, so the brief's seed put Insight, Assemble and Auto-Shelving too early. | **Resolved by D7.** Metric: median rows completed at the grant over at least 1,000 randomised playouts. Windows: Sort 5 to 15, Shelf Guide 20 to 45, Insight 37 to 62, Assemble 75 to 125, Auto-Shelving 150 to 250. Levers: keystone assignments and gate thresholds. Result: 5, 23, 50, 86, 189 (`docs/solver/pacing.csv`). |
| 3 | **Keystone count.** The brief defines 24 spell and ability rewards and names two utilities: 26 keystones, about 31% of 85 bookcases. It then said "about 30–35 (35–40%)", which needs utilities it never defines. | **Resolved by D7:** exactly 26 (4 + 5 + 15 + 2). Every "30 to 35" and "35 to 40 percent" is corrected. Optional extra utilities can be added later as data. |
| 4 | **Level-up before unlock.** Nothing stops a player completing "Insight L2" in Z7 before "Insight L1" in Z3. | Each spell keystone grants one rank of its spell. The first one obtained unlocks the spell at level 1, whichever bookcase it is. Labels show the intended order only. |
| 5 | **Classic costs leave points unused.** Five levels at cost = level number is 70 to 75 points for all five spells; 400 rows give 400 points. The fan guide says players finish with spells under-levelled, so the original's costs are much higher. | Keep the brief's default as instructed, log it in `docs/ASSUMPTIONS.md` as known to be too cheap, and tune in M5. |
| 6 | **Missing defaults.** Sort and Shelf Guide have no numeric unlock in Section 2.6 or 2.9. | Sort at 3 rows, Shelf Guide at 25 rows (Classic). Logged as assumptions. |
| 7 | **Stray books flood the Foyer.** At the start only Z1 is open. A quarter of the roughly 2,784 books that belong to locked zones is about 696 strays, on top of Z1's own 288 or so. | A stray may sit only in Z1 or in a zone whose row threshold is lower than its home zone's. Cap strays in Z1 (default 150); the rest are sealed in earlier zones and appear when those open. |
| 8 | **Read-only verifier.** The verifier must run builds, tests and a PIE check, but Cursor's read-only mode blocks state-changing shell commands. It must also differ in model from the implementer. | **Resolved by D5.** `readonly: false`; the prompt and orchestration rule 6 forbid changing tracked files; it may write only `Intermediate/`, `Saved/` and `docs/verification/`; it checks `git status --porcelain` after a run. A test in `Tools/tests/test_cursor_config.py` guards the wording. |
| 9 | **`docs/AGENTS.md`.** The brief stores the model log there; Cursor treats any `AGENTS.md` in a subfolder as instructions for that folder. | **Owner chose `docs/AGENTS.md` (D5).** The file starts with docs-folder instructions, then the roster (default D-DOCS-AGENTS; rename to `docs/AGENT_MODELS.md` if it causes trouble). |
| 10 | **Clean-room rule against the spec.** Section 0 forbids copying the original's text and name. Sections 2 and 3 reuse its achievement names, key names, spell names, 31 section names and the premise. | Original names stay as internal ids and in parity tests only. All player-facing text is original; `Tools/tests/test_originality.py` scans generated data against `Tools/tests/original_names.txt`. The project folder keeps the name `Librarian` for now (default D-REPO). |
| 11 | **"Every major zone pair must have at least 2 independent routes"** is undefined for 45 zone pairs. | Read it as: with every gate open, removing any one connector still leaves all zones mutually reachable. The solver checks this, and counts at least 3 one-way shortcuts that open from the far side. |
| 12 | **Waystones** "activate on first visit" but the "Waystone network" is a keystone reward in Z3. | A waystone registers when its zone opens. Travelling between waystones needs the Waystone network reward. |
| 13 | **Sprint-gated zone (Z9)** could be read as a timed crossing, which would break the "no timed input" accessibility commitment. | The gate tests ownership of Sprint and the row count only. No connector depends on timing. |
| 14 | **Expanded maximum level is 4, Classic is 5.** | Level curves are per variant, so level 4 in Expanded is full strength. |

Items 1 to 4 and 7 change data and rules, not code structure, and stand as defaults unless the user objects when approving this plan.

## 5. Architecture (brief Section 4)

### 5.1 Engine, toolchain and editor

| Item | Choice | Basis |
|---|---|---|
| Engine | UE 5.8.x only (D1), newest hotfix (5.8.4 is the newest listed). Not 5.9 Preview. The owner's `.uproject` points at a GUID-registered build, so the actual version must be printed and confirmed (`docs/HUMAN_TODO.md`). | E1–E3 |
| Compiler | Visual Studio 2026 18.x with the MSVC 14.50 toolset installed as an individual component, Windows SDK 10.0.26100, .NET 10. VS 2022 17.14 with MSVC 14.44 is the fallback. Do not let 14.51 become the only toolset. | E5, E6 |
| Language split | Systems in C++. Blueprints only as thin `BP_` subclasses that assign meshes, materials and effects. UI in UMG with C++ view-models. | Brief 4.1 |
| Code editor | Cursor with clangd only (D4). `Tools/gen_compile_commands.ps1` writes `compile_commands.json` once `GenerateClangDatabase` is confirmed (E24). | E24, C10 |
| Debugging | Visual Studio or Rider. | C11 |
| Live Coding | Used for function-body edits. Policy: after a header or reflection change, close the editor and do a full build. | E25 |
| Editor control | Epic's Unreal MCP plugin, used only by a local Cursor session on the PC. In 5.8 Auto Start Server is off by default and must be turned on by hand (E10). Everything the editor produces must be reproducible from files in Git. | E7–E13 |
| Source control | Git with LFS, conventional commits. Lore and Perforce are not used. | E27 |
| Platform | Windows 64-bit, DirectX 12, Shader Model 6. | Brief 4.1 |

Plugins in the `.uproject` (written, UNVERIFIED): Enhanced Input, Niagara, MetaSound, Python Editor Script Plugin, Editor Scripting Utilities and Geometry Script (editor only), and Unreal MCP plus All Toolsets (optional, editor only). Common UI is left until M6. Online Subsystem Steam is not in the `.uproject`; the environment variable `SHELFWRIGHT_WITH_STEAM=1` enables it for a build. Each plugin is confirmed in the Plugins window on the PC and recorded in `docs/ENGINE_NOTES.md`.

### 5.2 Modules

- `Shelfwright` (runtime): all gameplay.
- `ShelfwrightEditor` (editor): data import, validators, level-build tools, commandlets. No gameplay logic.

Naming follows the brief: `SM_ SK_ M_ MI_ MF_ T_ BP_ WBP_ DA_ DT_ NS_ MS_ SC_ IA_ IMC_ L_` plus PascalCase.

### 5.3 Runtime classes

| Area | Classes | Responsibility |
|---|---|---|
| Framework | `AShelfwrightGameMode`, `AShelfwrightPlayerController`, `AShelfwrightCharacter` | First-person character. Sprint and jump heights come from data and from owned abilities. |
| Carrying | `UHandStackComponent`, `UInteractionComponent`, `UThrowComponent` | Ordered hand stack with capacity and rearranging; trace and prompt; throwing. |
| Books | `ABook`, `FBookId {SeriesId, Volume}`, book store subsystem (5.4) | State is Loose, Held, Shelved or Staged. |
| Shelving | `AShelfRow`, `ABookcase`, `ASectionPlaque` | Slots, validation, row marker, placement hints, bookcase completion, section plaque. |
| World | `UZoneGraphAsset`, `AZone`, `AZoneGate`, `AConnector` with subclasses Stairs, Ladder, Ledge, Lift, Chute, Waystone, SecretDoor; `AKeystoneChest`, `ABookTrolley`, `ARecallStone`, `ADoorExit`, `AStairMap` | Zone graph actors placed from data. |
| Classic only | `AKeyPickup`, `AKeyChest` | Hidden keys and chests. |
| State | `ULibraryStateSubsystem` (world) | Valid rows, shelved books, bookcase and section state; raises `OnRowValid`, `OnBookcaseComplete`. |
| Progression | `UProgressionSubsystem`, `UUnlockSubsystem`, `URewardSubsystem`, `UUnlockCondition` with subclasses | Abilities, spells, points; gate evaluation; one-time reward grants. |
| Spells | `USpellBase` with Sort, ShelfGuide, Insight, Assemble, AutoShelving, Ultimate; `DA_Spell_*` data assets | Cooldowns and level curves from data. The cast entry point sets `bUsedMajorMagic`. |
| Services | `USaveSubsystem` (game instance), `UAchievementSubsystem`, `UEvaluationSubsystem`, `UBookCatalogSubsystem`, `UCatalogueSubsystem` | Saves; achievements behind a backend interface (local, Steam); Principal's grade; dataset lookups; the player-facing Catalogue. |
| Config | `UDeveloperSettings` subclass | Default variant, unlock mode, upgrade source mode. |

Event flow for one placement:

```
book placed -> AShelfRow revalidates -> ULibraryStateSubsystem
   -> OnRowValid -> bookcase check -> OnBookcaseComplete
        -> URewardSubsystem grants the mapped reward once
        -> UUnlockSubsystem re-evaluates gates -> zone ceremony
   -> counters, evaluation, achievements, audio mix, autosave
```

Row validation is a pure function, unit-tested, and the same in both variants:

```
valid(row) := every slot is filled
           && the books in slot order equal the ordered concatenation,
              over row.ExpectedSeriesIds, of volumes 1..N of each series
```

With the default of one series per row this reduces to the brief's rule: `slot[i].series == expected && slot[i].volume == i + 1`. Validation reads slot order, so filling a row in reverse is allowed.

Rules that follow from the brief's "permanent once granted" default: an opened zone stays open, a granted reward stays granted, and a Classic skill point is paid once per row, the first time that row becomes valid. The on-screen counters show the current number of valid rows.

### 5.4 The 3,072 books (decided by the M0b spike)

The hypothesis to test, not a decision:

| Book state | Representation | Physics |
|---|---|---|
| Shelved | An instance in an instanced static mesh owned by the bookcase, with per-instance data for cover, emblem and title index | None |
| Loose and far from the player | An instance in a per-zone instanced mesh at a fixed transform | None |
| Loose and near the player | A pooled `ABook` actor with a physics body | Simulating, asleep when at rest |
| Held | Attached to the hand stack | None |

One subsystem owns a flat array of 3,072 book records (state, row and slot or transform, zone). Books swap between representations at an activation radius with hysteresis. Budget: fewer than about 300 awake bodies. Spells query the array, never physics, so Insight and Assemble work on far books.

The spike must answer, with measurements on the PC:

1. Does the swap hold 60 fps at 1080p on the target GPU with all books scattered, while walking, picking up and throwing?
2. How do stacked far books behave when a book under them is picked up?
3. Do custom-depth outlines work on instanced and Nanite book meshes (E21)?
4. How many shadow-casting lights does a zone afford in the Standard tier without MegaLights (5.5)? This is also an M0c question.

**Titles.** The brief asks for all 3,072 titles pre-rendered into atlases. Sizes, uncompressed pixel counts: a 256×64 spine label per book is 50 million pixels, which fits one 8192×8192 atlas. A 512×256 cover per book is 403 million pixels, six such atlases. An alternative to measure in M3: render the 400 series titles (52 million pixels of covers, 13 million of spines) and draw the volume numeral from a small digit atlas using per-instance data. That is about one seventh of the texture memory for the same legibility. It deviates from the brief's wording and needs approval at M3.

### 5.5 Rendering tiers (D2)

The brief's baseline (Nanite, Lumen, MegaLights, Virtual Shadow Maps) cannot run on its own target GPU (E17, E19). Decision D2 sets new tiers. All frame rates are targets to measure in M0c, none is a result.

| Tier | Hardware | Global illumination | Local lights and shadows | Notes |
|---|---|---|---|---|
| Standard (baseline, 60 fps target measured here) | RTX 2060 / RX 6600 class | Lumen Lite (Beta, 5.8) | Nanite, Virtual Shadow Maps; no MegaLights; no global hardware ray tracing | Authored first; every zone must work here |
| High (optional) | Stronger than Standard | Lumen | Adds MegaLights | An enhancement; nothing depends on it |
| Compat | GTX 1080 / RX 5700 XT class | Decided after the M0c spike: Lumen Lite if it holds, otherwise baked-look lighting with fewer real lights | Fewer shadow-casting lights | Not promised until measured |

**Candle rule.** A candle, lamp or chandelier flame is an emissive mesh plus a Niagara flame. Only a small budget of them per view is also a real light, and those are the ones near the player. The budget is a number from M0c, stored in a scalability setting, never hand-tuned per zone. Without MegaLights, many shadow-casting lights are not affordable, so mood comes from emissive materials, Lumen Lite bounce, light shafts and exposure.

`Config/DefaultEngine.ini` sets `r.RayTracing=False` and `r.RayTracing.RayTracingProxies.ProjectEnabled=False` for Standard (needs an editor restart, UNVERIFIED). Substrate is left as the owner set it until M0c measures it (default D-SUBST). A first-launch preset picker and Render Scale are part of M6.

### 5.6 Save format

Per slot: version number, variant and mode flags (fixed at slot creation), playtime, abilities, spell ranks and points, run flags (`bUsedMajorMagic` and others), opened zones, completed bookcases, granted rewards, activated waystones, discovered series, curiosities, counters, and one compact record per book (state, then row and slot or a quantised transform). At 3,072 books this is well under 1 MB. Autosave runs after each completed row, asynchronously. Each older version is migrated by explicit code and covered by a test.

### 5.7 Data pipeline

`/Data` is the source of truth. A seeded generator in `/Tools` writes it; an editor tool imports it into DataTables and data assets.

| File | Contents |
|---|---|
| `sections.json`, `series.json`, `books.json` (derived), `rows.json` | 31 sections, 400 series, 3,072 books, 400 rows |
| `zones.json`, `connectors.json`, `gates.json`, `bookcases.json`, `rewards.json`, `layout_graph.json` | The Expanded design |
| `spells.json`, `keys.json`, `evaluation.json`, `achievements.json`, `catalogue_blurbs.json` | Tunable rules and text |

Generated files are committed, and a test checks that regenerating with the same seed reproduces them byte for byte. The validator and the solver are plain Python over these files, so cloud agents and the PC run the same checks.

**Where the checks live.** The brief calls the validator and the solver editor commandlets. The plan keeps one solver, in Python, with two inputs: the generated data, and a graph that an editor commandlet exports from the placed level. The commandlet is a thin exporter, and it also re-checks the counts on the imported assets. This keeps a single implementation, lets cloud agents run the solver on every data change, and avoids depending on the editor's embedded Python, which Epic marks Experimental (E22).

**Mods.** JSON book packs and layout packs load from `Mods/` at start-up and pass through the same schema and count checks, reimplemented in C++ for runtime.

## 6. Expanded design (brief Section 3)

Two variants ship from one codebase, chosen per save slot at creation and fixed afterwards: `Classic` (Section 2 as written) and `Expanded` (default). Settings: `UnlockMode` (Gated, OpenAll) and `UpgradeSourceMode` (BookcaseBound, ClassicKeysAndPoints, Hybrid).

### 6.1 Zone graph

Hierarchy: a zone holds sections, a section holds bookcases of 3–6 rows, a bookcase holds rows. Player-facing codes look like `1M-03`; internal ids look like `Z2-1M-B03-R2`.

| Zone | Level | Sections | Rows | Gate (v2, tuned by the solver; brief's value in brackets) |
|---|---|---|---|---|
| Z1 Foyer & Reading Room | 0 | 1A, 1K, 1L | 36 | Open |
| Z2 East Elemental Wing | 0/+1 | 1M, 1N, 1G | 40 | 55 rows (was 20) |
| Z3 West Mind & Shadow Wing | 0/+1 | 1I, 1H, 1F | 36 | 20 rows (was 30) |
| Z4 Undercroft | −1 | 1C, 1E | 26 | Sanctum Case complete and 120 rows (was 45) |
| Z5 North Tower | +1 to +3 | 1B, 1D, 1J | 34 | High jump owned and 135 rows (was 60) |
| Z6 Mezzanine Gallery | +1 | 2C, 2D, 2E | 40 | 110 rows (was 50) |
| Z7 Scholars' Hall | +2 | 2F, 2G, 2H, 2K | 48 | 130 rows (was 90) |
| Z8 Humanities Gallery | +2 | 2I, 2J, 2L, 2M | 48 | 150 rows (was 130) |
| Z9 Martial Annex | 0 | 2A, 2B | 24 | Sprint owned and 100 rows |
| Z10 Deep Archive & Observatory | +2/+3 | 2N, 2O, 2P, 2Q | 68 | 250 rows and 10 keystone bookcases |

Opening order by threshold in v2 is Z3, Z2, Z9, Z6, Z4, Z7, Z5, Z8, Z10. The solver also adds five extra two-way connectors (among them C17 Z2 to Z9 and C20 Z5 to Z10) so that no single connector disconnects the graph (fix 11); the full list is `Data/connectors.json`.

Illustrative connector seed, to be tuned by the solver. Each connector is data. A connector works only when the zones at both ends are open; "gate" in the last column marks the entrance where a zone's ward stands, and any other entry is an extra requirement.

| From | To | Connector | Requirement |
|---|---|---|---|
| Z1 | Z2 | East arch | Z2 gate |
| Z2 | Z1 | Balcony door, one-way shortcut opened from the Z2 side | None |
| Z1 | Z3 | West arch | Z3 gate |
| Z1 | Z4 | Crypt stairs under the rotunda | Z4 gate |
| Z1 | Z4 | Dumbwaiter lift | Carry limit applies |
| Z4 | Z3 | Secret passage, opens when a named Z4 bookcase is complete | Bookcase complete |
| Z1 | Z6 | Grand stairs | Z6 gate |
| Z2 | Z6 | Ladder from the east wing's upper level | None |
| Z3 | Z6 | Door from the west wing's upper level | None |
| Z6 | Z5 | Tower door | Z5 gate |
| Z2 | Z5 | Ledge into the tower base | High jump |
| Z5 | Z5 | Spiral stairs, +1 to +3 | None |
| Z6 | Z7 | Stairs to the Upper Gallery | Z7 gate |
| Z6 | Z8 | Stairs | Z8 gate |
| Z7 | Z8 | Gallery bridge | None |
| Z1 | Z9 | Courtyard door | Z9 gate |
| Z9 | Z3 | Side door, one-way shortcut opened from the Z9 side | None |
| Z8 | Z10 | Archive door | Z10 gate |
| Z10 | Z5 | Observatory stair, one-way shortcut opened from the Z10 side | None |
| Z5, Z7, Z10 | Z1 | Book chutes to the Foyer return table, one-way, books only | None |
| All zones | All zones | Waystones | Waystone network reward |

With all gates open, every zone in this seed has at least two connectors to the rest, and three one-way shortcuts open from the far side.

Each zone has its own silhouette, palette, lighting mood, ambience preset and one hand-authored set piece; the rest comes from the modular kit and the layout tool. Diegetic maps in the Foyer update as zones open and show locked zones as silhouettes with their requirement.

### 6.2 Gates

- `UUnlockCondition` is an instanced, data-authored object: `RowsCompletedTotal(n)`, `RowsCompletedInSection(code, n)`, `SectionComplete(code)`, `BookcaseComplete(id)`, `ZoneCompletePct(zone, p)`, `AbilityOwned(id)`, combined with And, Or and Not.
- `AZoneGate` is a visible ward that shows its progress, for example "Seal of the East Wing: 14 / 20 rows". Opening plays a ceremony: the ward dissolves, lights come on, a music sting plays, the waystone registers, the Foyer map updates.
- `UUnlockSubsystem` evaluates gates on `OnRowValid`, `OnBookcaseComplete` and `OnAbilityGranted`. Opened state is saved and never reverts.
- Book spawn policy: about 25% of the books of a locked zone start as strays elsewhere, under the host rule in fix 7; the rest are sealed in their home zone. Shelves in a locked zone cannot be filled, and its rows never count as available.
- A ward also stops thrown books. A book that ends up inside a locked zone is returned to the nearest return table.
- Gates form a directed acyclic graph and must never soft-lock, which the solver proves.

### 6.3 Keystone bookcases

A keystone bookcase is a normal bookcase with a reward. Completing all its rows opens the adjacent Sigil Chest and grants the reward once, with a short ceremony. Each upgrade has exactly one source. Keystones show a sigil for their reward type; the Foyer map shows them once their zone is discovered.

Rewards: 4 minor abilities, 5 spell unlocks, 15 spell ranks (three per spell after the unlock), and 2 utilities: exactly 26 (D7, about 31% of 85 bookcases). Ranks above 1 stay sealed until the previous rank of that spell is owned, so each upgrade has one source and order does not matter. The generator places keystones under two rules: every zone has at least one, and ranks of one spell are spread across zones.

Seed mapping (v2, tuned by the solver; the keystone bookcase is the first bookcase of the named section unless stated):

| Zone | Keystones (section, reward) |
|---|---|
| Z1 | 1A Primer Case: Sort unlock (starter bookcase, 5 rows); 1K Apothecary Case: Shelf Guide unlock; 1L Sanctum Case: high jump (also part of the Z4 gate) |
| Z2 | 1N Alchemist's Bench Case: sprint; 1G Artificer's Case: carry +3; 1M Elemental Tome Case: Assemble unlock |
| Z3 | 1I Mirror Case: Insight unlock; 1H Shadow Case: Waystone network |
| Z4 | 1C Ledger of Wards Case: Shelf Guide rank 2; 1E Ossuary Case: Insight rank 2 |
| Z5 | 1B Constellation Case: carry +2; 1J Conjurer's Case: Sort rank 3 |
| Z6 | 2D Numerals Case: Book Trolley; 2C Household Hex Case: Auto-Shelving unlock |
| Z7 | 2G Ledger Case: Sort rank 2; 2K Tribunal Case: Insight rank 3; 2H Survey Case: Sort rank 4 |
| Z8 | 2J Lyceum Case: Shelf Guide rank 3; 2I Reflection Case: Assemble rank 2; 2L Courtship Case: Shelf Guide rank 4 |
| Z9 | 2A Armoury Case: Assemble rank 3; 2B Quiver Case: Auto-Shelving rank 2 |
| Z10 | 2N Annals Case: Insight rank 4; 2O Outworld Case: Assemble rank 4; 2P Delver's Case: Auto-Shelving rank 3; 2Q Polyglot Case: Auto-Shelving rank 4 |

The first rank obtained of a spell unlocks it. ⚠ Deviation from the owner's starting direction: Assemble is in Z2 and Auto-Shelving in Z6 rather than Z7 and Z8, because the solver's random bookcase order dilutes later zones (`docs/DECISIONS.md`, D7).

In Expanded the hidden-key hunt becomes one optional curiosity per zone. Achievement conditions follow D6; Anti-Magic is judged by casting, not by owning spells. Optional Expanded-only achievements: Cartographer, Keystone Keeper, Curious.

### 6.4 Progression solver (D8: Python, built)

Implemented in `Tools/solver/` and run from `Tools/` with `python -m solver` (CI does the same). It reads `Data/*.json`, writes `docs/solver/pacing.csv` and exits non-zero when a check or a pacing window fails. The Unreal side adds only a thin consistency check later (an exporter of the placed level graph and a count comparison).

**Model.** Zones, connectors with requirements, gates, keystones, abilities, rows, and the zone each book starts in. Progress only adds: rows completed, zones opened, abilities gained. The reachable end state is therefore the same for every order of play and one fixed-point pass computes it. One-way connectors and thrown books are checked separately.

**Checks (all fail the build):**

1. All 400 rows are reachable, by a fixed-point pass plus randomised and adversarial play orders.
2. No deadlock: no keystone depends on an ability obtainable only from itself or later.
3. Every gate can be met using rows in zones already open, and at least 8 unfinished available rows remain before the final gate.
4. Every book can reach its home shelf; every place is connected to the Foyer; places a book can fall to are reachable or covered by the Recall Stone.
5. A full clear is possible with minor abilities only.
6. Structure: row sums, one source per upgrade, rewards name existing bookcases, the connector graph meets fix 11 (two-edge-connected, at least three one-way shortcuts).
7. Pacing against the D7 windows (median over 1,000 playouts; seed 1 gave 5, 23, 50, 86 and 189).

**Negative tests (`Tools/tests/test_negative.py`).** A gate cycle, an unreachable keystone, a row that needs a spell, plus an unsatisfiable gate, a duplicate upgrade source and a bridge connector each make the solver fail.

**Evidence.** On 28 Nov 2026 in the cloud VM: `python3 -m pytest` printed `45 passed in 14.01s`; `python3 -m solver` from `Tools/` exited 0 with all six checks passing. CI must reproduce this; its first run is listed in the pull request.

### 6.5 Other features

In scope for version 1 (Tier A): waystones, chutes and the dumbwaiter; the Book Trolley; the Catalogue with assist levels Off, Section, Section and bookcase; a placement ghost, one-step undo and "pick up whole row"; a one-to-two sentence original blurb per series in the inspect view; visible restoration per zone and a library cat in the Foyer; accessibility options (shape and colour markers, text scale, reduced motion, high-contrast outlines, hold or toggle, one-handed layout, subtitles) and a photo mode; JSON mod packs.

Hooks only (Tier B): New Game+ with a scatter seed, mischief events, daily challenge, leaderboards and speedrun tools, Steam Deck verification, extra wings. Co-op is not planned.

## 7. Content scope per zone

Effort is given as a size (S, M, L, XL) with what drives it, not as time. Bookcase counts are a split of 85 that keeps every zone between 3 and 6 rows per bookcase. Book counts assume the group averages (8.00 and 7.44 per row); the generator's real figures replace them in M1.

| Zone | Rows | Bookcases | Books | Set piece | Greybox | Art pass |
|---|---|---|---|---|---|---|
| Z1 Foyer | 36 | 8 | ~288 | Rotunda with crest, central table, scale, grand stairs, podium | M: start area, return table, maps, exit door, Recall Stone, most connectors | XL: the most seen space; needs the most unique props |
| Z2 East Wing | 40 | 8 | ~320 | Alchemist's bench hall | M: two levels, balcony shortcut, ladder, ledge | L |
| Z3 West Wing | 36 | 8 | ~288 | Hall of mirrors | M: two levels, secret-passage exit | L |
| Z4 Undercroft | 26 | 6 | ~208 | Crypt | M: stairs, dumbwaiter, secret passage | L: its own stone kit; dark space is the hardest case without MegaLights |
| Z5 North Tower | 34 | 7 | ~272 | Spiral stair | L: three levels, spiral, ledges, chute | L |
| Z6 Mezzanine | 40 | 9 | ~298 | Gallery overlooking the Foyer | M: the hub with the most connectors | M: mostly kit |
| Z7 Scholars' Hall | 48 | 10 | ~357 | Lecture dais | S–M | M |
| Z8 Humanities Gallery | 48 | 10 | ~357 | Reading alcoves | S–M | M |
| Z9 Martial Annex | 24 | 5 | ~179 | Courtyard crossing | M: the only exterior | L: sky, exterior set, unique props |
| Z10 Archive & Observatory | 68 | 14 | ~506 | Observatory dome | L: largest zone, two levels, final gate | XL |
| Total | 400 | 85 | 3,072 | | | |

Build order from the brief: Z1, Z2, Z4 and Z5, then the rest. Each zone is greybox-complete and solver-verified before its art pass. Greybox uses engine primitives and generated books and shelves, so no zone waits for assets. Placement of bookcases and rows is done by the layout tool from `layout_graph.json`, never by hand.

## 8. Assumptions (brief Section 2.9, plus those found while planning; the maintained list is `docs/ASSUMPTIONS.md`)

All are implemented as data and logged in `docs/ASSUMPTIONS.md` in M0.

| # | Topic | Default |
|---|---|---|
| 1 | Row to series mapping | One series per row; capacity equals the series' volume count. Modelled as `RowDef {RowId, Section, Capacity, ExpectedSeriesIds[]}`. |
| 2 | Volumes per series | Any distribution in [3, 10] that sums to 1,376 over 172 series and 1,696 over 228; seeded generator with asserts and the budget rule from 4.1. |
| 3 | Spell levels and costs | Classic: 5 levels, cost equals the level number, 1 point per row, hotkeys 1–5. Expanded: 4 ranks from keystones. |
| 4 | Principal's grade | S, A, B, C, D from weighted valid-row percentage, wrong placements and elapsed time. |
| 5 | Special Stage | A small scene with a pile of loose books and one ultimate button that validates it and grants the achievement. |
| 6 | Placement hints | Gold when series and slot are correct, faint red otherwise; setting on by default. |
| 7 | Movement and carrying | Base carry 3; throw force, interaction range, jump heights and sprint speed tuned in M2. |
| 8 | Exit door | D6: opens when all 3,072 books are shelved; confirmation if any row is invalid; endings perfect, passing, fired; completion only at 400/400. |
| 9 | Sort and Shelf Guide unlocks (Classic) | 3 rows and 25 rows. |
| 10 | Spell ranks in Expanded | One rank per keystone, order-independent (fix 4). |
| 11 | Stray hosting | Fix 7: threshold rule and a cap of 150 strays in Z1. |
| 12 | Keystone count | 26 (D7), about 31%. |
| 13 | Pacing measure | Median rows at grant over at least 1,000 randomised playouts, inside the D7 windows. |
| 14 | Row re-validation | Rewards, opened zones and paid skill points are permanent; counters show current valid rows. |
| 15 | Sort's effect | Sorts the held stack by series, as in the brief; fan sources differ (G5). |
| 16 | Recall Stone | Re-piles up to 20 unshelved, stuck or out-of-bounds books; does not move shelved books. |
| 17 | Key rebinding and gamepad | Full remapping and gamepad support, a deliberate improvement on the original. |

## 9. Asset acquisition (brief Section 5)

### 9.1 Policy

- Free only (D3). Allowed license tags: `own` (generated by us), `CC0`, and `Fab-Standard-Free` (local only). Read each license on the day of download.
- Every third-party asset gets a row in `docs/ASSETS.md` and `Tools/asset_manifest.json`: name, URL, author, license, price (0), version, download date, path in the project, modifications. The in-game Credits screen is generated from that file.
- Third-party assets live under `Content/ThirdParty/<Vendor>/` and are never edited in place.
- **Fab and Megascans assets are never committed while this repository is public** (A1, D3); `/Content/ThirdParty/Fab/` is git-ignored. Nothing paid is recommended, listed for approval or acquired; a need with no free option gets a procedural version or placeholder (`docs/ASSETS_TODO.md`).
- The game must stay fully playable with primitives and generated books and shelves. Assets never block a milestone.
- The owner may add free Fab items to their library and import them through the editor's Fab window; this is optional and needs their Epic login, which no agent uses.

### 9.2 Free sources and free Fab candidates (all price: Free)

| Source | URL | License tag | Committed? |
|---|---|---|---|
| Generated by us (Geometry Script, Blender Python, procedural materials, Niagara, MetaSounds) | n/a | own | yes |
| Poly Haven | https://polyhaven.com/license | CC0 | yes |
| Kenney | https://kenney.nl/support | CC0 | yes |
| Freesound, CC0 filter | https://freesound.org/help/faq/ | CC0 | yes |
| Quixel Megascans library on Fab | https://quixel.com/news/update-megascans-are-going-free-again | Fab-Standard-Free | no |
| Cigar Room Environment, Hane Studios (candidate) | https://www.fab.com/listings/4da78da6-44b3-4adf-8883-219fe17b44d4 | Fab-Standard-Free | no |
| Low-Poly Bookshelf, Piepsquek (candidate; glTF only) | https://www.fab.com/listings/4036b4b8-022a-468d-bb39-66632ee8ae56 | Fab-Standard-Free | no |

The two candidates showed "Free" on their pages on 28 Nov 2026 and are not downloaded. Details and caveats: `docs/ASSETS.md`.

### 9.3 Acquisition table

| Need | First source | Licence | Who acquires | Fallback | Priority |
|---|---|---|---|---|---|
| Book meshes (6–8 variants), spine and cover atlases, 400 series titles and blurbs, gameplay effects, audio logic, UI, room layout | Made for the project | Own work | Agents: Python and Geometry Script | None needed | 1 |
| Fonts for UI and titles | Kenney fonts | CC0 | Cloud, scripted | Engine default font | 1 |
| Wood, stone, plaster, leather, fabric and metal surfaces | Poly Haven through its API | CC0 (verified) | Cloud, scripted | Procedural materials; free Megascans surfaces locally | 2 |
| Window light and sky reference | Poly Haven HDRIs | CC0 (verified) | Cloud, scripted | Engine sky | 3 |
| Modular walls, floors, arches, stairs, railings | Generated with Geometry Script; Poly Haven models if any fit | own or CC0 | Agents | Greybox kit | 2 |
| Shelves and bookcases | Generated parametrically | Own work | Agents | None needed | 1 |
| Props: tables, chairs, ladders, chests, candles, chandeliers, vases, scale, globe, banners | Poly Haven models; otherwise procedural stand-ins; free Fab candidates locally | CC0, own, or Fab-Standard-Free (local only) | Cloud for Poly Haven and own | Primitive stand-ins | 3 |
| UI icons and controller glyphs | Kenney | CC0 (verified) | Cloud, scripted | Text labels | 3 |
| Sound effects and ambience | Kenney, Freesound (CC0 filter), OpenGameArt | CC0; licence checked per file | Cloud where scripting is allowed, otherwise human | MetaSounds-generated tones | 3 |
| Music | An original ambient bed generated in MetaSounds; otherwise CC0 | own or CC0 | Agents | Silence with ambience | 4 |

M0 produces `docs/ASSETS_TODO.md`: one row per needed asset with search keywords, acceptance criteria (licence, Nanite-ready or polygon count, PBR, 5.8 compatible, style fit) and priority.

## 10. Agent orchestration (brief Section 4.6)

### 10.1 Roster

| Subagent | Job | Intended model (brief) | Frontmatter now | Writes files |
|---|---|---|---|---|
| `design-reviewer` | Reviews plans and diffs against the spec at the end of each milestone and before risky designs | Claude Fable 5.2, high | `inherit`, `readonly: true` | No |
| `cpp-implementer` | C++, automation tests and Python tools from a precise task brief; never binary assets, never Unreal MCP | Claude Sonnet 5.5, high | `inherit`, `readonly: false` | Yes |
| `unreal-operator` | The only agent that uses Unreal MCP: greybox from `layout_graph.json`, materials, imports, PIE runs, screenshots; never C++ | Claude Sonnet 5.5, high | `inherit`, `readonly: false` | Assets, through the editor |
| `verifier` | Re-runs build, tests, solver and a PIE check after a task is claimed done | Claude Opus 5.5, medium | `inherit`, `readonly: false` | Only `Intermediate/`, `Saved/`, `docs/verification/` |
| `debugger` | Root cause for failures that survive two attempts, crashes, performance and toolchain errors | Claude Opus 5.5, high | `inherit`, `readonly: false` | Yes, minimal fixes |

D5: every agent uses `model: inherit`. The intended models are in `docs/AGENTS.md`, no model ID is invented, and the owner is asked for exact ID strings. The smoke test (PC) reads the model shown on each task card and records it in `docs/AGENTS.md`. No sixth subagent is added without a clear need.

### 10.2 Model per kind of work

| Work | Model | Note |
|---|---|---|
| Plan, architecture, solver design, the physics decision, milestone reviews | Claude Fable 5.2, high | Few calls. $8 / $40 per million tokens. |
| Day-to-day C++, data tools, tests | Claude Sonnet 5.5, high | $2 / $10. |
| Hard bugs, second failed attempt | Claude Opus 5.5, high | $4 / $20. |
| Independent verification | Claude Opus 5.5, medium | Must differ from the implementer's model (fix 8). |
| Codebase search | Cursor's built-in Explore | Leave at its default. |

The human picks the parent model in the model picker; an agent cannot change it. Each milestone summary starts with the model to select for the next phase. All three Claude models are billed as third-party usage and need a plan that allows them (C7).

### 10.3 Concurrency rules

1. **One editor driver.** Only `unreal-operator` or the main agent calls Unreal MCP, one call at a time.
2. **One builder at a time.** UnrealBuildTool and `Intermediate/` are not safe for concurrent builds in one checkout. Parallel subagents are allowed for read-only work and for Python, documents and test authoring. Concurrent C++ edits need separate Git worktrees, merged before anyone builds.
3. **Binary assets change only through the editor**, and are committed through LFS. Text-based agents never edit `.uasset` or `.umap` files.
4. **Brief every subagent fully**: goal, spec references, files it may touch, files it must not touch, acceptance criteria, report format. Subagents have no memory of the conversation.
5. **Escalation**: `cpp-implementer`, then after two failed attempts `debugger`, then `design-reviewer` or the parent on Fable.
6. **Independence**: the verifier should run on a different model from the implementer when the picker allows it. It is `readonly: false` only because builds and tests write to `Intermediate/` and `Saved/`; it must not modify any tracked file and may write only under `Intermediate/`, `Saved/` and `docs/verification/`. After a run it checks `git status --porcelain`, and any tracked change outside `docs/verification/` is reported as a failure, not fixed.
7. **Evidence, not claims**: every report lists the commands run and their results.
8. **Cloud agents never report a build, test or PIE result.** A cloud pull request lists its PC checks as open items with the exact commands to run.
9. **One branch per milestone.** Cloud and PC commits land on the same branch; the pull request merges only after the PC checks pass.

Rules 1–7 are the brief's; 8 and 9 follow from the cloud and PC split. `.cursor/rules/orchestration.mdc` restates all nine.

### 10.4 How PC-only steps get done

A cloud agent cannot reach the PC. The PC steps are run by a local Cursor session opened on the repository on the Windows machine, which also gives `unreal-operator` its Unreal MCP connection, or by the user running the scripts in `Tools/` (`build.ps1`, `test.ps1`, `package.ps1`). Logs and screenshots go under `docs/evidence/<milestone>/` or into the pull request. This is default D-PLAN-Q in `docs/DECISIONS.md`.

## 11. Milestones (brief Section 6)

Each milestone is one branch and one pull request. Each ends with a second-pass review of its own diff against Sections 2 and 3 of the brief.

**M0: Foundations.** Parent model: Sonnet 5.5; Fable for the closing review.
- Cloud (done, UNVERIFIED-COMPILE where C++): `.gitignore`/`.gitattributes` additions, `AGENTS.md`, six rules, five subagent files, `.clangd`, `docs/` records, `Tools/*.ps1`, `Source/` for both modules and both `Target.cs` files, `.uproject` modules and plugins, `Config` edits (D2), asset register and licence guard, Content skeleton.
- **PC status 29 Nov 2026: done and verified except the Cursor GUI items (`GenerateClientConfig Cursor`, subagent models); see `docs/evidence/m0/README.md` and `docs/ENGINE_NOTES.md`.** Original wording of the open item: confirm the engine version, install Visual Studio and MSVC 14.50, generate project files, build the editor target, open the editor, enable and start Unreal MCP, `GenerateClientConfig Cursor`, "list toolsets", package an empty map, subagent smoke test, resolve E11, E12, E14, E22 and E24 in `docs/ENGINE_NOTES.md`.
- Accept: Python tests pass in CI (Cloud). Clean build; editor opens; MCP answers "list toolsets"; an empty map packages; each subagent's actual model is recorded (PC).

**M0b: Risk spike.** Parent model: Fable for the decision, Sonnet for the prototype. **Status 29 Nov 2026: measured on a 5060 Ti; pooled swap adopted provisionally (D-SPIKE-B); decision with numbers in `docs/ENGINE_NOTES.md`; first-swap hitch fixed (2 groups per frame). Open: a 2060-class run and rendered outlines (M2).**
- Cloud: prototype source for the book store and representation swap; a measurement plan.
- PC: greybox hall with 3,072 books; measurements for each tier in 5.5.
- Accept (all PC): a recorded decision in `docs/ENGINE_NOTES.md` covering the four questions in 5.4; at least 60 fps at 1080p on the Standard tier with all books scattered while walking, picking up and throwing; fewer than about 300 awake bodies; no hitch on pickup.

**M0c: Lighting and hardware spike (D2).** Parent model: Fable for the decision, Sonnet for the test map. **Status 29 Nov 2026: lighting matrix measured on a 5060 Ti at 1080p; provisional light budget set (D-LIGHT-BUDGET). Results: `docs/spikes/M0_RESULTS.md`. Open: 2060 and GTX 1080 class runs, Substrate, MegaLights (needs ray tracing).**
- PC: one representative library room with Nanite shelves and books; Lumen Lite, Virtual Shadow Maps, the candle rule and Substrate on and off; measure `stat unit`, `stat gpu` and Unreal Insights on an RTX 2060 / RX 6600 class card (Standard) and on a GTX 1080 class card if available (Compat).
- Accept: recorded numbers and decisions in `docs/ENGINE_NOTES.md`: the real-light budget per view, whether Substrate stays, whether Lumen Lite holds 60 fps at 1080p on Standard, and the Compat approach (or a statement that Compat is dropped). High (MegaLights) is checked once on a capable card.

**M1: Data pipeline.** Parent model: Sonnet; Fable to review the solver design.
- Cloud (done and passing here): seeded Python generator, original titles for 400 series in 31 sections with the sorting traps, all files in 5.7, JSON schemas, validator, the Python solver with pacing and negative tests (D8), GitHub Actions workflow.
- PC (open): the import tool creates DataTables and data assets; the commandlet runs; a thin exporter writes the placed graph.
- Accept: CI green; pacing inside the D7 windows; the three required negative tests fail as intended; no duplicate titles; no text copied from the original; same seed reproduces the committed files byte for byte (Cloud). Import succeeds and row counts match (PC).

**M2: Vertical slice.** Parent model: Sonnet. **Status 29 Nov 2026: done on branch `m2-vertical-slice`; evidence in `docs/evidence/m2/`, verifier report in `docs/verification/`.**
- Cloud: source for character, hand stack, interaction, throwing, one `AShelfRow`, hints, marker, counters; unit tests for validation.
- PC: build, the 10-book starter row in a test map, PIE.
- Accept (PC): a row completed end to end with a screenshot; validation tests pass for ordered, reverse-filled, swapped-volume, split-series and wrong-section cases, plus the randomised permutation test.

**M3: Books at scale.** Parent model: Sonnet; Opus for performance problems. **Status 29 Nov 2026: done on branch `m3-books-at-scale`; evidence in `docs/evidence/m3/`.**
- Cloud: atlas builder and its tests; pooling and instancing source per the M0b decision.
- PC: all books in the level, material variation, inspect view, measurements.
- Accept (PC): 3,072 books exist and are readable up close; frame rate holds per M0b; save and load round-trips random mixed states.

**M4a: Greybox zone graph.** Parent model: Sonnet. **Status 29 Nov 2026: in progress on branch `m4a-greybox-zones`.**
- Cloud: zone, gate and connector source; layout tool source; `layout_graph.json`; solver on the data.
- PC: the layout tool places all 10 zones, every connector type, about 85 bookcases and 400 rows; the commandlet exports the placed graph.
- Accept: solver passes on the data (Cloud) and on the exported level graph (PC); every row reachable in PIE spot checks; gates open and persist across save and load (PC).

**M4b: Art pass per zone**, in the order Z1, Z2, Z4, Z5, then the rest. Parent model: Sonnet.
- Cloud: `ASSETS.md` upkeep, fetch scripts for CC0 sources.
- PC: asset import (CC0 only is committed), materials, lighting per 5.5 (Standard tier first; MegaLights only on the optional High tier), restoration effects, per-zone measurements.
- Accept (PC): each zone meets its frame budget on the target tier; collision and navigation are sane; the solver still passes on the re-exported level.

**M5: Progression.** Parent model: Sonnet; Fable to review gates and rewards. **Status 29 Nov 2026: implemented on branch `feat/m5-progression`, pending review.**
- Cloud: source and tests for upgrade modes, keystones, abilities, spells, unlock and reward subsystems, waystones, trolley, Catalogue, Recall Stone; pacing CSV.
- PC: ceremonies, spell UI, both variants in PIE.
- Accept: pacing within ±25% (Cloud). Each spell behaves as Section 2.6 says (Assemble never pulls shelved books, Auto-Shelving yields a valid row, Insight highlights loose same-series books); a keystone grants its reward exactly once; gates persist; tests cover cooldowns, gates and both variants (PC).

**M6: Game flow, UI, settings, saves.** Parent model: Sonnet. **Status 29 Nov 2026: implemented on branch `feat/m6-flow-ui`, pending review.**
- Cloud: source for menus, slots, settings, rebinding, String Tables (English complete; Simplified Chinese, Traditional Chinese and Japanese stubbed).
- PC: UMG layout, controller glyphs, first-launch preset picker.
- Accept (PC): save and load across versions; settings persist; rebinding and gamepad work.

**M7: Atmosphere and endgame.** Parent model: Sonnet. **Status 29 Nov 2026: implemented on branch `feat/m7-atmosphere-endgame`, stacked on unmerged `feat/m6-flow-ui`. M4b was not started.**
- PC-heavy: MetaSounds ambience and music scaled by completion, row chime, glow and dust effects, floor reveal, evaluation, exit door, endings (D6) and Special Stage.
- Accept (PC): audio parameters track progress; the door opens when all 3,072 books are shelved, asks for confirmation when any row is invalid, and the endings perfect, passing and fired follow D6 (the reference rules are `Tools/shelfwright/achievements.py`).

**M7b: Atmosphere assets.** **Status 29 Nov 2026: implemented on branch `feat/m7b-audio-vfx`, stacked on unmerged `feat/m8-achievements`.** Recorded during M8 so the M7 stand-ins were not forgotten. Do not build these inside M8; this milestone builds them.
- A real MetaSound graph driven by completion percentage, including the per-zone ambience presets (pitch and wet) already stored on each zone in `Data/evaluation.json`.
- Niagara effects: a blue glow on every valid row, dust motes, the floor reveal as books leave the floor, and per-zone restoration (dust and cobwebs fade, lights ignite).
- M7 shipped the same numbers as a generated PCM bed and one foyer light (D-M7-AUDIO, D-M7-VFX).

**M8: Achievements and stats.** Parent model: Sonnet. **Status 29 Nov 2026: implemented on branch `feat/m8-achievements`, stacked on unmerged `feat/m7-atmosphere-endgame`. M7b was recorded and not built.**
- Cloud: achievement logic with run flags (reference model and eight tests already exist in Python), local backend, Steam backend behind the interface, scripted scenarios.
- Accept (PC): automation covers all 12 conditions, including the four D6 scenarios (You are Fired!, Efficiency, Anti-Magic, Special Stage unlock), in both variants.

**M9: Optimisation, QA, packaging.** Parent model: Opus for profiling, Fable for the final review.
- Accept: licence audit of `docs/ASSETS.md` and Credits generation (Cloud). Profiling passes, scalability presets, the 2-hour soak, a shipping package, and every item in Section 12 (PC).

## 12. Test strategy (brief Section 8)

### 12.1 Automated

| Test | Runs on |
|---|---|
| Dataset counts: 31 sections (14 + 17), 400 series (172 + 228), 400 rows, 3,072 books (1,376 + 1,696), unique ids, volumes contiguous from 1, row capacity equals volume count | Cloud and PC |
| Generator determinism: same seed, same files | Cloud |
| Solver on generated data, with negative tests | Cloud |
| Solver on the graph exported from the placed level | PC |
| Row validation: the M2 cases and random permutations (valid only for the identity order) | PC |
| Unlock conditions: every type, with And, Or and Not; persistence across save and load; strays respect locked zones | PC |
| Keystones: one mapped reward, granted once; a row broken after completion does not revoke it | PC |
| Spells: gates, cooldowns, Assemble on loose books only, carry limit, Auto-Shelving result valid | PC |
| Save and load round trip from random mid-game states; version migration | PC |
| Achievements: scripted scenarios for all 12, including the mutually exclusive run flags | PC |
| Variant parity: core validation and achievement tests under Classic and Expanded | PC |
| Soak: a 2-hour scripted session that shelves every book; frame-time percentiles, memory growth | PC |

Tests that need no engine types (validation, unlock conditions, pacing) are also mirrored in Python where the logic lives in data, so a cloud agent catches rule errors before the PC builds. The C++ tests remain the authority.

### 12.2 Manual, in `docs/TEST_PLAN.md`

Fresh playthrough smoke test; every curiosity and Classic key reachable; every row reachable; a full gamepad run; all four languages load.

### 12.3 Per task

Build, run the relevant tests, run PIE and capture a screenshot or log excerpt, and summarise what was seen. A task with no PC evidence is reported as "written, not built".

### 12.4 Continuous integration

GitHub-hosted runners have no Unreal Engine. `.github/workflows/ci.yml` runs the Cloud column on every push: generate, `git diff --exit-code -- Data`, validate, solve from `Tools/`, `git diff --exit-code -- docs/solver/pacing.csv`, pytest. The PC column runs from `Tools/*.ps1` on the development machine. A self-hosted runner on that machine is possible later and is not planned for M0.

## 13. Risk register (brief Section 7, extended)

| # | Risk | Mitigation |
|---|---|---|
| 1 | 3,072 physics-active books | M0b spike; pooling and representation swap |
| 2 | Spine-title legibility against texture memory | Atlases, virtual textures, mip bias tuning, the per-series alternative in 5.4 |
| 3 | UE 5.8 and Visual Studio 2026 toolchain friction | Follow the 5.8 setup page; install MSVC 14.50 explicitly; prove the build first |
| 4 | Unreal MCP is experimental | Everything reproducible from files; no hard dependency on MCP |
| 5 | Free Fab items need the owner's Epic login | Optional; CC0, own and procedural assets cover everything; greybox fallback |
| 6 | Ambiguities in Section 2.9 | Data-driven defaults, logged |
| 7 | Steam integration | Compile-time flag; local achievements first |
| 8 | Soft-locks from gates, keystones and connectors | Solver on every data change; negative tests |
| 9 | Scope growth | Greybox first, zone by zone, layout tool, set pieces only by hand |
| 10 | Pacing drift | Pacing CSV with ±25% bands; tune by data |
| 11 | A skipped keystone makes a row unreachable | Solver check 2 |
| 12 | Parallel agents corrupt the checkout, overlap MCP calls or collide builds | Rules 1–3 in 10.3; worktrees |
| 13 | A subagent's model is silently replaced | D5: all `inherit`; smoke test records the actual model in `docs/AGENTS.md` |
| 14 | Cost from running the top model everywhere | Fable only for planning, reviews and escalations |
| 15 | MegaLights and hardware ray tracing are unavailable below RTX 2000 class; Lumen Lite may still be too slow on Compat | Standard tier authored first without them (D2); M0c measures; candle rule |
| 16 | Fab assets committed to a public repository breach the licence | D3: git-ignored path; `Tools/tests/test_asset_manifest.py` fails if a tracked file sits there or a manifest entry is not free |
| 17 | Git LFS quota (10 GiB storage and bandwidth on GitHub Free); the owner's template already uses about 134 MB | Keep source art small; avoid re-saving large assets; watch usage |
| 18 | Clean-room breach through reused names and text | Fix 10; original strings only; a test that scans String Tables for a list of the original's names |
| 19 | Code written in the cloud piles up unbuilt | Rule 8; small pull requests; PC checks before merge |
| 20 | UE 5.9 ships mid-project, or agents read 5.9 documentation by mistake | Pin 5.8.x; always open Epic docs with `?application_version=5.8`; stated in `AGENTS.md` |
| 21 | MSVC 14.51 or newer becomes the default toolset after a Visual Studio update | Keep 14.50 installed; record the toolset UnrealBuildTool selects in every build log |
| 22 | The verifier needs write access for builds | D5: `readonly: false`, forbidden to change tracked files, guarded by a test and a `git status` check |
| 23 | Books thrown or dropped into a locked or unreachable place | Wards block and return books; Recall Stone; solver check 4 |
| 24 | Stray books overload the Foyer | Fix 7 |
| 25 | Facts about the original come from fan guides | Marked in 3.4; everything tunable is data; parity tests are against the brief, not the live game |
| 26 | A project named Librarian may collide with the original game's save folder | ⚠ Name kept for now (D-REPO); back up `%LOCALAPPDATA%\Librarian` before packaged runs; rename command in `docs/HUMAN_TODO.md` |
| 27 | 5.8 unified Enhanced Input and Common UI input; older tutorials mislead | Read the 5.8 release notes and source before M6; record in `docs/ENGINE_NOTES.md` |
| 28 | The editor's embedded Python is marked Experimental | The solver and tools run on system Python (D8); the editor only exports data |

## 14. Decisions: resolved and still open

Resolved by the owner (D1 to D8) and by agent defaults (⚠): see `docs/DECISIONS.md`. The nine v1 questions now stand as follows.

| v1 question | Answer |
|---|---|
| 1 Starting point | Resolved: build on the repository as it is (the owner's `Librarian` project). |
| 2 Engine version | D1: 5.8.x; the GUID association must be confirmed on the PC. |
| 3 Compiler | ⚠ MSVC 14.50 with Visual Studio 2026 (the 5.8 page's recommended value). Confirm what is installed. |
| 4 Target hardware | D2: Standard RTX 2060 / RX 6600; Compat decided in M0c. Still open: which GPU is in the development PC. |
| 5 Repository visibility | D3: stays public; only own and CC0 assets are committed. |
| 6 Cursor plan and budget | Open: needs the owner (`docs/HUMAN_TODO.md`). |
| 7 Names | ⚠ Original wording for all player-facing text; original names stay internal. Repository rename: open (D-REPO). |
| 8 Asset budget | D3: free assets only; nothing paid, ever. |
| 9 Who runs PC steps | ⚠ A local Cursor session on the Windows PC, or the owner running `Tools/*.ps1`. |

The human's next steps, in order, are in `docs/HUMAN_TODO.md`.


