# Engine notes (Unreal Engine 5.8.x)

**Update 29 Nov 2026:** the section "Verified on the owner's PC" at the end supersedes any UNVERIFIED mark above it that it covers (engine version, build, tests, `GenerateClangDatabase`, MCP behaviour, packaging). Source for every other line below: Epic documentation pages opened with `?application_version=5.8`, read on 28 Nov 2026, not run. Anything not stated by a page is UNVERIFIED. The human fills the "Result on PC" column in `docs/HUMAN_TODO.md` step by step and copies findings here.

## Unreal MCP (Experimental in 5.8)

| Fact | Status |
|---|---|
| Plugin identifier is `ModelContextProtocol`; the user enables Unreal MCP and All Toolsets (`AllToolsets`) in Edit > Plugins. The page does not say either is enabled by default. | Read on 5.8 page |
| `ToolsetRegistry` (under `Engine/Plugins/Experimental/ToolsetRegistry`) is enabled automatically. | Read |
| Server settings: Editor Preferences > General > Model Context Protocol. Auto Start Server defaults to off. Port 8000, path `/mcp`. | Read |
| Console command `GenerateClientConfig <ClaudeCode\|Cursor\|VSCode\|Gemini\|Codex\|All>` writes a client config to the project root (installed build) or workspace root (source build). The page's example shows `.mcp.json` for ClaudeCode; the exact Cursor file name and location are not stated. | Read; Cursor file UNVERIFIED (check the Output Log) |
| Tool search is on by default; the client sees meta-tools `list_toolsets`, `describe_toolset`, `call_tool`. | Read |
| Whether tool names are prefixed by the client | UNVERIFIED |
| An "Unreal Assistant" panel on the MCP page | Not on the 5.8 MCP page. Release notes mention an AI assistant tab label; details UNVERIFIED. |
| `ModelContextProtocol` and `ModelContextProtocolEngine` are runtime modules, so a cooked build could host the server. We keep the plugins editor-only in the `.uproject` (`TargetAllowList: ["Editor"]`). | Read; behaviour UNVERIFIED |
| A project-settings field for MCP instructions | Not on the 5.8 page. We did not invent a `DefaultGame.ini` key. UNVERIFIED |

## Rendering (5.8 release notes and hardware table, read)

- Lumen Lite (Beta): medium-quality GI using irradiance fields with probe occlusion; about 2x faster than high-quality Lumen; supported on PC; lighting becomes view-dependent, especially indoors; needs improvement.
- MegaLights: Production Ready.
- Hardware table: Lumen GI, Lumen reflections and MegaLights need Intel Arc A or newer, or NVIDIA RTX 2000 or newer; Lumen hardware ray tracing needs SM6.
- Consequence for D2: the Standard tier (RTX 2060 / RX 6600) is on supported hardware for Lumen Lite and Nanite; the GTX 1080 class is not on the hardware table for these features. M0c measures.
- All performance numbers: UNVERIFIED until M0c.

## Toolchain (5.8 Visual Studio page, read)

Visual Studio 2026; MSVC min 14.38, recommended 14.50; Windows SDK min 10.0.22621.0, recommended 10.0.26100+; LLVM min 18.1.8, recommended 20.1.8; .NET 10.0 for VS 2026.

## Project files

| Item | Status |
|---|---|
| `.uproject` `Modules` and `Plugins` format used here follows the owner's existing file | Written, UNVERIFIED-COMPILE |
| `BuildSettingsVersion.Latest` and `EngineIncludeOrderVersion.Latest` in `Source/*.Target.cs` | UNVERIFIED-COMPILE. Compare with the engine's `Templates/*/Source/*.Target.cs` and copy its values (HUMAN_TODO step 4). |
| `IMPLEMENT_PRIMARY_GAME_MODULE(..., "Librarian")` game name argument | VERIFIED (builds, packaged game runs) |
| Automation test flags `EAutomationTestFlags::EditorContext \| ProductFilter` | VERIFIED (compiles, test discovered and passed) |
| `Optional: true` on a plugin reference | UNVERIFIED |
| `UnrealBuildTool -mode=GenerateClangDatabase` for clangd | VERIFIED on 5.8.4 (needs LLVM clang-cl installed) |
| Engine path lookup in `Tools/ue-env.ps1` | VERIFIED on Windows (found the 5.8.4 install) |
| `Tools/test.ps1` headless automation command line (`-ExecCmds`, `-nullrhi`) | VERIFIED (exit 0, smoke test passed) |

## Verified on the owner's PC, 29 Nov 2026

Evidence index: `docs/evidence/m0/README.md`. Everything in this section was run, not read.

