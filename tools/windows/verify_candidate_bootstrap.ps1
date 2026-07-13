param(
    [string]$CandidateRoot = "C:\dev\SAMP-CANDIDATE",
    [string]$ReferenceRoot = "C:\dev\GTA-SA",
    [string]$BuildMetadata = "C:\dev\samp-r5-build\candidate-bootstrap\build.json",
    [string]$LaunchScript = "C:\dev\samp-tools\launch_samp.ps1",
    [string]$Server = "127.0.0.1:7777",
    [int]$TimeoutSeconds = 30
)

$ErrorActionPreference = "Stop"

$originalHash = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"
$expectedSignature = "8935c0d4c800b8010000000fa2895574b8000000800fa23d00000080760c"
$referenceDll = Join-Path $ReferenceRoot "samp.dll"
$candidateDll = Join-Path $CandidateRoot "samp.dll"
$candidateExe = Join-Path $CandidateRoot "gta_sa.exe"
$logPath = Join-Path $CandidateRoot "samp-rebuild.log"
$sessionId = [Guid]::NewGuid().ToString("N")
$candidateProcess = $null
$result = $null

$actualReferenceHash = (Get-FileHash -LiteralPath $referenceDll -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualReferenceHash -ne $originalHash) {
    throw "Frozen original samp.dll was modified."
}
if (-not (Test-Path -LiteralPath $BuildMetadata -PathType Leaf)) {
    throw "Candidate build metadata is missing: $BuildMetadata"
}
if (-not (Test-Path -LiteralPath $LaunchScript -PathType Leaf)) {
    throw "Candidate launch script is missing: $LaunchScript"
}
$metadata = Get-Content -LiteralPath $BuildMetadata -Raw | ConvertFrom-Json
if ($metadata.Version -ne "0.0.3-state-bridge" -or $metadata.NominalGtaCasCount -ne 1) {
    throw "Candidate build metadata does not describe the audited state bridge."
}
$candidateHash = (Get-FileHash -LiteralPath $candidateDll -Algorithm SHA256).Hash.ToLowerInvariant()
if ($candidateHash -ne $metadata.CandidateSHA256) {
    throw "Deployed candidate hash differs from build metadata."
}
if ($candidateHash -eq $originalHash) {
    throw "Candidate still contains the proprietary original DLL."
}
if (Test-Path -LiteralPath (Join-Path $CandidateRoot "dinput8.dll")) {
    throw "Candidate is contaminated by an ASI loader."
}
if (Get-ChildItem -LiteralPath $CandidateRoot -Filter "*.asi" -File -ErrorAction SilentlyContinue) {
    throw "Candidate is contaminated by an ASI plugin."
}
$running = Get-Process gta_sa, samp -ErrorAction SilentlyContinue
if ($null -ne $running) {
    $description = ($running | ForEach-Object { "$($_.Name):$($_.Id)" }) -join ", "
    throw "Refuse to start a mixed verification session while SA-MP/GTA is active: $description"
}

$verificationStartedUtc = (Get-Date).ToUniversalTime()
Remove-Item -LiteralPath $logPath -Force -ErrorAction SilentlyContinue
[IO.File]::WriteAllBytes($logPath, (New-Object byte[] 0))
$preLaunchLog = Get-Item -LiteralPath $logPath
if ($preLaunchLog.Length -ne 0 -or $preLaunchLog.LastWriteTimeUtc -lt $verificationStartedUtc.AddSeconds(-1)) {
    throw "Could not establish a fresh zero-byte log for this verification session."
}
$buildUtc = [DateTime]::Parse(
    [string]$metadata.BuiltAtUtc,
    [Globalization.CultureInfo]::InvariantCulture,
    [Globalization.DateTimeStyles]::RoundtripKind
).ToUniversalTime()
if ($buildUtc -gt $verificationStartedUtc) {
    throw "Build metadata timestamp is later than verification start."
}

