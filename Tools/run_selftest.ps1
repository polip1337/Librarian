# Runs the in-game self test (rendering on, standalone game mode of the editor binary) and reports its result.
#   Tools\run_selftest.ps1 -Name M2 -Map /Game/Shelfwright/Maps/L_Slice
# The self test (Source/Shelfwright/Private/Dev/SelfTest.cpp) logs SW_SELFTEST lines, writes screenshots to
# Saved/SelfTest/<Name>/ and ends with SW_SELFTEST_DONE result=PASS|FAIL. Exit code 0 only on PASS.
param(
    [Parameter(Mandatory)][string]$Name,
    [Parameter(Mandatory)][string]$Map,
    [int]$TimeoutSec = 300,
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [string]$Extra = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$log = Join-Path $root "Saved\Logs\selftest-$Name.log"
$shots = Join-Path $root "Saved\SelfTest\$Name"
if (Test-Path $shots) { Remove-Item $shots -Recurse -Force }
$args_ = @("`"$root\Librarian.uproject`"", $Map, '-game', "-SWSelfTest=$Name", '-windowed', '-ResX=1280', '-ResY=720',
    '-nosound', '-unattended', '-nosplash', "-abslog=`"$log`"")
if ($Extra) { $args_ += $Extra.Split(' ') }
$p = Start-Process $exe -ArgumentList $args_ -PassThru
$t = 0
while (-not $p.HasExited -and $t -lt $TimeoutSec) {
    Start-Sleep 3; $t += 3
    if ((Test-Path $log) -and (Select-String $log -Pattern 'SW_SELFTEST_DONE' -Quiet)) { break }
}
Start-Sleep 3
if (-not $p.HasExited) { Stop-Process $p -Force }
$done = Select-String $log -Pattern 'SW_SELFTEST_DONE' | Select-Object -Last 1
Write-Host "waited ${t}s; log: $log"
if ($done) { Write-Host $done.Line } else { Write-Host 'NO SW_SELFTEST_DONE line (crash or timeout)' }
if ($done -and $done.Line -match 'result=PASS') { exit 0 } else { exit 1 }