| Item | Result |
|---|---|
| Engine behind the GUID | **5.8.4**, promoted build, branch `++UE5+Release-5.8`, installed at `C:/Program Files/Epic Games/UE_5.8` (`Build.version.txt`). D1 holds. |
| Editor build | `Tools/build.ps1` exit 0, 99 s. UBT selected **Visual Studio 14.51.36256** (VS 2026, "not a preferred version"; 14.50 is preferred). 14.39 is rejected by UBT 5.8. Windows SDK 10.0.22621. |
| Game target build | `Librarian Win64 Development` builds, including `Bench/` code. |
| Headless tests | `Tools/test.ps1`: 48 Python tests passed; the automation run exited 0 and `Shelfwright.Smoke.ModuleLoaded` passed. Command line `-ExecCmds="Automation RunTests Shelfwright; Quit" -nullrhi` works. |
| `GenerateClangDatabase` | Exists in 5.8 (`UnrealBuildTool -mode=GenerateClangDatabase`). It needs LLVM clang-cl installed (LLVM 20.1.8 via winget). `clangd --check` resolves engine headers. |
| Unreal MCP | Starts with `-ModelContextProtocolStartServer`. Endpoint `http://127.0.0.1:8000/mcp`, JSON-RPC over HTTP, session in the `Mcp-Session-Id` header after `initialize` and `notifications/initialized`. Only three meta-tools are exposed: `list_toolsets`, `describe_toolset`, `call_tool(toolset_name, tool_name, arguments)`. Tool names are therefore not client-prefixed. `Tools/mcp_call.ps1` does the handshake. |
| MCP toolsets | 50 registered (`mcp-list_toolsets.json`), including `AutomationTestToolset`, `ConfigSettingsToolset`, `EditorToolset.EditorAppToolset` (console variables, PIE, selection, viewport), `LogsToolset`, `PluginToolset`, and Python toolsets `editor_toolset...SceneTools`, `ActorTools`, `MaterialTools`, `AssetTools`. Descriptions come back in the editor's language (Polish here). **Only `AutomationTestToolset` was called** (`RunTestsByFilter` ran the smoke test: 1 passed). The scene, actor and console tools are registered but UNVERIFIED in use. |
| `GenerateClientConfig Cursor` | Not run (needs the GUI). The workspace has `.cursor/mcp.json` (git-ignored) written by hand to the HTTP endpoint. |
| Packaging | `Tools/package.ps1 -SkipBuildEditor` succeeds; the packaged `Librarian.exe` starts on `L_Empty` with no errors. |
| `Optional: true` plugins | The editor loaded with `ModelContextProtocol` and `AllToolsets` enabled (`mcp-enabled-plugins.txt`). |

Findings that change the plan:

1. **Cook needs a `GameFeatureData` asset-manager rule.** Without `+PrimaryAssetTypesToScan=(PrimaryAssetType="GameFeatureData",...)` in `Config/DefaultGame.ini`, every cook and commandlet logs an Error and the cook fails (exit 25). Added (⚠ D-GFD).
2. **A packaged game also needs the `GameFeatures` plugin enabled** in the `.uproject`, or it fails to load `/Script/GameFeatures.GameFeatureData`. Added.
3. **Live Coding blocks UBT** for the editor target while any editor is open. Use `Tools/package.ps1 -SkipBuildEditor` and build the Game target. The owner's open editor therefore blocks a rebuild of the editor target.
4. **UAT quoting:** a repository path with a space needs quoting in `-Key="path"` command-line values read with `FParse::Value`; unquoted, the value is cut at the first space (this wrote a stray file in M0b before `Tools/run_bench.ps1` was fixed).
5. **MegaLights needs hardware ray tracing** in 5.8 per the description of `r.MegaLights.EnableForProject`. D2 turns ray tracing off for Standard, so MegaLights is High only and was not measured. Needs the owner's call (see DECISIONS).
6. CVars used by the bench (read from engine source, then exercised): `r.DynamicGlobalIlluminationMethod` (0 none, 1 Lumen), `r.Lumen.FinalGatherMethod` (0 = Lumen Lite irradiance field, 1 = full), `r.Shadow.Virtual.Enable`, `r.ScreenPercentage`. GPU time from `RHIGetGPUFrameCycles()` (modules `RHI`, `RenderCore`).
7. M0b and M0c results and the provisional decisions: `docs/spikes/M0_RESULTS.md`.

## M0b decision: how the 3,072 books are stored (29 Nov 2026, ⚠ provisional)

Measured on an RTX 5060 Ti, packaged Development build, 1920x1080, one run per cell (CSV in `docs/spikes/data/`, tables in `docs/spikes/M0_RESULTS.md`). The 5060 Ti is faster than the Standard target, so the pass is provisional until a 2060-class run.

**Decision.** Books are records in one flat array. Shelved and far-loose books are instances in instanced static meshes with no physics. Books within an activation radius are converted **by group** (a shelf stack or a pile) into pooled physics actors (pool of 320), with deactivation at a larger radius (hysteresis). **At most 2 groups, about 20 bodies, convert per frame.** Held books are not physics bodies. Spells query the record array, never physics.

