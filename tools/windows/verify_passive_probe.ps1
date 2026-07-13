param(
    [string]$TraceRoot = "C:\dev\SAMP-TRACE"
)

$ErrorActionPreference = "Stop"

$logPath = Join-Path $TraceRoot "trace\samp-r5-passive-probe.log"
$sampPath = Join-Path $TraceRoot "samp.dll"
$expectedSampHash = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"

if (-not (Test-Path -LiteralPath $logPath -PathType Leaf)) {
    throw "Passive probe log is missing: $logPath"
}

$actualSampHash = (Get-FileHash -LiteralPath $sampPath -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualSampHash -ne $expectedSampHash) {
    throw "Observed samp.dll is not the frozen R5 binary. Expected $expectedSampHash, got $actualSampHash"
}

$content = Get-Content -LiteralPath $logPath
$requiredLines = @(
    "probe.version=1.0.0",
    "probe.behavior=passive_no_hooks_no_memory_writes_no_network_interception",
    "samp.status=loaded",
    "samp.pe_status=valid",
    "samp.machine=0x014C",
    "samp.section_count=5",
    "module=name:DINPUT8.dll",
    "module=name:samp-r5-passive-probe.asi"
)

foreach ($required in $requiredLines) {
    if (-not ($content | Where-Object { $_.StartsWith($required, [System.StringComparison]::OrdinalIgnoreCase) })) {
        throw "Required trace record is missing: $required"
    }
}

$beginCount = @($content | Where-Object { $_ -eq "=== samp-r5-passive-probe begin ===" }).Count
$endCount = @($content | Where-Object { $_ -eq "=== samp-r5-passive-probe end ===" }).Count
if ($beginCount -ne 1 -or $endCount -ne 1) {
    throw "Expected one complete probe session, found begin=$beginCount end=$endCount"
}

$moduleCount = @($content | Where-Object { $_.StartsWith("module=name:") }).Count
if ($moduleCount -lt 1) {
    throw "Trace contains no module records."
}

[pscustomobject]@{
    Result = "PASS"
    Log = $logPath
    LogSHA256 = (Get-FileHash -LiteralPath $logPath -Algorithm SHA256).Hash.ToLowerInvariant()
    SampSHA256 = $actualSampHash
    Sessions = $beginCount
    Modules = $moduleCount
} | Format-List
