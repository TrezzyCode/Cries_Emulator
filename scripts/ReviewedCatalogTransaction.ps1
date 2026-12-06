# Catalog-only transactions. Runtime binaries and immutable release packages are read-only.
. (Join-Path $PSScriptRoot 'ViewmodelRuntimeTransaction.ps1')
function Get-CriesCatalogRevisionContext([string]$Project,[string]$Package){
 $root=[IO.Path]::GetFullPath($Project);$package=[IO.Path]::GetFullPath($Package)
 $revision=Get-Content -LiteralPath (Join-Path $package 'catalog-update.json') -Raw|ConvertFrom-Json
 if($revision.schema-ne1-or$revision.purpose-ne'reviewed-viewmodel-catalog-update'-or$revision.revision-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid catalog update manifest'}
 $pointer=Join-Path $root 'docs\viewmodel-runtime.json';$record=Get-Content -LiteralPath $pointer -Raw|ConvertFrom-Json
 if($record.status-ne'applied'-or$record.build-ne$revision.baseBuild-or$record.build-notmatch'^[A-Za-z0-9._-]+$'-or$record.manifestSha256-ne$revision.baseRuntimeManifestSha256){throw 'Catalog update requires its exact installed runtime'}
 $manifestPath=Join-Path $root ('build\'+$record.build+'\manifest.json')
 if((Get-CriesRuntimeHash $manifestPath)-ne$record.manifestSha256){throw 'Runtime manifest differs'}
 $manifest=Get-Content -LiteralPath $manifestPath -Raw|ConvertFrom-Json
 if($manifest.purpose-ne'persistent-viewmodel-runtime'-or-not$manifest.releaseViewmodel-or$manifest.ownedApplicationFixture){throw 'Unknown runtime package'}
 $snapshot=[IO.Path]::GetFullPath([string]$record.snapshot);$backupRoot=[IO.Path]::GetFullPath((Join-Path $root 'backups\viewmodel-runtime'))+'\'
 if(-not$snapshot.StartsWith($backupRoot,[StringComparison]::OrdinalIgnoreCase)-or(Split-Path -Leaf $snapshot)-notmatch'^\d{8}T\d{9}Z$'){throw 'Invalid runtime snapshot'}
 $statePath=Join-Path $snapshot 'state.json';$state=Get-Content -LiteralPath $statePath -Raw|ConvertFrom-Json
 if($state.status-ne'applied'){throw 'Runtime recovery is pending'}
 $target=Join-Path $root 'profiles\viewmodel\reviewed-source-variants.json';$source=Join-Path $package 'reviewed-source-variants.json'
 $entries=@($state.files|Where-Object target -eq $target);if($entries.Count-ne1){throw 'Catalog must have one tracked install target'}
 foreach($entry in $state.files){if((Get-CriesRuntimeHash $entry.target)-ne$entry.installedSha){throw ('Installed runtime file differs: '+$entry.target)}}
 foreach($entry in @(@('opengl32.dll','dllSha256'),@('Cries.Viewmodel.Runtime.exe','controllerSha256'),@('Cries.Desktop.dll','desktopSha256'),@('Cries.exe','launcherSha256'))){if((Get-CriesRuntimeHash (Join-Path $root ('build\'+$record.build+'\'+$entry[0])))-ne$manifest.($entry[1])){throw 'Immutable runtime payload differs'}}
 if((Get-CriesRuntimeHash $target)-ne$revision.basePolicySha256-or$entries[0].installedSha-ne$revision.basePolicySha256-or(Get-CriesRuntimeHash $source)-ne$revision.sourcePolicySha256){throw 'Catalog update source/base hash differs'}
 $before=Get-Content -LiteralPath $target -Raw|ConvertFrom-Json;$after=Get-Content -LiteralPath $source -Raw|ConvertFrom-Json
 if($after.Schema-ne1-or$after.Instance-ne'Android_1'-or$after.Package-ne'com.axlebolt.standoff2'-or$before.Schema-ne1-or$before.Instance-ne$after.Instance-or$before.Package-ne$after.Package){throw 'Catalog target/schema differs'}
 if(@($before.Entries).Count-ne$revision.oldCount-or@($after.Entries).Count-ne$revision.newCount-or$revision.newCount-ne$revision.oldCount+1-or$revision.newCount-gt62){throw 'Expected one reviewed appended material'}
 for($i=0;$i-lt$revision.oldCount;$i++){if(($before.Entries[$i]|ConvertTo-Json -Compress -Depth 6)-cne($after.Entries[$i]|ConvertTo-Json -Compress -Depth 6)){throw 'Existing reviewed material changed'}}
 $seen=@{};foreach($e in $after.Entries){
  if($e.Reviewed-isnot[bool]-or-not$e.Reviewed-or$e.Vertex-notmatch'^[a-fA-F0-9]{64}$'-or$e.Fragment-notmatch'^[a-fA-F0-9]{64}$'-or$e.Vertex-eq('0'*64)-or$e.Fragment-eq('0'*64)-or$e.Role-notin'weapon','arms'){throw 'Invalid reviewed material'}
  $key=($e.Vertex+$e.Fragment).ToLowerInvariant();if($seen.ContainsKey($key)){throw 'Duplicate material'};$seen[$key]=$true
  foreach($flag in @('AllowDepthOnly','AllowDepthMasked','AllowDepthLess')){if($e.PSObject.Properties[$flag]-and$e.$flag-isnot[bool]){throw 'Boolean pass capability required'}}
  if([string]::IsNullOrWhiteSpace($e.Evidence)){throw 'Missing review evidence'};$evidence=[IO.Path]::GetFullPath((Join-Path $root $e.Evidence))
  if(-not$evidence.StartsWith((Join-Path $root 'inspect')+'\',[StringComparison]::OrdinalIgnoreCase)-or-not(Test-Path -LiteralPath $evidence)){throw 'Review evidence outside project or missing'}
 }
 $added=$after.Entries[$revision.oldCount];$review=Get-Content -LiteralPath (Join-Path $root $added.Evidence) -Raw|ConvertFrom-Json
 if($review.reviewed-ne$true){throw 'New material lacks completed review'}
 return @{root=$root;revision=$revision;target=$target;source=$source;state=$state;statePath=$statePath;pointer=$pointer;policyEntry=$entries[0]}
}
function Undo-CriesCatalogRevisionFiles($Context,[string]$JournalDirectory){
 $j=Get-Content -LiteralPath (Join-Path $JournalDirectory 'journal.json') -Raw|ConvertFrom-Json
 $policyHash=Get-CriesRuntimeHash $Context.target;$stateHash=Get-CriesRuntimeHash $Context.statePath
 if($policyHash-notin@($j.oldPolicySha256,$j.newPolicySha256)-or$stateHash-notin@($j.oldStateSha256,$j.newStateSha256)){throw 'Concurrent catalog/metadata edit preserved; recovery journal retained'}
 Set-CriesRuntimeFile (Join-Path $JournalDirectory 'policy-before.json') $Context.target $j.oldPolicySha256
 Set-CriesRuntimeFile (Join-Path $JournalDirectory 'state-before.json') $Context.statePath $j.oldStateSha256
 $j.status='rolled-back';Save-CriesRuntimeJson (Join-Path $JournalDirectory 'journal.json') $j
}
function Install-CriesCatalogRevision([string]$Project,[string]$Package,[switch]$PreflightOnly,[scriptblock]$AfterPolicy){
 $c=Get-CriesCatalogRevisionContext $Project $Package
 if($PreflightOnly){return @{status='catalog-preflight-passed';revision=$c.revision.revision;oldCount=$c.revision.oldCount;newCount=$c.revision.newCount;runtimeBinariesModified=$false}}
 $mutex=[Threading.Mutex]::new($false,'Local\CriesViewmodelInstall-Android_1');$held=$false
 try{
  $held=$mutex.WaitOne(0);if(-not$held){throw 'Another runtime transaction is active'};$c=Get-CriesCatalogRevisionContext $Project $Package
  $dir=Join-Path $c.root ('backups\viewmodel-catalog\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $dir -ErrorAction Stop|Out-Null
  Copy-Item -LiteralPath $c.target -Destination (Join-Path $dir 'policy-before.json');Copy-Item -LiteralPath $c.statePath -Destination (Join-Path $dir 'state-before.json')
  Copy-Item -LiteralPath $c.source -Destination (Join-Path $dir 'policy-after.json');Copy-Item -LiteralPath (Join-Path $Package 'catalog-update.json') -Destination (Join-Path $dir 'catalog-update.json')
  $c.policyEntry.installedSha=$c.revision.sourcePolicySha256
  $history=@();if($c.state.PSObject.Properties['catalogRevisions']){$history+=@($c.state.catalogRevisions)}
  $history+=@{revision=$c.revision.revision;journal=$dir;previousPolicySha256=$c.revision.basePolicySha256;installedPolicySha256=$c.revision.sourcePolicySha256}
  $c.state|Add-Member -NotePropertyName catalogRevisions -NotePropertyValue $history -Force
  Save-CriesRuntimeJson (Join-Path $dir 'state-after.json') $c.state
  $j=@{status='prepared';revision=$c.revision.revision;target=$c.target;runtimeSnapshot=$c.statePath;oldPolicySha256=$c.revision.basePolicySha256;newPolicySha256=$c.revision.sourcePolicySha256;oldStateSha256=(Get-CriesRuntimeHash (Join-Path $dir 'state-before.json'));newStateSha256=(Get-CriesRuntimeHash (Join-Path $dir 'state-after.json'));runtimeBinariesModified=$false}
  Save-CriesRuntimeJson (Join-Path $dir 'journal.json') $j
  try{
   if((Get-CriesRuntimeHash $c.target)-ne$j.oldPolicySha256-or(Get-CriesRuntimeHash $c.statePath)-ne$j.oldStateSha256){throw 'Catalog changed after validation'}
   Set-CriesRuntimeFile (Join-Path $dir 'policy-after.json') $c.target $j.newPolicySha256
   if($AfterPolicy){&$AfterPolicy}
   Set-CriesRuntimeFile (Join-Path $dir 'state-after.json') $c.statePath $j.newStateSha256
   $j.status='applied';Save-CriesRuntimeJson (Join-Path $dir 'journal.json') $j
  }catch{$message=$_.Exception.Message;Undo-CriesCatalogRevisionFiles $c $dir;throw ('Catalog update rolled back: '+$message)}
  return @{status='catalog-applied';revision=$c.revision.revision;journal=$dir;oldCount=$c.revision.oldCount;newCount=$c.revision.newCount;runtimeBinariesModified=$false}
 }finally{if($held){$mutex.ReleaseMutex()};$mutex.Dispose()}
}
