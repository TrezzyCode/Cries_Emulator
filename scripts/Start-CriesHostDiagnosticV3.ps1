[CmdletBinding()]
param([switch]$Elevated,[switch]$PreflightOnly,[ValidatePattern('^[a-fA-F0-9]{32}$')][string]$RequestId)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$package='D:\Cries.prj\build\host-route-diagnostic-v3'
$main=Join-Path $package 'Run-CriesHostDiagnostic.ps1'
$logs='D:\Cries.prj\inspect\host-route-launcher'
New-Item -ItemType Directory -Path $logs -Force|Out-Null
if(-not $RequestId){$RequestId=[Guid]::NewGuid().ToString('N')}
$mode=if($PreflightOnly){'preflight'}else{'run'}
$runFile=Join-Path $logs ('run-'+$RequestId+'.json')
$transcript=Join-Path $logs ('run-'+$RequestId+'.txt')
function SaveJson([string]$path,$value){
 $temporary=$path+'.'+[Guid]::NewGuid().ToString('N')+'.tmp'
 try{
  $value|ConvertTo-Json -Depth 8|Set-Content -LiteralPath $temporary -Encoding UTF8
  if(Test-Path -LiteralPath $path){[IO.File]::Replace($temporary,$path,[NullString]::Value)}else{[IO.File]::Move($temporary,$path)}
 }finally{if(Test-Path -LiteralPath $temporary){Remove-Item -LiteralPath $temporary}}
}
$identity=[Security.Principal.WindowsIdentity]::GetCurrent()
$administrator=([Security.Principal.WindowsPrincipal]::new($identity)).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
$locator=[pscustomobject]@{schema=1;requestId=$RequestId;mode=$mode;utc=[DateTime]::UtcNow.ToString('o');runFile=$runFile;transcript=$transcript;requestFile=(Join-Path $logs ('request-'+$RequestId+'.json'))}
SaveJson (Join-Path $logs 'latest-launch.json') $locator
if(-not $administrator -and -not $PreflightOnly){
 $request=[pscustomobject]@{schema=1;requestId=$RequestId;phase='elevation-requested';utc=[DateTime]::UtcNow.ToString('o');error=$null;childPid=$null}
 SaveJson $locator.requestFile $request
 try{
  if($Elevated){throw 'The elevated launch did not receive administrator rights.'}
  $powershell=Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'
  $arguments='-NoProfile -NoExit -ExecutionPolicy Bypass -File "'+$PSCommandPath+'" -Elevated -RequestId '+$RequestId
  # Intentionally interactive: user must see/approve Windows UAC and the final
  # restoration result. Never silently approve or change security settings.
  $child=Start-Process -FilePath $powershell -ArgumentList $arguments -Verb RunAs -PassThru
  $request.childPid=$child.Id;$request.phase='elevation-delivered';SaveJson $locator.requestFile $request
  Write-Output 'Continue in the new Administrator PowerShell window. Logs are saved automatically.'
 }catch{
  $request.phase='elevation-failed';$request.error=$_.Exception.GetBaseException().Message;SaveJson $locator.requestFile $request
  Write-Error -ErrorAction Continue ('Administrator launch did not complete: '+$request.error)
 }
 return
}
$state=[pscustomobject]@{schema=1;requestId=$RequestId;mode=$mode;phase='starting';administrator=[bool]$administrator;processId=$PID;pointerBytes=[IntPtr]::Size;startedUtc=[DateTime]::UtcNow.ToString('o');endedUtc=$null;transcript=$transcript;error=$null;journalPointer='D:\Cries.prj\inspect\gl-live-host\last-journal.txt';journal=$null}
SaveJson $runFile $state
$recording=$false;$lease=$null
try{
 Start-Transcript -LiteralPath $transcript -Force|Out-Null;$recording=$true
 Write-Output ('Cries host diagnostic; mode='+$mode+'; administrator='+$administrator+'; log='+$transcript)
 if(-not (Test-Path -LiteralPath $main)){throw 'Diagnostic package script is missing.'}
 if($PreflightOnly){& $main -PreflightOnly;$state.phase='preflight-completed'}
 else{
  if(-not $administrator){throw 'Administrator rights are required for native installation.'}
  $lease=[IO.FileStream]::new((Join-Path $logs 'run.lock'),[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
  $state.phase='diagnostic-running';SaveJson $runFile $state
  & $main
  if(Test-Path -LiteralPath $state.journalPointer){$state.journal=(Get-Content -LiteralPath $state.journalPointer -Raw).Trim()}
  $state.phase='diagnostic-completed'
 }
}catch{
 $state.phase='failed';$state.error=$_.Exception.GetBaseException().Message
 Write-Output ('DIAGNOSTIC FAILED: '+$state.error)
 Write-Output ($_|Out-String)
}finally{
 if($lease){$lease.Dispose()}
 $state.endedUtc=[DateTime]::UtcNow.ToString('o');SaveJson $runFile $state
 if($recording){try{Stop-Transcript|Out-Null}catch{}}
}
Write-Output ('Saved result: '+$runFile)
if($state.phase -eq 'diagnostic-completed'){Write-Output 'Diagnostic finished. Check the restoration message above; you may now close this window.'}
elseif($state.phase -eq 'preflight-completed'){Write-Output 'Read-only preflight completed. No emulator restart or installation performed.'}
else{Write-Output 'The failure is saved automatically. Do not rerun the diagnostic until the log has been checked.'}
