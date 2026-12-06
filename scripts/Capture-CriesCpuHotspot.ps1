[CmdletBinding()]
param([switch]$ValidateOnly)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
$wpr=Join-Path $env:WINDIR 'System32\wpr.exe'
if(-not (Test-Path -LiteralPath $wpr)){throw 'Windows Performance Recorder is unavailable.'}
$runtime=Get-Content -LiteralPath (Join-Path $projectRoot 'docs\runtime-build.json') -Raw | ConvertFrom-Json
if($runtime.status -ne 'applied'){throw 'Expected a recorded installed Cries candidate.'}
$player=@(Get-Process HD-Player -ErrorAction SilentlyContinue)
if($player.Count -ne 1){throw 'Keep exactly one existing emulator instance open.'}
$statusOutput=@(& $wpr -status 2>&1)
if($LASTEXITCODE -ne 0 -or ($statusOutput -join "`n") -notmatch 'WPR is not recording'){throw 'A recording may already be active or its status is unknown; nothing was stopped.'}
$identity=[Security.Principal.WindowsIdentity]::GetCurrent()
$principal=[Security.Principal.WindowsPrincipal]::new($identity)
$admin=$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if($ValidateOnly){[ordered]@{validated=$true;elevated=$admin;playerId=$player[0].Id;recordingAlreadyActive=$false;captureSeconds=12;startDelaySeconds=5;gameDataWrites=$false}|ConvertTo-Json;return}
if(-not $admin){throw 'Run this script from an Administrator PowerShell window; Windows rejected the unprivileged CPU profiling policy.'}
$stamp=(Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssfffZ')
$directory=Join-Path $projectRoot ('inspect\cpu-hotspot\'+$stamp)
New-Item -ItemType Directory -Path $directory -Force | Out-Null
$started=$false
try{
 Write-Output 'Switch back to the emulator. CPU recording starts in 5 seconds and lasts 12 seconds.'
 Start-Sleep -Seconds 5
 $startOutput=@(& $wpr -start CPU -filemode -recordtempto $directory 2>&1)
 if($LASTEXITCODE -ne 0){throw ('Could not start CPU recording: '+($startOutput -join "`n"))}
 $started=$true
 Start-Sleep -Seconds 12
}finally{
 if($started){$trace=Join-Path $directory 'cpu-hotspot.etl';& $wpr -stop $trace;if($LASTEXITCODE -ne 0){throw 'This recording could not be finalized. Check WPR status; do not stop another recording blindly.'}}
}
[ordered]@{readOnlyDiagnostics=$true;systemWideCpuTrace=$true;analysisTargetPlayerId=$player[0].Id;installedBuild=$runtime.build;durationSeconds=12;trace=$trace;gameDataWrites=$false}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $directory 'capture.json') -Encoding utf8
Write-Output ('Saved local CPU trace: '+$trace)
