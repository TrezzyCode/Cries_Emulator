param([int]$Seconds = 40,[string]$OutFile)
# Harvests the rotating camera-refusal matrix dump published on the knife-preview
# channel: reason = 0xAB000000 | index<<18 | bfloat16<<2 (index 0..47: observed
# matrix, active uniform, scene VP) and 0xAC... = the refusal analysis word.
# Refuses to report unless the heartbeat advanced, so stale values are not read.
$ErrorActionPreference = 'Stop'
$session = Join-Path 'D:\Cries.prj' 'inspect\viewmodel-runtime\active-session.json'
$info = Get-Content $session -Raw | ConvertFrom-Json
$map = [IO.MemoryMappedFiles.MemoryMappedFile]::OpenExisting($info.channel + '-knife-preview')
$view = $map.CreateViewAccessor(0, 128, [IO.MemoryMappedFiles.MemoryMappedFileAccess]::Read)
function ToFloat([uint32]$word) { $bits = [uint32](($word -shr 2) -band 0xFFFF) -shl 16; [BitConverter]::ToSingle([BitConverter]::GetBytes([uint32]$bits), 0) }
try {
  $beat0 = $view.ReadUInt64(72); $values = @{}; $analysis = $null; $other = @{}
  $stop = (Get-Date).AddSeconds($Seconds)
  while ((Get-Date) -lt $stop -and $values.Count -lt 48) {
    $r = [uint32]$view.ReadUInt32(120)
    $top = $r -shr 24
    if ($top -eq 0xAB) { $values[[int](($r -shr 18) -band 63)] = ToFloat $r }
    elseif ($top -eq 0xAC) { $analysis = '0x{0:X8}' -f $r }
    else { $k = '0x{0:X8}' -f $r; $other[$k] = 1 }
  }
  $beat1 = $view.ReadUInt64(72)
  $m = @{ observed = @(); active = @(); scene = @() }
  for ($i = 0; $i -lt 48; $i++) {
    $v = if ($values.ContainsKey($i)) { [math]::Round($values[$i], 5) } else { $null }
    if ($i -lt 16) { $m.observed += $v } elseif ($i -lt 32) { $m.active += $v } else { $m.scene += $v }
  }
  $result = [ordered]@{ heartbeatAdvanced = ($beat1 -ne $beat0); captured = $values.Count; analysis = $analysis; otherReasons = @($other.Keys); matrices = $m }
  if (-not $result.heartbeatAdvanced) { $result.verdict = 'lease inactive: values would be stale' }
  $json = $result | ConvertTo-Json -Depth 6
  if ($OutFile) { $json | Set-Content -LiteralPath $OutFile }
  $json
} finally { $view.Dispose(); $map.Dispose() }
