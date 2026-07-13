param(
    [Parameter(Mandatory = $true)]
    [string]$ReferenceManifest,

    [Parameter(Mandatory = $true)]
    [string]$CandidateManifest
)

$ErrorActionPreference = "Stop"

$reference = Import-Csv -LiteralPath $ReferenceManifest | Select-Object RelativePath, Length, SHA256
$candidate = Import-Csv -LiteralPath $CandidateManifest | Select-Object RelativePath, Length, SHA256

$differences = Compare-Object `
    -ReferenceObject $reference `
    -DifferenceObject $candidate `
    -Property RelativePath, Length, SHA256

[pscustomobject]@{
    ReferenceFiles = @($reference).Count
    CandidateFiles = @($candidate).Count
    Differences = @($differences).Count
} | Format-List

if (@($differences).Count -ne 0) {
    $differences | Sort-Object RelativePath, SideIndicator | Format-Table -AutoSize
    exit 1
}

Write-Output "MATCH: candidate file paths, lengths, and SHA-256 values equal the frozen reference."
