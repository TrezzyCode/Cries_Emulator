[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ClientDirectory,
    [Parameter(Mandatory)][string]$BuildDirectory,
    [switch]$Restore,
    [switch]$FileFixture
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$client = (Resolve-Path -LiteralPath $ClientDirectory).Path
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$fixtureRoot = [IO.Path]::GetFullPath((Join-Path $root 'qa\fixtures')) + [IO.Path]::DirectorySeparatorChar
if ($FileFixture -and -not ([IO.Path]::GetFullPath($client) + [IO.Path]::DirectorySeparatorChar).StartsWith($fixtureRoot,[StringComparison]::OrdinalIgnoreCase)) { throw 'FileFixture mode is restricted to the project QA fixture directory.' }
if (-not $FileFixture) {
    if (-not $Restore) {
        $approval = Get-Content -LiteralPath (Join-Path $root 'docs\ui-approvals.json') -Raw | ConvertFrom-Json
        if ($approval.surfaces.clientTitle.approved -ne $true) { throw 'UI preview approval required: show the client title mockup and wait for the user instruction before applying this patch to the real installation.' }
    }
    $running = @(Get-Process -ErrorAction Stop | Where-Object {$_.ProcessName -match '^(Bluestacks|HD-Player|HD-Agent|BstkSVC|BstkVMMgr)$'})
    if ($running.Count -gt 0) { throw 'Close the BlueStacks client and engine before replacing files.' }
}
$manifest = Get-Content -LiteralPath (Join-Path $build 'manifest.json') -Raw | ConvertFrom-Json
if ($manifest.patchId -ne 'cries-title-v1' -or @($manifest.files).Count -ne 1) { throw 'Unsupported patch manifest.' }
$entry = $manifest.files[0]
if ($entry.relativePath -ne 'Bluestacks.exe' -or $entry.payload -ne 'payload/Bluestacks.exe' -or $entry.originalSha256 -ne '6187F9507D454B6E804E7DE09C7C5ACDCC068C791F9F0EC4BBB4389057FE8DAA') { throw 'Unexpected target or base hash in manifest.' }
$target = Join-Path $client 'Bluestacks.exe'
$backup = Join-Path $client 'Bluestacks.exe.cries-original'
$staged = Join-Path $client 'Bluestacks.exe.cries-staged'
$current = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
if (Test-Path -LiteralPath $staged) { throw 'A staging file already exists. Inspect the previous operation before continuing.' }

if ($Restore) {
    if ($current -ne $entry.patchedSha256) { throw 'Restore refused: installed client does not match this exact patched build.' }
    if ((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $entry.originalSha256) { throw 'Original backup hash mismatch.' }
    Copy-Item -LiteralPath $backup -Destination $staged
    [IO.File]::Replace($staged,$target,[NullString]::Value,$true)
    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $entry.originalSha256) { throw 'Restored file verification failed.' }
    Write-Output "Original client restored and verified: $target"
} else {
    if ($current -ne $entry.originalSha256) { throw 'Apply refused: client hash does not match the pinned original.' }
    $payload = Join-Path $build $entry.payload
    if ((Get-FileHash -LiteralPath $payload -Algorithm SHA256).Hash -ne $entry.patchedSha256) { throw 'Payload hash mismatch.' }
    if (Test-Path -LiteralPath $backup) {
        if ((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $entry.originalSha256) { throw 'Existing original backup does not match.' }
    } else {
        Copy-Item -LiteralPath $target -Destination $backup
        if ((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $entry.originalSha256) { throw 'Backup verification failed.' }
    }
    Copy-Item -LiteralPath $payload -Destination $staged
    if ((Get-FileHash -LiteralPath $staged -Algorithm SHA256).Hash -ne $entry.patchedSha256) { throw 'Staged payload hash mismatch.' }
    [IO.File]::Replace($staged,$target,[NullString]::Value,$true)
    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $entry.patchedSha256) { throw 'Installed file verification failed.' }
    Write-Output "Cries title patch applied and verified: $target"
}
