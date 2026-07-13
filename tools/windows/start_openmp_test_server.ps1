param(
    [string]$ServerRoot = "C:\dev\openmp-test-server"
)

$ErrorActionPreference = "Stop"
$serverExe = Join-Path $ServerRoot "omp-server.exe"
$pidFile = Join-Path $ServerRoot "r5-testbed.pid"

if (-not (Test-Path -LiteralPath $serverExe -PathType Leaf)) {
    throw "Server executable is missing: $serverExe"
}

if (Test-Path -LiteralPath $pidFile) {
    $oldPid = [int](Get-Content -LiteralPath $pidFile -Raw)
    if ($null -ne (Get-Process -Id $oldPid -ErrorAction SilentlyContinue)) {
        throw "Test server is already running with PID $oldPid"
    }
    Remove-Item -LiteralPath $pidFile -Force
}

$process = Start-Process -FilePath $serverExe -WorkingDirectory $ServerRoot -PassThru
Set-Content -LiteralPath $pidFile -Value $process.Id -Encoding ASCII
Start-Sleep -Seconds 2

if ($process.HasExited) {
    throw "Test server exited during startup with code $($process.ExitCode)"
}

Write-Output "open.mp test server started: PID=$($process.Id) endpoint=127.0.0.1:7777"
