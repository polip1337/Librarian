# Decisions

Dated 28 Nov 2026 (Europe/Warsaw). Entries D1 to D8 were resolved by the repository owner. Entries marked with a warning sign (⚠) are defaults chosen by the agent because no decision was given; each is the most conservative reversible choice and says how to undo it. Evidence rule: **VERIFIED** means a command was run in this environment and its output observed; **UNVERIFIED** means it was not.

## Owner decisions

### D1. Engine: Unreal Engine 5.8.x only

- Append `?application_version=5.8` to every Epic documentation URL. Epic's default pages describe 5.9 Preview.
- Unreal MCP set-up was re-checked against the 5.8 pages. Findings and what remains UNVERIFIED are in `docs/ENGINE_NOTES.md`.
- `Tools/ue-env.ps1` refuses to build when `Engine/Build/Build.version` is not 5.8 (parse-checked and exercised against a fake `Build.version` with PowerShell 7.7.0 on Linux; never run against a real engine).

### D2. Rendering tiers

| Tier | Hardware | Features |
|---|---|---|
| Standard (baseline) | RTX 2060 / RX 6600 class | Nanite, Lumen Lite, Virtual Shadow Maps. No MegaLights in the baseline. No global hardware ray tracing. |
| High (optional) | Newer than Standard | Adds MegaLights. |
| Compat | GTX 1080 class | Decided after a spike (M0c). Not promised. |