try {
    & $LaunchScript -Mode "candidate" -Server $Server

    $processDeadline = (Get-Date).AddSeconds(10)
    do {
        $candidateProcess = Get-Process gta_sa -ErrorAction SilentlyContinue |
            Where-Object { $_.Path -eq $candidateExe } |
            Select-Object -First 1
        if ($null -eq $candidateProcess) {
            Start-Sleep -Milliseconds 100
        }
    } while ($null -eq $candidateProcess -and (Get-Date) -lt $processDeadline)
    if ($null -eq $candidateProcess) {
        throw "Candidate GTA process did not start."
    }

    $completionDeadline = (Get-Date).AddSeconds($TimeoutSeconds)
    $sessionComplete = $false
    do {
        if (Test-Path -LiteralPath $logPath -PathType Leaf) {
            $currentLog = Get-Content -LiteralPath $logPath -Raw -ErrorAction SilentlyContinue
            $sessionComplete = $null -ne $currentLog -and
                $currentLog.Contains("=== samp-r5-rebuild candidate end ===")
        }
        if (-not $sessionComplete) {
            if ($candidateProcess.HasExited) {
                throw "Candidate GTA exited before the verification session completed."
            }
            Start-Sleep -Milliseconds 100
            $candidateProcess.Refresh()
        }
    } while (-not $sessionComplete -and (Get-Date) -lt $completionDeadline)
    if (-not $sessionComplete) {
        throw "Timed out waiting for a complete candidate verification session."
    }

    $logFile = Get-Item -LiteralPath $logPath
    $processStartUtc = $candidateProcess.StartTime.ToUniversalTime()
    if ($processStartUtc -lt $verificationStartedUtc.AddSeconds(-1)) {
        throw "Candidate PID predates this verification session."
    }
    if ($logFile.LastWriteTimeUtc -lt $verificationStartedUtc -or
        $logFile.LastWriteTimeUtc -lt (Get-Item -LiteralPath $candidateDll).LastWriteTimeUtc) {
        throw "Candidate log is not fresh relative to this launch and build."
    }

    [string[]]$content = @(Get-Content -LiteralPath $logPath)
    if ($content.Count -eq 0) {
        throw "Fresh candidate log is empty."
    }
    $payloads = New-Object System.Collections.Generic.List[string]
    $timestamps = New-Object System.Collections.Generic.List[DateTime]
    foreach ($line in $content) {
        if ($line -notmatch '^(?<Timestamp>\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z) (?<Payload>.+)$') {
            throw "Malformed or unscoped log line: $line"
        }
        $timestamp = [DateTime]::ParseExact(
            $Matches.Timestamp,
            "yyyy-MM-dd'T'HH:mm:ss.fff'Z'",
            [Globalization.CultureInfo]::InvariantCulture,
            [Globalization.DateTimeStyles]::AssumeUniversal -bor
                [Globalization.DateTimeStyles]::AdjustToUniversal
        )
        if ($timestamps.Count -ne 0 -and $timestamp -lt $timestamps[$timestamps.Count - 1]) {
            throw "Candidate log timestamps are not monotonic."
        }
        $timestamps.Add($timestamp)
        $payloads.Add($Matches.Payload)
    }
    if ($timestamps[0] -lt $verificationStartedUtc.AddSeconds(-1)) {
        throw "First log timestamp predates this verification launch."
    }

    $beginRecord = "=== samp-r5-rebuild candidate begin ==="
    $endRecord = "=== samp-r5-rebuild candidate end ==="
    if ($payloads[0] -ne $beginRecord -or $payloads[$payloads.Count - 1] -ne $endRecord) {
        throw "Log is not delimited by one complete candidate session."
    }
    if (@($payloads | Where-Object { $_ -eq $beginRecord }).Count -ne 1 -or
        @($payloads | Where-Object { $_ -eq $endRecord }).Count -ne 1) {
        throw "Log aggregates multiple candidate runs."
    }

    $pidRecord = "process.pid=$($candidateProcess.Id)"
    $requiredUniqueRecords = @(
        "candidate.version=0.0.3-state-bridge",
        "candidate.behavior=one_gta_state_cas_no_hooks_no_virtualprotect_no_network",
        $pidRecord,
        "launch.status=valid",
        "launch.mode_c=1",
        "launch.mode_d=0",
        "launch.host=127.0.0.1",
        "launch.port=7777",
        "gta.file_size_high=0",
        "gta.file_size_low=14383616",
        "gta.sha256=a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26",
        "bridge.guard.gta_file_size=pass",
        "bridge.guard.gta_sha256=pass",
        "gta.identity_status=verified",
        "host.status=pe32_x86",
        "host.image_base=0x00400000",
        "host.image_size=0x01177000",
        "host.optional_magic=0x010B",
        "host.machine=0x014C",
        "bridge.guard.host_identity=pass",
        "bridge.guard.signature_virtual_query=pass",
        "bridge.guard.signature_page=pass",
        "bridge.guard.signature_region=pass",
        "bridge.signature.before=$expectedSignature",
        "bridge.guard.signature_bytes=pass",
        "bridge.guard.state_virtual_query=pass",
        "bridge.guard.state_page=pass",
        "bridge.guard.state_region=pass",
        "bridge.state.before=0",
        "bridge.guard.initial_state_zero=pass",
        "bridge.cas.count=1",
        "bridge.cas.expected=0",
        "bridge.cas.desired=5",
        "bridge.cas.previous=0",
        "bridge.cas.success=1",
        "bridge.guard.cas_nominal=pass",
        "bridge.state.after_cas=5",
        "bridge.signature.after=$expectedSignature",
        "bridge.guard.signature_after=pass",
        "gta.state=5",
        "gta.state=6",
        "gta.state=7",
        "observer.completed=1",
        "observer.final_state=7",
        "candidate.phase=gta_observer_complete",
        "candidate.phase=safe_stub_ready"
    )
    foreach ($record in $requiredUniqueRecords) {
        if (@($payloads | Where-Object { $_ -eq $record }).Count -ne 1) {
            throw "Required record is not unique in this session: $record"
        }
    }

    $casRecords = @($payloads | Where-Object { $_.StartsWith("bridge.cas.") })
    $expectedCasRecords = @(
        "bridge.cas.count=1",
        "bridge.cas.expected=0",
        "bridge.cas.desired=5",
        "bridge.cas.previous=0",
        "bridge.cas.success=1"
    )
    if ($casRecords.Count -ne $expectedCasRecords.Count) {
        throw "Session contains an unexpected number of CAS records: $($casRecords.Count)"
    }
    for ($index = 0; $index -lt $expectedCasRecords.Count; ++$index) {
        if ($casRecords[$index] -ne $expectedCasRecords[$index]) {
            throw "CAS records are not unique and nominally ordered."
        }
    }

    $observedStates = @(
        $payloads |
            Where-Object { $_ -match '^gta\.state=\d+$' } |
            ForEach-Object { [int]($_.Substring("gta.state=".Length)) }
    )
    if ($observedStates.Count -ne 3 -or
        $observedStates[0] -ne 5 -or
        $observedStates[1] -ne 6 -or
        $observedStates[2] -ne 7) {
        throw "Observed GTA states are not exactly the ordered progression 5-to-6-to-7."
    }
    $stateAfterCas = [int](
        @($payloads | Where-Object { $_ -match '^bridge\.state\.after_cas=\d+$' })[0].Substring(
            "bridge.state.after_cas=".Length
        )
    )
    $finalState = [int](
        @($payloads | Where-Object { $_ -match '^observer\.final_state=\d+$' })[0].Substring(
            "observer.final_state=".Length
        )
    )
    if ($stateAfterCas -ne 5 -or $finalState -ne 7) {
        throw "CAS post-state or observer final state differs from the required 5/7 contract."
    }
    $state8Evidence = @(
        $payloads | Where-Object {
            $_ -eq "gta.state=8" -or
            $_ -eq "bridge.cas.desired=8" -or
            $_ -match '(?i)forced[^=]*=8' -or
            $_ -match '(?i)state[^=]*forced[^=]*=8'
        }
    )
    if ($state8Evidence.Count -ne 0) {
        throw "Session contains evidence of state 8 or a forced state 8."
    }

    $orderedRecords = @(
        $beginRecord,
        "candidate.version=0.0.3-state-bridge",
        $pidRecord,
        "bridge.state.before=0",
        "bridge.cas.count=1",
        "bridge.cas.expected=0",
        "bridge.cas.desired=5",
        "bridge.cas.previous=0",
        "bridge.cas.success=1",
        "bridge.state.after_cas=5",
        "gta.state=5",
        "gta.state=6",
        "gta.state=7",
        "observer.final_state=7",
        $endRecord
    )
    $cursor = -1
    foreach ($record in $orderedRecords) {
        $recordIndex = $payloads.IndexOf($record)
        if ($recordIndex -le $cursor) {
            throw "Session record is missing or out of order: $record"
        }
        $cursor = $recordIndex
    }

    if (-not ("SampCandidateMemory" -as [type])) {
        Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

public static class SampCandidateMemory
{
    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool ReadProcessMemory(
        IntPtr process,
        IntPtr address,
        byte[] buffer,
        UIntPtr size,
        out UIntPtr bytesRead);

    public static bool ReadExact(IntPtr process, IntPtr address, byte[] buffer)
    {
        UIntPtr bytesRead;
        return ReadProcessMemory(
            process,
            address,
            buffer,
            new UIntPtr((uint)buffer.Length),
            out bytesRead) && bytesRead.ToUInt64() == (ulong)buffer.Length;
    }
}
"@
    }
    $signature = New-Object byte[] 30
    if (-not [SampCandidateMemory]::ReadExact(
            $candidateProcess.Handle,
            [IntPtr]0x00747483,
            $signature)) {
        throw "Could not verify the GTA signature directly after the scenario."
    }
    $runtimeSignature = ($signature | ForEach-Object { $_.ToString("x2") }) -join ""
    if ($runtimeSignature -ne $expectedSignature) {
        throw "GTA signature changed after the state bridge scenario: $runtimeSignature"
    }

    $result = [pscustomobject]@{
        Result = "PASS"
        VerificationSessionId = $sessionId
        VerificationStartedUtc = $verificationStartedUtc.ToString("O")
        PreLaunchLogBytes = $preLaunchLog.Length
        FirstLogTimestampUtc = $timestamps[0].ToString("O")
        ProcessId = $candidateProcess.Id
        ProcessStartUtc = $processStartUtc.ToString("O")
        ProcessResponding = $candidateProcess.Responding
        CandidateSHA256 = $candidateHash
        CandidateBytes = (Get-Item -LiteralPath $candidateDll).Length
        LogSHA256 = (Get-FileHash -LiteralPath $logPath -Algorithm SHA256).Hash.ToLowerInvariant()
        OriginalSHA256 = $actualReferenceHash
        RuntimeSignatureAfter = $runtimeSignature
        NominalCasCount = @($payloads | Where-Object { $_ -eq "bridge.cas.count=1" }).Count
        StateAfterCas = $stateAfterCas
        ObservedStates = $observedStates -join " -> "
        FinalState = $finalState
        State8EvidenceCount = $state8Evidence.Count
    }
}
finally {
    $cleanupProcesses = @(
        Get-Process gta_sa -ErrorAction SilentlyContinue |
            Where-Object { $_.Path -eq $candidateExe }
    )
    if ($cleanupProcesses.Count -ne 0) {
        $cleanupIds = @($cleanupProcesses | ForEach-Object { $_.Id })
        Stop-Process -Id $cleanupIds -Force -ErrorAction SilentlyContinue
        $cleanupDeadline = (Get-Date).AddSeconds(10)
        do {
            Start-Sleep -Milliseconds 200
            $cleanupProcesses = @(
                Get-Process gta_sa -ErrorAction SilentlyContinue |
                    Where-Object { $_.Path -eq $candidateExe }
            )
            if ($cleanupProcesses.Count -ne 0) {
                $cleanupProcesses | Stop-Process -Force -ErrorAction SilentlyContinue
            }
        } while ($cleanupProcesses.Count -ne 0 -and (Get-Date) -lt $cleanupDeadline)
    }
}

if ($null -eq $result) {
    throw "Candidate verification ended without a result."
}
$processStopped = (
    $null -eq (Get-Process gta_sa -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $candidateExe } |
        Select-Object -First 1)
)
$result | Add-Member -NotePropertyName ProcessStopped -NotePropertyValue $processStopped
if (-not $processStopped) {
    throw "Candidate GTA process remained active after forced cleanup."
}
$result | Format-List
