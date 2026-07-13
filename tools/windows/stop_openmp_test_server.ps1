param(
    [string]$ServerRoot = "C:\dev\openmp-test-server"
)

$ErrorActionPreference = "Stop"
$pidFile = Join-Path $ServerRoot "r5-testbed.pid"

if (-not (Test-Path -LiteralPath $pidFile)) {
    Write-Output "Test server PID file is absent; nothing to stop."
    exit 0
}

$serverPid = [int](Get-Content -LiteralPath $pidFile -Raw)
$process = Get-Process -Id $serverPid -ErrorAction SilentlyContinue
if ($null -ne $process) {
    Stop-Process -Id $serverPid -Force
    $process.WaitForExit()
}

Remove-Item -LiteralPath $pidFile -Force
Write-Output "open.mp test server stopped: PID=$serverPid"
