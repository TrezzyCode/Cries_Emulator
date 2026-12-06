[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$PackageRoot,[switch]$PreflightOnly,[switch]$RestoreOnly,[string]$CoordinationDirectory)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Net.Http
if(-not$PackageRoot){$PackageRoot=$PSScriptRoot}
$project=(Resolve-Path -LiteralPath $ProjectRoot).Path
if($project-ne'D:\Cries.prj'){throw 'This preview is pinned to the existing development project'}
$package=(Resolve-Path -LiteralPath $PackageRoot).Path
if($CoordinationDirectory){
 $coordination=[IO.Path]::GetFullPath($CoordinationDirectory);$sessionRoot=Join-Path $package 'sessions';$leaf=Split-Path -Leaf $coordination
 if((Split-Path -Parent $coordination)-ne$sessionRoot-or$leaf-notmatch'^[a-f0-9]{32}$'-or-not(Test-Path -LiteralPath $coordination)){throw 'Invalid coordinated preview directory'}
 if(Test-Path -LiteralPath (Join-Path $coordination 'ready.json')){throw 'Preview coordinator was already used'}
 Start-Transcript -LiteralPath (Join-Path $coordination 'install-transcript.txt') -Force|Out-Null
}
$native='C:\Program Files\BlueStacks_bgp64';$proxy=Join-Path $native 'opengl32.dll'
$client=Join-Path $project 'runtime\BlueStacks_bgp64\Client';$desktop=Join-Path $client 'Cries.Desktop.dll'
$manifest=Get-Content -LiteralPath (Join-Path $package 'manifest.json') -Raw|ConvertFrom-Json
function Hash([string]$p){if(Test-Path -LiteralPath $p){return (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash};return $null}
function SaveJson([string]$path,$value){$temp=$path+'.'+[guid]::NewGuid().ToString('N')+'.tmp';$value|ConvertTo-Json -Depth 8|Set-Content -LiteralPath $temp -Encoding UTF8;if(Test-Path -LiteralPath $path){[IO.File]::Replace($temp,$path,[NullString]::Value)}else{[IO.File]::Move($temp,$path)}}
function OriginalBase{
 if((Hash (Join-Path $native 'HD-Player.exe'))-ne'51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD'){throw 'Original player changed; no replacement performed'}
 if((Hash (Join-Path $native 'HD-Opengl-Native.dll'))-ne'F3858993196244A24F55845AEC1E4677F7488A41D68F3780725BC9C48D12EC97'){throw 'Original renderer changed; no replacement performed'}
}
function StopInstance{
 if(@(Get-Process Bluestacks,HD-Player -ErrorAction SilentlyContinue).Count){& (Join-Path $project 'scripts\Stop-CriesDevelopmentInstance.ps1')}
 if(@(Get-Process Bluestacks,HD-Player -ErrorAction SilentlyContinue).Count){throw 'Emulator has not stopped; no forced termination or file changes performed'}
}
function Restore($state,[string]$journal){
 if(@(Get-Process Cries.FovTraining -ErrorAction SilentlyContinue).Count){throw 'Close the training controller first (Q); recovery will not compete with its profile writer'}
 StopInstance;OriginalBase
 if((Hash $proxy)-eq$state.dllSha256){Remove-Item -LiteralPath $proxy -Force}elseif(Test-Path -LiteralPath $proxy){throw 'Proxy differs from preview; preserved for manual review'}
 if((Hash $desktop)-eq$state.desktopSha256){
  if((Hash (Join-Path $state.snapshot 'Cries.Desktop.dll'))-ne$state.originalDesktopSha256){throw 'Original desktop backup differs'}
  $temp=Join-Path $client ('Cries.Desktop.restore-'+[guid]::NewGuid().ToString('N')+'.tmp');Copy-Item -LiteralPath (Join-Path $state.snapshot 'Cries.Desktop.dll') -Destination $temp;[IO.File]::Replace($temp,$desktop,[NullString]::Value)
 }elseif((Hash $desktop)-ne$state.originalDesktopSha256){throw 'Desktop changed by another operation; preserved'}
 # Crash recovery for an unchanged temporary owned profile. User edits survive.
 $active=Join-Path $project 'inspect\fov-training\active-session.json'
 if(Test-Path -LiteralPath $active){
  $a=Get-Content -LiteralPath $active -Raw|ConvertFrom-Json;$runs=(Resolve-Path -LiteralPath (Join-Path $project 'inspect\fov-training')).Path+'\';$run=[IO.Path]::GetFullPath([string]$a.run)
  if(-not$run.StartsWith($runs,[StringComparison]::OrdinalIgnoreCase)){throw 'Recovery profile run is outside training folder'}
  $profileJournal=Join-Path $run 'profile-journal.json'
  if(Test-Path -LiteralPath $profileJournal){$p=Get-Content -LiteralPath $profileJournal -Raw|ConvertFrom-Json;$fixedProfile=Join-Path $project 'profiles\viewmodel\Android_1\com.axlebolt.standoff2.json'
   if($p.path-ne$fixedProfile){throw 'Unexpected profile recovery target'}
   if($p.stagedSha256-and(Hash $fixedProfile)-eq$p.stagedSha256){
    if($p.existed){$before=Join-Path $run 'profile-before.json';if((Hash $before)-ne$p.originalSha256){throw 'Profile recovery backup mismatch'};$temp=$fixedProfile+'.'+[guid]::NewGuid().ToString('N')+'.tmp';Copy-Item -LiteralPath $before -Destination $temp;[IO.File]::Replace($temp,$fixedProfile,[NullString]::Value)}else{Remove-Item -LiteralPath $fixedProfile}
   }
  }
  Remove-Item -LiteralPath $active
 }
 if((Hash $desktop)-ne$state.originalDesktopSha256){throw 'Desktop recovery verification failed'}
 if((Hash $state.keymapPath)-ne$state.keymapSha256){Write-Warning 'Current keymap changed during preview; user changes were preserved'}
 $state.restoreRequired=$false;$state.status='restored';SaveJson $journal $state
}
if($manifest.purpose-ne'manual-training-viewmodel-preview'-or-not$manifest.trainingPreview-or$manifest.ownedApplicationFixture){throw 'Not a deployment training preview'}
foreach($entry in @(@('opengl32.dll','dllSha256'),@('Cries.FovTraining.exe','controllerSha256'),@('Cries.Desktop.dll','desktopSha256'))){if((Hash (Join-Path $package $entry[0]))-ne$manifest.($entry[1])){throw ('Package hash mismatch: '+$entry[0])}}
OriginalBase
$runtime=Get-Content -LiteralPath (Join-Path $project 'docs\runtime-build.json') -Raw|ConvertFrom-Json
if($runtime.status-ne'applied'-or$runtime.build-ne'0.3.0-macos-v3-30'){throw 'Preview expects the verified UI30 baseline'}
$runtimeManifest=Get-Content -LiteralPath (Join-Path $project 'build\0.3.0-macos-v3-30\manifest.json') -Raw|ConvertFrom-Json
$rootKey=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
try{$bs=$rootKey.OpenSubKey('SOFTWARE\BlueStacks_bgp64');$vm=$bs.OpenSubKey('Guests\Android_1');if([string]$bs.GetValue('Version')-ne'4.220.0.4001'-or[string]$vm.GetValue('BootParameters')-notmatch'(?:^|\s)abivalue=7(?=\s|$)'){throw 'Expected N-64 (32 bit apps) Android_1 target'} }finally{if($vm){$vm.Dispose()};if($bs){$bs.Dispose()};$rootKey.Dispose()}
$pointer=Join-Path $project 'inspect\fov-training\last-install-journal.txt'
if($RestoreOnly){
 if(-not(Test-Path -LiteralPath $pointer)){throw 'No installation journal exists'}
 $journal=(Get-Content -LiteralPath $pointer -Raw).Trim();$expectedRoot=[IO.Path]::GetFullPath((Join-Path $project 'backups\fov-training'))+'\'
 if(-not[IO.Path]::GetFullPath($journal).StartsWith($expectedRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'Unexpected journal path'}
 $state=Get-Content -LiteralPath $journal -Raw|ConvertFrom-Json;Restore $state $journal;Write-Output 'Training preview restored.';return
}
foreach($entry in $runtimeManifest.files){if((Hash (Join-Path $client $entry.relativePath))-ne$entry.sha256){throw ('Installed client differs: '+$entry.relativePath)}}
if(Test-Path -LiteralPath $proxy){throw 'An application-local OpenGL DLL already exists; no overwrite performed'}
if(Test-Path -LiteralPath $pointer){$old=(Get-Content -LiteralPath $pointer -Raw).Trim();if((Test-Path -LiteralPath $old)-and(Get-Content -LiteralPath $old -Raw|ConvertFrom-Json).restoreRequired){throw 'An unfinished preview needs -RestoreOnly first'}}
if($PreflightOnly){[ordered]@{status='preflight-passed';package=$package;originalPlayerUnchanged=$true;originalRendererUnchanged=$true;runtimeInstalled=$false;fovApplied=$false;requiresAdministrator=$true;newProtectedFile=$proxy}|ConvertTo-Json;return}
$principal=[Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
if(-not$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)){throw 'Run this complete training preview in Administrator PowerShell; Windows protects the actual native player folder'}
$mutex=[Threading.Mutex]::new($false,'Local\CriesFovTrainingInstall-Android_1');$owned=$false
try{
 $owned=$mutex.WaitOne(0);if(-not$owned){throw 'Another training preview is already active'}
 StopInstance
 $snapshot=Join-Path $project ('backups\fov-training\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $snapshot -Force|Out-Null
 Copy-Item -LiteralPath $desktop -Destination (Join-Path $snapshot 'Cries.Desktop.dll')
 $keymap=Join-Path $project 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'
 $state=[ordered]@{status='installing';snapshot=$snapshot;restoreRequired=$true;dllSha256=$manifest.dllSha256;desktopSha256=$manifest.desktopSha256;originalDesktopSha256=(Hash $desktop);keymapPath=$keymap;keymapSha256=(Hash $keymap);package=$package}
 $journal=Join-Path $snapshot 'install-journal.json';SaveJson $journal $state
 New-Item -ItemType Directory -Path (Split-Path -Parent $pointer) -Force|Out-Null;$journal|Set-Content -LiteralPath $pointer -Encoding UTF8
 try{
  if((Hash (Join-Path $snapshot 'Cries.Desktop.dll'))-ne$state.originalDesktopSha256){throw 'Desktop backup failed'}
  # Verify a unique stage then Move without overwrite, including on a race.
  $stage=Join-Path $native ('opengl32.cries-'+[guid]::NewGuid().ToString('N')+'.tmp')
  try{Copy-Item -LiteralPath (Join-Path $package 'opengl32.dll') -Destination $stage;if((Hash $stage)-ne$state.dllSha256){throw 'Proxy staging hash mismatch'};[IO.File]::Move($stage,$proxy)}finally{if(Test-Path -LiteralPath $stage){Remove-Item -LiteralPath $stage}}
  if((Hash $proxy)-ne$state.dllSha256){throw 'Proxy installation verification failed'}
  $temp=Join-Path $client ('Cries.Desktop.preview-'+[guid]::NewGuid().ToString('N')+'.tmp');Copy-Item -LiteralPath (Join-Path $package 'Cries.Desktop.dll') -Destination $temp;[IO.File]::Replace($temp,$desktop,[NullString]::Value)
  if((Hash $desktop)-ne$state.desktopSha256){throw 'Desktop installation verification failed'}
  $state.status='manual-training-preview';SaveJson $journal $state
  if($CoordinationDirectory){
   SaveJson (Join-Path $coordination 'ready.json') ([ordered]@{status='ready';installerPid=$PID;journal=$journal})
   $start=[DateTime]::UtcNow;$seenController=$false
   while(-not(Test-Path -LiteralPath (Join-Path $coordination 'done.json'))){
    $pidFile=Join-Path $coordination 'controller-pid.txt'
    if(Test-Path -LiteralPath $pidFile){$controllerId=0;if(-not[int]::TryParse(([IO.File]::ReadAllText($pidFile)).Trim(),[ref]$controllerId)-or$controllerId-lt1){throw 'Invalid preview controller PID'};$seenController=$true;if(-not(Get-Process -Id $controllerId -ErrorAction SilentlyContinue)){break}}
    $elapsed=([DateTime]::UtcNow-$start).TotalSeconds;if((-not$seenController-and$elapsed-gt45)-or$elapsed-gt930){throw 'Preview coordination deadline reached'}
    Start-Sleep -Milliseconds 250
   }
  }else{throw 'Use Start-CriesFovTraining.ps1 from ordinary PowerShell; only installation/recovery should be elevated'}
 }finally{Restore $state $journal}
 Write-Host 'Training preview ended; the original player and UI30 are restored.' -ForegroundColor Green
}finally{if($owned){$mutex.ReleaseMutex()};$mutex.Dispose()}
