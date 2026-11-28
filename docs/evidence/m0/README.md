# M0 evidence (run on the owner's Windows PC, 29 Nov 2026)

Raw logs stay local in `Saved/evidence_raw/m0/` (git-ignored; they contain user names and paths). The files here are trimmed, with the user name replaced by `<user>`.

| Claim | Command or action | Evidence file |
|---|---|---|
| Engine is 5.8.4, promoted build | read `Engine/Build/Build.version` | `Build.version.txt` |
| Editor target builds, exit 0 | `Tools/build.ps1` (UBT, MSVC 14.51.36256 selected) | `build-editor-tail.txt` |
| Game target builds with bench code | UBT `Librarian Win64 Development` | `build-game-bench-tail.txt` |
| Smoke test passes headless | `Tools/test.ps1` (`UnrealEditor-Cmd`, `Automation RunTests Shelfwright`, `-nullrhi`) | `tests-headless-tail.txt` |
| clangd database generated, clangd parses engine headers | `UnrealBuildTool -mode=GenerateClangDatabase`, `clangd --check` | `clangd-generate-tail.txt`, `clangd-check-tail.txt` |
| Unreal MCP server runs and lists toolsets | editor with `-ModelContextProtocolStartServer`; `Tools/mcp_call.ps1` | `mcp-list_toolsets.json`, `mcp-describe-*.txt`, `mcp-enabled-plugins.txt` |
| Test run through MCP | `AutomationTestToolset` `RunTestsByFilter` | `mcp-run-tests.txt`, `mcp-test-results.txt` (1 passed, 0 failed) |
| Empty map packaged and started | `Tools/package.ps1 -SkipBuildEditor` on `/Game/Shelfwright/Maps/L_Empty`, then run `Librarian.exe` | `package-tail.txt`, `packaged-run-tail.txt` |
| Bench packaged | same, with bench assets in `DirectoriesToAlwaysCook` | `package-bench-tail.txt` |
| M0b and M0c numbers | `Tools/run_bench.ps1` | `../../spikes/data/*.csv`, analysis in `../../spikes/M0_RESULTS.md` |

Not run, still UNVERIFIED: the new `Shelfwright.Bench.Stats` automation test (the editor target cannot be rebuilt while the owner's editor with Live Coding is open); Cursor subagent smoke test; first-launch of the editor GUI by a human.
