# UNVERIFIED: written on Linux, never executed. Runs Python tests, then Unreal automation tests headless.
param(
    [string]$EngineRoot,
    [string]$Filter = 'Shelfwright',
    [switch]$PythonOnly
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'ue-env.ps1')

Push-Location $script:RepoRoot
try {
    python -m pytest
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if ($PythonOnly) { exit 0 }

    $root = Get-EngineRoot -EngineRoot $EngineRoot
    Assert-Engine58 -Root $root
    $exe = Join-Path $root 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $report = Join-Path $script:RepoRoot 'Saved\AutomationReports'
    $log = New-LogPath 'automation'

    & $exe $script:ProjectFile "-ExecCmds=Automation RunTests $Filter; Quit" `
        -unattended -nullrhi -nosplash -NoSound "-ReportExportPath=$report" "-abslog=$log"
    $code = $LASTEXITCODE
    Write-Host "Automation log: $log (exit code $code)"
    exit $code
} finally {
    Pop-Location
}
