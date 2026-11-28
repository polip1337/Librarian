# Shelfwright: project plan (Step 1)

Status: **awaiting approval**. Nothing is scaffolded. This file is the only deliverable of Step 1 of the brief (the project prompt, Sections 0–9). Work on M0 starts only after the plan is approved and the decisions in [Section 14](#14-decisions-needed-before-m0) are made.

Written 28 Nov 2026 by a cloud agent that can change files in this repository and read public web pages. It had no Unreal Engine install, no engine source and no Windows machine. Every engine class, setting and command named below is therefore a design intent to confirm on the development PC, except where Section 3 marks a claim as verified against an official page.

## 1. How to read this plan

**Where work runs.** Each step and acceptance check carries one of two tags.

- **PC**: needs the user's Windows machine with Unreal Engine 5.8, Visual Studio and a GPU. This covers every build, editor session, Play-In-Editor (PIE) run, automation test, packaging run, performance measurement, Unreal MCP call, `.uasset`/`.umap` change, Fab download and Cursor subagent smoke test.
- **Cloud**: file-only work a cloud agent can do and check by itself: C++ source and config text (written but not compiled), Python tools and their tests, JSON data, the data validator, the progression solver on generated data, and documents.

A milestone is done only when both its Cloud checks and its PC checks have passed and the evidence is in the pull request. Code written in the cloud is "written, not built" until the PC has compiled it.

**Claim status.** Section 3 marks each engine, tooling, Cursor and licence claim from the brief as **Verified** (with a source id from Section 3.5), **Not verified**, or **Differs from brief**.

**Variants.** Section 3 of the brief (Expanded design) is the default product and overrides Section 2 where they conflict. Section 2 is the reference for the Classic variant and for parity tests.

### Findings that change the brief

1. **The repository holds no Unreal project.** It has one commit with a one-line `README.md`. M0 starts from an empty repository (Section 2).
2. **MegaLights cannot run on the target GPU.** MegaLights requires hardware ray tracing, which Epic documents for NVIDIA RTX 2000 / AMD RX 6000 and newer. The brief's 60 fps target is a GTX 1080 / RX 5700 XT. Lighting must be designed for a tier without MegaLights (Sections 3.1, 5.5).
3. **UE 5.8 is no longer the newest UE5 line.** Epic shipped UE 5.9 Preview 1 on 9 Nov 2026 and Preview 2 on 19 Nov 2026, with the full release planned for 2027. Epic's documentation now opens the 5.9 pages by default, and several Unreal MCP details in the brief come from the 5.9 page, not the 5.8 one. The plan stays on 5.8.x.
4. **The repository is public, and Fab assets may not be redistributed.** The Fab Standard License allows sharing assets with collaborators through a private repository only. Megascans and other Fab content cannot be committed here while the repository is public.
5. **All seven candidate Fab library kits cost money** ($6.99 to $24.99 on 28 Nov 2026). None is free.
6. **Microsoft's C/C++ extension does not run in Cursor.** Use clangd. The brief offered both.
7. **The brief contradicts itself in several places**: the exit door against the "You are Fired!" achievement, the seed keystone placement against its own pacing targets, the keystone count, the read-only verifier that must run builds, a `docs/AGENTS.md` file that Cursor would read as instructions, and the clean-room rule against reusing the original's names. Section 4 lists each with a proposed fix.

## 2. Where the repository is today, and how M0 gets to the target layout

Checked on 28 Nov 2026 (last at about 17:30, Europe/Warsaw time) against `github.com/polip1337/Librarian`:

| Item | State |
|---|---|
| Branches | `main` only |
| Commits | One: `c110fc9` "Initial commit", 28 Nov 2026 16:26 Europe/Warsaw |
| Files | `README.md` containing `# Librarian` |
| Unreal project, `Source/`, `Content/`, `Config/` | None |
| `.gitattributes`, Git LFS objects, `.gitignore` | None |
| Visibility | Public |

The assignment for this plan described the repository as already holding an Unreal project named Librarian tracked with Git LFS. That project is not on the remote. Either it was never pushed or it went to a different repository. Decision 1 in Section 14 asks which.

### Path A: start from the empty repository (recommended, and the brief's own M0)

| # | Step | Where |
|---|---|---|
| 1 | Add `.gitignore` and `.gitattributes` (Git LFS rules) **before any binary file is committed**. LFS rules cover `Content/**` binaries (`.uasset`, `.umap`) and source art (textures, audio, FBX). Small PNGs under `docs/` stay in plain Git. | Cloud |
| 2 | Add the text skeleton: `docs/` files, root `AGENTS.md`, `.cursor/rules/*.mdc`, `.cursor/agents/*.md`, `Tools/`, `Data/`, build and test scripts. Scripts are untested until step 6. | Cloud |
| 3 | Install UE 5.8.x from the Epic Games Launcher and Visual Studio with the toolset in Section 5.1. Run `git lfs install`. | PC |
| 4 | Create a Blank C++ project named `Shelfwright` with no starter content, in a temporary folder. Copy it into the repository root so `Shelfwright.uproject` sits at the top level. | PC |
| 5 | Add the `ShelfwrightEditor` module and the plugin list. The files can be written in the cloud; only the PC can compile them. | Cloud writes, PC builds |
| 6 | Confirm UnrealBuildTool builds the editor target, the editor opens, and an empty map packages. Record findings in `docs/ENGINE_NOTES.md`. | PC |
| 7 | Enable Unreal MCP and All Toolsets, generate the Cursor client config, connect, and run the subagent smoke test. | PC |

### Path B: an existing local "Librarian" Unreal project is pushed later

1. **Audit it before merging** (Cloud for the text files, PC for content): engine version in the `.uproject`, modules, enabled plugins, content size, where each asset came from and under what licence, and whether binaries were committed with or without LFS.
2. **Fix LFS first.** If binaries are already in plain Git history, converting them with `git lfs migrate import` rewrites history and needs a force-push. That is the user's call.
3. **Do not rename the project in place.** Create the fresh `Shelfwright` project from Path A and move wanted assets across with the editor's Migrate command into `Content/Shelfwright/` or `Content/ThirdParty/<Vendor>/`. Keep the old project reachable under a tag, off `main`.

The project must not keep the name `Librarian`, for two reasons. The brief's clean-room rule forbids the original's name. And a fan guide reports that the original game saves to `%LOCALAPPDATA%\Librarian\Saved\SaveGames` ([S35], not verified against an official source); an Unreal project with the same name would write to the same folder and could overwrite the user's real saves of the original game.

### Target layout (brief Section 4.2, with three additions)

```
/.cursor/rules/   /.cursor/agents/   /AGENTS.md
/docs/  PLAN, ASSUMPTIONS, ASSETS, ASSETS_TODO, ENGINE_NOTES, TEST_PLAN, AGENT_MODELS, evidence/
/Shelfwright.uproject   /Config/   /Source/Shelfwright/   /Source/ShelfwrightEditor/
/Content/Shelfwright/{Core,Player,Library,Books,Spells,UI,Audio,VFX,Maps,Data}
/Content/ThirdParty/<Vendor>/     third-party assets, never edited in place
/Tools/   Python: data generator, validator, solver, atlas builder, licence logger
/Data/    JSON and CSV, the source of truth
```

Additions: `.cursor/agents/` (Section 4.6 of the brief needs it but 4.2 omits it), `docs/ASSETS_TODO.md` (Section 5 of the brief), and `docs/AGENT_MODELS.md` in place of the brief's `docs/AGENTS.md` (fix 9 in Section 4.2).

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
| E12 | Project Settings > Agentic Workflows > Model Context Protocol > Instructions, stored in `DefaultGame.ini` | Not verified for 5.8 [S3] | This setting is on the 5.9 page only. If 5.8 lacks it, project conventions go in `AGENTS.md` and the rules files instead. |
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
| C3 | The IDs `claude-fable-5-2[effort=high]`, `claude-sonnet-5-5[effort=high]`, `claude-opus-5-5[effort=medium]` | Not verified [S17][S18] | Cursor's docs show `claude-opus-5[effort=high]` and `claude-opus-5-5-fast`, which makes `claude-opus-5-5` likely but does not confirm it. The cloud run that wrote this plan was offered subagent model names with the effort as a suffix (`claude-fable-5-2-high`, `claude-opus-5-5-medium`, `claude-sonnet-5-5-high`). Which form the frontmatter accepts is settled by the M0 smoke test. |
| C4 | Clean context, foreground or background, parallel, shared checkout unless isolated in a worktree, one level of nesting, MCP tools inherited | Verified [S17] | Exception: cloud subagents use the team's MCP servers, not the local session's. A cloud agent can never reach Unreal MCP on the PC. |
| C5 | Fallback when the admin blocks a model, the plan lacks it, or a legacy plan has Max Mode off | Verified [S17] | |
| C6 | Prices per million tokens: Fable 5.2 $8/$40, Opus 5.5 $4/$20, Sonnet 5.5 $2/$10, Haiku 5.5 $0.10/$0.50 | Verified [S18] | Haiku 5.5 bills at five times that rate above 100k input tokens. |
| C7 | Third-party models need a plan that allows them; Fable needs data-retention approval under Privacy Mode | Verified [S18] | Claude models are third-party: available on Premium and above, paid from prepaid credit; not on Plus or Free. |
| C8 | `readonly: true` suits the verifier | Differs from brief [S17] | Read-only means "no file edits, no state-changing shell commands". A build writes to `Binaries/` and `Intermediate/`. See fix 8 in Section 4.2. |
| C9 | Rules in `.cursor/rules/*.mdc` and a root `AGENTS.md` | Verified [S19] | Cursor also applies an `AGENTS.md` found in a subfolder to work in that folder. See fix 9 in Section 4.2. |
| C10 | Install Microsoft C/C++ and/or clangd in Cursor | Differs from brief [S20][S21] | Cursor staff: the Microsoft C/C++ extension "doesn't work in Cursor"; clangd is the working option. |
| C11 | Microsoft's `cppvsdbg` debugger does not run in Cursor | Verified [S21] | Debug in Visual Studio or Rider. |

### 3.3 Assets and licences

| # | Claim in the brief | Status | What the source says |
|---|---|---|---|
| A1 | Fab Standard License allows commercial use in any engine | Verified [S22] | It also forbids redistributing an asset on its own, and allows sharing with collaborators "via a private repository". |
| A2 | Megascans became free on Fab from 5 Nov 2026, with AI-training rights | Verified [S23] | Quixel's own post. The "about 23,000 assets" and "listings updated through 12 Nov" figures come from Quixel's announcement as quoted by the press; the Fab seller page did not show listings to an automated reader. Read each listing's licence at download time. |
| A3 | Poly Haven assets are CC0 | Verified [S24] | The site's terms forbid scraping. Its public API is free, needs a unique User-Agent, and asks for a Poly Haven credit when the live API is used [S25]. `Tools/fetch_assets.py` will use the API. |
| A4 | Kenney assets are CC0 | Verified [S26] | |
| A5 | Freesound: filter to CC0 | Verified [S27] | Freesound hosts CC0, CC-BY and CC-BY-NC sounds. Whether downloads can be scripted without a login is not verified. |
| A6 | OpenGameArt: licence per asset | Verified [S28] | |
| A7 | Cinzel, EB Garamond and IM Fell are under the SIL Open Font License | Verified [S29] | |
| A8 | Candidate Fab kits: price, licence tier and 5.8 compatibility unknown | Checked [Fab listing pages] | See the table in Section 9.2. All seven are paid. |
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

Epic documentation pages below were read in their 5.8 version at `https://dev.epicgames.com/documentation/en-us/unreal-engine/<page>?application_version=5.8`.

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
| S21 | https://github.com/microsoft/vscode-cpptools/issues/13142 |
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
| "About 30–35" keystones | **Inconsistent**: see fix 3 in 4.2 |
| Pacing targets against the seed keystone table | **Inconsistent**: see fix 2 in 4.2 |

**A constraint the brief does not state.** With every series between 3 and 10 volumes, each group has a fixed "shortfall" from all-tens: 1,720 − 1,376 = 344 for the magic group and 2,280 − 1,696 = 584 for the society group. A 5-volume series spends 5 of that budget and a 3-volume series spends 7. So the magic group can hold at most 68 five-volume series or 49 three-volume series, and the society group at most 83 three-volume series. Every other series must then be close to 10 volumes. The generator must enforce this, and it limits how many "quick" rows exist for early pacing.

### 4.2 Inconsistencies and gaps

Later sections refer to the rows of this table as "fix 1", "fix 2" and so on.

| # | Problem | Proposed fix |
|---|---|---|
| 1 | **Exit door against "You are Fired!".** Section 2.9 item 8 and the M7 acceptance say the door opens only at 400/400 valid rows. The achievement needs the player to leave with all 3,072 books shelved and zero valid rows. | The door opens when all 3,072 books are shelved. Leaving at 400/400 is the completion ending. Leaving with fewer valid rows is a "dismissal" ending with a failing grade that does not count as a clear; with zero valid rows it grants "You are Fired!". Completion achievements require 400/400. M7 acceptance becomes "the completion ending triggers only at 400/400". |
| 2 | **Seed keystones fail the pacing targets.** A reward can be claimed at (zone gate + rows in its bookcase). Insight in Z3 (gate 30): 33–36 rows, target 37.5–62.5. Assemble in Z6 (gate 50): 53–56, target 75–125. Auto-Shelving in Z7 (gate 90): 93–96, target 150–250. | Move the rewards, as data: raise the Z3 gate to 35 (Insight at 38–41); put Assemble L1 on a Z7 bookcase (93–96); put Auto-Shelving L1 on a Z8 bookcase and raise the Z8 gate from 130 to 150 (153–156). The solver reports two numbers per upgrade: the earliest possible and the median over seeded play orders. Both must sit inside the ±25% band. |
| 3 | **Keystone count.** The brief defines 24 spell and ability rewards and names two utilities (Waystone network, Book Trolley): 26 keystones, 31% of 85 bookcases. It then says "about 30–35 (35–40%)", which needs 6 to 11 utilities it never defines. | Default to 26. Four more optional utility keystones can be added as data if wanted: dumbwaiter service, chute network, Catalogue upgrade, Recall Stone capacity. |
| 4 | **Level-up before unlock.** Nothing stops a player completing "Insight L2" in Z7 before "Insight L1" in Z3. | Each spell keystone grants one rank of its spell. The first one obtained unlocks the spell at level 1, whichever bookcase it is. Labels show the intended order only. |
| 5 | **Classic costs leave points unused.** Five levels at cost = level number is 70 to 75 points for all five spells; 400 rows give 400 points. The fan guide says players finish with spells under-levelled, so the original's costs are much higher. | Keep the brief's default as instructed, log it in `docs/ASSUMPTIONS.md` as known to be too cheap, and tune in M5. |
| 6 | **Missing defaults.** Sort and Shelf Guide have no numeric unlock in Section 2.6 or 2.9. | Sort at 3 rows, Shelf Guide at 25 rows (Classic). Logged as assumptions. |
| 7 | **Stray books flood the Foyer.** At the start only Z1 is open. A quarter of the roughly 2,784 books that belong to locked zones is about 696 strays, on top of Z1's own 288 or so. | A stray may sit only in Z1 or in a zone whose row threshold is lower than its home zone's. Cap strays in Z1 (default 150); the rest are sealed in earlier zones and appear when those open. |
| 8 | **Read-only verifier.** The verifier must run the build, tests and a PIE check, but Cursor's read-only mode blocks state-changing shell commands. Also, if the parent implements on Opus 5.5 (allowed by the model table), the verifier on Opus 5.5 is no longer a different model, which rule 6 requires. | Test read-only behaviour in the M0 smoke test. If builds are blocked, the verifier loses `readonly` and is instead forbidden by its prompt and a rule from editing tracked files. If the parent runs on Opus, the verifier switches to another model. |
| 9 | **`docs/AGENTS.md`.** The brief stores the model smoke-test log there. Cursor treats any `AGENTS.md` in a subfolder as instructions for that folder. | Name the log `docs/AGENT_MODELS.md`. |
| 10 | **Clean-room rule against the spec.** Section 0 forbids copying the original's text and name. Sections 2 and 3 reuse its achievement names "exactly", its key names, spell names, 31 section names and the fairy-and-Principal premise. Classic also reproduces the two-floor arrangement. | Keep the original's terms as internal ids and in parity tests only. All player-facing text comes from String Tables with original Shelfwright wording. Classic matches the original's counts and rules, with its own room geometry. This is Decision 7. |
| 11 | **"Every major zone pair must have at least 2 independent routes"** is undefined for 45 zone pairs. | Read it as: with every gate open, removing any one connector still leaves all zones mutually reachable. The solver checks this, and counts at least 3 one-way shortcuts that open from the far side. |
| 12 | **Waystones** "activate on first visit" but the "Waystone network" is a keystone reward in Z3. | A waystone registers when its zone opens. Travelling between waystones needs the Waystone network reward. |
| 13 | **Sprint-gated zone (Z9)** could be read as a timed crossing, which would break the "no timed input" accessibility commitment. | The gate tests ownership of Sprint and the row count only. No connector depends on timing. |
| 14 | **Expanded maximum level is 4, Classic is 5.** | Level curves are per variant, so level 4 in Expanded is full strength. |

Items 1 to 4 and 7 change data and rules, not code structure, and stand as defaults unless the user objects when approving this plan.

## 5. Architecture (brief Section 4)

### 5.1 Engine, toolchain and editor

| Item | Choice | Basis |
|---|---|---|
| Engine | UE 5.8, newest hotfix (5.8.4 is the newest listed), installed from the Epic Games Launcher. Not 5.9 Preview. | E1–E3 |
| Compiler | Visual Studio 2026 18.x with the MSVC 14.50 toolset installed as an individual component, Windows SDK 10.0.26100, .NET 10. VS 2022 17.14 with MSVC 14.44 is the fallback. Do not let 14.51 become the only toolset. | E5, E6 |
| Language split | Systems in C++. Blueprints only as thin `BP_` subclasses that assign meshes, materials and effects. UI in UMG with C++ view-models. | Brief 4.1 |
| Code editor | Cursor, opened on the `.code-workspace` generated by the engine, with clangd. `compile_commands.json` comes from UnrealBuildTool once the exact command is confirmed. | E23, E24, C10 |
| Debugging | Visual Studio or Rider. | C11 |
| Live Coding | Used for function-body edits. Policy: after a header or reflection change, close the editor and do a full build. | E25 |
| Editor control | Epic's Unreal MCP plugin, used only by a local Cursor session on the PC. Turn Auto Start Server on by hand in 5.8. Everything the editor produces must be reproducible from files in Git. | E7–E13 |
| Source control | Git with LFS, conventional commits. Lore and Perforce are not used. | E27 |
| Platform | Windows 64-bit, DirectX 12, Shader Model 6. | Brief 4.1 |

Plugins to enable in M0, each confirmed in the Plugins window on the PC and recorded in `docs/ENGINE_NOTES.md`: Enhanced Input (already on by default), Common UI (optional), Niagara, MetaSounds, Geometry Script, Python Editor Script Plugin, Editor Scripting Utilities, Online Subsystem Steam (behind a build flag so the game runs without Steam), Unreal MCP and All Toolsets (editor only; exclusion from shipping to be confirmed, E14).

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
4. How many shadow-casting lights does a zone afford without MegaLights (5.5)?

**Titles.** The brief asks for all 3,072 titles pre-rendered into atlases. Sizes, uncompressed pixel counts: a 256×64 spine label per book is 50 million pixels, which fits one 8192×8192 atlas. A 512×256 cover per book is 403 million pixels, six such atlases. An alternative to measure in M3: render the 400 series titles (52 million pixels of covers, 13 million of spines) and draw the volume numeral from a small digit atlas using per-instance data. That is about one seventh of the texture memory for the same legibility. It deviates from the brief's wording and needs approval at M3.

### 5.5 Rendering tiers

The brief's baseline (Nanite, Lumen, MegaLights, Virtual Shadow Maps) cannot all run on its own target GPU (E17, E19). The plan authors lighting for the tier without ray tracing first, and treats ray-traced features as enhancements.

| Preset | Global illumination | Local lights | Runs on |
|---|---|---|---|
| Low | No Lumen; ambient and distance-field based | Few shadow-casting lights per view, the rest unshadowed | Minimum spec |
| Medium | Lumen Lite (Beta), if M0b shows it holds the frame rate on a GTX 1080 | As Low | Recommended spec (GTX 1080 class); **the 60 fps target is measured here** |
| High | Lumen, software ray tracing | Budgeted shadow casters | Stronger GPUs without ray tracing |
| Epic | Lumen with hardware ray tracing | MegaLights | RTX 2000 / RX 6000 and newer |

Every row is a proposal until `stat unit`, `stat gpu` and Unreal Insights numbers from M0b are in `docs/ENGINE_NOTES.md`. A first-launch preset picker and Render Scale are part of M6.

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

| Zone | Level | Sections | Rows | Gate (brief seed, with fix 2 applied in brackets) |
|---|---|---|---|---|
| Z1 Foyer & Reading Room | 0 | 1A, 1K, 1L | 36 | Open |
| Z2 East Elemental Wing | 0/+1 | 1M, 1N, 1G | 40 | 20 rows |
| Z3 West Mind & Shadow Wing | 0/+1 | 1I, 1H, 1F | 36 | 30 rows [35] |
| Z4 Undercroft | −1 | 1C, 1E | 26 | Sanctum Case complete and 45 rows |
| Z5 North Tower | +1 to +3 | 1B, 1D, 1J | 34 | High jump owned and 60 rows |
| Z6 Mezzanine Gallery | +1 | 2C, 2D, 2E | 40 | 50 rows |
| Z7 Scholars' Hall | +2 | 2F, 2G, 2H, 2K | 48 | 90 rows |
| Z8 Humanities Gallery | +2 | 2I, 2J, 2L, 2M | 48 | 130 rows [150] |
| Z9 Martial Annex | 0 | 2A, 2B | 24 | Sprint owned and 100 rows |
| Z10 Deep Archive & Observatory | +2/+3 | 2N, 2O, 2P, 2Q | 68 | 250 rows and 10 keystones |

Opening order by threshold is Z2, Z3, Z4, Z6, Z5, Z7, Z9, Z8, Z10, which differs from the zone numbers.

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

Rewards: 4 minor abilities, 5 spell unlocks, 15 spell ranks (three per spell after the unlock), and 2 utilities: 26 in total (fix 3). The generator places the rest under two rules: every zone has at least one keystone, and ranks of one spell are spread across zones.

Seed mapping from the brief, with fix 2 applied:

| Keystone bookcase | Zone | Reward |
|---|---|---|
| Bestiary Primer (1A, includes the 10-book starter row) | Z1 | Sprint |
| Apothecary Case (1K) | Z1 | Sort, rank 1 |
| Sanctum Case (1L) | Z1 | High jump; also part of the Z4 gate |
| Alchemist's Bench Case (1N) | Z2 | Shelf Guide, rank 1 |
| Artificer's Case (1G) | Z2 | Carry +3 |
| Elemental Tome Case (1M) | Z2 | Sort, rank 2 |
| Mirror Case (1I) | Z3 | Insight, rank 1 |
| Shadow Case (1H) | Z3 | Waystone network |
| Constellation Case (1B) | Z5 | Carry +2 |
| Numerals Case (2D) | Z6 | Shelf Guide, rank 2 (was Assemble rank 1) |
| Ledger Case (2G) | Z7 | Assemble, rank 1 (was Auto-Shelving rank 1) |
| Tribunal Case (2K) | Z7 | Insight, rank 2 |
| A bookcase in Z8, to be named | Z8 | Auto-Shelving, rank 1 |

In Expanded the hidden-key hunt becomes one optional curiosity per zone. Achievement conditions are unchanged; Anti-Magic Master is judged by casting, not by owning spells. Optional Expanded-only achievements: Cartographer, Keystone Keeper, Curious.

### 6.4 Progression solver

**Model.** Zones, connectors with requirements, gates, keystones, abilities, rows, and the zone each book starts in. Progress only ever adds: rows completed, zones opened, abilities gained. Because nothing a player does can remove an option, the set of things reachable in the end is the same for every order of play, and one fixed-point pass computes it. Two kinds of move can take something away, and the solver checks them separately: a one-way connector (a player or a book goes somewhere it cannot return from) and a thrown book.

**Checks, each of which fails the build:**

1. All 400 rows are reachable: the fixed-point pass, plus randomised and adversarial play orders (rush gates, avoid keystones, finish zones in reverse) as a test of the argument above.
2. No deadlock: in every state the play orders visit, at least one unfinished row is available that needs no unowned upgrade, and no keystone depends on an ability obtainable only from itself or later.
3. Every gate can be met using rows in zones already open, and at least 8 unfinished available rows remain before the final gate.
4. Every book can reach its home shelf with the abilities owned by then. No region traps the player: from every reachable place the Foyer can be reached. Any place a book can fall or be thrown is either reachable or covered by the Recall Stone.
5. A full clear is possible with minor abilities only.
6. Structure: bookcase rows sum to section rows, zone rows sum to 400, each reward names an existing bookcase, each upgrade has one source, the connector graph meets fix 11.
7. Pacing: a CSV of rows completed when each upgrade and zone becomes available, earliest and median, checked against the ±25% bands.

**Negative tests.** Deliberately broken data (a gate cycle, an unreachable keystone, a row that needs a spell) must make the solver fail.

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

## 8. Assumptions (brief Section 2.9, plus those found while planning)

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
| 8 | Exit door | Per fix 1: opens when all books are shelved; completion only at 400/400. |
| 9 | Sort and Shelf Guide unlocks (Classic) | 3 rows and 25 rows. |
| 10 | Spell ranks in Expanded | One rank per keystone, order-independent (fix 4). |
| 11 | Stray hosting | Fix 7: threshold rule and a cap of 150 strays in Z1. |
| 12 | Keystone count | 26 (fix 3). |
| 13 | Pacing measure | Earliest and median, both within ±25% (fix 2). |
| 14 | Row re-validation | Rewards, opened zones and paid skill points are permanent; counters show current valid rows. |
| 15 | Sort's effect | Sorts the held stack by series, as in the brief; fan sources differ (G5). |
| 16 | Recall Stone | Re-piles up to 20 unshelved, stuck or out-of-bounds books; does not move shelved books. |
| 17 | Key rebinding and gamepad | Full remapping and gamepad support, a deliberate improvement on the original. |

## 9. Asset acquisition (brief Section 5)

### 9.1 Policy

- Prefer CC0, then the Fab Standard License and Epic content. Read each licence on the day of download.
- Every third-party asset gets a row in `docs/ASSETS.md`: name, URL, author, licence, version, download date, path in the project, modifications. The in-game Credits screen is generated from that file.
- Third-party assets live under `Content/ThirdParty/<Vendor>/` and are never edited in place.
- **Fab and Megascans assets are not committed while this repository is public** (A1). See Decision 5.
- The game must stay fully playable with primitives and generated books and shelves. Assets never block a milestone.
- The human adds Fab items to their library and imports them through the editor's Fab window. No agent can log in to Epic.

### 9.2 Candidate Fab library kits

Prices are from each listing's page on 28 Nov 2026, in US dollars before tax, and may be sale prices. The licence tier is chosen at purchase and was not readable without logging in.

| Kit | Seller | Price | Notes from the listing |
|---|---|---|---|
| Modular Library and Office (`a422f326…`) | JuliaArt | $24.99 | Unreal Engine format; engine versions not shown |
| The Scholar's Archive: Grand Library Kit (`e184061c…`) | Ultima Store | $6.99 | Unreal Engine format; Nanite; the listing declares it was generated with AI |
| Medieval Library Model Pack Tortilla (`3bca1615…`) | Insya | $7.49 | FBX, OBJ, glTF, Blender files; not an Unreal-native pack |
| Medieval Library Model Pack Mocha (`c390cb1b…`) | Insya | $7.49 | As above |
| Medieval Library Model Pack Rustic (`cb73ced9…`) | Insya | $7.49 | As above |
| Medieval Library Model Pack (Black) low-poly (`92ca1f27…`) | Insya | $7.49 | As above |
| Library furniture props 1900s (`d9a9b6dc…`) | BREAKUNT GAMES | $19.99 | States Unreal Engine 5 to 5.8; Nanite; 60 assets |

Default without approval of a purchase: use none of them.

### 9.3 Acquisition table

| Need | First source | Licence | Who acquires | Fallback | Priority |
|---|---|---|---|---|---|
| Book meshes (6–8 variants), spine and cover atlases, 400 series titles and blurbs, gameplay effects, audio logic, UI, room layout | Made for the project | Own work | Agents: Python and Geometry Script | None needed | 1 |
| Fonts for UI and titles | Google Fonts: Cinzel, EB Garamond, IM Fell | SIL OFL (verified) | Cloud, scripted | Engine default font | 1 |
| Wood, stone, plaster, leather, fabric and metal surfaces | Poly Haven through its API | CC0 (verified) | Cloud, scripted | Megascans; flat colours | 2 |
| Window light and sky reference | Poly Haven HDRIs | CC0 (verified) | Cloud, scripted | Engine sky | 3 |
| Modular walls, floors, arches, stairs, railings | Megascans on Fab; otherwise built from primitives and Geometry Script | Fab Standard (verified in summary) | Human, through Fab | Greybox kit | 2 |
| Shelves and bookcases | Generated parametrically | Own work | Agents | None needed | 1 |
| Props: tables, chairs, ladders, chests, candles, chandeliers, vases, scale, globe, banners | Poly Haven models, then free Fab listings | CC0 or Fab Standard | Cloud for Poly Haven; human for Fab | Primitive stand-ins | 3 |
| UI icons and controller glyphs | Kenney | CC0 (verified) | Cloud, scripted | Text labels | 3 |
| Sound effects and ambience | Kenney, Freesound (CC0 filter), OpenGameArt | CC0; licence checked per file | Cloud where scripting is allowed, otherwise human | MetaSounds-generated tones | 3 |
| Music | An original ambient bed generated in MetaSounds; otherwise CC0, or CC-BY with credit | Own work or CC0 / CC-BY | Agents or human | Silence with ambience | 4 |
| Paid library kits (9.2) | Fab | Fab Standard | Human, only if approved | Everything above | Optional |

M0 produces `docs/ASSETS_TODO.md`: one row per needed asset with search keywords, acceptance criteria (licence, Nanite-ready or polygon count, PBR, 5.8 compatible, style fit) and priority.

## 10. Agent orchestration (brief Section 4.6)

### 10.1 Roster

| Subagent | Job | Model in the brief | Writes files | Where it can run |
|---|---|---|---|---|
| `design-reviewer` | Reviews plans and diffs against the spec at the end of each milestone and before risky designs | Claude Fable 5.2, high | No (`readonly`) | Cloud or PC |
| `cpp-implementer` | C++, automation tests and Python tools from a precise task brief; never binary assets, never Unreal MCP | Claude Sonnet 5.5, high | Yes | Cloud to write; PC to build |
| `unreal-operator` | The only agent that uses Unreal MCP: greybox from `layout_graph.json`, materials, imports, PIE runs, screenshots; never C++ | Claude Sonnet 5.5, high | Assets, through the editor | PC only |
| `verifier` | Re-runs build, tests, solver and a PIE check after a task is claimed done | Claude Opus 5.5, medium | No (see fix 8) | PC for build and PIE; Cloud for the solver and Python tests |
| `debugger` | Root cause for failures that survive two attempts, crashes, performance and toolchain errors | Claude Opus 5.5, high | Yes, minimal fixes | PC |

The model IDs in the brief's frontmatter are not verified (C3). M0 smoke-tests each subagent with a trivial task, reads the model shown on its task card, and records intended against actual in `docs/AGENT_MODELS.md`. A model that is not honoured is set to `inherit` and noted. No sixth subagent is added without a clear need.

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
6. **Independence**: the verifier runs a different model from the implementer and does not edit tracked files.
7. **Evidence, not claims**: every report lists the commands run and their results.
8. **Cloud agents never report a build, test or PIE result.** A cloud pull request lists its PC checks as open items with the exact commands to run.
9. **One branch per milestone.** Cloud and PC commits land on the same branch; the pull request merges only after the PC checks pass.

Rules 1–7 are the brief's; 8 and 9 follow from the cloud and PC split. `.cursor/rules/orchestration.mdc` restates all nine.

### 10.4 How PC-only steps get done

A cloud agent cannot reach the PC. The PC steps are run by a local Cursor session opened on the repository on the Windows machine, which also gives `unreal-operator` its Unreal MCP connection, or by the user running the scripts in `Tools/ci/`. Logs and screenshots go under `docs/evidence/<milestone>/` or into the pull request. Decision 9 asks the user to confirm this.

## 11. Milestones (brief Section 6)

Each milestone is one branch and one pull request. Each ends with a second-pass review of its own diff against Sections 2 and 3 of the brief.

**M0: Foundations.** Parent model: Sonnet 5.5; Fable for the closing review.
- Cloud: `.gitignore`, `.gitattributes`, `AGENTS.md`, rules, the five subagent files, `docs/` skeletons including `ASSUMPTIONS.md` and `ASSETS_TODO.md`, `Tools/` skeleton with a Python test runner, `Data/` skeleton, `Tools/ci/` scripts for build, automation tests and packaging, source text for both modules.
- PC: steps 3–7 of Path A in Section 2.
- Accept: Python test runner passes (Cloud). Clean build of the editor target; editor opens; Unreal MCP answers "list toolsets"; an empty map packages; each subagent's actual model is recorded; unverified items E11, E12, E14, E22 and E24 are resolved in `docs/ENGINE_NOTES.md`, and C3 and C8 in `docs/AGENT_MODELS.md` (all PC).

**M0b: Risk spike.** Parent model: Fable for the decision, Sonnet for the prototype.
- Cloud: prototype source for the book store and representation swap; a measurement plan.
- PC: greybox hall with 3,072 books; measurements on the target-class GPU for each preset in 5.5.
- Accept (all PC): a recorded decision in `docs/ENGINE_NOTES.md` covering the four questions in 5.4; at least 60 fps at 1080p on the agreed target GPU with all books scattered while walking, picking up and throwing; fewer than about 300 awake bodies; no hitch on pickup.

**M1: Data pipeline.** Parent model: Sonnet; Fable to review the solver design.
- Cloud: seeded generator, original titles for 400 series in 31 sections with the sorting traps from Section 2.3, all files in 5.7, the validator, the solver with its negative tests.
- PC: the import tool creates DataTables and data assets; the commandlet runs.
- Accept: validator passes every count and structure assert; no duplicate titles; every book id unique; same seed reproduces the committed files; the solver runs on the generated data and its negative tests fail as intended (all Cloud). Import succeeds and row counts in the editor match (PC).

**M2: Vertical slice.** Parent model: Sonnet.
- Cloud: source for character, hand stack, interaction, throwing, one `AShelfRow`, hints, marker, counters; unit tests for validation.
- PC: build, the 10-book starter row in a test map, PIE.
- Accept (PC): a row completed end to end with a screenshot; validation tests pass for ordered, reverse-filled, swapped-volume, split-series and wrong-section cases, plus the randomised permutation test.

**M3: Books at scale.** Parent model: Sonnet; Opus for performance problems.
- Cloud: atlas builder and its tests; pooling and instancing source per the M0b decision.
- PC: all books in the level, material variation, inspect view, measurements.
- Accept (PC): 3,072 books exist and are readable up close; frame rate holds per M0b; save and load round-trips random mixed states.

**M4a: Greybox zone graph.** Parent model: Sonnet.
- Cloud: zone, gate and connector source; layout tool source; `layout_graph.json`; solver on the data.
- PC: the layout tool places all 10 zones, every connector type, about 85 bookcases and 400 rows; the commandlet exports the placed graph.
- Accept: solver passes on the data (Cloud) and on the exported level graph (PC); every row reachable in PIE spot checks; gates open and persist across save and load (PC).

**M4b: Art pass per zone**, in the order Z1, Z2, Z4, Z5, then the rest. Parent model: Sonnet.
- Cloud: `ASSETS.md` upkeep, fetch scripts for CC0 sources.
- PC: asset import, materials, lighting per 5.5 (MegaLights on the Epic preset only, a change from the brief's M4b), restoration effects, per-zone measurements.
- Accept (PC): each zone meets its frame budget on the target tier; collision and navigation are sane; the solver still passes on the re-exported level.

**M5: Progression.** Parent model: Sonnet; Fable to review gates and rewards.
- Cloud: source and tests for upgrade modes, keystones, abilities, spells, unlock and reward subsystems, waystones, trolley, Catalogue, Recall Stone; pacing CSV.
- PC: ceremonies, spell UI, both variants in PIE.
- Accept: pacing within ±25% (Cloud). Each spell behaves as Section 2.6 says (Assemble never pulls shelved books, Auto-Shelving yields a valid row, Insight highlights loose same-series books); a keystone grants its reward exactly once; gates persist; tests cover cooldowns, gates and both variants (PC).

**M6: Game flow, UI, settings, saves.** Parent model: Sonnet.
- Cloud: source for menus, slots, settings, rebinding, String Tables (English complete; Simplified Chinese, Traditional Chinese and Japanese stubbed).
- PC: UMG layout, controller glyphs, first-launch preset picker.
- Accept (PC): save and load across versions; settings persist; rebinding and gamepad work.

**M7: Atmosphere and endgame.** Parent model: Sonnet.
- PC-heavy: MetaSounds ambience and music scaled by completion, row chime, glow and dust effects, floor reveal, evaluation, exit door and endings, Special Stage.
- Accept (PC): audio parameters track progress; the completion ending triggers only at 400/400 and the dismissal ending behaves as in fix 1.

**M8: Achievements and stats.** Parent model: Sonnet.
- Cloud: achievement logic with run flags, local backend, Steam backend behind the interface, scripted scenarios.
- Accept (PC): automation covers all 12 conditions, including "You are Fired!", Anti-Magic Master and the Efficiency timer, in both variants.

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

GitHub-hosted runners have no Unreal Engine. A GitHub Actions workflow can run the Cloud column above on every push. The PC column runs from `Tools/ci/` scripts on the development machine. A self-hosted runner on that machine is possible later and is not planned for M0.

## 13. Risk register (brief Section 7, extended)

| # | Risk | Mitigation |
|---|---|---|
| 1 | 3,072 physics-active books | M0b spike; pooling and representation swap |
| 2 | Spine-title legibility against texture memory | Atlases, virtual textures, mip bias tuning, the per-series alternative in 5.4 |
| 3 | UE 5.8 and Visual Studio 2026 toolchain friction | Follow the 5.8 setup page; install MSVC 14.50 explicitly; prove the build first |
| 4 | Unreal MCP is experimental | Everything reproducible from files; no hard dependency on MCP |
| 5 | Fab acquisition needs the user's Epic login | Manual step; greybox fallback |
| 6 | Ambiguities in Section 2.9 | Data-driven defaults, logged |
| 7 | Steam integration | Compile-time flag; local achievements first |
| 8 | Soft-locks from gates, keystones and connectors | Solver on every data change; negative tests |
| 9 | Scope growth | Greybox first, zone by zone, layout tool, set pieces only by hand |
| 10 | Pacing drift | Pacing CSV with ±25% bands; tune by data |
| 11 | A skipped keystone makes a row unreachable | Solver check 2 |
| 12 | Parallel agents corrupt the checkout, overlap MCP calls or collide builds | Rules 1–3 in 10.3; worktrees |
| 13 | A subagent's model is silently replaced | M0 smoke test; `docs/AGENT_MODELS.md`; fall back to `inherit` |
| 14 | Cost from running the top model everywhere | Fable only for planning, reviews and escalations |
| 15 | MegaLights and hardware ray tracing are unavailable on the target GPU; Lumen may be too slow there | Lighting authored for the non-ray-traced tier; presets in 5.5; measured in M0b |
| 16 | Fab assets committed to a public repository breach the licence | Decision 5; a check in the licence logger that refuses Fab-licensed paths while the repository is public |
| 17 | Git LFS quota (10 GiB storage and bandwidth on GitHub Free) | Keep source art small; avoid re-saving large assets; watch usage; Decision 5 |
| 18 | Clean-room breach through reused names and text | Fix 10; original strings only; a test that scans String Tables for a list of the original's names |
| 19 | Code written in the cloud piles up unbuilt | Rule 8; small pull requests; PC checks before merge |
| 20 | UE 5.9 ships mid-project, or agents read 5.9 documentation by mistake | Pin 5.8.x; always open Epic docs with `?application_version=5.8`; stated in `AGENTS.md` |
| 21 | MSVC 14.51 or newer becomes the default toolset after a Visual Studio update | Keep 14.50 installed; record the toolset UnrealBuildTool selects in every build log |
| 22 | The read-only verifier cannot run builds | Fix 8; tested in M0 |
| 23 | Books thrown or dropped into a locked or unreachable place | Wards block and return books; Recall Stone; solver check 4 |
| 24 | Stray books overload the Foyer | Fix 7 |
| 25 | Facts about the original come from fan guides | Marked in 3.4; everything tunable is data; parity tests are against the brief, not the live game |
| 26 | A project named Librarian collides with the original game's save folder | Project is named Shelfwright |
| 27 | 5.8 unified Enhanced Input and Common UI input; older tutorials mislead | Read the 5.8 release notes and source before M6; record in `docs/ENGINE_NOTES.md` |
| 28 | The editor's embedded Python is marked Experimental | The solver and tools run on system Python; the editor only exports data |

## 14. Decisions needed before M0

1. **Starting point.** The repository has only a `README.md`. Is there a local "Librarian" Unreal project that should be brought in (Path B), or does M0 start from a fresh Blank C++ project named Shelfwright (Path A, recommended)?
2. **Engine version.** Confirm UE 5.8 with the newest hotfix, installed from the Epic Games Launcher, and not the 5.9 Preview.
3. **Compiler.** Is Visual Studio 2026 18.x installed, or should M0 use Visual Studio 2022 17.14? Either way the matching MSVC toolset (14.50 or 14.44) must be installed explicitly.
4. **Target hardware and lighting.** Keep the GTX 1080 / RX 5700 XT 60 fps target and accept that MegaLights and hardware ray tracing appear only on the Epic preset (recommended), or raise the recommended spec to an RTX 2060 / RX 6600 class card? Also: which GPU is in the development PC, and is a GTX 1080-class card available for M0b measurements?
5. **Repository visibility and assets.** The repository is public. Make it private before any Fab or Megascans asset is committed (recommended), or keep it public and hold `Content/ThirdParty/` outside it? This also sets how much the 10 GiB LFS allowance matters.
6. **Cursor plan and budget.** Which Cursor plan is in use? Claude models need Premium or above with prepaid credit, legacy request-based plans need Max Mode, and Fable needs data-retention approval if Privacy Mode is on. Is there a spending cap to respect?
7. **Names.** Approve original Shelfwright wording for all player-facing text, with the original game's achievement, key, spell and section names kept as internal ids only (recommended)? Should the repository itself be renamed from `Librarian`?
8. **Asset budget.** Free sources only (default), or is a purchase of any kit in Section 9.2 approved?
9. **Who runs the PC steps.** Confirm that a local Cursor session on the Windows PC, or the user running the `Tools/ci/` scripts, will carry out the PC steps and return logs and screenshots, since cloud agents cannot.
