param(
    [string]$TraceRoot = "C:\dev\SAMP-TRACE",
    [string]$BuildRoot = "C:\dev\samp-r5-build\bootstrap-probe"
)

$ErrorActionPreference = "Stop"

$expectedHashes = @{
    "gta_sa.exe" = "a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26"
    "samp.exe" = "910227f4b451e3ecd1e0c8565fb2951e1f34164c2f441c6f384ee343b414a1b4"
    "samp.dll" = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"
    "dinput8.dll" = "c7277e832f6f07af64903a99ecebab2936260cbf55eda70787c5d7b2d5b9fe60"
}
$visualStudioVariables = "C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\Tools\vsvars32.bat"
$probeSource = Join-Path (Split-Path -Parent $PSScriptRoot) "passive_probe\src\bootstrap_probe.c"

foreach ($name in $expectedHashes.Keys) {
    $path = Join-Path $TraceRoot $name
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Required trace file is missing: $path"
    }
    $actual = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $expectedHashes[$name]) {
        throw "Trace identity check failed for $path. Expected $($expectedHashes[$name]), got $actual"
    }
}
if (-not (Test-Path -LiteralPath $probeSource -PathType Leaf)) {
    throw "Probe source is missing: $probeSource"
}

New-Item -ItemType Directory -Path $BuildRoot -Force | Out-Null
$localSource = Join-Path $BuildRoot "bootstrap_probe.c"
$localOutput = Join-Path $BuildRoot "samp-r5-bootstrap-probe.asi"
Copy-Item -LiteralPath $probeSource -Destination $localSource -Force
Remove-Item -LiteralPath $localOutput -Force -ErrorAction SilentlyContinue

$compileCommand = 'call "{0}" && cl.exe /nologo /W4 /O2 /MT /LD "{1}" /link /OUT:"{2}"' -f `
    $visualStudioVariables, $localSource, $localOutput
$compileProcess = Start-Process `
    -FilePath $env:COMSPEC `
    -ArgumentList @("/d", "/s", "/c", "`"$compileCommand`"") `
    -WorkingDirectory $BuildRoot `
    -Wait `
    -PassThru `
    -NoNewWindow
if ($compileProcess.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $localOutput -PathType Leaf)) {
    throw "Bootstrap probe build failed with exit code $($compileProcess.ExitCode)"
}

$traceDirectory = Join-Path $TraceRoot "trace"
New-Item -ItemType Directory -Path $traceDirectory -Force | Out-Null
Remove-Item -LiteralPath (Join-Path $TraceRoot "samp-r5-passive-probe.asi") -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath (Join-Path $TraceRoot "samp-r5-bootstrap-probe.asi") -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath (Join-Path $traceDirectory "samp-r5-bootstrap-probe.log") -Force -ErrorAction SilentlyContinue
Copy-Item -LiteralPath $localOutput -Destination (Join-Path $TraceRoot "samp-r5-bootstrap-probe.asi")

$metadata = [ordered]@{
    InstalledAtUtc = (Get-Date).ToUniversalTime().ToString("O")
    TraceRoot = $TraceRoot
    ProbeVersion = "1.0.0"
    ProbeSHA256 = (Get-FileHash -LiteralPath $localOutput -Algorithm SHA256).Hash.ToLowerInvariant()
    Compiler = "Microsoft Visual C++ .NET 2003 x86"
    Behavior = "read-only; no hooks; no process-memory writes; no network interception"
    SampSHA256 = $expectedHashes["samp.dll"]
    GtaSHA256 = $expectedHashes["gta_sa.exe"]
}
$metadata | ConvertTo-Json | Set-Content `
    -LiteralPath (Join-Path $traceDirectory "bootstrap-environment.json") `
    -Encoding UTF8
$metadata | Format-List
Write-Output "Bootstrap probe installed successfully."
