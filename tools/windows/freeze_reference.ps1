param(
    [string]$GamePath = "C:\dev\GTA-SA",
    [string]$OutputDirectory = "C:\dev\samp-r5-reference-baseline"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path -LiteralPath $GamePath -PathType Container)) {
    throw "Game directory does not exist: $GamePath"
}

New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null

$manifest = Get-ChildItem -LiteralPath $GamePath -File -Recurse | ForEach-Object {
    $hash = Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256
    [pscustomobject]@{
        RelativePath = $_.FullName.Substring($GamePath.Length).TrimStart("\")
        Length = $_.Length
        SHA256 = $hash.Hash.ToLowerInvariant()
        LastWriteTimeUtc = $_.LastWriteTimeUtc.ToString("O")
    }
} | Sort-Object RelativePath

$manifestPath = Join-Path $OutputDirectory "game-files-sha256.csv"
$manifest | Export-Csv -LiteralPath $manifestPath -NoTypeInformation -Encoding UTF8

$operatingSystem = Get-CimInstance Win32_OperatingSystem
$computerSystem = Get-CimInstance Win32_ComputerSystem
$processor = Get-CimInstance Win32_Processor | Select-Object -First 1
$directPlayState = try {
    [string](Get-WindowsOptionalFeature -Online -FeatureName DirectPlay -ErrorAction Stop).State
}
catch {
    "unknown-requires-elevation"
}

$environment = [ordered]@{
    CapturedAtUtc = (Get-Date).ToUniversalTime().ToString("O")
    GamePath = $GamePath
    FileCount = @($manifest).Count
    TotalBytes = ($manifest | Measure-Object Length -Sum).Sum
    WindowsCaption = $operatingSystem.Caption
    WindowsVersion = $operatingSystem.Version
    WindowsBuild = $operatingSystem.BuildNumber
    OSArchitecture = $operatingSystem.OSArchitecture
    ComputerModel = $computerSystem.Model
    ProcessorName = $processor.Name
    DirectPlayState = $directPlayState
}

$environmentPath = Join-Path $OutputDirectory "environment.json"
$environment | ConvertTo-Json | Set-Content -LiteralPath $environmentPath -Encoding UTF8

$coreNames = @(
    "gta_sa.exe",
    "samp.exe",
    "samp.dll",
    "samp.saa",
    "bass.dll",
    "SAMP\SAMP.img",
    "SAMP\SAMPCOL.img",
    "SAMP\SAMP.ide",
    "SAMP\SAMP.ipl"
)

$core = foreach ($name in $coreNames) {
    $record = $manifest | Where-Object RelativePath -EQ $name | Select-Object -First 1
    if ($null -eq $record) {
        [pscustomobject]@{ RelativePath = $name; Length = $null; SHA256 = "MISSING" }
    }
    else {
        [pscustomobject]@{
            RelativePath = $record.RelativePath
            Length = $record.Length
            SHA256 = $record.SHA256
        }
    }
}

$corePath = Join-Path $OutputDirectory "core-files-sha256.txt"
$core | Format-Table -AutoSize | Out-String -Width 240 | Set-Content -LiteralPath $corePath -Encoding UTF8

$sid = ([System.Security.Principal.WindowsIdentity]::GetCurrent()).User.Value
$sampRegistryPath = "Registry::HKEY_USERS\$sid\Software\SAMP"
$layersRegistryPath = "Registry::HKEY_USERS\$sid\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers"
$registrySnapshot = [ordered]@{
    UserSid = $sid
    Samp = if (Test-Path $sampRegistryPath) {
        Get-ItemProperty $sampRegistryPath | Select-Object gta_sa_exe, PlayerName
    } else { $null }
    Compatibility = if (Test-Path $layersRegistryPath) {
        Get-ItemProperty $layersRegistryPath | Select-Object `
            @{Name="gta_sa.exe"; Expression={ $_."$GamePath\gta_sa.exe" }}, `
            @{Name="samp.exe"; Expression={ $_."$GamePath\samp.exe" }}
    } else { $null }
}

$registryPath = Join-Path $OutputDirectory "registry.json"
$registrySnapshot | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $registryPath -Encoding UTF8

$summary = [pscustomobject]@{
    Manifest = $manifestPath
    Environment = $environmentPath
    CoreHashes = $corePath
    Registry = $registryPath
    FileCount = @($manifest).Count
    TotalBytes = ($manifest | Measure-Object Length -Sum).Sum
}

$summary | Format-List
