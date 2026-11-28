# UNVERIFIED: written on Linux, never executed. Builds the editor target (default) with UnrealBuildTool.
param(
    [string]$EngineRoot,
    [string]$Target = 'LibrarianEditor',
    [ValidateSet('Development', 'DebugGame', 'Shipping')][string]$Configuration = 'Development',
    [switch]$WithSteam
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'ue-env.ps1')

$root = Get-EngineRoot -EngineRoot $EngineRoot
Assert-Engine58 -Root $root
if ($WithSteam) { $env:SHELFWRIGHT_WITH_STEAM = '1' }

$log = New-LogPath 'build'
$bat = Join-Path $root 'Engine\Build\BatchFiles\Build.bat'
& $bat $Target Win64 $Configuration "-Project=$script:ProjectFile" -WaitMutex -NoHotReloadFromIDE 2>&1 | Tee-Object -FilePath $log
$code = $LASTEXITCODE

Select-String -Path $log -Pattern 'toolchain|MSVC|Using ' -SimpleMatch:$false | Select-Object -First 10 | ForEach-Object { $_.Line }
Write-Host "Build log: $log (exit code $code)"
exit $code
