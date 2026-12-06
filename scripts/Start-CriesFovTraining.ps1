[CmdletBinding()]
param([switch]$RestoreOnly)
$ErrorActionPreference='Stop'
$script=Join-Path $PSScriptRoot 'Run-CriesFovTraining.ps1'
if(-not(Test-Path -LiteralPath $script)){throw 'Launch from the complete built training package'}
$arguments=@('-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+$script+'"'),'-PackageRoot',('"'+$PSScriptRoot+'"'))
$identity=[Security.Principal.WindowsIdentity]::GetCurrent();$admin=([Security.Principal.WindowsPrincipal]$identity).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if($RestoreOnly){if($admin){& $script -PackageRoot $PSScriptRoot -RestoreOnly}else{$arguments+='-RestoreOnly';Start-Process -FilePath "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -ArgumentList $arguments -Verb RunAs -WindowStyle Hidden -Wait};return}
if($admin){throw 'Use ORDINARY PowerShell for this launcher. It elevates installation/recovery only; Cries and its input controller must run at normal user privilege.'}
$coordination=Join-Path (Join-Path $PSScriptRoot 'sessions') ([guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $coordination -Force|Out-Null
$arguments+=@('-CoordinationDirectory',('"'+$coordination+'"'))
$installer=Start-Process -FilePath "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -ArgumentList $arguments -Verb RunAs -WindowStyle Hidden -PassThru
$controller=$null;$ready=Join-Path $coordination 'ready.json';$began=[DateTime]::UtcNow
try{
 while(-not(Test-Path -LiteralPath $ready)){
  if($installer.HasExited){$log=Join-Path $coordination 'install-transcript.txt';if(Test-Path -LiteralPath $log){Get-Content -LiteralPath $log -Tail 12|Write-Host};throw 'Guarded installation did not complete; no controller was launched'}
  if(([DateTime]::UtcNow-$began).TotalSeconds-gt45){throw 'Installation did not become ready within 45 seconds'}
  Start-Sleep -Milliseconds 200
 }
 $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=Join-Path $PSScriptRoot 'Cries.FovTraining.exe';$info.Arguments='"D:\Cries.prj" "'+$PSScriptRoot+'"';$info.WorkingDirectory=$PSScriptRoot;$info.UseShellExecute=$false
 # User console is intentionally inherited for Enter/Q; this process stays ordinary.
 $controller=[Diagnostics.Process]::Start($info);$pidFile=Join-Path $coordination 'controller-pid.txt';[IO.File]::WriteAllText(($pidFile+'.tmp'),[string]$controller.Id);[IO.File]::Move(($pidFile+'.tmp'),$pidFile)
 $controller.WaitForExit();if($controller.ExitCode-ne0){Write-Warning ('Preview stopped with code '+$controller.ExitCode+'; restoring original files.')}
}finally{
 if(-not$controller-or$controller.HasExited){[IO.File]::WriteAllText((Join-Path $coordination 'done.json'),'{"status":"finished"}')}
 if(-not$installer.WaitForExit(30000)){Write-Warning 'Recovery is still running; keep this window open and check the installation journal.'}elseif($installer.ExitCode-ne0){Write-Warning 'Recovery needs review. Run this launcher with -RestoreOnly before starting another preview.'}
}
