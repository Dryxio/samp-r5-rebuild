param(
    [string]$Destination = "C:\dev\openmp-test-server",
    [string]$ProjectRoot = "\\Mac\Home\Documents\GitHub\samp-r5-rebuild"
)

$ErrorActionPreference = "Stop"

$version = "v1.5.8.3079"
$assetName = "open.mp-win-x86.zip"
$assetSha256 = "d1b5ea1d09e7de0f144bf0055183e3ceaad5ff8a0a8e791021141e8973f84e03"
$assetUrl = "https://github.com/openmultiplayer/open.mp/releases/download/$version/$assetName"
$downloadDirectory = "C:\dev\downloads"
$archivePath = Join-Path $downloadDirectory "open.mp-$version-win-x86.zip"
$extractPath = "C:\dev\openmp-$version-extract"

if (Test-Path -LiteralPath $Destination) {
    throw "Destination already exists: $Destination"
}

New-Item -ItemType Directory -Path $downloadDirectory -Force | Out-Null

if (-not (Test-Path -LiteralPath $archivePath)) {
    Invoke-WebRequest -Uri $assetUrl -OutFile $archivePath
}

$actualSha256 = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualSha256 -ne $assetSha256) {
    throw "open.mp archive hash mismatch. Expected $assetSha256, got $actualSha256"
}

Remove-Item -LiteralPath $extractPath -Recurse -Force -ErrorAction SilentlyContinue
Expand-Archive -LiteralPath $archivePath -DestinationPath $extractPath -Force
Move-Item -LiteralPath (Join-Path $extractPath "Server") -Destination $Destination
Remove-Item -LiteralPath $extractPath -Recurse -Force

Copy-Item -LiteralPath (Join-Path $ProjectRoot "testbed\openmp\config.json") -Destination (Join-Path $Destination "config.json") -Force
Copy-Item -LiteralPath (Join-Path $ProjectRoot "testbed\openmp\gamemodes\r5_baseline.pwn") -Destination (Join-Path $Destination "gamemodes\r5_baseline.pwn") -Force

$compiler = Join-Path $Destination "qawno\pawncc.exe"
$includeDirectory = Join-Path $Destination "qawno\include"
$source = Join-Path $Destination "gamemodes\r5_baseline.pwn"
$outputBase = Join-Path $Destination "gamemodes\r5_baseline"

& $compiler "-;+" "-(+" "-\" "-Z-" "-d0" "-O2" "-t4" "-i$includeDirectory" "-o$outputBase" $source
if ($LASTEXITCODE -ne 0) {
    throw "Pawn compilation failed with exit code $LASTEXITCODE"
}

$amx = "$outputBase.amx"
if (-not (Test-Path -LiteralPath $amx -PathType Leaf)) {
    throw "Pawn compiler did not produce: $amx"
}

$installation = [ordered]@{
    Version = $version
    Asset = $assetName
    AssetSHA256 = $assetSha256
    ServerExecutableSHA256 = (Get-FileHash -LiteralPath (Join-Path $Destination "omp-server.exe") -Algorithm SHA256).Hash.ToLowerInvariant()
    GamemodeSHA256 = (Get-FileHash -LiteralPath $amx -Algorithm SHA256).Hash.ToLowerInvariant()
    InstalledAtUtc = (Get-Date).ToUniversalTime().ToString("O")
}

$installation | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $Destination "r5-testbed-installation.json") -Encoding UTF8
$installation | Format-List
