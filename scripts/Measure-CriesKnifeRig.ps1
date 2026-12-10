param(
    [int]$Seconds = 12,
    [int]$HeartbeatTimeoutSeconds = 8
)
# Trustworthy measurement of the CS knife rig.
#
# The preview channel only publishes while the controller's lease is live, so a
# stale reading looks identical to "nothing happened". This script refuses to
# report numbers until the heartbeat field (offset 72) has advanced recently.
$ErrorActionPreference = 'Stop'
$session = Join-Path 'D:\Cries.prj' 'inspect\viewmodel-runtime\active-session.json'
if (-not (Test-Path $session)) { throw 'no active session: ' + $session }
$info = Get-Content $session -Raw | ConvertFrom-Json
$map = [IO.MemoryMappedFiles.MemoryMappedFile]::OpenExisting($info.channel + '-knife-preview')
$view = $map.CreateViewAccessor(0, 128, [IO.MemoryMappedFiles.MemoryMappedFileAccess]::Read)

function Read-Beats {
    $h1 = $view.ReadUInt64(72)
    Start-Sleep -Milliseconds 400
    $h2 = $view.ReadUInt64(72)
    return @($h1, $h2)
}

try {
    $deadline = (Get-Date).AddSeconds($HeartbeatTimeoutSeconds)
    $alive = $false
    $beats = Read-Beats
    while ((Get-Date) -lt $deadline) {
        if ($beats[1] -ne $beats[0]) { $alive = $true; break }
        $beats = Read-Beats
    }
    $result = [ordered]@{
        channel        = $info.channel
        heartbeatLive  = $alive
        heartbeatDelta = [int64]($beats[1] - $beats[0])
        leaseDeadline  = $view.ReadUInt64(88)
        samples        = @()
        finalReason    = $null
        verdict        = $null
    }
    if (-not $alive) {
        $result.verdict = 'lease-inactive (no heartbeat advance; numbers below would be stale)'
        $result.samples = @([ordered]@{
            matched = $view.ReadUInt64(96); drawn = $view.ReadUInt64(104)
            refused = $view.ReadUInt64(112); reason = ('0x{0:X8}' -f [uint32]$view.ReadUInt32(120))
        })
        $result | ConvertTo-Json -Depth 6
        return
    }
    $stop = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $stop) {
        $result.samples += [ordered]@{
            t       = [int](($Seconds * 1000 - ($stop - (Get-Date)).TotalMilliseconds))
            matched = $view.ReadUInt64(96)
            drawn   = $view.ReadUInt64(104)
            refused = $view.ReadUInt64(112)
            reason  = ('0x{0:X8}' -f [uint32]$view.ReadUInt32(120))
        }
        Start-Sleep -Milliseconds 1000
    }
    $first = $result.samples[0]; $last = $result.samples[-1]
    $result.finalReason = $last.reason
    $result.delta = [ordered]@{
        matched = [int64]($last.matched - $first.matched)
        drawn   = [int64]($last.drawn - $first.drawn)
        refused = [int64]($last.refused - $first.refused)
    }
    if ($result.delta.drawn -gt 0) {
        $result.verdict = 'replacing'
    } elseif ($result.delta.matched -gt 0) {
        $result.verdict = 'attempting-but-refused'
    } else {
        $result.verdict = 'no-attempts (game not drawing the viewmodel)'
    }
    $result | ConvertTo-Json -Depth 6
} finally {
    $view.Dispose()
    $map.Dispose()
}
