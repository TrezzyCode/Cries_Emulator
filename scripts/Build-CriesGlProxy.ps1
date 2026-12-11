[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-opengl-proxy-v1',[switch]$SerialPreview,[switch]$ResetDiagnostic,[switch]$ViewmodelApplication,[switch]$OwnedApplicationFixture,[switch]$OwnedPbufferFixture,[switch]$OwnedCoreFixture,[switch]$OwnedLegacyFixture,[switch]$OwnedCameraFixture,[switch]$TrainingPreview,[switch]$ReleaseViewmodel,[string]$OutputDirectory,[string]$CacheDirectory,[ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$PlayerSha256='51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD',[switch]$DecorativeTrimPreview,[switch]$DrawCensus,[switch]$MaterialSamples,[switch]$WeaponMaterialSamples,[switch]$LocalMaterialPreview,[switch]$LocalSkinPacks,[switch]$WeaponMeshCapture,[switch]$ForegroundBatchTrace,[switch]$ForegroundPoseSamples,[switch]$KnifeMeshDiagnostic,[switch]$KnifeRigDiagnostic,[switch]$KnifeModelPreview,[switch]$CsKnifeRigPreview,[string]$CsKnifeActionPack,[ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$CsKnifeActionPackSha256,[string]$KnifeModelResource,[ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$KnifeModelResourceSha256)
$ErrorActionPreference='Stop'
if($CsKnifeRigPreview-and($KnifeModelPreview-or-not$ReleaseViewmodel-or-not$KnifeMeshDiagnostic-or-not$KnifeRigDiagnostic-or-not$WeaponMeshCapture-or-not$CsKnifeActionPack-or-not$CsKnifeActionPackSha256)){throw 'CS rig trial requires exclusive opt-in, reviewed Knife/arms read path and pinned resource'}
if(-not$CsKnifeRigPreview-and($CsKnifeActionPack-or$CsKnifeActionPackSha256)){throw 'CS rig resource requires explicit trial opt-in'}
if($CsKnifeRigPreview-and((Get-Item -LiteralPath $CsKnifeActionPack).Length-gt67108864-or(Get-FileHash -LiteralPath $CsKnifeActionPack).Hash-ne$CsKnifeActionPackSha256)){throw 'Private CS action resource differs'}
if($KnifeRigDiagnostic-and(-not$KnifeMeshDiagnostic-or-not$WeaponMeshCapture-or-not$ReleaseViewmodel)){throw 'Knife rig diagnostic requires the existing exact-knife read-only release path'}
if($KnifeModelPreview-and(-not$ReleaseViewmodel-or-not$KnifeMeshDiagnostic-or-not$WeaponMeshCapture-or-not$KnifeModelResource-or-not$KnifeModelResourceSha256)){throw 'Private knife preview requires the pinned release, exact mesh gate and explicit resource hash'}
if(-not$KnifeModelPreview-and($KnifeModelResource-or$KnifeModelResourceSha256)){throw 'Knife resources require explicit private preview opt-in'}
if($KnifeModelPreview-and((Get-Item -LiteralPath $KnifeModelResource).Length-gt1048576-or(Get-FileHash -LiteralPath $KnifeModelResource).Hash-ne$KnifeModelResourceSha256)){throw 'Private knife resource differs'}
if($KnifeMeshDiagnostic-and(-not$WeaponMeshCapture-or-not$ReleaseViewmodel)){throw 'Knife mesh diagnostic requires the existing bounded mesh channel and release host'}
if($ForegroundPoseSamples-and(-not$ForegroundBatchTrace-or-not$WeaponMeshCapture)){throw 'Pose samples require the separate foreground diagnostic and mesh layout reader'}
if($ForegroundBatchTrace-and-not$ReleaseViewmodel){throw 'Foreground batch diagnostics require the pinned release host'}
if($WeaponMeshCapture-and-not$LocalMaterialPreview){throw 'Mesh capture requires the paired exact-material qualification; no arbitrary mesh capture'}
if($WeaponMaterialSamples-and-not$MaterialSamples){throw 'Weapon material diagnostics require bounded material sampling'}
if($WeaponMaterialSamples-and$DecorativeTrimPreview){throw 'Weapon material diagnostics exclude decorative filtering'}
if($LocalMaterialPreview-and-not$WeaponMaterialSamples){throw 'Local material preview requires the paired qualified weapon diagnostics'}
if($LocalSkinPacks-and-not$LocalMaterialPreview){throw 'Local skin packs require the paired local material preview'}
if($MaterialSamples-and-not$DrawCensus){throw 'Material samples require the bounded draw census'}
if($DrawCensus-and-not$ReleaseViewmodel){throw 'Draw census requires the paired release host'}
if($DecorativeTrimPreview-and-not$ReleaseViewmodel){throw 'Decorative trim preview requires the pinned release host'}
if($ReleaseViewmodel){if($TrainingPreview-or$OwnedApplicationFixture){throw 'Release runtime excludes manual/owned build policies'};$TrainingPreview=$true}
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
if($ResetDiagnostic-and-not$SerialPreview){throw 'Reset diagnostic requires serial submission'}
if($ViewmodelApplication-and-not$ResetDiagnostic){throw 'Viewmodel application requires reset provider'}
if($OwnedApplicationFixture-and-not$ViewmodelApplication){throw 'Owned application fixture requires application join'}
if($OwnedPbufferFixture-and-not$OwnedApplicationFixture){throw 'Pbuffer application fixture requires the never-deploy owned policy'}
if($OwnedCoreFixture-and-not$OwnedApplicationFixture){throw 'Core fixture requires the never-deploy owned policy'}
if($OwnedCameraFixture-and-not$OwnedApplicationFixture){throw 'Camera fixture requires the never-deploy owned policy'}
if($OwnedLegacyFixture-and(-not$OwnedApplicationFixture-or$OwnedCoreFixture)){throw 'Legacy fixture requires never-deploy owned policy and excludes core fixture'}
if($TrainingPreview-and(-not$ViewmodelApplication-or$OwnedApplicationFixture)){throw 'Training preview requires application join, excludes owned fixture'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path;$out=if($OutputDirectory){[IO.Path]::GetFullPath($OutputDirectory)}else{Join-Path $root ('build\'+$BuildName)}
if(Test-Path -LiteralPath $out){throw 'Use a fresh proxy build directory'}
New-Item -ItemType Directory -Path $out|Out-Null
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip')).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$proxy=Join-Path $root 'src\Cries.GLProxy';$producer=Join-Path $root 'src\Cries.GLProducer';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$exports=Get-Content -LiteralPath (Join-Path $proxy 'original-exports.json') -Raw|ConvertFrom-Json
if((Get-FileHash -LiteralPath $exports.systemPath).Hash-ne$exports.systemSha256){throw 'System OpenGL changed; regenerate and inspect the original export map'}
$priorGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$priorLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=if($CacheDirectory){[IO.Path]::GetFullPath($CacheDirectory)}else{Join-Path $root '.tools\zig\cache'};$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 $object=Join-Path $out 'typed_extras.obj'
 $python=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
 $typed=Join-Path $out 'typed_extras.cpp'; & $python -X utf8 (Join-Path $producer 'generate_typed_extras.py') $typed
 if($LASTEXITCODE-ne0){throw 'Typed extra generation failed'}
 & $zig c++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -c $typed -o $object
 if($LASTEXITCODE-ne0){throw 'Typed extra compilation failed'}
 $flags=@('-std=c11','-O2','-Wall','-Wextra','-Werror','-DCRIES_VM_BUILD','-DCV_TYPED_EXTRA_CALLS',('-I'+$proxy),('-I'+$producer),('-I'+$native))
 if($SerialPreview){$flags+='-DCV_SERIAL_HOST_PREVIEW'}
 $diagnosticSources=@();$diagnosticLibraries=@();if($ResetDiagnostic){$flags+='-DCV_HOST_RESET_DIAGNOSTIC';$diagnosticSources+=(Join-Path $native 'reset_reader.c');$diagnosticLibraries+='-luser32'}
 if($ViewmodelApplication){$flags+='-DCV_HOST_VIEWMODEL_APPLICATION';$diagnosticSources+=(Join-Path $native 'draw_apply.c');$diagnosticSources+=(Join-Path $native 'runtime_profile.c')}
 if($OwnedCoreFixture-or$OwnedLegacyFixture){$flags+='-DCV_RESET_READER_TEST_DIAGNOSTICS'}
 if($OwnedCameraFixture){$flags+='-DCV_OWNED_CAMERA_CACHE'}
 $fixtureSha=$null
 $controllerSha=$null
 if($TrainingPreview){
  $controller=Join-Path $out $(if($ReleaseViewmodel){'Cries.Viewmodel.Runtime.exe'}else{'Cries.FovTraining.exe'})
  $controllerOptions=@('/target:exe');$controllerSources=@();if($ReleaseViewmodel){
   $controllerOptions=@('/target:winexe','/main:Cries.FovTraining.RuntimeProgram');foreach($name in @('RuntimeController.cs','ProgramAudit.cs','LiveCatalog.cs','PlayerSubsystemPolicy.cs','LiveViewmodelServer.cs','DrawCensusWire.cs','LocalSkinPack.cs','LocalSkinChannel.cs','MeshCaptureChannel.cs','ForegroundBatchChannel.cs','KnifePreviewChannel.cs','LocalSkinSelection.cs')){$controllerSources+=Join-Path $root ('src\Cries.FovTraining\'+$name)};$controllerSources+=Join-Path $root 'src\Cries.Viewmodel.Bridge\LiveViewmodelProtocol.cs'
   $tuned=if($PlayerSha256-ne'51B16E747CB3ED6CF09278D261809C30BD88B1F295D611FAC8C2D9CC47E6DBAD'){'true'}else{'false'}
   $trust=Join-Path $out 'PlayerRuntimeTrust.cs';('namespace Cries.FovTraining { internal static class PlayerRuntimeTrust { internal const string PlayerSha256="'+$PlayerSha256.ToUpperInvariant()+'"; internal const bool Tuned='+$tuned+'; } }')|Set-Content $trust -Encoding ascii;$controllerSources+=$trust
   if($tuned-eq'true'){$playerPin=@();for($i=0;$i-lt32;$i++){$playerPin+=('0x'+$PlayerSha256.Substring($i*2,2))};('static const unsigned char cries_player_sha256[32]={'+($playerPin-join',')+'};')|Set-Content (Join-Path $out 'player_identity_pin.h') -Encoding ascii;$flags+='-DCV_PINNED_PLAYER'}
  }
  & "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo @controllerOptions /optimize+ "/out:$controller" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Drawing.dll (Join-Path $root 'src\Cries.FovTraining\TrainingController.cs') (Join-Path $root 'src\Cries.FovTraining\ActionEvents.cs') (Join-Path $root 'src\Cries.Viewmodel.Bridge\ProfileBridge.cs') @controllerSources
  if($LASTEXITCODE-ne0){throw 'Training controller compilation failed'}
  if($ReleaseViewmodel){$selfTest=Join-Path $out 'controller-self-test.json';$p=Start-Process -FilePath $controller -ArgumentList @('--self-test',('"'+$selfTest+'"')) -WindowStyle Hidden -PassThru -Wait;if($p.ExitCode-ne0-or-not(Test-Path -LiteralPath $selfTest)){throw 'Release controller ABI verification failed'}}else{& $controller --self-test;if($LASTEXITCODE-ne0){throw 'Training controller ABI verification failed'}}
  $controllerSha=(Get-FileHash -LiteralPath $controller).Hash;$pin=@();for($i=0;$i-lt32;$i++){$pin+=('0x'+$controllerSha.Substring($i*2,2))}
  ('static const unsigned char training_controller_sha256[32]={'+($pin-join',')+'};')|Set-Content -LiteralPath (Join-Path $out 'training_controller_pin.h') -Encoding ascii
  $flags+='-DCV_TRAINING_PREVIEW';$flags+=('-I'+$out);$diagnosticSources+=(Join-Path $native 'training_policy.c');$diagnosticSources+=(Join-Path $native 'training_session.c');$diagnosticLibraries+='-lshell32'
  if($KnifeModelPreview){
   $flags+=@('-DCV_KNIFE_MODEL_PREVIEW','-DCV_SKIN_DIRECT_GL');foreach($file in @('knife_preview_channel.c','knife_resource.c','knife_mount.c','skinned_direct_gl.c','skinned_preview.c')){$diagnosticSources+=Join-Path $native $file}
   $resource=Join-Path $out 'knife-model.bin';Copy-Item -LiteralPath $KnifeModelResource -Destination $resource
   $bytes=[IO.File]::ReadAllBytes($resource);$generatedResource=Join-Path $out 'knife_model_resource.c'
   ('#include <stdint.h>'+[Environment]::NewLine+'const uint32_t CvKnifeResourceBytes='+$bytes.Length+';'+[Environment]::NewLine+'const unsigned char CvKnifeResourceData[] __attribute__((aligned(16)))={0x'+[BitConverter]::ToString($bytes).Replace('-',',0x')+'};')|Set-Content -LiteralPath $generatedResource -Encoding ascii
   $diagnosticSources+=$generatedResource
  }
  if($CsKnifeRigPreview){
   $flags+=@('-DCV_CS_KNIFE_RIG_PREVIEW','-DCV_SKIN_DIRECT_GL');foreach($file in @('knife_preview_channel.c','knife_signature.c','rig_scene.c','rig_action_pack.c','rig_intent.c','rig_player.c','rig_group_policy.c','rig_camera.c','skinned_direct_gl.c','skinned_preview.c','skinned_target.c','skinned_composite.c')){$diagnosticSources+=Join-Path $native $file}
   $embedding=& (Join-Path $PSScriptRoot 'Build-CriesRigResource.ps1') -Resource $CsKnifeActionPack -Sha256 $CsKnifeActionPackSha256 -OutputDirectory (Join-Path $out 'cs-rig-resource')
   $diagnosticSources+=$embedding.assembly;Copy-Item -LiteralPath $embedding.resource -Destination (Join-Path $out 'cs-knife-actions.bin')
  }
  if($KnifeRigDiagnostic){$flags+='-DCV_KNIFE_RIG_DIAGNOSTIC';$diagnosticSources+=Join-Path $native 'knife_rig_relation.c'}
  if($KnifeMeshDiagnostic){$flags+='-DCV_KNIFE_MESH_DIAGNOSTIC';$diagnosticSources+=Join-Path $native 'knife_mesh_policy.c'}
  if($ForegroundPoseSamples){$flags+='-DCV_FOREGROUND_POSE_SAMPLES';$diagnosticSources+=Join-Path $native 'pose_sample.c'}
  if($ForegroundBatchTrace){$flags+='-DCV_FOREGROUND_BATCH_TRACE';$diagnosticSources+=Join-Path $native 'foreground_batch.c';$diagnosticSources+=Join-Path $native 'foreground_channel.c'}
  if($DrawCensus){$flags+='-DCV_DRAW_CENSUS';$diagnosticSources+=Join-Path $native 'draw_census.c'}
  if($MaterialSamples){$flags+='-DCV_MATERIAL_SAMPLES';$diagnosticSources+=Join-Path $native 'material_samples.c';$diagnosticSources+=Join-Path $native 'material_binding.c'}
  if($WeaponMaterialSamples){$flags+='-DCV_WEAPON_MATERIAL_SAMPLES'}
  if($LocalSkinPacks){$flags+='-DCV_LOCAL_SKIN_PACKS';$diagnosticSources+=Join-Path $native 'local_skin_channel.c'}
  if($WeaponMeshCapture){$flags+='-DCV_WEAPON_MESH_CAPTURE';$diagnosticSources+=Join-Path $native 'mesh_capture.c';$diagnosticSources+=Join-Path $native 'mesh_channel.c'}
  if($ReleaseViewmodel){$flags+='-DCV_RELEASE_VIEWMODEL';$diagnosticSources+=Join-Path $native 'program_audit.c';$diagnosticSources+=Join-Path $native 'render_texture.c';if($DecorativeTrimPreview-or$LocalMaterialPreview){$flags+='-DCV_RENDER_TRIM_PREVIEW';$diagnosticSources+=Join-Path $native 'render_trim.c';$diagnosticSources+=Join-Path $native 'render_trim_raw.c'};if($LocalMaterialPreview){$flags+='-DCV_LOCAL_MATERIAL_PREVIEW';$diagnosticSources+=Join-Path $native 'local_material.c';$diagnosticSources+=Join-Path $native 'local_material_policy.c'}}
 }
 if($OwnedApplicationFixture){
  $fixture=Join-Path $out 'proxy-application-probe.exe'
  $fixtureFlags=@('-DCV_APPLICATION_FIXTURE_PROBE');if($OwnedPbufferFixture){$fixtureFlags+='-DCV_PBUFFER_FIXTURE_PROBE'}
  if($OwnedCameraFixture){$fixtureFlags+='-DCV_CAMERA_RECOVERY_FIXTURE'}
  if($OwnedCoreFixture){$fixtureFlags+='-DCV_CORE_PROFILE_FIXTURE_PROBE'}
  if($OwnedLegacyFixture){$fixtureFlags+='-DCV_LEGACY_PROFILE_FIXTURE_PROBE'}
  & $zig cc -std=c11 -O2 -Wall -Wextra -Werror @fixtureFlags ('-I'+$native) ('-I'+$producer) (Join-Path $proxy 'proxy_reset_probe.c') -lgdi32 -luser32 -o $fixture
  if($LASTEXITCODE-ne0){throw 'Pinned owned application fixture compilation failed'}
  $fixtureSha=(Get-FileHash -LiteralPath $fixture).Hash
  $pin=@();for($i=0;$i-lt32;$i++){$pin+=('0x'+$fixtureSha.Substring($i*2,2))}
  ('static const unsigned char owned_image_sha256[32]={'+($pin-join',')+'};')|Set-Content -LiteralPath (Join-Path $out 'owned_application_pin.h') -Encoding ascii
  $flags+='-DCV_OWNED_APPLICATION_FIXTURE';$flags+=('-I'+$out);$diagnosticSources+=(Join-Path $proxy 'owned_application_fixture.c')
 }
 $generated=Join-Path $out 'producer.c';$python=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
 & $python -X utf8 (Join-Path $producer 'generate_producer.py') $generated
 if($LASTEXITCODE-ne0){throw 'Producer generation failed'}
 & $zig cc @flags -shared (Join-Path $proxy 'proxy.c') (Join-Path $proxy 'proxy_exports.S') (Join-Path $proxy 'proxy_exports.def') $generated (Join-Path $native 'observer.c') (Join-Path $native 'viewmodel.c') (Join-Path $native 'reset_packet.c') (Join-Path $native 'program_gate.c') @diagnosticSources $object @diagnosticLibraries -lbcrypt -o (Join-Path $out 'opengl32.dll')
 if($LASTEXITCODE-ne0){throw 'OpenGL proxy compilation failed'}
 Copy-Item -LiteralPath (Join-Path $proxy 'original-exports.json') -Destination $out
 [ordered]@{purpose=$(if($TrainingPreview){'manual-training-viewmodel-preview'}elseif($OwnedApplicationFixture){'owned-executable-only-application-fixture-never-deploy'}else{'application-local-opengl-proxy'});dllSha256=(Get-FileHash -LiteralPath (Join-Path $out 'opengl32.dll')).Hash;controllerSha256=$controllerSha;originalExports=$exports.entries.Count;serialPreview=[bool]$SerialPreview;resetDiagnostic=[bool]$ResetDiagnostic;ownedApplicationFixture=[bool]$OwnedApplicationFixture;trainingPreview=[bool]$TrainingPreview;fixtureProbeSha256=$fixtureSha;runtimeInstalled=$false;fovApplied=$false;gdiSwapBuffersRouted=$false;drawApplicationLinked=[bool]$ViewmodelApplication;drawCensus=[bool]$DrawCensus;materialSamples=[bool]$MaterialSamples;weaponMaterialSamples=[bool]$WeaponMaterialSamples;localMaterialPreview=[bool]$LocalMaterialPreview;localSkinPacks=[bool]$LocalSkinPacks;weaponMeshCapture=[bool]$WeaponMeshCapture;foregroundBatchTrace=[bool]$ForegroundBatchTrace;foregroundPoseSamples=[bool]$ForegroundPoseSamples;knifeMeshDiagnostic=[bool]$KnifeMeshDiagnostic;knifeRigDiagnostic=[bool]$KnifeRigDiagnostic;knifeModelPreview=[bool]$KnifeModelPreview;csKnifeRigPreview=[bool]$CsKnifeRigPreview;csKnifeActionPackSha256=$(if($CsKnifeRigPreview){$CsKnifeActionPackSha256.ToUpperInvariant()}else{$null});knifeModelResourceSha256=$KnifeModelResourceSha256;gameAccepted=$false}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding utf8
 Write-Output $out
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$priorGlobal;$env:ZIG_LOCAL_CACHE_DIR=$priorLocal}
