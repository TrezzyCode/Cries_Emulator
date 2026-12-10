param(
    [int]$Seconds = 15,
    [string]$OutFile
)
# Harvests the 32-byte knife shape digest that the native side publishes over the
# knife-preview channel: eight rotating records whose reason field carries
# 0x80000000 | (index<<24) | chunk. Ordinary reason codes never set the high bit.
$ErrorActionPreference = 'Stop'
$session = Join-Path 'D:\Cries.prj' 'inspect\viewmodel-runtime\active-session.json'
if (-not (Test-Path $session)) { throw 'no active session: ' + $session }
$info = Get-Content $session -Raw | ConvertFrom-Json
$map = [IO.MemoryMappedFiles.MemoryMappedFile]::OpenExisting($info.channel + '-knife-preview')
$view = $map.CreateViewAccessor(0, 128, [IO.MemoryMappedFiles.MemoryMappedFileAccess]::Read)
$chunks = @{}
$chunkCount = 11
$reasons = @{}
$deadline = (Get-Date).AddSeconds($Seconds)
try {
    while ((Get-Date) -lt $deadline) {
        $reason = [uint32]$view.ReadUInt32(120)
        $key = '{0:X8}' -f $reason
        if (-not $reasons.ContainsKey($key)) { $reasons[$key] = 0 }
        $reasons[$key]++
        if (($reason -band 0x80000000) -ne 0) {
            $index = [int](($reason -shr 24) -band 0xF)
            if ($index -ge 0 -and $index -le 10) { $chunks[$index] = ($reason -band 0x00FFFFFF) }
        }
        if ($chunks.Count -eq 11) { break }
        Start-Sleep -Milliseconds 40
    }
} finally {
    $view.Dispose()
    $map.Dispose()
}
$bytes = New-Object byte[] 32
$missing = @()
foreach ($i in 0..10) {
    if ($chunks.ContainsKey($i)) {
        $v = [uint32]$chunks[$i]
        for ($k = 0; $k -lt 3; $k++) {
            $at = $i * 3 + $k
            if ($at -lt 32) { $bytes[$at] = [byte](($v -shr (8 * $k)) -band 0xFF) }
        }
    } else { $missing += $i }
}
$digest = ($bytes | ForEach-Object { $_.ToString('x2') }) -join ''
$result = [ordered]@{
    channel   = $info.channel
    seconds   = $Seconds
    chunks    = $chunks.Count
    missing   = $missing
    digest    = if ($missing.Count -eq 0) { $digest } else { $null }
    complete  = ($missing.Count -eq 0)
    reasons   = $reasons
}
if ($OutFile) {
    $result | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $OutFile -Encoding UTF8
}
$result | ConvertTo-Json -Depth 4