- Candle rule: a candle or lamp that is a light source may be one of a small budget of real lights per view; the rest are emissive meshes plus Niagara flames. The budget is set in M0c from measurements.
- New milestone **M0c: Lighting and hardware spike** (see `docs/PLAN.md`). It measures Standard on the weakest GPU available and settles Compat.
- Config change made: `Config/DefaultEngine.ini` now has `r.RayTracing=False` and `r.RayTracing.RayTracingProxies.ProjectEnabled=False` (they were `True` in the owner's template). Takes effect after an editor restart. Not run (UNVERIFIED). To undo, set both back to `True`.
- Basis, from Epic's 5.8 release notes (read, not run): Lumen Lite is Beta, medium quality, about twice as fast as high-quality Lumen, supported on PC, view-dependent indoors and "needs improvement". MegaLights is Production Ready; Lumen GI, reflections and MegaLights need an RTX 2000 or newer, Intel Arc A or newer. UNVERIFIED on real hardware.

### D3. Assets: free only (hard rule, updated 28 Nov 2026)

- **Use FREE assets only. Never recommend, list for approval, or acquire anything paid.** This supersedes the earlier wording that allowed an approved purchase. All earlier paid-kit lists were removed from `docs/PLAN.md`, `docs/ASSETS.md`, `docs/ASSETS_TODO.md`, `Tools/asset_manifest.json` and `docs/HUMAN_TODO.md`, including the "paid kit needs owner approval" item.
- Allowed sources only:
  1. `own`: assets we generate (Geometry Script, Blender Python, procedural materials, Niagara, MetaSounds). May be committed.
  2. `CC0`: Poly Haven, Kenney, Freesound filtered to CC0 (OpenGameArt only when an item's own page says CC0). May be committed; license and URL are logged.
  3. `Fab-Standard-Free`: free Fab listings, including the free Quixel Megascans library. Local only, never committed to the public repository; `/Content/ThirdParty/Fab/` (plus `Megascans/`, `Quixel/`, `Local/`) is in `.gitignore`. Each is listed by name, URL and price "Free" in `docs/ASSETS.md`.
- A need with no free option gets a procedural version or a placeholder, noted in `docs/ASSETS_TODO.md`; the owner is never asked to buy anything.
- Guard: `Tools/tests/test_asset_manifest.py` fails if any manifest entry has a license outside {own, CC0, Fab-Standard-Free} or a price other than 0, if a non-own/CC0 entry is marked committed, or if a tracked file sits under a local-only path.
- Consequence: fonts under SIL OFL (Cinzel, EB Garamond, IM Fell) are no longer used, because OFL is not an allowed license; the UI font is a Kenney CC0 font or the engine default.
- ⚠ The owner's committed First Person template content (Epic, ships with the engine at no cost) is tracked outside the asset list under `engineTemplateContent`, because its license (Unreal Engine EULA) is not in the allowed set and its redistribution terms are UNVERIFIED. Undo: delete the template folders listed in `docs/ASSETS.md` when replacing them in M2.
- `docs/ASSETS.md` carries a legal reminder (not legal advice).

### D4. C++ language server: clangd only

- `Tools/gen_compile_commands.ps1` and `.clangd` were added. No other C++ extension is referenced anywhere in the repository.
- `UnrealBuildTool -mode=GenerateClangDatabase` is not confirmed for 5.8 in the pages read (UNVERIFIED). The script has a `-Check` switch that prints whether the mode exists.

### D5. Subagents

- Five subagents in `.cursor/agents/`: `design-reviewer`, `cpp-implementer`, `unreal-operator`, `verifier`, `debugger`. All use `model: inherit`. Intended models are in `docs/AGENTS.md`. No model ID was invented; `docs/HUMAN_TODO.md` asks the owner for exact ID strings.
- `verifier` is `readonly: false` because builds write `Intermediate/` and `Saved/`. It is forbidden to modify tracked files and may write only to `Intermediate/`, `Saved/` and `docs/verification/`. Orchestration rule 6 in `.cursor/rules/orchestration.mdc` says so. `design-reviewer` stays `readonly: true`.

### D6. Exit door and endings

- The exit door opens when all 3,072 books are shelved, whether or not every row is valid. If any row is invalid the player is asked to confirm.
- Exit record: `{validRows, shelvedBooks, elapsedSeconds, bUsedMajorMagic}`.
- Endings: `perfect` (400 valid), `passing` (fewer than 400 valid, at least one valid), `fired` (0 valid with all 3,072 shelved).
- Achievements (reference rules in `Tools/shelfwright/achievements.py`, tested in `Tools/tests/test_achievements.py`):
  - You are Fired!: exit with 3,072 shelved and 0 valid rows.
  - Grand Librarian: awarded when 400 valid rows is reached.
  - Efficiency: exit with 400 valid in under 3 hours.
  - Anti-Magic: exit with 400 valid and no major magic used.
  - Special Stage unlock (Overtime Avoider): exit with 400 valid.
  - No double awards.
- Eight tests cover the four required scenarios (fired, 399 valid, 400 valid fast without magic, 400 valid with magic) plus door, confirmation, double-award and Special Stage lock. Spec 2.9 item 8, M7 and M8 are updated in `docs/PLAN.md` v2.

### D7. Keystones and pacing

- Exactly 26 keystones: 4 minor + 5 spell unlocks + 15 spell ranks + 2 utilities. That is about 31% of 85 bookcases, so every "30 to 35 %" and "35 to 40 %" in the earlier plan is corrected to 26 (about 31%).
- Metric: median number of completed rows at the moment of grant, over at least 1,000 randomised playouts (greedy-completionist player, random bookcase order).
- Windows and result (1,000 playouts, seed 1, `docs/solver/pacing.csv`):

| Reward | Window | Median | Result |
|---|---|---|---|
| Sort | 5 to 15 | 5 | pass |
| Shelf Guide | 20 to 45 | 23 | pass |
| Insight | 37 to 62 | 50 | pass |
| Assemble | 75 to 125 | 86 | pass |
| Auto-Shelving | 150 to 250 | 189 | pass |

- Invariants hold: 400 rows, 3,072 books, 31 sections, 172 + 228 rows, one source per upgrade.
- Levers used: keystone assignments and gate thresholds (row counts): Z2 55, Z3 20, Z4 120, Z5 135, Z6 110, Z7 130, Z8 150, Z9 100, Z10 250.
- ⚠ Deviation from the owner's starting direction (Insight in Z3 was kept; Assemble sits in Z2 (`Z2-1M-B01`) and Auto-Shelving in Z6 (`Z6-2C-B01`), not Z7 and Z8). Random bookcase order dilutes later zones, so Assemble and Auto-Shelving landed too late there. Undo by editing `KEYSTONES` and `GATE_ROWS` in `Tools/shelfwright/design.py` and rerunning the generator and solver; the solver will say what breaks.
- ⚠ Playout assumption: the player takes the starter bookcase first, then random order.

### D8. Solver language

- The solver is Python (`Tools/solver/`), tested with pytest, reads `Data/*.json`. The UE side will add only a thin consistency check later.
- Six checks kept, with negative tests: gate cycle, unreachable keystone, spell-required row (plus unsatisfiable gate, duplicate source and bridge connector).

## Agent defaults (⚠)

| # | ⚠ Default | Why | How to undo |
|---|---|---|---|
| D-REPO | Keep the repository and `Librarian.uproject` names. | Renaming the owner's project is intrusive. A fan guide claims the original saves to `%LOCALAPPDATA%\Librarian\Saved\SaveGames` (not verified against an official source), and a packaged build named Librarian would write to that folder. | `git mv Librarian.uproject Shelfwright.uproject` and rename `Source/Librarian*.Target.cs` to `Shelfwright*.Target.cs` with the class names; before any packaged run, back up `%LOCALAPPDATA%\Librarian`. See `docs/HUMAN_TODO.md`. |
| D-ENGINE-ID | Leave `EngineAssociation` as the owner's GUID `{8C1F2AAE-4CA6-7D6C-A9FE-A0BF8991D347}`. | A GUID means a registered source or custom build, not a launcher version string; the engine version is therefore UNVERIFIED. Template assets carry `++UE5+Dev-Release-5.6`, which only shows the template was saved by 5.6. | The human prints `Engine/Build/Build.version`. If it is not 5.8.x, install 5.8 and switch the association. |
| D-TEMPLATE | Keep the First Person template content. | It is the owner's content and is never deleted by agents. Redistribution terms of template content in a public repo are UNVERIFIED. | Remove the folders listed in `docs/ASSETS.md` when replacing them in M2. |
| D-MCP-PLUGINS | `ModelContextProtocol` and `AllToolsets` are in the `.uproject` as `Enabled`, `Optional`, editor-only (`TargetAllowList: ["Editor"]`). | They are Experimental. `Optional` should stop the project failing to open if a plugin is missing (UNVERIFIED). | Delete the two entries. |
| D-STEAM | Steam is off by default and enabled by the environment variable `SHELFWRIGHT_WITH_STEAM=1` (or `-WithSteam` on the scripts). | Keeps Steam out of ordinary builds. | Edit the Target and Build files. |
| D-INSTR | No MCP "project instructions" keys were written to `DefaultGame.ini`. | The 5.8 page does not document one (UNVERIFIED). Conventions live in `AGENTS.md` and `.cursor/rules`. | Add a key after reading the 5.8 plugin settings. |
| D-SUBST | `r.Substrate=True` left as the owner set it. | Its cost on the Standard tier is unmeasured. | Measure in M0c; set to `False` if it costs too much. |
| D-DOCS-AGENTS | `docs/AGENTS.md` exists as the owner asked. Cursor may read a nested `AGENTS.md` as instructions when files under `docs/` are in play, so the file starts with docs-folder instructions and the model roster follows. | Avoids polluting agent context with a bare table. | Rename it to `docs/AGENT_MODELS.md`. |
| D-EOL | `.gitattributes` forces LF for `Data/**`, `docs/solver/**`, `*.py`, `*.md`, `*.mdc`, `*.yml`. | Generated files must match byte for byte on Windows. | Remove those lines. |
| D-LFS | LFS rules were appended for jpg, jpeg, tif, tiff, ogg, flac, mp4, ttf, otf, blend, abc. | The owner's list lacked common asset types. Existing lines are unchanged. | Remove the lines. |
| D-CI | One GitHub Actions job runs generator, diff, validator, solver and pytest on Python 3.11. | No Unreal is needed. | Delete `.github/workflows/ci.yml`. |
| D-PLAN-Q | Section 14 questions without an owner answer use: free assets only (D3); local Cursor session on the Windows PC runs PC steps; original wording for all player-facing text; MSVC 14.50 (the 5.8 page's recommended value). Cursor plan and budget and the GPU in the PC stay open and are in `docs/HUMAN_TODO.md`. | Conservative and free. | Change here and in `docs/PLAN.md`. |
| D-DIRS | Skeleton folders under `Content/Shelfwright/` hold `.gitkeep` files. | Git tracks no empty folders. | Delete the files. |
| D-GFD ⚠ | `Config/DefaultGame.ini` has a `PrimaryAssetTypesToScan` rule for `GameFeatureData` and the `.uproject` enables the `GameFeatures` plugin. | Without them the cook fails (exit 25) and the packaged game logs an ensure. Same rule the 5.8 editor offers itself. Evidence: `docs/evidence/m0/package-tail.txt`. | Remove the rule and the plugin entry; packaging will fail again. |
| D-BENCH-COOK ⚠ | `DirectoriesToAlwaysCook` lists `/Game/Shelfwright/Bench` and `/Engine/BasicShapes`. | The bench loads assets by path at run time, so the cooker cannot see them. | Delete the two lines when the bench is removed. |
| D-SKIP-EDITOR ⚠ | `Tools/package.ps1 -SkipBuildEditor` was added and used. | Live Coding in an open editor blocks UAT's editor build. The Game target is still built. | Close all editors and omit the switch. |
| D-LLVM ⚠ | Installed LLVM 20.1.8 with winget. | `GenerateClangDatabase` needs clang-cl. Free, no login, the version the 5.8 pages recommend. | Uninstall it from Windows Settings; clangd then stops working. |
| D-MSVC ⚠ | Build with MSVC 14.51 (VS 2026) although D-PLAN-Q chose 14.50. | Only 14.51 is installed; UBT accepts it with a warning and the build succeeded. | Install the 14.50 component and rebuild. |
| D-MCP-HTTP ⚠ | `.cursor/mcp.json` (git-ignored) points Cursor at `http://127.0.0.1:8000/mcp`. `Tools/mcp_call.ps1` is the agent's fallback client. | The server only runs while an editor started with `-ModelContextProtocolStartServer` is open. | Delete the file. |
| D-SPIKE-B ⚠ | Adopt the pooled book swap (M0b variant B) for M2 on provisional evidence. At most 2 groups convert per frame (fixes the 30 ms frame). | Variant A hit p99 23.3 ms when all 3,072 bodies woke; B stayed at p99 7.3 ms (`docs/spikes/M0_RESULTS.md`). | Revisit if a 2060-class run or the hitch fix fails. |
| D-LIGHT-BUDGET ⚠ | Standard tier plans for about 4 real shadowed lights per view with Lumen Lite and VSM; screen percentage 75 is the first fallback. High-tier MegaLights needs hardware ray tracing (conflicts with D2's "no hardware RT" wording) and is deferred. | Extrapolated from a 5060 Ti at 8 lights holding 60 fps (p99 13.2 ms); the 2060 is not measured. | Re-measure on a 2060-class card, then change this row. |

| D-DATA-RUNTIME ⚠ | The game reads `Data/*.json` at run time (`UBookCatalogSubsystem`, staged as NonUFS through `Shelfwright.Build.cs`) instead of importing them into DataTables with an editor commandlet (the open PC half of M1). | No binary assets, always in sync with the generator, works in packaged builds. | Add the importer in `ShelfwrightEditor` later and switch the subsystem to the DataTables. |
| D-INPUT-RUNTIME ⚠ | Enhanced Input actions and the mapping context are created in C++ at run time (`NewObject`), not as `.uasset` files. | Keeps input in text, no editor step. Rebinding (M6) must then edit this mapping context at run time. | Create `IA_*` and `IMC_*` assets in the editor and load them instead. |
| D-SELFTEST ⚠ | Each milestone is verified by an in-game self test (`-SWSelfTest=<Name>`, `Source/Shelfwright/Private/Dev/SelfTest.cpp`) that drives the real gameplay functions, logs `SW_SELFTEST` lines and writes screenshots. `Tools/run_selftest.ps1` runs it in standalone game mode, `Tools/run_pie_selftest.ps1` inside a real PIE session through Unreal MCP. | Repeatable, no human at the keyboard, and the screenshots are looked at. It tests the same functions input calls, not the input bindings themselves. | Delete the scripts and `Dev/`. |
| D-SLOT-DIR ⚠ | Shelf slots run along the row actor's local -Y axis with the viewer on +X, so slot 0 (volume 1) is at the viewer's left. | The first PIE screenshot showed volume 1 at the right end. Reading order is left to right. | Flip the six `Y` expressions in `ShelfRow.cpp`. |
| D-TITLES ⚠ | Titles are not baked into texture atlases (PLAN 5.4 alternative skipped). Near books (at most about 340 actors) keep `TextRender` components for the title and volume; far books are instances that show only their cover colour. The inspect view shows title, volume and cover colour. | Meets "readable up close" with no new texture pipeline; measured p99 10.3 ms walking. | Build the atlas (400 series covers plus a digit atlas) only if a profile shows text cost; M9 decides. |
| D-ISM-MOVABLE ⚠ | The far-book instanced mesh is Movable with shadows off, and `M_Book_ISM` and `M_Book_Basic` have `used_with_instanced_static_meshes` saved (set by `Tools/create_slice_assets.py`). | The bench measured Movable; without the usage flag the engine drew the default material (found by looking at the screenshots: far books were black). | Make the mesh Static if the swap rate allows. |
| D-SAVE-DATA ⚠ | M3 ships the save data layer (`UShelfwrightSaveGame`, version 1, store `CaptureSave`/`ApplySave`, slot wrappers) without UI. A loaded loose book is restored asleep at its saved transform. | M3 acceptance needs a save and load round trip. UI, settings and migration are M6. | Replace the wrappers in M6. |
| D-GATE-PROGRESS ⚠ | M4a evaluates gates from a progress snapshot (valid-row count, completed bookcase ids, owned ability ids, keystone-bookcase count). Abilities are granted only by tests and save data until M5 keystones exist. An opened zone stays open. Coordinates live only in layout_graph.json "placement", produced by Tools/shelfwright/layout.py. | Keeps M4a playable without the M5 reward loop. | M5 replaces GrantAbility test hooks with real keystone grants. |
| D-M5-REAL-GRANTS ⚠ | Keystones and Classic keys are the only play grants. `UZoneGraphSubsystem::GrantAbility` does nothing. The console command `Shelfwright.GrantAbility` is the old test grant. Sprint does not speed the player up until the sprint ability is owned. Spell radii, carry, recall, trolley size and ceremony length live in `Data/spells.json` and `Data/progression.json`. | The M4a hook was a stand-in. A free sprint would open the Z9 fantasy before the keystone. | Delete the console command when a real cheat menu exists, and put the sprint gate back on the shift key alone if playtests hate it. |
| D-M6-BASE ⚠ | `feat/m6-flow-ui` starts at the M5 tip, not at `origin/main`. M5 pull request 8 was still open when M6 began, and M6 save version 4 migrates the M5 version 3 record. The M6 pull request targets `feat/m5-progression`. | Branching from M4a main would drop keystones and the version 3 save. | Retarget the pull request at `main` after M5 merges. |
| D-M6-UI ⚠ | The menu is a C++ `UUserWidget`. Common UI is enabled in the project file and unused, because its button styles are binary assets. String tables are CSV files loaded at runtime. Autosave waits until the frame after a row becomes valid. Glyphs are text labels. Noto Sans (OFL) is on disk for UI text; the canvas HUD still uses the engine font. | Avoids hand-written `.uasset` widgets. The licence test now allows OFL for font files only. | Build a Common UI style in the editor and switch the menu over, and assign Noto Sans to the canvas font. |
| D-M7-BASE ⚠ | `feat/m7-atmosphere-endgame` starts at `feat/m6-flow-ui` (`f7699cc`). Pull request 9 is still open, so the M7 pull request targets that branch. `origin/main` is the M5 merge only. Save version 5 adds the exit log. Accuracy for the live grade is valid rows over 400, because the library does not count wrong placements separately. | Branching from main would drop the menu and save version 4. | Retarget the pull request at `main` after M6 merges. |
| D-M7-AUDIO ⚠ | The bed is a generated PCM wave (`USoundWaveProcedural` in `EndgameSubsystem`), not a MetaSound asset. Completion, reverb, music, ambience, zone pitch and the row chime are the mix parameters a MetaSound graph would expose. Reverb is a tracked parameter and a HUD number; it is not a convolution send. M7b plays `MS_LibraryBed` when that asset loads and keeps this wave only as the fallback. | Text agents must not author `.uasset` files, and no CC0 loop was downloaded. | Route reverb through an audio submix. The graph itself is `Tools/create_atmosphere_assets.py`. |
| D-M7-VFX ⚠ | Valid-row glow, dust, floor reveal and zone restoration are scalars on `FAtmosphereMix` plus one foyer point light. There is no Niagara system. The Special Stage is the unlocked ultimate on the rules object, not a second map. M7b spawns `NS_RowGlow`, `NS_Dust`, `NS_FloorReveal` and `NS_ZoneRestore` from the same mix when those assets load. The foyer light remains the fallback. | A Niagara system is a binary asset. Four hundred row lights would break the light budget in D-LIGHT-BUDGET. | The systems are generated by `Tools/create_atmosphere_assets.py` and `-run=CreateAtmosphereFx`. |
| D-M8-BASE ⚠ | `feat/m8-achievements` starts at `feat/m7-atmosphere-endgame` (`1ca507b`). Pull request 10 is still open, so the M8 pull request targets that branch. `origin/main` is the M5 merge. Save version 6 adds `bEverValidAtExit` and the odd-find list. | Branching from main would drop the exit door and the menu. | Retarget the pull request at `main` after M7 merges. |
| D-M8-NAMES ⚠ | The board uses our own titles and condition sentences. The twelve conditions keep the ids in `achievements.json`. The original Steam titles stay on the denylist and are not shown. | `Tools/tests/original_names.txt` forbids those phrases in player-facing text. | None. The ids already name the conditions. |
| D-M8-STEAM ⚠ | `IAchievementBackend` has a local implementation. `FSteamAchievementBackend` compiles only when `SHELFWRIGHT_WITH_STEAM` is 1. This build leaves the flag at 0 and does not log into Steam. | The acceptance needs a backend with no Steam. | Set the environment variable and fill the Steam class when a login is available. |
| D-M7B-BASE ⚠ | `feat/m7b-audio-vfx` starts at `feat/m8-achievements` (`533b720`). Pull requests 10 and 11 are still open, so the M7b pull request targets `feat/m8-achievements`. `origin/main` is the M5 merge. No new save fields. | The MetaSound and Niagara systems need the M7 mix, which is not on main. | Retarget the pull request at `main` after M8 merges. |
| D-M7B-EMITTER ⚠ | Each Niagara system copies the engine Minimal emitter (`/Niagara/DefaultAssets/Templates/Emitters/Minimal`) and then adds the five User parameters. A from-scratch emitter from `InitializeEmitter` has no graph source and crashes `AddEmitterHandle`. | The copy is the smallest sprite emitter the editor will save. The module scripts stay in the engine and are not committed. | Replace the copy with a graph we build once that path stops crashing. |
| D-M7B-BUDGET ⚠ | Row glow is a Niagara sprite on the nearest valid rows, capped at 8, 24, 64 and 128 for quality presets 0 through 3. Dust, floor and zone rates use 0.35, 0.55, 0.8 and 1.0. `fx.Niagara.QualityLevel` follows the same preset. Measured on the RTX 5060 Ti only. | D-LIGHT-BUDGET forbids a light on every row. A 2060-class card has not run this scene. | Re-measure on a 2060-class GPU and lower the caps if the frame time misses 16.6 ms. |
| D-LAYOUT-AABB ⚠ | A zone AABB is every row of that zone plus the zone anchor, expanded by 50 cm. The anchor is inside the box so the foyer floor slab covers the player start at (200, 0, 120). | The row grid starts 200 cm north-east of the anchor; a row-only box would leave that start in the air. | Stop passing the anchor into the point list in `Tools/shelfwright/layout.py` if the slab should hug the rows only. |
