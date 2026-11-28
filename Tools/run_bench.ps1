# Runs one M0b or M0c measurement pass in the packaged Development build and collects the CSV.
# Needs Saved\Packaged from Tools\package.ps1. Close other GPU-heavy apps first; note what else is open in the results.
# Usage:
#   Tools\run_bench.ps1 -Mode M0b -Variant A
#   Tools\run_bench.ps1 -Mode M0b -Variant B
#   Tools\run_bench.ps1 -Mode M0c
param(
    [Parameter(Mandatory)][ValidateSet('M0b', 'M0c')][string]$Mode,
    [ValidateSet('A', 'B')][string]$Variant = 'B',
    [int]$ResX = 1920,
    [int]$ResY = 1080,
    [int]$TimeoutSec = 600,
    [string]$Extra = ''
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$pkg = Join-Path $repo 'Saved\Packaged\Windows'
$stub = Join-Path $pkg 'Librarian.exe'
if (-not (Test-Path $stub)) { throw "No package at $pkg. Run Tools\package.ps1 -Map /Game/Shelfwright/Maps/L_Empty -SkipBuildEditor first." }

$outDir = Join-Path $repo 'docs\spikes\data'
New-Item -ItemType Directory -Force $outDir | Out-Null
$name = if ($Mode -eq 'M0b') { "M0b_$Variant" } else { 'M0c' }
$csv = Join-Path $outDir "$name.csv"
Remove-Item $csv -ErrorAction SilentlyContinue

function Smi {
    $q = & nvidia-smi --query-gpu=memory.used,utilization.gpu,clocks.sm,clocks.max.sm,temperature.gpu,power.draw --format=csv,noheader,nounits 2>$null
    if ($q) { ($q -split ',').ForEach({ [double]$_.Trim() }) } else { @(0, 0, 0, 0, 0, 0) }
}
$base = Smi
Write-Host ("baseline VRAM used (MB): {0}" -f $base[0])

$args = @('/Game/Shelfwright/Maps/L_Empty', '-windowed', "-ResX=$ResX", "-ResY=$ResY", '-nosound', '-nosplash', '-unattended',
    "-SWBench=$Mode", "-SWVariant=$Variant", "-SWOut=`"$csv`"", '-log')   # quoted: the repo path has a space
if ($Extra) { $args += $Extra.Split(' ') }
$start = Get-Date
$null = Start-Process -FilePath $stub -ArgumentList $args -PassThru
Start-Sleep -Seconds 5

$peakVram = $base[0]; $peakUtil = 0; $minClk = 99999; $maxClk = 0; $maxPower = 0; $maxTemp = 0
while ($true) {
    if (Test-Path $csv) { Start-Sleep -Seconds 2; break }
    if (((Get-Date) - $start).TotalSeconds -gt $TimeoutSec) { Write-Warning 'timeout'; break }
    $game = Get-Process Librarian -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$pkg*" }
    if (-not $game -and ((Get-Date) - $start).TotalSeconds -gt 20) { Write-Warning 'game process ended without a CSV'; break }
    $s = Smi
    $peakVram = [Math]::Max($peakVram, $s[0]); $peakUtil = [Math]::Max($peakUtil, $s[1])
    if ($s[2] -gt 0) { $minClk = [Math]::Min($minClk, $s[2]); $maxClk = [Math]::Max($maxClk, $s[2]) }
    $maxPower = [Math]::Max($maxPower, $s[5]); $maxTemp = [Math]::Max($maxTemp, $s[4])
    Start-Sleep -Seconds 2
}
Get-Process Librarian -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$pkg*" } | Stop-Process -Force -ErrorAction SilentlyContinue

if (Test-Path $csv) {
    Add-Content $csv ("# vram_baseline_mb={0} vram_peak_mb={1} vram_delta_mb={2} gpu_util_peak_pct={3} sm_clock_mhz_min={4} sm_clock_mhz_max={5} power_peak_w={6} temp_peak_c={7}" -f `
        $base[0], $peakVram, ($peakVram - $base[0]), $peakUtil, $minClk, $maxClk, $maxPower, $maxTemp)
    Write-Host "Wrote $csv"
    Get-Content $csv
} else {
    throw 'No CSV was produced. Check Saved\Packaged\Windows\Librarian\Saved\Logs.'
}
