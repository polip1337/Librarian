# Environment record

Recorded 28 Nov 2026 by a cloud agent. Commands and results below were run in this environment unless marked UNVERIFIED.

## Repository (as it is now)

| Item | Value | Source |
|---|---|---|
| Remote | `github.com/polip1337/Librarian`, **public**, default branch `main` | `gh repo view --json visibility,defaultBranchRef` printed `PUBLIC`, `main` |
| `origin/main` | `3eaa997` "Initial Unreal project with Git LFS", konra, 28 Nov 2026 21:23 Europe/Warsaw (unrelated to the earlier `c110fc9` README commit; merged into this branch with `--allow-unrelated-histories` as `2ad6528`) | `git log origin/main` |
| Project file | `Librarian.uproject`, `FileVersion` 3 | read |
| `EngineAssociation` | GUID `{8C1F2AAE-4CA6-7D6C-A9FE-A0BF8991D347}`, not a version string. This means a registered source or custom engine build. Engine version is UNVERIFIED. | read |
| Plugins in the owner's file | `ModelingToolsEditorMode` (Editor only), `GameplayStateTree` | read |
| Template | Blueprint-only First Person template, no `Source/`. Asset headers show `++UE5+Dev-Release-5.6` (strings search of a few fetched assets); this proves the template was saved by 5.6, not which engine the owner runs. | `strings` on fetched assets |
| Content | 239 tracked files under `Content/`, 238 are LFS pointers (`git lfs ls-files` printed 238), about 134 MB | counted |
| LFS rules in the owner's `.gitattributes` | tga, psd, hdr, png, mp3, fbx, wav, exr, uasset, umap. Appended by us: jpg, jpeg, tif, tiff, ogg, flac, mp4, ttf, otf, blend, abc. | `git cat-file` |
| `.gitignore` | Owner's: starts with a UTF-8 byte order mark, ignores `Binaries/`, `DerivedDataCache/`, `Intermediate/`, `Saved/`, `Build/`, `.vs/`, `.idea/`, solution files. Appended: Fab and Megascans paths, generated tooling files, Python caches. | read |
| Rendering config in the owner's `DefaultEngine.ini` | DX12 with SM6, `r.RayTracing=True` (now False, D2), Substrate on, Lumen GI and reflections, Virtual Shadow Maps, static lighting off | read |

## Which paths follow the target layout (brief Section 4.2)

| Path | State |
|---|---|
| `Librarian.uproject`, `Config/`, `Content/` | Owner's; `.uproject` and two ini files edited, see `docs/DECISIONS.md` |
| `Source/Shelfwright/`, `Source/ShelfwrightEditor/` | Added (UNVERIFIED-COMPILE) |
| `Content/Shelfwright/{Core,Player,Library,Books,Spells,UI,Audio,VFX,Maps,Data}` | Added as empty folders with `.gitkeep` |
| `Content/ThirdParty/<Vendor>/` | Not created; Fab path is git-ignored |
| `Data/`, `Tools/`, `docs/`, `.cursor/`, `AGENTS.md`, `.github/` | Added |
| `Tools/gen_compile_commands.ps1`, `build.ps1`, `test.ps1`, `package.ps1` | Added (parse-checked, never run against an engine) |

## This machine

| Item | Result | Command |
|---|---|---|
| OS | Linux 6.12.113+, Ubuntu 24.04.5, 4 CPUs, 15 GB RAM | `uname -sr`, `nproc`, `free -g` |
| Python | 3.12.3. Project requires 3.11+. | `python3 --version` |
| git, git-lfs | 2.43.0, 3.8.1 | `git --version`, `git lfs version` |
| PowerShell | not installed; 7.7.0 downloaded to `/tmp/pwsh` for parse checks only | `/tmp/pwsh/pwsh -Command '$PSVersionTable.PSVersion'` printed 7.7.0 |
| Unreal Engine, Visual Studio, MSVC, `cl`, `msbuild`, `nvidia-smi`, GPU | none found | `which`; no `Engine/Build/Build.version` found |
| clang | present at `/usr/bin/clang` (not used) | `which clang` |

**Consequence.** This environment cannot compile C++, open the editor, run PIE, run Unreal MCP or package. Everything that needs those is written as text, marked UNVERIFIED-COMPILE or UNVERIFIED, and its Windows steps are in `docs/HUMAN_TODO.md`. Engine-independent work (Python generator, validator, solver, tests, CI) was run here.

## Windows toolchain requirements (from the 5.8 pages, read not run)

Visual Studio 2026 for general development (2022 only for Nintendo and old AGDE); MSVC minimum 14.38, recommended 14.50; Windows SDK minimum 10.0.22621.0, recommended 10.0.26100 or newer; LLVM minimum 18.1.8, recommended 20.1.8 (useful for clangd); .NET 10.0 for VS 2026.

## Re-check, 28 Nov 2026 late

A later session was told it ran on the owner's Windows PC. It did not: `uname -a` printed `Linux cursor 6.12.113+ ... x86_64 GNU/Linux`, `/mnt/c` does not exist, and `find / -maxdepth 4 -name UnrealEditor* -o -name Build.version` found nothing. Engine version, build, tests, clangd database, Unreal MCP and packaging therefore remain UNVERIFIED.

## Development PC (measured 29 Nov 2026)

| Item | Value | Source |
|---|---|---|
| OS | Windows 10 (10.0.19045) | session info |
| CPU, RAM | AMD Ryzen 7 3700X (8 cores), 32 GB | `Get-CimInstance Win32_Processor`, `Win32_ComputerSystem` |
| GPU | NVIDIA GeForce RTX 5060 Ti, 16,311 MiB, driver 596.36 | `nvidia-smi` |
| Engine | 5.8.4, promoted build, `C:/Program Files/Epic Games/UE_5.8` | `docs/evidence/m0/Build.version.txt` |
| Toolchain | Visual Studio 2026 Community, MSVC **14.51.36256** (UBT: "not a preferred version"; 14.50 preferred, 14.39 rejected), Windows SDK 10.0.22621 | `docs/evidence/m0/build-editor-tail.txt` |
| LLVM / clangd | 20.1.8, installed with winget during M0 (free, no login) | `docs/evidence/m0/clangd-*.txt` |
| Python in editor | 3.11.8 | editor log |

**Consequence for the GPU tiers (D2).** The 5060 Ti is well above the Standard target (RTX 2060 / RX 6600). M0b and M0c numbers here are upper bounds on speed; see `docs/spikes/M0_RESULTS.md`. A GTX 1080 class card is not available, so Compat is undecided.

**Superseded.** The sections above titled "Consequence", "Windows toolchain requirements" and "Re-check, 28 Nov 2026 late" describe the cloud VM; the PC record in this section and `docs/ENGINE_NOTES.md` replace them. The repository facts above are unchanged, except that the engine version is now known (5.8.4).
