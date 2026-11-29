# Runs the in-game self test inside a real Play In Editor session, driven through Unreal MCP.
#   Tools\run_pie_selftest.ps1 -Name M2 -Map /Game/Shelfwright/Maps/L_Slice
# Starts an editor with the MCP server on port 8000 (do not run while another editor holds that port), calls
# EditorToolset.EditorAppToolset StartPIE, waits for SW_SELFTEST_DONE in the log, then stops ONLY the editor it started.
# Screenshots land in Saved/SelfTest/<Name>/. Exit code 0 only on result=PASS.
param(
    [Parameter(Mandatory)][string]$Name,
    [Parameter(Mandatory)][string]$Map,
    [int]$TimeoutSec = 400,
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [int]$Port = 8000
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$log = Join-Path $root "Saved\Logs\pie-$Name.log"
$shots = Join-Path $root "Saved\SelfTest\$Name"
if (Test-Path $shots) { Remove-Item $shots -Recurse -Force }
if (Test-Path $log) { Remove-Item $log -Force }
$p = Start-Process $exe -ArgumentList @("`"$root\Librarian.uproject`"", $Map, '-ModelContextProtocolStartServer',
    "-ModelContextProtocolPort=$Port", "-SWSelfTest=$Name", '-nosplash', '-unattended', "-abslog=`"$log`"") -PassThru
try {
    # Wait for the map to be loaded (the log says so), then for the MCP endpoint.
    $t = 0
    while ($t -lt 240 -and -not ((Test-Path $log) -and (Select-String $log -Pattern 'LogAudio: Display: Audio Device .* registered with world' -Quiet))) { Start-Sleep 3; $t += 3 }
    Start-Sleep 15   # let the Python toolsets register
    $argsJson = '{\"toolset_name\":\"EditorToolset.EditorAppToolset\",\"tool_name\":\"StartPIE\",\"arguments\":{\"options\":{\"bSimulate\":false,\"warmupSeconds\":2}}}'
    $out = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'mcp_call.ps1') -Tool call_tool -ArgumentsJson $argsJson -Port $Port 2>&1 | Out-String
    Write-Host "StartPIE -> $($out.Trim())"
    $t = 0
    while ($t -lt $TimeoutSec -and -not (Select-String $log -Pattern 'SW_SELFTEST_DONE' -Quiet)) { Start-Sleep 3; $t += 3 }
    Start-Sleep 2
}
finally {
    if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force }
}
$done = Select-String $log -Pattern 'SW_SELFTEST_DONE' | Select-Object -Last 1
$pieWorld = Select-String $log -Pattern 'SW_SELFTEST armed map=UEDPIE' -Quiet
Write-Host "log: $log; PIE world used: $pieWorld"
if ($done) { Write-Host $done.Line } else { Write-Host 'NO SW_SELFTEST_DONE line (crash or timeout)' }
if ($done -and $pieWorld -and $done.Line -match 'result=PASS') { exit 0 } else { exit 1 }
