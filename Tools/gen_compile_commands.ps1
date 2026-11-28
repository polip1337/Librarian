# UNVERIFIED: written on Linux, never executed. Generates compile_commands.json for clangd (decision D4).
# The -mode=GenerateClangDatabase option is not confirmed for 5.8 in the pages read; run with -Check first.
param(
    [string]$EngineRoot,
    [string]$Target = 'LibrarianEditor',
    [switch]$Check
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'ue-env.ps1')

$root = Get-EngineRoot -EngineRoot $EngineRoot
Assert-Engine58 -Root $root
$ubt = Join-Path $root 'Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe'
if (-not (Test-Path $ubt)) { throw "UnrealBuildTool not found at $ubt" }

if ($Check) {
    & $ubt -Help 2>&1 | Select-String -Pattern 'ClangDatabase' | ForEach-Object { $_.Line }
    Write-Host 'If nothing was printed above, GenerateClangDatabase is unavailable; record that in docs/ENGINE_NOTES.md.'
    exit 0
}

& $ubt -mode=GenerateClangDatabase "-project=$script:ProjectFile" $Target Win64 Development "-OutputDir=$script:RepoRoot"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$out = Join-Path $script:RepoRoot 'compile_commands.json'
if (-not (Test-Path $out)) { throw "Expected $out was not produced." }
Write-Host "Wrote $out ($((Get-Item $out).Length) bytes). Reload the clangd language server in Cursor."
