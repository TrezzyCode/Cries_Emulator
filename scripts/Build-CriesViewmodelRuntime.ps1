[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[string]$CacheDirectory,[string]$InstallBuild='viewmodel-runtime-v1-rc11',[string]$ReviewedSourceCatalog,[ValidatePattern('^[A-Za-z0-9._-]+$')][string]$Baseline='0.3.0-macos-v3-30',[string]$PlayerPackage,[switch]$DecorativeTrimPreview,[switch]$DrawCensus,[switch]$MaterialSamples,[switch]$WeaponMaterialSamples,[switch]$LocalMaterialPreview,[switch]$LocalSkinPacks,[switch]$WeaponMeshCapture,[switch]$ForegroundBatchTrace,[switch]$ForegroundPoseSamples,[switch]$KnifeMeshDiagnostic,[switch]$KnifeRigDiagnostic,[switch]$KnifeModelPreview,[switch]$CsKnifeRigPreview,[string]$CsKnifeActionPack,[ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$CsKnifeActionPackSha256,[string]$KnifeModelResource,[ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$KnifeModelResourceSha256)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$knifeOptions=@{};if($KnifeModelPreview){$knifeOptions=@{KnifeModelResource=$KnifeModelResource;KnifeModelResourceSha256=$KnifeModelResourceSha256}}elseif($KnifeModelResource-or$KnifeModelResourceSha256){throw 'Knife resources require explicit preview opt-in'}
$csOptions=@{};if($CsKnifeRigPreview){$csOptions=@{CsKnifeActionPack=$CsKnifeActionPack;CsKnifeActionPackSha256=$CsKnifeActionPackSha256}}elseif($CsKnifeActionPack-or$CsKnifeActionPackSha256){throw 'CS resource requires explicit rig opt-in'}
$stock='51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD';$playerHash=$stock;$playerSource=Join-Path $root 'base\extracted\pf\HD-Player.exe';$playerReport=$null
if($PlayerPackage){$playerFolder=(Resolve-Path -LiteralPath $PlayerPackage).Path;$playerReport=Get-Content (Join-Path $playerFolder 'player-subsystems.json') -Raw|ConvertFrom-Json;if($playerReport.purpose-ne'guarded-host-sensor-polling-v1'-or$playerReport.ownedApplicationFixture-or$playerReport.sourceSha256-ne$stock-or$playerReport.changedMethods-ne1-or-not$playerReport.originalWorkerBodyPreserved){throw 'Unsupported player tuning package'};$playerHash=$playerReport.playerSha256;$playerSource=Join-Path $playerFolder 'HD-Player.exe'}
if((Get-FileHash -LiteralPath $playerSource).Hash-ne$playerHash){throw 'Player tuning payload differs'}
& (Join-Path $PSScriptRoot 'Build-CriesGlProxy.ps1') -ProjectRoot $root -SerialPreview -ResetDiagnostic -ViewmodelApplication -ReleaseViewmodel -OutputDirectory $OutputDirectory -CacheDirectory $CacheDirectory -PlayerSha256 $playerHash -DecorativeTrimPreview:$DecorativeTrimPreview -DrawCensus:$DrawCensus -MaterialSamples:$MaterialSamples -WeaponMaterialSamples:$WeaponMaterialSamples -LocalMaterialPreview:$LocalMaterialPreview -LocalSkinPacks:$LocalSkinPacks -WeaponMeshCapture:$WeaponMeshCapture -ForegroundBatchTrace:$ForegroundBatchTrace -ForegroundPoseSamples:$ForegroundPoseSamples -KnifeMeshDiagnostic:$KnifeMeshDiagnostic -KnifeRigDiagnostic:$KnifeRigDiagnostic -KnifeModelPreview:$KnifeModelPreview -CsKnifeRigPreview:$CsKnifeRigPreview @knifeOptions @csOptions
if($LASTEXITCODE-ne0){throw 'Persistent runtime native build failed'}
$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$m=Get-Content -LiteralPath (Join-Path $out 'manifest.json') -Raw|ConvertFrom-Json
Copy-Item -LiteralPath $playerSource -Destination (Join-Path $out 'HD-Player.exe')
$m|Add-Member -NotePropertyName playerSha256 -NotePropertyValue $playerHash
$m|Add-Member -NotePropertyName playerSubsystems -NotePropertyValue ([bool]$playerReport)
if($playerReport){Copy-Item -LiteralPath (Join-Path $playerFolder 'player-subsystems.json') -Destination $out}
$controllerSha=(Get-FileHash -LiteralPath (Join-Path $out 'Cries.Viewmodel.Runtime.exe')).Hash
('namespace Cries.Desktop { internal static class TrainingPreviewTrust { public const string ControllerSha256="'+$controllerSha+'"; } }')|Set-Content -LiteralPath (Join-Path $out 'TrainingPreviewTrust.cs') -Encoding ascii
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF'
$sources=@(Get-ChildItem -LiteralPath (Join-Path $root 'src\Cries.MacDesktop') -Filter '*.cs'|Select-Object -ExpandProperty FullName)
& $csc /nologo /target:library /optimize+ /define:CRIES_FOV_TRAINING,CRIES_RELEASE_VIEWMODEL "/out:$out\Cries.Desktop.dll" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Xaml.dll "/resource:$root\assets\brand\cries-wordmark-c-v1.svg,Cries.Wordmark.svg" "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" "/reference:$wpf\UIAutomationProvider.dll" "/reference:$wpf\UIAutomationTypes.dll" $sources (Join-Path $out 'TrainingPreviewTrust.cs')
if($LASTEXITCODE-ne0){throw 'Persistent runtime settings build failed'}
$icon=Join-Path $root 'build\launcher-tools\icon.ico';$iconArgs=@();if(Test-Path -LiteralPath $icon){$iconArgs+='/win32icon:'+$icon}
& $csc /nologo /target:winexe /optimize+ "/out:$out\Cries.exe" @iconArgs /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.Desktop\Launcher.cs')
if($LASTEXITCODE-ne0){throw 'Persistent runtime launcher build failed'}
$m.purpose='persistent-viewmodel-runtime';$m.trainingPreview=$false
$m|Add-Member -NotePropertyName decorativeTrimPreview -NotePropertyValue ([bool]$DecorativeTrimPreview)
$m|Add-Member -NotePropertyName releaseViewmodel -NotePropertyValue $true
$m|Add-Member -NotePropertyName installBuild -NotePropertyValue $InstallBuild
$m|Add-Member -NotePropertyName desktopSha256 -NotePropertyValue (Get-FileHash -LiteralPath (Join-Path $out 'Cries.Desktop.dll')).Hash
$m|Add-Member -NotePropertyName launcherSha256 -NotePropertyValue (Get-FileHash -LiteralPath (Join-Path $out 'Cries.exe')).Hash
$m|Add-Member -NotePropertyName baseline -NotePropertyValue $Baseline
$m|Add-Member -NotePropertyName sourceCatalogCount -NotePropertyValue 2
if($ReviewedSourceCatalog){$policy=Get-Content -LiteralPath $ReviewedSourceCatalog -Raw|ConvertFrom-Json;if($policy.Schema-ne1-or$policy.Instance-ne'Android_1'-or$policy.Package-ne'com.axlebolt.standoff2'-or@($policy.Entries).Count-gt62){throw 'Invalid reviewed source policy'};Copy-Item -LiteralPath $ReviewedSourceCatalog -Destination (Join-Path $out 'reviewed-source-variants.json');$m|Add-Member -NotePropertyName sourcePolicySha256 -NotePropertyValue (Get-FileHash -LiteralPath (Join-Path $out 'reviewed-source-variants.json')).Hash}
$m|Add-Member -NotePropertyName coverage -NotePropertyValue 'Reviewed shared gun/arms sources and compatible first-person render pipeline; all-weapon/map acceptance pending'
foreach($name in @('Install-CriesViewmodelRuntime.ps1','ViewmodelRuntimeTransaction.ps1')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $out}
$m|ConvertTo-Json -Depth 6|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding utf8
Write-Output $out
