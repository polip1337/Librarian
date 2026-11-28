# UNVERIFIED: written on Linux, never executed. Dot-source from the other scripts.
# Resolves the Unreal Engine root and the project paths.
Set-StrictMode -Version Latest

$script:RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$script:ProjectFile = Join-Path $script:RepoRoot 'Librarian.uproject'

function Get-EngineRoot {
    param([string]$EngineRoot)

    if ($EngineRoot) { return (Resolve-Path $EngineRoot).Path }
    if ($env:UE_ROOT) { return (Resolve-Path $env:UE_ROOT).Path }

    $assoc = (Get-Content -Raw $script:ProjectFile | ConvertFrom-Json).EngineAssociation

    if ($assoc -match '^\{.*\}$') {
        # Source or custom build registered by GUID.
        $builds = 'HKCU:\Software\Epic Games\Unreal Engine\Builds'
        if (Test-Path $builds) {
            $prop = (Get-ItemProperty $builds).PSObject.Properties[$assoc]
            if ($prop) { return (Resolve-Path $prop.Value).Path }
        }
    } else {
        $key = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$assoc"
        if (Test-Path $key) {
            $prop = (Get-ItemProperty $key).PSObject.Properties['InstalledDirectory']
            if ($prop) { return (Resolve-Path $prop.Value).Path }
        }
    }
    throw "Cannot locate Unreal Engine for EngineAssociation '$assoc'. Pass -EngineRoot or set UE_ROOT."
}

function Assert-Engine58 {
    param([string]$Root)
    $vf = Join-Path $Root 'Engine\Build\Build.version'
    if (-not (Test-Path $vf)) { throw "Missing $vf" }
    $v = Get-Content -Raw $vf | ConvertFrom-Json
    Write-Host ("Engine version: {0}.{1}.{2} branch={3}" -f $v.MajorVersion, $v.MinorVersion, $v.PatchVersion, $v.BranchName)
    if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 8) {
        throw "Shelfwright requires Unreal Engine 5.8.x (decision D1); found $($v.MajorVersion).$($v.MinorVersion)."
    }
}

function New-LogPath {
    param([string]$Name)
    $dir = Join-Path $script:RepoRoot 'Saved\Logs'
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    return Join-Path $dir ("{0}-{1:yyyyMMdd-HHmmss}.log" -f $Name, (Get-Date))
}
