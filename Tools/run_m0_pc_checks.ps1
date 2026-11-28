# UNVERIFIED: written on Linux, never executed. Runs every scriptable M0 PC check in order and records evidence.
# Usage (Windows, repo root): pwsh Tools\run_m0_pc_checks.ps1 [-EngineRoot <path>] [-SkipPackage]
# Steps that need the editor GUI (Unreal MCP, Output Log reading) are not scripted; see docs/HUMAN_TODO.md.
param(
    [string]$EngineRoot,
    [switch]$SkipPackage,
    [string]$PackageMap = '/Game/FirstPerson/Lvl_FirstPerson'
)
$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'ue-env.ps1')

$ev = Join-Path $script:RepoRoot 'docs\evidence\m0'
New-Item -ItemType Directory -Force -Path $ev | Out-Null
$summary = New-Object System.Collections.Generic.List[string]
$summary.Add("# M0 PC checks, run $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss zzz')")
$summary.Add("Host: $([System.Environment]::OSVersion.VersionString), PowerShell $($PSVersionTable.PSVersion)")
$summary.Add("Git HEAD: $(git -C $script:RepoRoot rev-parse HEAD)")

function Step([string]$Name, [scriptblock]$Body, [string]$File) {
    Write-Host "== $Name"
    $out = Join-Path $ev $File
    $code = 0
    try {
        & $Body 2>&1 | Tee-Object -FilePath $out | Out-Host
        $code = if ($null -ne $LASTEXITCODE) { $LASTEXITCODE } else { 0 }
    } catch {
        $_ | Out-String | Tee-Object -FilePath $out -Append | Out-Host
        $code = 1
    }
    $summary.Add("| $Name | exit $code | docs/evidence/m0/$File |")
    return $code
}

$summary.Add('')
$summary.Add('| Step | Result | Evidence |')
$summary.Add('|---|---|---|')

$root = $null
[void](Step 'Locate engine and read Build.version' {
    $script:root = Get-EngineRoot -EngineRoot $EngineRoot
    Write-Host "Engine root: $script:root"
    Get-Content -Raw (Join-Path $script:root 'Engine\Build\Build.version')
    Assert-Engine58 -Root $script:root
} 'engine-version.txt')
if (-not $script:root) { $summary | Set-Content (Join-Path $ev 'summary.md'); Write-Host 'No engine found; stopping.'; exit 1 }

$buildCode = Step 'Build LibrarianEditor Win64 Development' { & (Join-Path $PSScriptRoot 'build.ps1') -EngineRoot $script:root } 'build.txt'
if ($buildCode -eq 0) {
    [void](Step 'Automation tests (Shelfwright.*)' { & (Join-Path $PSScriptRoot 'test.ps1') -EngineRoot $script:root } 'tests.txt')
    [void](Step 'clangd: is GenerateClangDatabase available' { & (Join-Path $PSScriptRoot 'gen_compile_commands.ps1') -EngineRoot $script:root -Check } 'clangd-check.txt')
    [void](Step 'clangd: generate compile_commands.json' { & (Join-Path $PSScriptRoot 'gen_compile_commands.ps1') -EngineRoot $script:root } 'clangd-generate.txt')
    if (-not $SkipPackage) {
        [void](Step 'Package Win64 Development (stand-in map)' { & (Join-Path $PSScriptRoot 'package.ps1') -EngineRoot $script:root -Map $PackageMap } 'package.txt')
    }
} else {
    $summary.Add('Build failed; later steps skipped.')
}

$summary | Set-Content (Join-Path $ev 'summary.md')
Write-Host "Summary: $(Join-Path $ev 'summary.md')"
