param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("reference", "candidate", "trace")]
    [string]$Mode,

    [string]$Server = "rp.valrisegaming.com:7777",

    [switch]$NoLaunch
)

$ErrorActionPreference = "Stop"

$roots = @{
    reference = "C:\dev\GTA-SA"
    candidate = "C:\dev\SAMP-CANDIDATE"
    trace = "C:\dev\SAMP-TRACE"
}

$root = $roots[$Mode]
$gtaExe = Join-Path $root "gta_sa.exe"
$sampExe = Join-Path $root "samp.exe"
$sampDll = Join-Path $root "samp.dll"

if ($Server -notmatch "^(?<Host>[^:]+):(?<Port>[0-9]{1,5})$") {
    throw "Server must use host:port syntax: $Server"
}

$serverHost = $Matches.Host
$serverPort = [int]$Matches.Port
if ($serverPort -lt 1 -or $serverPort -gt 65535) {
    throw "Server port is outside 1..65535: $serverPort"
}

$serverAddress = [System.Net.Dns]::GetHostAddresses($serverHost) |
    Where-Object AddressFamily -EQ ([System.Net.Sockets.AddressFamily]::InterNetwork) |
    Select-Object -First 1

if ($null -eq $serverAddress) {
    throw "Server hostname has no IPv4 address: $serverHost"
}

$serverEndpoint = "${serverAddress}:$serverPort"

foreach ($path in @($gtaExe, $sampExe, $sampDll)) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Required file is missing: $path"
    }
}

$running = Get-Process gta_sa, samp -ErrorAction SilentlyContinue
if ($null -ne $running) {
    $description = ($running | ForEach-Object { "$($_.Name):$($_.Id)" }) -join ", "
    throw "Close the active SA-MP/GTA process before switching installations: $description"
}

if ($Mode -in @("reference", "trace")) {
    $expectedHashes = @{
        $gtaExe = "a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26"
        $sampExe = "910227f4b451e3ecd1e0c8565fb2951e1f34164c2f441c6f384ee343b414a1b4"
        $sampDll = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"
    }

    foreach ($path in $expectedHashes.Keys) {
        $actual = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
        if ($actual -ne $expectedHashes[$path]) {
            throw "Original core integrity check failed for $path. Expected $($expectedHashes[$path]), got $actual"
        }
    }
}

$sampRegistry = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey("Software\SAMP")
$layersRegistry = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey(
    "Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers"
)

try {
    $sampRegistry.SetValue("gta_sa_exe", $gtaExe, [Microsoft.Win32.RegistryValueKind]::String)
    $layersRegistry.SetValue($gtaExe, "ARM64CHPEDISABLED", [Microsoft.Win32.RegistryValueKind]::String)
    $layersRegistry.SetValue($sampExe, "ARM64CHPEDISABLED", [Microsoft.Win32.RegistryValueKind]::String)
}
finally {
    $sampRegistry.Dispose()
    $layersRegistry.Dispose()
}

Write-Output "SA-MP mode: $Mode"
Write-Output "Game root: $root"
Write-Output "Registry gta_sa_exe: $gtaExe"
Write-Output "ARM64 hybrid execution disabled for gta_sa.exe and samp.exe."
Write-Output "Direct server: $Server -> $serverEndpoint"

if ($NoLaunch) {
    Write-Output "Validation only: launcher was not started."
    exit 0
}

Start-Process -FilePath $sampExe -WorkingDirectory $root -ArgumentList @($serverEndpoint)
Write-Output "Started: $sampExe $serverEndpoint"
