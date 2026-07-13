param(
    [int]$DurationSeconds = 120,
    [string]$LogPath = "C:\dev\samp-launch-trace.log"
)

$ErrorActionPreference = "Stop"
$watchedNames = @("samp.exe", "gta_sa.exe", "WerFault.exe")
$startSource = "SampRebuild.ProcessStart.$PID"
$stopSource = "SampRebuild.ProcessStop.$PID"

function Write-TraceLine {
    param([string]$Text)

    $line = "{0:O} {1}" -f (Get-Date), $Text
    Add-Content -LiteralPath $LogPath -Value $line -Encoding UTF8
}

Remove-Item -LiteralPath $LogPath -Force -ErrorAction SilentlyContinue
Write-TraceLine "watch-begin duration_seconds=$DurationSeconds session=$([System.Diagnostics.Process]::GetCurrentProcess().SessionId)"

Register-CimIndicationEvent -ClassName Win32_ProcessStartTrace -SourceIdentifier $startSource | Out-Null
Register-CimIndicationEvent -ClassName Win32_ProcessStopTrace -SourceIdentifier $stopSource | Out-Null

try {
    $deadline = (Get-Date).AddSeconds($DurationSeconds)
    while ((Get-Date) -lt $deadline) {
        $event = Wait-Event -Timeout 1
        if ($null -eq $event) {
            continue
        }

        do {
            $record = $event.SourceEventArgs.NewEvent
            $name = [string]$record.ProcessName
            if ($watchedNames -contains $name) {
                if ($event.SourceIdentifier -eq $startSource) {
                    $processId = [uint32]$record.ProcessID
                    $details = Get-CimInstance Win32_Process -Filter "ProcessId=$processId" -ErrorAction SilentlyContinue
                    $commandLine = if ($null -ne $details) { [string]$details.CommandLine } else { "<exited-before-query>" }
                    $executablePath = if ($null -ne $details) { [string]$details.ExecutablePath } else { "<unavailable>" }
                    Write-TraceLine "start name=$name pid=$processId parent=$($record.ParentProcessID) session=$($record.SessionID) path='$executablePath' command='$commandLine'"
                }
                else {
                    Write-TraceLine "stop name=$name pid=$($record.ProcessID) parent=$($record.ParentProcessID) session=$($record.SessionID) exit_status=$($record.ExitStatus)"
                }
            }

            Remove-Event -EventIdentifier $event.EventIdentifier
            $event = Get-Event | Select-Object -First 1
        } while ($null -ne $event)
    }
}
finally {
    Unregister-Event -SourceIdentifier $startSource -ErrorAction SilentlyContinue
    Unregister-Event -SourceIdentifier $stopSource -ErrorAction SilentlyContinue
    Write-TraceLine "watch-end"
}
