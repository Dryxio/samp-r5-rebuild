param(
    [string]$TraceRoot = "C:\dev\SAMP-TRACE",
    [string]$BuildRoot = "C:\dev\samp-r5-build\passive-probe",
    [string]$DownloadRoot = "C:\dev\downloads\ultimate-asi-loader-v9.7.2"
)

$ErrorActionPreference = "Stop"

$loaderTag = "v9.7.2"
$loaderUrl = "https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/v9.7.2/Ultimate-ASI-Loader.zip"
$loaderArchiveHash = "0f34758b30eaa0efb59f7ae04100db789914e1a08891b89878b8fdb189c2a7c5"
$loaderDllHash = "c7277e832f6f07af64903a99ecebab2936260cbf55eda70787c5d7b2d5b9fe60"
$visualStudioVariables = "C:\Program Files (x86)\Microsoft Visual Studio .NET 2003\Common7\Tools\vsvars32.bat"
$probeSource = Join-Path (Split-Path -Parent $PSScriptRoot) "passive_probe\src\passive_probe.c"

$expectedCoreHashes = @{
    "gta_sa.exe" = "a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26"
    "samp.exe" = "910227f4b451e3ecd1e0c8565fb2951e1f34164c2f441c6f384ee343b414a1b4"
    "samp.dll" = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"
}

if (-not (Test-Path -LiteralPath $TraceRoot -PathType Container)) {
    throw "Trace installation does not exist: $TraceRoot"
}

foreach ($name in $expectedCoreHashes.Keys) {
    $path = Join-Path $TraceRoot $name
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Trace core file is missing: $path"
    }

    $actual = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $expectedCoreHashes[$name]) {
        throw "Trace integrity check failed for $path. Expected $($expectedCoreHashes[$name]), got $actual"
    }
}

if (-not (Test-Path -LiteralPath $probeSource -PathType Leaf)) {
    throw "Probe source is missing: $probeSource"
}
if (-not (Test-Path -LiteralPath $visualStudioVariables -PathType Leaf)) {
    throw "Visual C++ 2003 environment script is missing: $visualStudioVariables"
}

New-Item -ItemType Directory -Path $DownloadRoot -Force | Out-Null
New-Item -ItemType Directory -Path $BuildRoot -Force | Out-Null

$loaderArchive = Join-Path $DownloadRoot "Ultimate-ASI-Loader.zip"
$loaderExtract = Join-Path $DownloadRoot "extracted"
if (-not (Test-Path -LiteralPath $loaderArchive -PathType Leaf) -or
    (Get-FileHash -LiteralPath $loaderArchive -Algorithm SHA256).Hash.ToLowerInvariant() -ne $loaderArchiveHash) {
    Invoke-WebRequest -Uri $loaderUrl -OutFile $loaderArchive -UseBasicParsing
}

$actualArchiveHash = (Get-FileHash -LiteralPath $loaderArchive -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualArchiveHash -ne $loaderArchiveHash) {
    throw "ASI loader archive hash mismatch. Expected $loaderArchiveHash, got $actualArchiveHash"
}

Remove-Item -LiteralPath $loaderExtract -Recurse -Force -ErrorAction SilentlyContinue
Expand-Archive -LiteralPath $loaderArchive -DestinationPath $loaderExtract
$loaderDll = Join-Path $loaderExtract "dinput8.dll"
$actualDllHash = (Get-FileHash -LiteralPath $loaderDll -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualDllHash -ne $loaderDllHash) {
    throw "ASI loader DLL hash mismatch. Expected $loaderDllHash, got $actualDllHash"
}

$localSource = Join-Path $BuildRoot "passive_probe.c"
$localOutput = Join-Path $BuildRoot "samp-r5-passive-probe.asi"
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
    throw "Passive probe build failed with exit code $($compileProcess.ExitCode)"
}

$traceDirectory = Join-Path $TraceRoot "trace"
New-Item -ItemType Directory -Path $traceDirectory -Force | Out-Null
Remove-Item -LiteralPath (Join-Path $traceDirectory "samp-r5-passive-probe.log") -Force -ErrorAction SilentlyContinue
Copy-Item -LiteralPath $loaderDll -Destination (Join-Path $TraceRoot "dinput8.dll") -Force
Copy-Item -LiteralPath $localOutput -Destination (Join-Path $TraceRoot "samp-r5-passive-probe.asi") -Force

$metadata = [ordered]@{
    InstalledAtUtc = (Get-Date).ToUniversalTime().ToString("O")
    TraceRoot = $TraceRoot
    LoaderRepository = "https://github.com/ThirteenAG/Ultimate-ASI-Loader"
    LoaderTag = $loaderTag
    LoaderUrl = $loaderUrl
    LoaderArchiveSHA256 = $actualArchiveHash
    LoaderDllSHA256 = $actualDllHash
    ProbeVersion = "1.0.0"
    ProbeSHA256 = (Get-FileHash -LiteralPath $localOutput -Algorithm SHA256).Hash.ToLowerInvariant()
    Compiler = "Microsoft Visual C++ .NET 2003 x86"
    Behavior = "passive; no hooks; no process-memory writes; no network interception"
}
$metadataPath = Join-Path $traceDirectory "environment.json"
$metadata | ConvertTo-Json | Set-Content -LiteralPath $metadataPath -Encoding UTF8

$metadata | Format-List
Write-Output "Trace environment installed successfully."
