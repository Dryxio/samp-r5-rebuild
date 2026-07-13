param(
    [string]$CandidateRoot = "C:\dev\SAMP-CANDIDATE",
    [string]$ReferenceRoot = "C:\dev\GTA-SA",
    [string]$BuildRoot = "C:\dev\samp-r5-build\candidate-bootstrap"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$visualStudioVariables = "C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\Tools\vsvars32.bat"
$originalHashes = @{
    "gta_sa.exe" = "a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26"
    "samp.exe" = "910227f4b451e3ecd1e0c8565fb2951e1f34164c2f441c6f384ee343b414a1b4"
    "samp.dll" = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"
}

$running = Get-Process gta_sa, samp -ErrorAction SilentlyContinue
if ($null -ne $running) {
    $description = ($running | ForEach-Object { "$($_.Name):$($_.Id)" }) -join ", "
    throw "Close active SA-MP/GTA processes before deploying: $description"
}

foreach ($name in $originalHashes.Keys) {
    $referencePath = Join-Path $ReferenceRoot $name
    $actual = (Get-FileHash -LiteralPath $referencePath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $originalHashes[$name]) {
        throw "Frozen reference identity failed for $referencePath"
    }
}
foreach ($name in @("gta_sa.exe", "samp.exe")) {
    $candidatePath = Join-Path $CandidateRoot $name
    $actual = (Get-FileHash -LiteralPath $candidatePath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $originalHashes[$name]) {
        throw "Candidate host identity failed for $candidatePath"
    }
}

if (Test-Path -LiteralPath (Join-Path $CandidateRoot "dinput8.dll")) {
    throw "Candidate root contains dinput8.dll; refuse to mix ASI instrumentation with the replacement DLL."
}
if (Get-ChildItem -LiteralPath $CandidateRoot -Filter "*.asi" -File -ErrorAction SilentlyContinue) {
    throw "Candidate root contains an ASI plugin; refuse contaminated deployment."
}
if (-not (Test-Path -LiteralPath $visualStudioVariables -PathType Leaf)) {
    throw "Visual C++ 2003 environment script is missing: $visualStudioVariables"
}

Remove-Item -LiteralPath $BuildRoot -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Path $BuildRoot -Force | Out-Null
$includeRoot = Join-Path $BuildRoot "include"
New-Item -ItemType Directory -Path $includeRoot -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $repoRoot "include\samp_rebuild") -Destination $includeRoot -Recurse

$sources = @(
    "src\platform\windows\dllmain.c",
    "src\platform\windows\file_identity.c",
    "src\bootstrap\runtime.c",
    "src\bootstrap\gta_observer.c",
    "src\bootstrap\gta_state_bridge.c",
    "src\bootstrap\state_bridge.c",
    "src\bootstrap\launch_options.c",
    "src\crypto\sha256.c",
    "src\logging\logger.c"
)
$localSources = @()
foreach ($relative in $sources) {
    $source = Join-Path $repoRoot $relative
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
        throw "Candidate source is missing: $source"
    }
    $destination = Join-Path $BuildRoot (Split-Path -Leaf $source)
    Copy-Item -LiteralPath $source -Destination $destination
    $localSources += $destination
}

$stateBridgeSource = Get-Content -LiteralPath (Join-Path $repoRoot "src\bootstrap\gta_state_bridge.c") -Raw
$nominalCas = [regex]::Matches(
    $stateBridgeSource,
    'InterlockedCompareExchange\s*\(\s*\(LONG \*\)state_address\s*,\s*5\s*,\s*0\s*\)'
)
if ($nominalCas.Count -ne 1) {
    throw "State bridge must contain exactly one nominal GTA CAS 0-to-5; found $($nominalCas.Count)."
}
if ([regex]::Matches($stateBridgeSource, 'InterlockedCompareExchange\s*\(').Count -ne 1) {
    throw "State bridge contains an additional InterlockedCompareExchange call."
}
foreach ($forbiddenApi in @("VirtualProtect", "WriteProcessMemory")) {
    if ($stateBridgeSource.Contains($forbiddenApi)) {
        throw "State bridge contains forbidden API: $forbiddenApi"
    }
}
if (-not $stateBridgeSource.Contains("VirtualQuery")) {
    throw "State bridge must validate target pages with VirtualQuery."
}

$output = Join-Path $BuildRoot "samp.dll"
$sourceArguments = ($localSources | ForEach-Object { '"{0}"' -f $_ }) -join " "
$compileCommand = 'call "{0}" && cl.exe /nologo /W4 /O2 /MT /LD /I"{1}" {2} /link /OUT:"{3}" /BASE:0x10000000 /INCREMENTAL:NO' -f `
    $visualStudioVariables, $includeRoot, $sourceArguments, $output
$compileProcess = Start-Process `
    -FilePath $env:COMSPEC `
    -ArgumentList @("/d", "/s", "/c", "`"$compileCommand`"") `
    -WorkingDirectory $BuildRoot `
    -Wait `
    -PassThru `
    -NoNewWindow
if ($compileProcess.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $output -PathType Leaf)) {
    throw "Candidate build failed with exit code $($compileProcess.ExitCode)"
}

$candidateDll = Join-Path $CandidateRoot "samp.dll"
$candidateSeedDirectory = "C:\dev\samp-r5-candidate-seed"
$candidateSeed = Join-Path $candidateSeedDirectory "samp-0.3.7-r5-original.dll"
$currentCandidateHash = (Get-FileHash -LiteralPath $candidateDll -Algorithm SHA256).Hash.ToLowerInvariant()
if ($currentCandidateHash -eq $originalHashes["samp.dll"] -and -not (Test-Path -LiteralPath $candidateSeed)) {
    New-Item -ItemType Directory -Path $candidateSeedDirectory -Force | Out-Null
    Copy-Item -LiteralPath $candidateDll -Destination $candidateSeed
}
if (Test-Path -LiteralPath $candidateSeed) {
    $seedHash = (Get-FileHash -LiteralPath $candidateSeed -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($seedHash -ne $originalHashes["samp.dll"]) {
        throw "Candidate seed backup has the wrong identity: $candidateSeed"
    }
}

Copy-Item -LiteralPath $output -Destination $candidateDll -Force
Remove-Item -LiteralPath (Join-Path $CandidateRoot "samp-rebuild.log") -Force -ErrorAction SilentlyContinue

$candidateHash = (Get-FileHash -LiteralPath $candidateDll -Algorithm SHA256).Hash.ToLowerInvariant()
if ($candidateHash -eq $originalHashes["samp.dll"]) {
    throw "Candidate build unexpectedly matches the proprietary original hash."
}

$metadata = [ordered]@{
    BuiltAtUtc = (Get-Date).ToUniversalTime().ToString("O")
    Version = "0.0.3-state-bridge"
    Compiler = "Microsoft Visual C++ .NET 2003 x86"
    CandidateRoot = $CandidateRoot
    CandidateSHA256 = $candidateHash
    CandidateBytes = (Get-Item -LiteralPath $candidateDll).Length
    OriginalSHA256 = $originalHashes["samp.dll"]
    OriginalPreservedAt = $candidateSeed
    Behavior = "exact GTA identity/page/signature gates; one atomic state CAS 0-to-5; read-only observation; no hooks, VirtualProtect, other GTA writes, or network"
    NominalGtaCasCount = $nominalCas.Count
}
$metadata | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $BuildRoot "build.json") -Encoding UTF8
$metadata | Format-List
Write-Output "Candidate bootstrap DLL deployed successfully."
