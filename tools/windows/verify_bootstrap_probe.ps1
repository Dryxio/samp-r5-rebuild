param(
    [string]$TraceRoot = "C:\dev\SAMP-TRACE"
)

$ErrorActionPreference = "Stop"

$logPath = Join-Path $TraceRoot "trace\samp-r5-bootstrap-probe.log"
if (-not (Test-Path -LiteralPath $logPath -PathType Leaf)) {
    throw "Bootstrap probe log is missing: $logPath"
}

$content = Get-Content -LiteralPath $logPath
$requiredPrefixes = @(
    "probe.version=1.0.0",
    "probe.behavior=read_only_no_hooks_no_process_memory_writes_no_network_interception",
    "samp.status=loaded",
    "launch.mode_c=1",
    "launch.host=127.0.0.1",
    "launch.port=7777",
    "samp.gta_variant=",
    "samp.post_ready=1",
    "gta.state=5",
    "gta.state=7",
    "gta.state=8",
    "observation.completed=1",
    "observation.final_state=8"
)

foreach ($prefix in $requiredPrefixes) {
    if (-not ($content | Where-Object { $_ -match ([regex]::Escape($prefix)) })) {
        throw "Required bootstrap trace record is missing: $prefix"
    }
}

$variantLine = $content | Where-Object { $_ -match "samp\.gta_variant=([12])$" } | Select-Object -Last 1
if ($null -eq $variantLine) {
    throw "Final GTA variant is not 1 or 2."
}

[pscustomobject]@{
    Result = "PASS"
    Log = $logPath
    LogSHA256 = (Get-FileHash -LiteralPath $logPath -Algorithm SHA256).Hash.ToLowerInvariant()
    ProbeSHA256 = (Get-FileHash -LiteralPath (Join-Path $TraceRoot "samp-r5-bootstrap-probe.asi") -Algorithm SHA256).Hash.ToLowerInvariant()
    GtaStates = ($content | Where-Object { $_ -match "gta\.state=" }) -join " | "
    Variant = $variantLine
} | Format-List
