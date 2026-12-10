[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu,[string]$PrivateActionPack,[string[]]$PrivateGeometry)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if([bool]$PrivateActionPack-ne[bool]$PrivateGeometry-or($PrivateGeometry-and$PrivateGeometry.Count-ne3)){throw 'Explicit pack and Knife/hands/sleeves sample triplet required'}
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh CS join output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$python=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe';if(-not(Test-Path -LiteralPath $python)){$python=(Get-Command python -ErrorAction Stop).Source}
$fixture=Join-Path $out 'owned-action-pack.bin'
$json=& $python -X utf8 (Join-Path $PSScriptRoot 'Build-CriesOwnedRigFixture.py') --output $fixture
if($LASTEXITCODE-ne0){throw 'Owned rig fixture build failed'}
$proof=$json|ConvertFrom-Json
$embedding=& (Join-Path $PSScriptRoot 'Build-CriesRigResource.ps1') -Resource $fixture -Sha256 $proof.sha256 -OutputDirectory (Join-Path $out 'owned-resource')
$n=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$files=@('cs_rig_join_gpu_probe.c','rig_player.c','rig_action_pack.c','rig_intent.c','rig_scene.c','rig_group_policy.c','rig_camera.c','skinned_preview.c','skinned_target.c','skinned_composite.c','skinned_direct_gl.c','knife_preview_channel.c','knife_rig_relation.c','knife_signature.c','training_policy.c','mesh_capture.c','observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $n $_}
function Compile-Join([string]$Assembly,[string]$Exe){
 & $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_SKIN_DIRECT_GL -DCV_TRAINING_PREVIEW -DCV_RELEASE_VIEWMODEL ('-I'+$n) ('-I'+(Join-Path $root 'src\Cries.GLProducer')) @files $Assembly -lbcrypt -luser32 -lgdi32 -lopengl32 -o $Exe
 if($LASTEXITCODE-ne0){throw 'CS rig producer join compilation failed'}
}
$exe=Join-Path $out 'cs-rig-join-owned.exe';Compile-Join $embedding.assembly $exe
if($Gpu){& $exe|Tee-Object -FilePath (Join-Path $out 'owned-gpu.json');if($LASTEXITCODE-ne0){throw 'Owned CS fallback checks failed'}}else{'{"compiled":true,"gpuExecution":"not-run","runtimeInstalled":false}'|Set-Content (Join-Path $out 'owned-gpu.json') -Encoding ascii}
if($PrivateActionPack){
 $sha=(Get-FileHash -LiteralPath $PrivateActionPack).Hash
 $private=& (Join-Path $PSScriptRoot 'Build-CriesRigResource.ps1') -Resource $PrivateActionPack -Sha256 $sha -OutputDirectory (Join-Path $out 'private-resource')
 $privateExe=Join-Path $out 'cs-rig-join-private.exe';Compile-Join $private.assembly $privateExe
 if($Gpu){$argsForProbe=@($PrivateGeometry|ForEach-Object {(Resolve-Path -LiteralPath $_).Path});& $privateExe @argsForProbe|Tee-Object -FilePath (Join-Path $out 'private-gpu.json');if($LASTEXITCODE-ne0){throw 'Private CS group join checks failed'}}
}
