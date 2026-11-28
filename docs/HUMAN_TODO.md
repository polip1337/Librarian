# Human to-do

Only the steps an agent cannot do: they need Windows, a GPU, an Epic or Steam login, money, or a decision that is yours. Do them in order. After each, paste the result where the last column says. Commands are PowerShell, run from the repository root unless stated. Everything here is UNVERIFIED until you run it.

**Update 28 Nov 2026 (late):** a session was told it was running on your Windows PC, but it was still the Linux cloud VM (`uname` printed Linux, no `C:` drive, no engine). So none of the PC steps below were run. They must run in a Cursor session opened locally on the Windows machine. In that session an agent can do steps 1 to 7, 9 and 11 itself: `pwsh Tools\run_m0_pc_checks.ps1` runs them in order and writes evidence to `docs/evidence/m0/` (UNVERIFIED script; parse-checked and dry-run against a fake engine only). Steps 8, 10, 12 to 14 need you or the editor GUI. M0b and M0c are plans only: `docs/spikes/M0b_PLAN.md`, `docs/spikes/M0c_PLAN.md`.

Recommended parent model for the next phase: Claude Sonnet 5.5 (high) for steps 1 to 12 (M0 on the PC); switch to Claude Fable 5.2 (high) for the M0c and M0b decisions.

| # | Step | Command or action | Record the result in |
|---|---|---|---|
| 1 | Pull the branch | `git fetch origin; git checkout cursor/shelfwright-plan-1234; git lfs install; git lfs pull` | - |
| 2 | Find out which engine `Librarian.uproject` really uses. Its `EngineAssociation` is a GUID, so it is a registered source or custom build. | `Get-ItemProperty 'HKCU:\Software\Epic Games\Unreal Engine\Builds'` shows the path; then `Get-Content '<path>\Engine\Build\Build.version'`. If it is not 5.8.x, install 5.8 (newest hotfix) from the Epic Games Launcher and right-click `Librarian.uproject` > Switch Unreal Engine version. | `docs/ENV.md` (engine row) |
| 3 | Install Visual Studio 2026 with the C++ game-development workload, the MSVC 14.50 toolset (individual component), Windows SDK 10.0.26100 or newer and .NET 10. Optionally LLVM 20.1.8 for clangd. Do not let 14.51 be the only toolset. | Visual Studio Installer | `docs/ENV.md` (toolchain) |
| 4 | Compare our `Source/Librarian.Target.cs` and `Source/LibrarianEditor.Target.cs` with the target files in one of the engine's C++ templates under `<UE>\Templates\` (template folder names UNVERIFIED). Copy the exact `DefaultBuildSettings` and `IncludeOrderVersion` values it uses, replacing `Latest`. | Open both files side by side | `docs/ENGINE_NOTES.md` |
| 5 | Build the editor target. Expect exit code 0. | `pwsh Tools\build.ps1` (or `powershell -File Tools\build.ps1`) | Last 30 lines of the log to `docs/evidence/m0/build.txt`; the toolset line to `docs/ENGINE_NOTES.md` |
| 6 | Open the editor and read the Output Log for plugin warnings. `ModelContextProtocol` and `AllToolsets` are listed as optional; confirm they load or say they are missing. | `& '<UE>\Engine\Binaries\Win64\UnrealEditor.exe' .\Librarian.uproject` | `docs/ENGINE_NOTES.md` |
| 7 | Run the automation smoke test. Expect `Shelfwright.Smoke.ModuleLoaded` to pass. | `pwsh Tools\test.ps1` | `docs/evidence/m0/tests.txt` |
| 8 | Unreal MCP. In the editor: Editor Preferences > General > Model Context Protocol > turn on Auto Start Server (default off in 5.8), restart the server. Run the console command `GenerateClientConfig Cursor` (prefix and exact name UNVERIFIED; the Output Log says where the file went). Open the folder in Cursor and ask the agent to "list toolsets". | Editor and Cursor | The file name and path, and the real tool names, in `docs/ENGINE_NOTES.md` |
| 9 | clangd. Install the clangd extension in Cursor. First check the mode exists, then generate. | `pwsh Tools\gen_compile_commands.ps1 -Check` then `pwsh Tools\gen_compile_commands.ps1` | `docs/ENGINE_NOTES.md` (does `GenerateClangDatabase` exist; does go-to-definition on `AActor` work) |
| 10 | **Before any packaged run, back up the original game's data.** An Unreal project named Librarian packages to the same folder name the original game reportedly uses. | `if (Test-Path "$env:LOCALAPPDATA\Librarian") { Copy-Item -Recurse "$env:LOCALAPPDATA\Librarian" "$env:USERPROFILE\Desktop\Librarian-backup" }` | - |
| 11 | Package. There is no empty map yet, so use the template map as a stand-in. | `pwsh Tools\package.ps1 -Map /Game/FirstPerson/Lvl_FirstPerson` | `docs/evidence/m0/package.txt`; run the packaged exe once and note whether it starts |
| 12 | Subagent smoke test. In Cursor give each of the five agents in `.cursor/agents/` a trivial task (for example "state your model and list the files you may edit") and read the model on the task card. | Cursor | Table in `docs/AGENTS.md` |
| 13 | **Send me the exact model-ID strings** Cursor accepts in a subagent's `model:` field for: Claude Fable 5.2 (high), Claude Sonnet 5.5 (high), Claude Opus 5.5 (medium and high). Agents will not guess them. | Cursor model picker or docs | Message to the agent; it will edit the five files |
| 14 | Tell me which GPU is in the development PC, and whether a GTX 1080 class card is available for the Compat spike. | - | `docs/ENV.md` |
| 15 | Check the first CI run on the pull request (Actions tab). It runs on GitHub, not here. | GitHub | PR comment |

## Decisions that are yours

| Topic | Question | Agent default if you do nothing |
|---|---|---|
| Repository and project name | Rename `Librarian` to `Shelfwright`? Before the first save code (M6) is wise because of the save-folder collision. To do it: `git mv Librarian.uproject Shelfwright.uproject; git mv Source/Librarian.Target.cs Source/Shelfwright.Target.cs; git mv Source/LibrarianEditor.Target.cs Source/ShelfwrightEditor.Target.cs`, then rename the classes inside to `ShelfwrightTarget` and `ShelfwrightEditorTarget`, change `"Librarian"` in `Source/Shelfwright/Private/Shelfwright.cpp`, `ActiveGameNameRedirects` in `Config/DefaultEngine.ini`, and `Tools/ue-env.ps1`. Rename the GitHub repository in its settings if you wish. | Keep the name (D-REPO) |
| First Person template content | Epic's template content is in a public repository. Check Epic's terms for redistribution. Delete it yourself when ready; agents will not. | Keep (D-TEMPLATE) |
| Free Fab downloads | Optional: add the free listings in `docs/ASSETS.md` (free Megascans, two free candidates) to your Fab library and import them into `Content/ThirdParty/Fab/`. They stay local, never committed. Needs your Epic login. | Not downloaded; procedural and CC0 assets are used |
| Cursor plan and budget | Which plan, and is there a spending cap? Claude models need a plan that allows third-party models. | Unknown |
| Epic and Steam logins | Needed only for the free Fab downloads above and for any Steam integration test. No agent will log in. | Not used |

## Things that need nothing from you but are not done

- Everything marked UNVERIFIED-COMPILE has never been compiled.
- M0b (book store spike), M0c (lighting spike) and M2 onward have not been started and will not be without you.
