# Engine notes (Unreal Engine 5.8.x)

Source for every line below: Epic documentation pages opened with `?application_version=5.8`, read on 28 Nov 2026, not run. Anything not stated by a page is UNVERIFIED. The human fills the "Result on PC" column in `docs/HUMAN_TODO.md` step by step and copies findings here.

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
| `IMPLEMENT_PRIMARY_GAME_MODULE(..., "Librarian")` game name argument | UNVERIFIED-COMPILE |
| Automation test flags `EAutomationTestFlags::EditorContext \| ProductFilter` | UNVERIFIED-COMPILE |
| `Optional: true` on a plugin reference | UNVERIFIED |
| `UnrealBuildTool -mode=GenerateClangDatabase` for clangd | Not in the 5.8 pages read. Use `Tools/gen_compile_commands.ps1 -Check`. |
| Engine path lookup in `Tools/ue-env.ps1` (registry keys for launcher and GUID-registered builds) | UNVERIFIED on Windows |
| `Tools/test.ps1` headless automation command line (`-ExecCmds`, `-nullrhi`, `-ReportExportPath`) | UNVERIFIED |

## Open items to resolve on the PC (each becomes a line here)

1. Real engine version behind the GUID association.
2. Whether `ModelContextProtocol` and `AllToolsets` load, and the real tool names.
3. Name and location of the file `GenerateClientConfig Cursor` writes.
4. Whether `GenerateClangDatabase` exists and clangd resolves Unreal headers.
5. Clean build of `LibrarianEditor Win64 Development`; the toolset UnrealBuildTool selected.
6. Package an empty map.
7. M0c measurements.
