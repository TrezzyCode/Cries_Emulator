[CmdletBinding()]
param([switch]$PreflightOnly,[switch]$ApplyInternal)
$ErrorActionPreference='Stop';$project='D:\Cries.prj';$entry=Join-Path $project 'Cries.Instances.exe'
if(-not(Test-Path -LiteralPath $entry)){throw 'Install the approved Cries instance manager first'}
$sources=@('C:\Users\Public\Desktop\BlueStacks Multi-Instance Manager (64-bit).lnk','C:\ProgramData\Microsoft\Windows\Start Menu\Programs\BlueStacks Multi-Instance Manager (64-bit).lnk')
$name='Cries '+[string][char]0x5B9E+[string][char]0x4F8B+[string][char]0x7BA1+[string][char]0x7406+'.lnk'
$shell=New-Object -ComObject WScript.Shell;$plan=@()
try{
 foreach($source in $sources){$destination=Join-Path (Split-Path -Parent $source) $name;if(-not(Test-Path -LiteralPath $source)){if(Test-Path -LiteralPath $destination){$link=$shell.CreateShortcut($destination);try{if($link.TargetPath-ine$entry){throw 'Existing shortcut belongs to another target'}}finally{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($link)}};continue}
  $link=$shell.CreateShortcut($source);try{if($link.TargetPath-ine'C:\Program Files\BlueStacks_bgp64\HD-MultiInstanceManager.exe'){throw 'Original shortcut target changed; preserved'}}finally{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($link)}
  if(Test-Path -LiteralPath $destination){throw 'New shortcut name already exists; preserved'}
  $plan+=@{source=$source;destination=$destination;before=(Get-FileHash -LiteralPath $source).Hash}
 }
 if($PreflightOnly){[pscustomobject]@{status='preflight-passed';matchingOriginalShortcuts=$plan.Count;targets=$plan.destination}|ConvertTo-Json;return}
 if(-not$plan.Count){Write-Output 'Cries manager shortcuts already updated';return}
 $admin=([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
 if(-not$admin){if($ApplyInternal){throw 'Windows elevation not granted'};$p=Start-Process -FilePath "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -ArgumentList @('-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+$PSCommandPath+'"'),'-ApplyInternal') -Verb RunAs -WindowStyle Hidden -PassThru -Wait;if($p.ExitCode-ne0){throw 'Shortcut update did not finish'};return}
 $snapshot=Join-Path $project ('backups\manager-shortcuts\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $snapshot -Force|Out-Null
 $index=0;foreach($file in $plan){$file.backup=Join-Path $snapshot ('original-'+$index+'.lnk');$file.staged=Join-Path $snapshot ('replacement-'+$index+'.lnk');$index++;Copy-Item -LiteralPath $file.source -Destination $file.backup;if((Get-FileHash -LiteralPath $file.backup).Hash-ne$file.before){throw 'Shortcut backup differs'};$link=$shell.CreateShortcut($file.staged);try{$link.TargetPath=$entry;$link.WorkingDirectory=$project;$link.IconLocation=$entry+',0';$link.Description='Cries Instance Manager';$link.Save()}finally{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($link)};$file.after=(Get-FileHash -LiteralPath $file.staged).Hash}
 $plan|ConvertTo-Json -Depth 4|Set-Content -LiteralPath (Join-Path $snapshot 'plan.json') -Encoding UTF8
 try{foreach($file in $plan){if((Get-FileHash -LiteralPath $file.source).Hash-ne$file.before-or(Test-Path -LiteralPath $file.destination)){throw 'Shortcut changed during update'};Copy-Item -LiteralPath $file.staged -Destination $file.destination;if((Get-FileHash -LiteralPath $file.destination).Hash-ne$file.after){throw 'Shortcut installation differs'};Remove-Item -LiteralPath $file.source}}
 catch{foreach($file in $plan){if(-not(Test-Path -LiteralPath $file.source)){Copy-Item -LiteralPath $file.backup -Destination $file.source};if((Test-Path -LiteralPath $file.destination)-and(Get-FileHash -LiteralPath $file.destination).Hash-eq$file.after){Remove-Item -LiteralPath $file.destination}};throw}
 [pscustomobject]@{status='applied';updated=$plan.Count;snapshot=$snapshot}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $snapshot 'result.json') -Encoding UTF8
}finally{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($shell)}
