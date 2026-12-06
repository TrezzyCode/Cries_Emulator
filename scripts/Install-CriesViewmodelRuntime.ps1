[CmdletBinding()]
param([string]$PackageRoot,[switch]$PreflightOnly,[switch]$RestoreOnly,[switch]$ApplyInternal,[switch]$Upgrade)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Net.Http
if([string]::IsNullOrWhiteSpace($PackageRoot)){$PackageRoot=$PSScriptRoot}
$project='D:\Cries.prj';$client=Join-Path $project 'runtime\BlueStacks_bgp64\Client';$native='C:\Program Files\BlueStacks_bgp64'
$pointer=Join-Path $project 'docs\viewmodel-runtime.json'
$package=(Resolve-Path -LiteralPath $PackageRoot).Path
. (Join-Path $PSScriptRoot 'ViewmodelRuntimeTransaction.ps1')
$manifest=Get-Content -LiteralPath (Join-Path $package 'manifest.json') -Raw|ConvertFrom-Json
$buildName=if($manifest.installBuild){[string]$manifest.installBuild}else{'viewmodel-runtime-v1-rc1'};if($buildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid install build name'};$destination=Join-Path $project ('build\'+$buildName)
if($manifest.purpose-ne'persistent-viewmodel-runtime'-or-not$manifest.releaseViewmodel-or$manifest.trainingPreview-or$manifest.ownedApplicationFixture){throw 'Not an installable persistent viewmodel runtime'}
$payload=@(@('opengl32.dll','dllSha256'),@('Cries.Viewmodel.Runtime.exe','controllerSha256'),@('Cries.Desktop.dll','desktopSha256'),@('Cries.exe','launcherSha256'))
foreach($entry in $payload){if((Get-CriesRuntimeHash (Join-Path $package $entry[0]))-ne$manifest.($entry[1])){throw ('Package hash differs: '+$entry[0])}}
function Original-Base {
 if((Get-CriesRuntimeHash (Join-Path $native 'HD-Player.exe'))-ne'51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD'-or(Get-CriesRuntimeHash (Join-Path $native 'HD-Opengl-Native.dll'))-ne'F3858993196244A24F55845AEC1E4677F7488A41D68F3780725BC9C48D12EC97'){throw 'Pinned native base differs'}
}
function Stop-OriginalInstance {
 if(@(Get-Process Bluestacks,HD-Player -ErrorAction SilentlyContinue).Count){& (Join-Path $project 'scripts\Stop-CriesDevelopmentInstance.ps1')}
 if(@(Get-Process Bluestacks,HD-Player -ErrorAction SilentlyContinue).Count){throw 'Close Cries normally; no process was force-terminated'}
 $began=[DateTime]::UtcNow
 while(@(Get-Process Cries.Viewmodel.Runtime -ErrorAction SilentlyContinue).Count-and([DateTime]::UtcNow-$began).TotalSeconds-lt8){Start-Sleep -Milliseconds 200}
 if(@(Get-Process Cries.Viewmodel.Runtime -ErrorAction SilentlyContinue).Count){throw 'Runtime controller is still exiting; no files replaced'}
}
Original-Base
$targets=@((Join-Path $native 'opengl32.dll'),(Join-Path $client 'Cries.Desktop.dll'),(Join-Path $project 'Cries.exe'))
$workspaceEntry='C:\Users\danie\Documents\Codex\2026-12-01\xue\outputs\Cries.exe'
if(Test-Path -LiteralPath $workspaceEntry){$targets+=$workspaceEntry}
$policyTarget=Join-Path $project 'profiles\viewmodel\reviewed-source-variants.json'
if($manifest.sourcePolicySha256){if((Get-CriesRuntimeHash (Join-Path $package 'reviewed-source-variants.json'))-ne$manifest.sourcePolicySha256){throw 'Reviewed source policy payload differs'};$targets+=$policyTarget}
$prior=$null;$priorManifest=$null
function Read-RuntimeSnapshot($record){
 $snap=[IO.Path]::GetFullPath([string]$record.snapshot);$backupRoot=[IO.Path]::GetFullPath((Join-Path $project 'backups\viewmodel-runtime'))+'\'
 if(-not$snap.StartsWith($backupRoot,[StringComparison]::OrdinalIgnoreCase)-or(Split-Path -Leaf $snap)-notmatch'^\d{8}T\d{9}Z$'){throw 'Unexpected runtime recovery snapshot'}
 $state=Get-Content -LiteralPath (Join-Path $snap 'state.json') -Raw|ConvertFrom-Json
 foreach($entry in $state.files){if($entry.target-notin$targets-or-not[IO.Path]::GetFullPath($entry.backup).StartsWith($snap+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Unexpected restore target or backup'}}
 return $state
}
if(-not$RestoreOnly){
 if(Test-Path -LiteralPath $pointer){
  if(-not$Upgrade){throw 'A runtime is installed; use -Upgrade to replace this known Cries component'}
  $prior=Get-Content -LiteralPath $pointer -Raw|ConvertFrom-Json
  if($prior.status-ne'applied'-or$prior.build-notmatch'^[A-Za-z0-9._-]+$'){throw 'Unfinished runtime requires -RestoreOnly'}
  $priorFile=Join-Path $project ('build\'+$prior.build+'\manifest.json');if((Get-CriesRuntimeHash $priorFile)-ne$prior.manifestSha256){throw 'Previous runtime manifest differs'}
  $priorManifest=Get-Content -LiteralPath $priorFile -Raw|ConvertFrom-Json;if($priorManifest.purpose-ne'persistent-viewmodel-runtime'-or-not$priorManifest.releaseViewmodel-or$priorManifest.ownedApplicationFixture){throw 'Previous runtime is not a known release'}
  $priorState=Read-RuntimeSnapshot $prior;foreach($entry in $priorState.files){if((Get-CriesRuntimeHash $entry.target)-ne$entry.installedSha){throw ('Previous runtime file changed: '+$entry.target)}}
 }
 if(Test-Path -LiteralPath (Join-Path $project 'inspect\fov-training\active-session.json')){throw 'Finish the manual training preview with Q before installing the persistent runtime'}
 if(-not$prior-and(Test-Path -LiteralPath $targets[0])){throw 'An OpenGL proxy already exists; it will not be overwritten'}
 $runtime=Get-Content -LiteralPath (Join-Path $project 'docs\runtime-build.json') -Raw|ConvertFrom-Json
 if($runtime.status-ne'applied'-or$runtime.build-ne$manifest.baseline){throw 'Expected verified UI30 baseline'}
 $baseManifest=Get-Content -LiteralPath (Join-Path $project ('build\'+$manifest.baseline+'\manifest.json')) -Raw|ConvertFrom-Json
 foreach($entry in $baseManifest.files){$expected=if($priorManifest-and$entry.relativePath-eq'Cries.Desktop.dll'){$priorManifest.desktopSha256}else{$entry.sha256};if((Get-CriesRuntimeHash (Join-Path $client $entry.relativePath))-ne$expected){throw ('Baseline client differs: '+$entry.relativePath)}}
 $hive=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
 try{$bs=$hive.OpenSubKey('SOFTWARE\BlueStacks_bgp64');$vm=$bs.OpenSubKey('Guests\Android_1');if([string]$bs.GetValue('Version')-ne'4.220.0.4001'-or[string]$vm.GetValue('BootParameters')-notmatch'(?:^|\s)abivalue=7(?=\s|$)'){throw 'Expected existing N64 (32 bit apps) Android_1'}}finally{if($vm){$vm.Dispose()};if($bs){$bs.Dispose()};$hive.Dispose()}
}
if($PreflightOnly){[ordered]@{status='preflight-passed';scope='persistent runtime install/restore checks; no runtime files modified';targets=$targets;requiresAdministrator=$true;universalGameAcceptance=$false}|ConvertTo-Json;return}
$admin=([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if(-not$admin){
 if($ApplyInternal){throw 'Elevated installer was not granted administrative privilege'}
 $arguments=@('-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+$PSCommandPath+'"'),'-PackageRoot',('"'+$package+'"'),'-ApplyInternal');if($RestoreOnly){$arguments+='-RestoreOnly'};if($Upgrade){$arguments+='-Upgrade'}
 $p=Start-Process -FilePath "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -ArgumentList $arguments -Verb RunAs -WindowStyle Hidden -PassThru -Wait
 if($p.ExitCode-ne0){throw 'Runtime installation/recovery did not finish; see inspect\viewmodel-runtime\install-result.json'}
 if(-not$RestoreOnly){Start-Process -FilePath (Join-Path $project 'Cries.exe')}
 return
}
if(-not$ApplyInternal){throw 'Run from ordinary PowerShell; elevate installation only, then launch Cries at normal privilege'}
$inspection=Join-Path $project 'inspect\viewmodel-runtime';New-Item -ItemType Directory -Path $inspection -Force|Out-Null
$mutex=[Threading.Mutex]::new($false,'Local\CriesViewmodelInstall-Android_1');$owned=$false
try{
 $owned=$mutex.WaitOne(0);if(-not$owned){throw 'Another runtime installation/recovery is active'}
 Stop-OriginalInstance;Original-Base
 if($prior){
  Restore-CriesRuntimeFiles $priorState;$priorState.status='restored-for-upgrade';$priorState.restoreRequired=$false;Save-CriesRuntimeJson (Join-Path $prior.snapshot 'state.json') $priorState;Remove-Item -LiteralPath $pointer
 }
 if($RestoreOnly){
  $record=Get-Content -LiteralPath $pointer -Raw|ConvertFrom-Json;$snap=[IO.Path]::GetFullPath([string]$record.snapshot);$journal=Join-Path $snap 'state.json';$state=Read-RuntimeSnapshot $record
  Restore-CriesRuntimeFiles $state;$state.status='restored';$state.restoreRequired=$false;Save-CriesRuntimeJson $journal $state;Remove-Item -LiteralPath $pointer
  Save-CriesRuntimeJson (Join-Path $inspection 'install-result.json') @{status='restored';snapshot=$snap};return
 }
 # Recheck after acquiring the installer mutex and stopping the old instance.
 if(Test-Path -LiteralPath $pointer){throw 'Runtime record appeared during installation'}
 if(Test-Path -LiteralPath $targets[0]){throw 'Another proxy appeared during installation'}
 foreach($entry in $baseManifest.files){if((Get-CriesRuntimeHash (Join-Path $client $entry.relativePath))-ne$entry.sha256){throw 'Baseline changed before installation'}}
 $copyNames=@('manifest.json','opengl32.dll','Cries.Viewmodel.Runtime.exe','Cries.Desktop.dll','Cries.exe','Install-CriesViewmodelRuntime.ps1','ViewmodelRuntimeTransaction.ps1','controller-self-test.json')
 if($manifest.sourcePolicySha256){$copyNames+='reviewed-source-variants.json'}
 New-Item -ItemType Directory -Path $destination -Force|Out-Null
 foreach($name in $copyNames){$from=Join-Path $package $name;$to=Join-Path $destination $name;if(Test-Path -LiteralPath $to){if((Get-CriesRuntimeHash $to)-ne(Get-CriesRuntimeHash $from)){throw ('Existing immutable package differs: '+$name)}}else{Copy-Item -LiteralPath $from -Destination $to}}
 $snap=Join-Path $project ('backups\viewmodel-runtime\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $snap|Out-Null
 $state=[ordered]@{status='prepared';restoreRequired=$true;files=@()};$sources=@('opengl32.dll','Cries.Desktop.dll','Cries.exe');if(Test-Path -LiteralPath $workspaceEntry){$sources+='Cries.exe'};if($manifest.sourcePolicySha256){$sources+='reviewed-source-variants.json'}
 for($i=0;$i-lt$targets.Count;$i++){$before=Get-CriesRuntimeHash $targets[$i];$backup=Join-Path $snap ('original-'+$i);if($before){Copy-Item -LiteralPath $targets[$i] -Destination $backup;if((Get-CriesRuntimeHash $backup)-ne$before){throw 'Backup verification failed'}};$state.files+=@{target=$targets[$i];backup=$backup;originalSha=$before;installedSha=(Get-CriesRuntimeHash (Join-Path $destination $sources[$i]))}}
 $journal=Join-Path $snap 'state.json';Save-CriesRuntimeJson $journal $state
 $record=[ordered]@{schema=1;status='prepared';build=$buildName;snapshot=$snap;manifestSha256=(Get-CriesRuntimeHash (Join-Path $destination 'manifest.json'))};Save-CriesRuntimeJson $pointer $record
 $protected=@((Join-Path $project 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'),(Join-Path $project 'profiles\viewmodel\Android_1\com.axlebolt.standoff2.json'));$beforeHashes=@{};foreach($file in $protected){$beforeHashes[$file]=Get-CriesRuntimeHash $file}
 try{
  for($i=0;$i-lt$state.files.Count;$i++){$entry=$state.files[$i];if((Get-CriesRuntimeHash $entry.target)-ne$entry.originalSha){throw 'Target changed since snapshot'};Set-CriesRuntimeFile (Join-Path $destination $sources[$i]) $entry.target $entry.installedSha}
  foreach($file in $protected){if((Get-CriesRuntimeHash $file)-ne$beforeHashes[$file]){throw 'User keymap/profile changed during installation; preserved for review'}}
  $record.status='applied';Save-CriesRuntimeJson $pointer $record
  $check=Start-Process -FilePath (Join-Path $project 'Cries.exe') -ArgumentList '--check' -WindowStyle Hidden -PassThru -Wait;if($check.ExitCode-ne0){throw 'Installed launcher verification failed'}
  $state.status='applied';Save-CriesRuntimeJson $journal $state
  Save-CriesRuntimeJson (Join-Path $inspection 'install-result.json') @{status='applied';snapshot=$snap;universalGameAcceptance=$false;userProfilePreserved=$true;keymapPreserved=$true}
 }catch{
  $errorText=$_.Exception.Message;Restore-CriesRuntimeFiles $state;$state.status='rolled-back';$state.restoreRequired=$false;Save-CriesRuntimeJson $journal $state;Remove-Item -LiteralPath $pointer
  throw ('Installation rolled back: '+$errorText)
 }
}catch{Save-CriesRuntimeJson (Join-Path $inspection 'install-result.json') @{status='error';message=$_.Exception.Message};throw}finally{if($owned){$mutex.ReleaseMutex()};$mutex.Dispose()}
