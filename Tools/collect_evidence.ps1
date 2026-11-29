# Copies a milestone's self-test evidence into docs/evidence/<name>/ : screenshots downscaled to 800 px wide,
# the SW_SELFTEST log lines (user name removed), the newest automation test results, and any Saved/Bench CSV.
#   Tools\collect_evidence.ps1 -Name M3 [-Prefix pie_]
param(
    [Parameter(Mandatory)][string]$Name,
    [string]$Prefix = 'pie_',
    [string]$LogName = ''     # e.g. pie-M3.log (default: Saved/Logs/pie-<Name>.log if present, else selftest-<Name>.log)
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$lower = $Name.ToLower()
$out = Join-Path $root "docs\evidence\$lower"
New-Item -ItemType Directory -Force $out | Out-Null
Add-Type -AssemblyName System.Drawing
$shots = Join-Path $root "Saved\SelfTest\$Name"
if (Test-Path $shots) {
    Get-ChildItem $shots -Filter *.png | ForEach-Object {
        $src = [Drawing.Image]::FromFile($_.FullName)
        $w = 800; $h = [int]($src.Height * $w / $src.Width)
        $bmp = New-Object Drawing.Bitmap $w, $h
        $g = [Drawing.Graphics]::FromImage($bmp); $g.InterpolationMode = 'HighQualityBicubic'; $g.DrawImage($src, 0, 0, $w, $h)
        $bmp.Save((Join-Path $out ($Prefix + $_.Name)), [Drawing.Imaging.ImageFormat]::Png)
        $g.Dispose(); $bmp.Dispose(); $src.Dispose()
    }
}
if (-not $LogName) {
    $LogName = if (Test-Path (Join-Path $root "Saved\Logs\pie-$Name.log")) { "pie-$Name.log" } else { "selftest-$Name.log" }
}
$log = Join-Path $root "Saved\Logs\$LogName"
if (Test-Path $log) {
    Select-String $log -Pattern 'SW_SELFTEST' | ForEach-Object {
        ($_.Line -replace '^\[[^\]]*\]\[[^\]]*\]LogShelfwright: Display: ', '') -replace [regex]::Escape($env:USERNAME), '<user>'
    } | Set-Content (Join-Path $out ($Prefix + 'selftest_log.txt')) -Encoding utf8
}
$auto = Get-ChildItem (Join-Path $root 'Saved\Logs') -Filter 'automation-*.log' | Sort-Object LastWriteTime | Select-Object -Last 1
if ($auto) {
    Select-String $auto.FullName -Pattern 'Test Completed. Result=' | ForEach-Object {
        $_.Line -replace '.*Result=\{(\w+)\} Name=\{(\w+)\} Path=\{([^}]*)\}', '$1 $3'
    } | Set-Content (Join-Path $out 'automation_results.txt') -Encoding utf8
}
Get-ChildItem (Join-Path $root 'Saved\Bench') -Filter "$Name*.csv" -ErrorAction SilentlyContinue | ForEach-Object { Copy-Item $_.FullName $out -Force }
$leak = Get-ChildItem $out -File | Where-Object { $_.Extension -in '.txt', '.csv' } | Select-String -Pattern ([regex]::Escape($env:USERNAME)), ([regex]::Escape($env:COMPUTERNAME))
if ($leak) { Write-Warning "personal strings found in evidence: $($leak.Path -join ', ')" }
Get-ChildItem $out | ForEach-Object { '{0} {1}' -f $_.Name, $_.Length }
