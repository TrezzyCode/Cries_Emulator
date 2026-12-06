[CmdletBinding()]
param([Parameter(Mandatory)][string]$BuildDirectory,[string]$Snapshot,[switch]$Restore,[switch]$Upgrade)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if($Restore -and $Upgrade){throw 'Choose restore or upgrade, not both.'}
$client=(Resolve-Path -LiteralPath (Join-Path $root 'runtime\BlueStacks_bgp64\Client')).Path
$build=(Resolve-Path -LiteralPath $BuildDirectory).Path
if(@(Get-Process Bluestacks,HD-Player -ErrorAction SilentlyContinue).Count){throw 'Close client and game engine before replacement.'}
$approved=Get-Content -LiteralPath (Join-Path $root 'docs\ui-approvals.json') -Raw|ConvertFrom-Json
if(-not $Restore){foreach($surface in 'mainClient','clientTitle','sidebar','clientSettings'){if($approved.surfaces.$surface.approved -ne $true){throw ('Approval missing: '+$surface)}}}
if(-not $Restore -and ($approved.macosV3.approved -ne $true -or $approved.macosV3.completeUIApproved -ne $true)){throw 'Complete V3 preview approval is required before replacing the running installation.'}
$manifest=Get-Content -LiteralPath (Join-Path $build 'manifest.json') -Raw|ConvertFrom-Json
if($manifest.patchId -ne 'cries-desktop-v3'){throw 'Unexpected build type'}
if(-not $Restore -and $manifest.fullscreenTopbarPreview -and $approved.fullscreenTopbarV1.approved -ne $true){throw 'Fullscreen topbar preview approval is required.'}
if(-not $Restore -and $manifest.titlebarAnimationPreview -and $approved.titlebarIceV2.approved -ne $true){throw 'Titlebar animation preview approval is required.'}
if(-not $Restore -and $manifest.wordmarkEdgePreview -and ($manifest.wordmarkEdgePreview -ne $approved.wordmarkVectorEdgeV1.previewVersion -or $approved.wordmarkVectorEdgeV1.approved -ne $true)){throw 'Vector wordmark edge preview approval is required.'}
if(-not $Restore -and $manifest.gameplayFixesPreview -and ($manifest.gameplayFixesPreview -ne $approved.gameplayFixesV1.previewVersion -or $approved.gameplayFixesV1.approved -ne $true)){throw 'Gameplay fixes preview approval is required.'}
if(-not $Restore -and $manifest.yAxisPreview -and ($manifest.yAxisPreview -ne $approved.yAxisCalibrationV1.previewVersion -or $approved.yAxisCalibrationV1.approved -ne $true)){throw 'Y-axis calibration preview approval is required.'}
if(-not $Restore -and $manifest.viewmodelPreview -and ($manifest.viewmodelPreview -ne $approved.viewmodelCompactV2.previewVersion -or $approved.viewmodelCompactV2.approved -ne $true)){throw 'Viewmodel compact preview approval is required.'}
$allow=@('Bluestacks.exe','HD-Common.dll','Cries.Desktop.dll','Cries\wordmark.png','Cries\icon.png','Cries\wallpaper.png')
if(@($manifest.files).Count -ne $allow.Count -or @($manifest.files|Select-Object -ExpandProperty relativePath -Unique).Count -ne $allow.Count){throw 'Payload must contain every fixed target exactly once.'}
foreach($entry in $manifest.files){if($entry.relativePath -notin $allow){throw 'Target outside fixed deployment scope'}}
function CheckedPath($base,$relative){$p=[IO.Path]::GetFullPath((Join-Path $base $relative));if(-not $p.StartsWith($base.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Path outside deployment root'};return $p}
if($Restore){
 if(-not $Snapshot){throw 'A snapshot is required for restore'}
 $snap=(Resolve-Path -LiteralPath $Snapshot).Path
 $backupRoot=[IO.Path]::GetFullPath((Join-Path $root 'backups\desktop-v3'))+'\'
 if(-not $snap.StartsWith($backupRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid snapshot location'}
 $state=Get-Content -LiteralPath (Join-Path $snap 'state.json') -Raw|ConvertFrom-Json
 foreach($entry in $state.files){$target=CheckedPath $client $entry.path;if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $entry.installedSha){throw ('Installed build changed: '+$entry.path)};if($entry.originalSha -and (Get-FileHash -LiteralPath (CheckedPath $snap ('original\'+$entry.path)) -Algorithm SHA256).Hash -ne $entry.originalSha){throw 'Original snapshot hash mismatch'}}
 foreach($entry in $state.files){$target=CheckedPath $client $entry.path;$archive=CheckedPath $snap ('restored-installed\'+$entry.path);New-Item -ItemType Directory -Force -Path (Split-Path -Parent $archive)|Out-Null;Move-Item -LiteralPath $target -Destination $archive;if($entry.originalSha){Copy-Item -LiteralPath (CheckedPath $snap ('original\'+$entry.path)) -Destination $target}}
 $state.status='restored';$state|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $snap 'state.json') -Encoding utf8
 if($state.PSObject.Properties['previousRuntime']){$state.previousRuntime|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $root 'docs\runtime-build.json') -Encoding utf8}else{[ordered]@{status='restored';snapshot=$snap}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $root 'docs\runtime-build.json') -Encoding utf8}
 Write-Output ('Restored snapshot '+$snap);return
}
$originals=@{'Bluestacks.exe'='6187F9507D454B6E804E7DE09C7C5ACDCC068C791F9F0EC4BBB4389057FE8DAA';'HD-Common.dll'='C027DB65ADBC794DECC1C3AF2A702184E8140C3E431A0CB324574E33C6BAF9FC'}
$state=[ordered]@{build=$build;client=$client;status='prepared';files=@()}
$priorFiles=@{}
if($Upgrade){
 $priorRuntime=Get-Content -LiteralPath (Join-Path $root 'docs\runtime-build.json') -Raw|ConvertFrom-Json
 if($priorRuntime.status -ne 'applied' -or $priorRuntime.patchId -ne 'cries-desktop-v3' -or $priorRuntime.build -notmatch '^[A-Za-z0-9._-]+$'){throw 'A known applied V3 build is required for upgrade.'}
 $priorManifest=Get-Content -LiteralPath (Join-Path $root ('build\'+$priorRuntime.build+'\manifest.json')) -Raw|ConvertFrom-Json
 if($priorManifest.patchId -ne $manifest.patchId -or $priorManifest.build -ne $priorRuntime.build -or @($priorManifest.files).Count -ne $allow.Count){throw 'Previous manifest mismatch.'}
 foreach($entry in $priorManifest.files){if($entry.relativePath -notin $allow -or $priorFiles.ContainsKey($entry.relativePath)){throw 'Invalid previous target set.'};$priorFiles[$entry.relativePath]=$entry.sha256}
 $state.previousRuntime=$priorRuntime
}
foreach($entry in $manifest.files){$target=CheckedPath $client $entry.relativePath;$payload=CheckedPath (Join-Path $build 'payload') $entry.relativePath;if((Get-FileHash -LiteralPath $payload -Algorithm SHA256).Hash -ne $entry.sha256){throw 'Payload mismatch'};$old=if(Test-Path -LiteralPath $target){(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash}else{$null};if($Upgrade){if(-not $old -or $old -ne $priorFiles[$entry.relativePath]){throw ('Installed previous build changed: '+$entry.relativePath)}}elseif($originals.ContainsKey($entry.relativePath)){if($old -ne $originals[$entry.relativePath]){throw 'Installed core is not the pinned original'}}elseif($old){throw 'New companion/asset target already exists'};$state.files+=@{path=$entry.relativePath;originalSha=$old;installedSha=$entry.sha256}}
$stamp=(Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssfffZ');$snap=Join-Path $root ('backups\desktop-v3\'+$stamp);New-Item -ItemType Directory -Path $snap|Out-Null
foreach($entry in $state.files){if($entry.originalSha){$backup=CheckedPath $snap ('original\'+$entry.path);New-Item -ItemType Directory -Force -Path (Split-Path -Parent $backup)|Out-Null;Copy-Item -LiteralPath (CheckedPath $client $entry.path) -Destination $backup;if((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $entry.originalSha){throw 'Backup mismatch'}}}
$state|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $snap 'state.json') -Encoding utf8
try{foreach($entry in $state.files){$target=CheckedPath $client $entry.path;$stage=$target+'.cries-stage';if(Test-Path -LiteralPath $stage){throw 'Old staging file found'};New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target)|Out-Null;Copy-Item -LiteralPath (CheckedPath (Join-Path $build 'payload') $entry.path) -Destination $stage;if(Test-Path -LiteralPath $target){[IO.File]::Replace($stage,$target,[NullString]::Value,$true)}else{Move-Item -LiteralPath $stage -Destination $target};if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $entry.installedSha){throw 'Installed hash mismatch'}};$state.status='applied'}finally{$state|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $snap 'state.json') -Encoding utf8}
[ordered]@{status='applied';build=$manifest.build;snapshot=$snap;patchId=$manifest.patchId}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $root 'docs\runtime-build.json') -Encoding utf8
Write-Output ('Applied snapshot '+$snap)


