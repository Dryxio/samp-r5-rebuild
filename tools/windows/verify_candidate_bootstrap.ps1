param(
    [string]$CandidateRoot = "C:\dev\SAMP-CANDIDATE",
    [string]$ReferenceRoot = "C:\dev\GTA-SA",
    [string]$BuildMetadata = "C:\dev\samp-r5-build\candidate-bootstrap\build.json"
)

$ErrorActionPreference = "Stop"

$originalHash = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"
$referenceDll = Join-Path $ReferenceRoot "samp.dll"
$candidateDll = Join-Path $CandidateRoot "samp.dll"
$logPath = Join-Path $CandidateRoot "samp-rebuild.log"

$actualReferenceHash = (Get-FileHash -LiteralPath $referenceDll -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualReferenceHash -ne $originalHash) {
    throw "Frozen original samp.dll was modified."
}
if (-not (Test-Path -LiteralPath $BuildMetadata -PathType Leaf)) {
    throw "Candidate build metadata is missing: $BuildMetadata"
}
$metadata = Get-Content -LiteralPath $BuildMetadata -Raw | ConvertFrom-Json
$candidateHash = (Get-FileHash -LiteralPath $candidateDll -Algorithm SHA256).Hash.ToLowerInvariant()
if ($candidateHash -ne $metadata.CandidateSHA256) {
    throw "Deployed candidate hash differs from build metadata."
}
if ($candidateHash -eq $originalHash) {
    throw "Candidate still contains the proprietary original DLL."
}
if (-not (Test-Path -LiteralPath $logPath -PathType Leaf)) {
    throw "Candidate bootstrap log is missing: $logPath"
}
if (Test-Path -LiteralPath (Join-Path $CandidateRoot "dinput8.dll")) {
    throw "Candidate is contaminated by an ASI loader."
}
if (Get-ChildItem -LiteralPath $CandidateRoot -Filter "*.asi" -File -ErrorAction SilentlyContinue) {
    throw "Candidate is contaminated by an ASI plugin."
}

$content = Get-Content -LiteralPath $logPath
$requiredRecords = @(
    "candidate.version=0.0.1-bootstrap",
    "candidate.behavior=no_hooks_no_gta_memory_writes_no_network",
    "candidate.phase=worker_started",
    "host.status=pe32_x86",
    "launch.status=valid",
    "launch.mode_c=1",
    "launch.mode_d=0",
    "launch.host=127.0.0.1",
    "launch.port=7777",
    "candidate.phase=command_parsed",
    "candidate.phase=safe_stub_ready",
    "=== samp-r5-rebuild candidate end ==="
)
foreach ($record in $requiredRecords) {
    if (-not ($content | Where-Object { $_.Contains($record) })) {
        throw "Required candidate record is missing: $record"
    }
}

$candidateProcess = Get-Process gta_sa -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -eq (Join-Path $CandidateRoot "gta_sa.exe") } |
    Select-Object -First 1
if ($null -eq $candidateProcess) {
    throw "Candidate GTA process is not alive after bootstrap."
}

[pscustomobject]@{
    Result = "PASS"
    CandidateSHA256 = $candidateHash
    CandidateBytes = (Get-Item -LiteralPath $candidateDll).Length
    LogSHA256 = (Get-FileHash -LiteralPath $logPath -Algorithm SHA256).Hash.ToLowerInvariant()
    ProcessId = $candidateProcess.Id
    ProcessResponding = $candidateProcess.Responding
    OriginalSHA256 = $actualReferenceHash
} | Format-List
