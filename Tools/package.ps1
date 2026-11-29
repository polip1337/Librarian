# Verified on Windows 5.8.4 (see docs/evidence/m0). Cooks and packages a Win64 build with RunUAT.
param(
    [string]$EngineRoot,
    [ValidateSet('Development', 'Shipping')][string]$Configuration = 'Development',
    [string]$Map,
    [string]$ArchiveDir,
    [switch]$WithSteam,
    [switch]$SkipBuildEditor   # use when the editor target is already built or an open editor has Live Coding on
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'ue-env.ps1')

$root = Get-EngineRoot -EngineRoot $EngineRoot
Assert-Engine58 -Root $root
if ($WithSteam) { $env:SHELFWRIGHT_WITH_STEAM = '1' }
if (-not $ArchiveDir) { $ArchiveDir = Join-Path $script:RepoRoot 'Saved\Packaged' }

$uat = Join-Path $root 'Engine\Build\BatchFiles\RunUAT.bat'
$log = New-LogPath 'package'
$uatArgs = @(
    'BuildCookRun', "-project=$script:ProjectFile", '-noP4', '-platform=Win64',
    "-clientconfig=$Configuration", '-build', '-cook', '-stage', '-pak', '-archive',
    "-archivedirectory=$ArchiveDir", '-utf8output'
)
if ($Map) { $uatArgs += "-map=$Map" }
if ($SkipBuildEditor) { $uatArgs += '-SkipBuildEditor' }

& $uat @uatArgs 2>&1 | Tee-Object -FilePath $log
$code = $LASTEXITCODE
Write-Host "Package log: $log (exit code $code); output in $ArchiveDir"
exit $code
