[CmdletBinding()]
param([switch]$PreflightOnly,[ValidateRange(1,45)][int]$WaitForCollectorSeconds=35)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($root-ne'D:\Cries.prj'){throw 'Expected canonical project'}
if(-not('CriesTrimClock' -as [type])){Add-Type 'using System; using System.Runtime.InteropServices; public static class CriesTrimClock {[DllImport("kernel32.dll")] public static extern ulong GetTickCount64(); [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out int pid); public static int ForegroundPid(){int pid;GetWindowThreadProcessId(GetForegroundWindow(),out pid);return pid;}}'}
function JsonFile([string]$Path){$stream=[IO.File]::Open($Path,[IO.FileMode]::Open,[IO.FileAccess]::Read,([IO.FileShare]::ReadWrite-bor[IO.FileShare]::Delete));try{$reader=[IO.StreamReader]::new($stream);try{$reader.ReadToEnd()|ConvertFrom-Json}finally{$reader.Dispose()}}finally{$stream.Dispose()}}
function Save([string]$Path,$Value){$Value|ConvertTo-Json -Depth 10|Set-Content -LiteralPath $Path -Encoding utf8}
$record=JsonFile (Join-Path $root 'docs\viewmodel-runtime.json');if($record.status-ne'applied'-or$record.build-ne'viewmodel-runtime-v1-rc25-upload-01'){throw 'Expected RC25'}
$active=JsonFile (Join-Path $root 'inspect\viewmodel-runtime\active-session.json');$manifestFile=Join-Path $active.package 'manifest.json';$manifest=JsonFile $manifestFile
if($active.package-ne(Join-Path $root ('build\'+$record.build))-or(Get-FileHash $manifestFile).Hash-ne$record.manifestSha256-or(Get-FileHash (Get-Process -Id $active.controllerPid).Path).Hash-ne$manifest.controllerSha256){throw 'Runtime identity mismatch'}
$initial=JsonFile (Join-Path $root 'inspect\viewmodel-runtime\latest-status.json');$nativeId=[int]$initial.native.Pid;$nativeStart=(Get-Process -Id $nativeId).StartTime.ToUniversalTime().Ticks
$foregroundIds=@($nativeId)+@(Get-Process -Name Bluestacks -ErrorAction SilentlyContinue|Where-Object Path -eq (Join-Path $root 'runtime\BlueStacks_bgp64\Client\Bluestacks.exe')|Select-Object -ExpandProperty Id)
if($initial.status-ne'running'-or$initial.profileStatus-ne'Valid'-or$initial.native.Flags-ne7-or(Get-FileHash 'C:\Program Files\BlueStacks_bgp64\opengl32.dll').Hash-ne$manifest.dllSha256){throw 'Native renderer not ready'}
$files=@('profiles\viewmodel\Android_1\com.axlebolt.standoff2.json','profiles\viewmodel\reviewed-source-variants.json','runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg');$hashes=@($files|ForEach-Object{@{path=$_;sha256=(Get-FileHash (Join-Path $root $_)).Hash}})
$mapping=[IO.MemoryMappedFiles.MemoryMappedFile]::OpenExisting($active.channel+'-programs');$view=$mapping.CreateViewAccessor();$folder=$null;$ownCapture=[UInt64]0;$ownTrim=[UInt64]0;$phases=@();$owned=$false;$mutex=[Threading.Mutex]::new($false,'Local\CriesTrimPhaseCapture')
function AssertSession([switch]$Foreground) {
 if($folder-and(Test-Path -LiteralPath (Join-Path $folder 'abort.request'))){throw 'Comparison stopped by user'}
 $nowActive=JsonFile (Join-Path $root 'inspect\viewmodel-runtime\active-session.json');if($nowActive.controllerPid-ne$active.controllerPid-or$nowActive.channel-ne$active.channel){throw 'Controller changed'}
 if((Get-Process -Id $nativeId).StartTime.ToUniversalTime().Ticks-ne$nativeStart){throw 'Native player changed'}
 $status=JsonFile (Join-Path $root 'inspect\viewmodel-runtime\latest-status.json');if($status.status-ne'running'-or$status.native.Pid-ne$nativeId-or$status.native.Flags-ne7-or$status.profileStatus-ne'Valid'){throw 'Renderer stopped or lost its healthy state'}
 if($Foreground-and[CriesTrimClock]::ForegroundPid()-notin$foregroundIds){throw 'Game left the foreground; comparison refused'}
}
function LatestTrim {
 $written=$view.ReadInt64(24);for($i=0;$i-lt256-and$written-$i-gt0;$i++){$serial=$written-$i;$offset=64+(($serial-1)%256)*65664
  if($view.ReadInt64($offset)-ne$serial-or$view.ReadUInt32($offset+16)-ne9-or$view.ReadUInt32($offset+36)-ne264-or$view.ReadUInt32($offset+32)-ne$nativeId){continue}
  [Threading.Thread]::MemoryBarrier();$value=[pscustomobject]@{serial=$serial;tick=$view.ReadUInt64($offset+8);captured=$view.ReadUInt64($offset+144);zeroed=$view.ReadUInt64($offset+168);invalidations=$view.ReadUInt64($offset+176);valid=$view.ReadUInt32($offset+184);unsafe=$view.ReadUInt32($offset+188)};[Threading.Thread]::MemoryBarrier();if($view.ReadInt64($offset)-eq$serial){return $value}
 };return $null
}
function ClearOwned {
 if($ownCapture-ne0-and$view.ReadUInt64(40)-eq$ownCapture){$view.Write(40,[UInt64]0)}
 if($ownTrim-ne0-and$view.ReadUInt64(48)-eq$ownTrim){$view.Write(48,[UInt64]0)}
 [Threading.Thread]::MemoryBarrier()
}
function Phase([string]$Name,[bool]$Filtered){
 AssertSession
 if($Filtered){
  if($view.ReadUInt64(40)-ne0-or$view.ReadUInt64(48)-ne0){throw 'Unexpected existing experiment'}
  $warmStart=[CriesTrimClock]::GetTickCount64();$stamp=[DateTime]::UtcNow.ToString('o');Set-Content (Join-Path $root 'inspect\viewmodel-runtime\capture-render-textures.request') $stamp -Encoding ascii;Set-Content (Join-Path $root 'inspect\viewmodel-runtime\preview-render-trim.request') $stamp -Encoding ascii
  $ready=$null;while([CriesTrimClock]::GetTickCount64()-$warmStart-lt3000){AssertSession;$script:ownCapture=$view.ReadUInt64(40);$script:ownTrim=$view.ReadUInt64(48);$ready=LatestTrim;if($ownCapture-ne0-and$ownTrim-ne0-and$ready-and$ready.captured-ge$warmStart-and$ready.valid-eq1-and$ready.unsafe-eq0){break};Start-Sleep -Milliseconds 100}
  if(-not$ready-or$ready.captured-lt$warmStart-or$ready.valid-ne1-or$ownTrim-eq0-or$ownCapture-eq0){throw 'Selected material was not freshly qualified; no comparison accepted'}
  $view.Write(40,[UInt64]0);[Threading.Thread]::MemoryBarrier();Start-Sleep -Milliseconds 1000
  if($view.ReadUInt64(40)-ne0-or$view.ReadUInt64(48)-ne$ownTrim-or$ownTrim-[CriesTrimClock]::GetTickCount64()-lt9000){throw 'No stable readback-free window remains'}
 }elseif($view.ReadUInt64(40)-ne0-or$view.ReadUInt64(48)-ne0){throw 'Off phase requires both leases zero'}
 AssertSession -Foreground;$startTrim=LatestTrim;$start=[Diagnostics.Stopwatch]::GetTimestamp();$startTick=[CriesTrimClock]::GetTickCount64();$deadline=$startTick+8000
 while([CriesTrimClock]::GetTickCount64()-lt$deadline){AssertSession -Foreground;if($view.ReadUInt64(40)-ne0){throw 'Readback enabled during measurement'};$t=LatestTrim
  if($Filtered){if($view.ReadUInt64(48)-ne$ownTrim-or$ownTrim-le[CriesTrimClock]::GetTickCount64()-or-not$t-or$t.valid-ne1-or$t.unsafe-ne0-or$t.invalidations-ne$startTrim.invalidations){throw 'Filtered phase lost qualification'}}elseif($view.ReadUInt64(48)-ne0){throw 'Filter enabled during off phase'}
  Start-Sleep -Milliseconds 100
 }
 $end=[Diagnostics.Stopwatch]::GetTimestamp();$endTrim=LatestTrim
 if($Filtered-and$endTrim.zeroed-le$startTrim.zeroed){throw 'No selected draw was suppressed in the on phase'}
 $script:phases+=@([ordered]@{name=$Name;filtered=$Filtered;foregroundVerified=$true;startQpc=$start;endQpc=$end;startTick=$startTick;endTick=[CriesTrimClock]::GetTickCount64();captureLease=0;trimDeadline=if($Filtered){$ownTrim}else{0};startTrim=$startTrim;endTrim=$endTrim})
 ClearOwned;Start-Sleep -Milliseconds 250
}
try{
 $owned=$mutex.WaitOne(0);if(-not$owned){throw 'Another phase controller is active'}
 if($view.ReadUInt32(0)-ne0x43565041-or$view.ReadUInt32(8)-ne$active.controllerPid-or$view.ReadUInt32(12)-ne256-or$view.ReadUInt32(16)-ne65664-or$view.ReadUInt64(40)-ne0-or$view.ReadUInt64(48)-ne0){throw 'Invalid actor or active experiment'}
 if($PreflightOnly){@{status='preflight-passed';runtimeChanged=$false;requiresAdministratorForCollector=$true;phases='OFF/ON/ON/OFF; 8 seconds each; no readback during measurement'}|ConvertTo-Json;return}
 $began=[DateTime]::UtcNow;$until=$began.AddSeconds($WaitForCollectorSeconds);$collector=$null
 while([DateTime]::UtcNow-lt$until){$pointer=Join-Path $root 'inspect\performance\trim-ab-current.json';if(Test-Path $pointer){$candidate=JsonFile $pointer;if($candidate.status-eq'capturing'-and[DateTime]::Parse($candidate.utc).ToUniversalTime()-ge$began.AddSeconds(-8)){$collector=$candidate;break}};Start-Sleep -Milliseconds 200}
 if(-not$collector){throw 'No fresh elevated collector started; runtime unchanged'}
 $folder=[IO.Path]::GetFullPath([string]$collector.folder);$parent=Join-Path $root 'inspect\performance\trim-ab-'
 if(-not$folder.StartsWith($parent,[StringComparison]::OrdinalIgnoreCase)-or$collector.controllerPid-ne$active.controllerPid-or$collector.nativePid-ne$nativeId-or$collector.build-ne$record.build-or$collector.qpcFrequency-ne[Diagnostics.Stopwatch]::Frequency){throw 'Collector identity or QPC clock differs'}
 $captureProcess=Get-Process -Id $collector.capturePid;if((Get-FileHash $captureProcess.Path).Hash-ne'B2A706BC6AD475749E3B7E3409263AA1E6906D45BDCF993F6DBC0F660188F1AF'){throw 'Collector image differs'}
 Start-Sleep -Seconds 5
 Phase 'OFF-1' $false;Phase 'ON-1' $true;Phase 'ON-2' $true;Phase 'OFF-2' $false
 foreach($file in $hashes){if((Get-FileHash (Join-Path $root $file.path)).Hash-ne$file.sha256){throw 'Current settings/keymap/catalog changed; comparison refused'}}
 Save (Join-Path $folder 'phases.json') @{schema=1;status='phases-completed';build=$record.build;nativePid=$nativeId;controllerPid=$active.controllerPid;qpcFrequency=[Diagnostics.Stopwatch]::Frequency;protectedPreserved=$true;phases=$phases;scope='Host present intervals; user must confirm comparable scene and continuous input'}
 Write-Output $folder
}catch{if($folder){Save (Join-Path $folder 'phases.json') @{schema=1;status='aborted';error=$_.Exception.Message;phases=$phases}};throw}finally{ClearOwned;$view.Dispose();$mapping.Dispose();if($owned){$mutex.ReleaseMutex()};$mutex.Dispose()}
