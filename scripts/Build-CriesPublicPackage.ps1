[CmdletBinding()]
param([string]$Version='0.3.0-rc11-c1',[string]$InstallBuild='viewmodel-runtime-v1-rc11-c1')
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($Version-notmatch'^[A-Za-z0-9._-]+$'-or$InstallBuild-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid release identifier'}
$record=Get-Content (Join-Path $root 'docs\viewmodel-runtime.json') -Raw|ConvertFrom-Json
if($record.status-ne'applied'-or$record.build-notmatch'^[A-Za-z0-9._-]+$'){throw 'No verified installed runtime'}
$source=Join-Path $root ('build\'+$record.build);$manifestPath=Join-Path $source 'manifest.json'
if((Get-FileHash $manifestPath).Hash-ne$record.manifestSha256){throw 'Installed package manifest differs'}
$manifest=Get-Content $manifestPath -Raw|ConvertFrom-Json
if($manifest.purpose-ne'persistent-viewmodel-runtime'-or$manifest.ownedApplicationFixture-or-not$manifest.releaseViewmodel){throw 'Not a release runtime'}
if($manifest.playerSubsystems){throw 'This legacy public component format cannot package a tuned vendor-derived player; use the reviewed source build and private composite deployment'}
$out=Join-Path $root ('dist\Cries-'+$Version);$zip=$out+'.zip'
if((Test-Path $out)-or(Test-Path $zip)){throw 'Release package already exists; use a new version'}
New-Item -ItemType Directory $out|Out-Null
foreach($entry in @(@('opengl32.dll','dllSha256'),@('Cries.Viewmodel.Runtime.exe','controllerSha256'),@('Cries.Desktop.dll','desktopSha256'),@('Cries.exe','launcherSha256'))){
 $file=Join-Path $source $entry[0];if((Get-FileHash $file).Hash-ne$manifest.($entry[1])){throw 'Runtime payload differs'};Copy-Item $file $out
}
$policy=Join-Path $root 'profiles\viewmodel\reviewed-source-variants.json';$doc=Get-Content $policy -Raw|ConvertFrom-Json
if($doc.Schema-ne1-or$doc.Instance-ne'Android_1'-or$doc.Package-ne'com.axlebolt.standoff2'-or@($doc.Entries).Count-ne22){throw 'Expected current RC11/C1 reviewed catalog'}
Copy-Item $policy $out;$manifest.installBuild=$InstallBuild;$manifest.sourcePolicySha256=(Get-FileHash $policy).Hash
$manifest|ConvertTo-Json -Depth 8|Set-Content (Join-Path $out 'manifest.json') -Encoding utf8
foreach($name in @('Install-CriesViewmodelRuntime.ps1','ViewmodelRuntimeTransaction.ps1','Install-CriesCatalogEvidence.ps1','Install-CriesPublishedUpdate.ps1')){Copy-Item (Join-Path $PSScriptRoot $name) $out}
Copy-Item (Join-Path $source 'controller-self-test.json') $out
New-Item -ItemType Directory (Join-Path $out 'catalog')|Out-Null
Copy-Item (Join-Path $root 'catalog\reviews') (Join-Path $out 'catalog\reviews') -Recurse
@'
Cries RC11/C1 component update (development release)

Requires an existing BlueStacks4.220.0.4001 bgp64 installation and verified Cries UI30 at D:\Cries.prj.
Not a complete installer for a new computer. No vendor engine, Android disks, APK/game resources or accounts are included.

Return to the lobby, close any manual preview, then run Install-CriesPublishedUpdate.ps1 from ordinary PowerShell.
Windows asks for administrator approval only to install the protected rendering component.
For checks without installing, use -PreflightOnly.
After installation, launch normally by double-clicking D:\Cries.prj\Cries.exe. No command startup is needed.
Current viewmodel settings, keymap and personal Android data are preserved.

22 reviewed extra materials; tested pistol/sniper stickers follow. All weapon/skin/map/action coverage remains unverified.
'@|Set-Content (Join-Path $out 'README.txt') -Encoding utf8
$sums=@(Get-ChildItem $out -Recurse -File|ForEach-Object {@{path=$_.FullName.Substring($out.Length+1).Replace('\','/');sha256=(Get-FileHash $_.FullName).Hash}})
$sums|ConvertTo-Json -Depth 4|Set-Content (Join-Path $out 'checksums.json') -Encoding utf8
Compress-Archive -Path (Join-Path $out '*') -DestinationPath $zip -CompressionLevel Optimal
$sha=(Get-FileHash $zip).Hash.ToLowerInvariant();($sha+'  '+(Split-Path $zip -Leaf))|Set-Content ($zip+'.sha256') -Encoding ascii
[ordered]@{package=$zip;sha256=$sha;files=$sums.Count+1;thirdPartyEngineIncluded=$false;personalDataIncluded=$false;installBuild=$InstallBuild}|ConvertTo-Json