| Question (PLAN 5.4) | Answer |
|---|---|
| 1. Does the swap hold 60 fps at 1080p with all books scattered, walking, picking up and throwing? | **Yes, on this GPU.** Pooled swap p99 by phase: walk 7.97 ms, throw 20 books 12.97 ms, stack pull 6.86 ms, wake all 7.22 ms (budget 16.7 ms). Worst single frame 15.5 ms (throw). Naive 3,072 simulating actors fail only when everything is awake: wake-all p99 23.26 ms, max 39.17 ms. |
| Awake-body budget (about 300) | Pooled swap: at most 153 awake in any phase. Naive: 3,072 in wake-all. |
| 2. Stacked far books when a book under them is picked up | A book can only be picked up inside the activation radius, and the radius converts its whole group, so the stack above it is already physical and falls. Stack-pull phase measured 6.86 ms p99, 9 bodies awake at most. The visual behaviour of a falling stack was not looked at; it is checked in the M2 PIE run. |
| 3. Custom-depth outlines on instanced and Nanite meshes | **Not rendered.** The engine header shows custom depth is a per-component property (`bRenderCustomDepth`, `CustomDepthStencilValue` on `UPrimitiveComponent`); instanced meshes have per-instance custom data floats but no per-instance custom depth. Design consequence: outline the book you look at or hold by making it a pooled actor (a component of its own), and use a per-instance custom-data float for tint on far books. Visual check in M2. |
| 4. Shadow-casting lights per zone (Standard) | See the M0c table in `docs/spikes/M0_RESULTS.md`: about 8 on this GPU at p99 13.2 ms with Lumen Lite; plan 4 for a 2060 (D-LIGHT-BUDGET). |
| No hitch on pickup | The only hitch seen (30.5 ms) came from converting 16 groups in one frame; with the 2-group cap the walk worst frame is 8.9 ms (swaps unchanged at 775). A literal pickup action does not exist yet; M2 re-measures it. |
| VRAM | +1.75 GB over baseline for the whole scene (cubes and one material, not final art). |

Caveats: single runs; the throw phase got worse with the cap (p99 8.55 to 12.97 ms), not explained; 2060-class and Compat untested; Nanite and outlines not rendered; the bench used engine cubes.

## M6 input and Common UI (29 Nov 2026)

UE 5.8 ships Common UI beside Enhanced Input (`Engine/Plugins/Runtime/CommonUI`). The project enables the plugin. The menu does not use `UCommonButtonBase`, because those buttons need a style data asset. Actions stay runtime `UInputAction` objects (D-INPUT-RUNTIME) and M6 rebinding rewrites the runtime mapping context from the saved chords. Gamepad face buttons, shoulders, triggers, sticks and the d-pad are mapped. Glyphs are the short labels in `ShelfFlow::GlyphFor`.

## M7 atmosphere (29 Nov 2026)

`USoundWaveProcedural` is an Engine class. Queueing PCM does not need the Metasound or Niagara modules. The mix numbers (completion, reverb, music, ambience, zone pitch, chime) are what the HUD and the `SW_AUDIO` log report. A MetaSound graph and Niagara systems remain editor assets (D-M7-AUDIO, D-M7-VFX).

## M7b atmosphere assets (29 Nov 2026)

`Tools/create_atmosphere_assets.py` builds `MS_LibraryBed` with `UMetaSoundBuilderSubsystem` (float pins `PrimaryOperand` / `AdditionalOperands`, audio gain via `UE.Multiply.Audio by Float`, filter `UE.One-Pole Low Pass Filter`). The same script creates empty Niagara systems. `-run=CreateAtmosphereFx` copies the engine Minimal emitter into each system (D-M7B-EMITTER). The PCM bed and the foyer light stay as fallbacks when those assets are missing (D-M7-AUDIO, D-M7-VFX).

## M8 achievements (29 Nov 2026)

`Shelfwright.Build.cs` already defines `SHELFWRIGHT_WITH_STEAM` from the environment, default 0. The local backend is a plain C++ object. The Steam class is behind that flag and was not compiled in this build. No Online Subsystem login is required.

## Still open (needs the owner or hardware)

1. `GenerateClientConfig Cursor` file name and location (GUI console command).
2. Scene, actor and console-variable MCP tools: registered, never called.
3. `BuildSettingsVersion.Latest` and `EngineIncludeOrderVersion.Latest` in the target files: the build succeeded, but the Template comparison (old HUMAN_TODO step 4) was not done.
4. M0c on a real RTX 2060 / RX 6600 class card and a GTX 1080 class card; Substrate; Nanite plus outlines (E21) rendered.

Closed on 29 Nov 2026: `Shelfwright.Bench.Stats` and `Shelfwright.Smoke.ModuleLoaded` both pass after an editor-target rebuild (`docs/evidence/m0/tests-automation-after-bench.txt`).


## Open: packaging without `-SkipBuildEditor` (exit code 6)

On 28 Nov 2026 a run of `Tools/package.ps1 -Map /Game/Shelfwright/Maps/L_Empty` **without** `-SkipBuildEditor` exited 6 after about 8 seconds. The captured log `docs/evidence/m0/package_full.txt` is not in the workspace, so the UAT line that produced exit 6 was not kept. The workaround that does package is `Tools/package.ps1 -SkipBuildEditor` (D-SKIP-EDITOR): Live Coding blocks UnrealBuildTool on the editor target while an editor is open, so packaging builds the Game target only. Exit code 6 itself is unexplained; it does not block later milestones. A clean log of a failing package without `-SkipBuildEditor` is still needed before this item can close.
