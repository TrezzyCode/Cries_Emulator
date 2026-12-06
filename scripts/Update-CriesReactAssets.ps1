[CmdletBinding()]
param([Parameter(Mandatory)][string]$UiPackage,[ValidatePattern('^[a-z0-9.-]{1,64}$')][string]$Revision='transparent-logo-v1',[switch]$Apply)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'ViewmodelRuntimeTransaction.ps1')
function ReadJson([string]$Path){Get-Content -LiteralPath $Path -Raw -Encoding UTF8|ConvertFrom-Json}
function Child([string]$Base,[string]$Relative){$path=[IO.Path]::GetFullPath((Join-Path $Base $Relative));if(-not$path.StartsWith($Base.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Asset outside allowed folder'};return $path}
$package=(Resolve-Path -LiteralPath $UiPackage).Path;$incoming=ReadJson (Join-Path $package 'manifest.json')
$statePath=Join-Path $root 'docs\react-ui-runtime.json';$record=ReadJson $statePath
if($record.status-ne'applied'-or$record.build-ne'react-electric-loading-v6'-or$record.appFolder-ne'apps\instances-v5'-or$incoming.build-ne$record.build){throw 'Matching installed Electric V6 required'}
if($incoming.assetRevision-and$incoming.assetRevision-ne$Revision){throw 'Frontend revision does not match the requested update'}
if($Revision-eq'transparent-thunder-v2'-and-not(ReadJson (Join-Path $root 'assets\previews\electric-logo-thunder-v2\preview.json')).approved){throw 'Thunder preview approval required'}
$app=Child $root $record.appFolder;$manifestPath=Join-Path $app 'manifest.json'
if((Get-CriesRuntimeHash $manifestPath)-ne$record.manifestSha256){throw 'Installed UI manifest differs'}
$old=ReadJson $manifestPath
foreach($entry in $old.files){if((Get-CriesRuntimeHash (Child $app $entry.path))-ne$entry.sha256){throw 'Installed UI assets differ'}}
$ui=Child $app 'ui';$sourceUi=Child $package 'ui';$assets=@($incoming.files|Where-Object {$_.path.Replace('\','/').StartsWith('ui/',[StringComparison]::Ordinal)});if($assets.Count-lt3){throw 'Incomplete frontend assets'}
$plan=@();$seen=@{}
foreach($entry in $assets){
 $relative=$entry.path.Substring(3);$source=Child $sourceUi $relative;$target=Child $ui $relative
 if([IO.Path]::GetExtension($target)-notin@('.html','.js','.css','.svg','.png','.webp','.jpg','.jpeg','.woff2','.ico')){throw 'Not a frontend asset'}
 if($seen.ContainsKey($target)){throw 'Duplicate frontend target'};$seen[$target]=$true
 if((Get-Item -LiteralPath $source).Attributes-band[IO.FileAttributes]::ReparsePoint){throw 'Asset link refused'}
 if((Get-CriesRuntimeHash $source)-ne$entry.sha256){throw 'New frontend hash differs'}
 $plan+=@{target=$target;source=$source;before=(Get-CriesRuntimeHash $target);after=$entry.sha256}
}
if(-not$seen.ContainsKey((Join-Path $ui 'index.html'))){throw 'Frontend entry missing'}
if(-not$Apply){@{status='preflight-passed';assets=$plan.Count;nativeFilesChanged=$false;administratorRequired=$false}|ConvertTo-Json;return}
if(@(Get-Process Bluestacks,HD-Player,Cries.Instances.Host -ErrorAction SilentlyContinue).Count){throw 'Close Cries normally before replacing startup assets'}
$gate=[Threading.Mutex]::new($false,'Local\CriesViewmodelInstall-Android_1');$owned=$false
try{
 $owned=$gate.WaitOne(0);if(-not$owned){throw 'Another update is active'}
 if((Get-CriesRuntimeHash $manifestPath)-ne$record.manifestSha256){throw 'UI changed after preflight'}
 foreach($item in $plan){if((Get-CriesRuntimeHash $item.target)-ne$item.before){throw 'Asset changed after preflight'}}
 $snapshot=Join-Path $root ('backups\react-ui-assets\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $snapshot|Out-Null
 $next=ReadJson $manifestPath;$next.files=@($old.files|Where-Object {-not$_.path.Replace('\','/').StartsWith('ui/',[StringComparison]::Ordinal)} )+$assets
 $next.features=$incoming.features
 $next|Add-Member -NotePropertyName assetRevision -NotePropertyValue $Revision -Force
 $newManifest=Join-Path $snapshot 'new-manifest.json';Save-CriesRuntimeJson $newManifest $next
 $record.manifestSha256=Get-CriesRuntimeHash $newManifest;$record|Add-Member -NotePropertyName assetsSnapshot -NotePropertyValue $snapshot -Force
 $newRecord=Join-Path $snapshot 'new-runtime.json';Save-CriesRuntimeJson $newRecord $record
 $plan+=@{source=$newManifest;target=$manifestPath;before=(Get-CriesRuntimeHash $manifestPath);after=(Get-CriesRuntimeHash $newManifest)}
 $plan+=@{source=$newRecord;target=$statePath;before=(Get-CriesRuntimeHash $statePath);after=(Get-CriesRuntimeHash $newRecord)}
 $state=@{status='prepared';restoreRequired=$true;files=@()};$i=0
 foreach($item in $plan){$backup=Join-Path $snapshot ('original-'+$i++);if($item.before){Copy-Item -LiteralPath $item.target -Destination $backup};$state.files+=@{target=$item.target;backup=$backup;originalSha=$item.before;installedSha=$item.after}}
 Save-CriesRuntimeJson (Join-Path $snapshot 'state.json') $state
 try{foreach($item in $plan){New-Item -ItemType Directory -Path (Split-Path -Parent $item.target) -Force|Out-Null;Set-CriesRuntimeFile $item.source $item.target $item.after};$state.status='applied';Save-CriesRuntimeJson (Join-Path $snapshot 'state.json') $state}
 catch{Restore-CriesRuntimeFiles $state;$state.status='rolled-back';$state.restoreRequired=$false;Save-CriesRuntimeJson (Join-Path $snapshot 'state.json') $state;throw}
 @{status='applied';snapshot=$snapshot;assetRevision=$Revision;nativeFilesChanged=$false}|ConvertTo-Json
}finally{if($owned){$gate.ReleaseMutex()};$gate.Dispose()}
