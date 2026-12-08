[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu,[string]$PrivateActionPack,[string[]]$PrivateArmGeometry)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh rig playback output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$n=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$common=@('observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $n $_}
$intent=Join-Path $out 'rig-intent-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $n 'rig_intent.c') (Join-Path $n 'rig_intent_tests.c') -o $intent
if($LASTEXITCODE-ne0){throw 'Cosmetic intent compilation failed'}
& $intent|Tee-Object -FilePath (Join-Path $out 'intent.json');if($LASTEXITCODE-ne0){throw 'Cosmetic intent checks failed'}
$scene=Join-Path $out 'rig-scene-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $n 'rig_scene.c') (Join-Path $n 'rig_scene_tests.c') (Join-Path $n 'skinned_preview.c') -lopengl32 -o $scene
if($LASTEXITCODE-ne0){throw 'Rig scene compilation failed'}
& $scene|Tee-Object -FilePath (Join-Path $out 'scene.json');if($LASTEXITCODE-ne0){throw 'Rig scene checks failed'}
$pack=Join-Path $out 'rig-action-pack-tests.exe'
$packFiles=@('rig_action_pack.c','rig_action_pack_tests.c','rig_scene.c','skinned_preview.c')|ForEach-Object {Join-Path $n $_}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD @packFiles @common -lopengl32 -lbcrypt -o $pack
if($LASTEXITCODE-ne0){throw 'Rig action pack compilation failed'}
$privateArgs=@();if($PrivateActionPack){$privateArgs+=(Resolve-Path -LiteralPath $PrivateActionPack).Path}
& $pack @privateArgs|Tee-Object -FilePath (Join-Path $out 'pack.json');if($LASTEXITCODE-ne0){throw 'Rig action pack checks failed'}
$policy=Join-Path $out 'rig-group-policy-tests.exe'
$policyFiles=@('rig_group_policy.c','rig_group_policy_tests.c','knife_rig_relation.c','training_policy.c')|ForEach-Object {Join-Path $n $_}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_TRAINING_PREVIEW -DCV_RELEASE_VIEWMODEL @policyFiles @common -lbcrypt -o $policy
if($LASTEXITCODE-ne0){throw 'Rig group policy compilation failed'}
$armArgs=@();if($PrivateArmGeometry){$armArgs=@($PrivateArmGeometry|ForEach-Object {(Resolve-Path -LiteralPath $_).Path})}
& $policy @armArgs|Tee-Object -FilePath (Join-Path $out 'policy.json');if($LASTEXITCODE-ne0){throw 'Rig group policy checks failed'}
$probe=Join-Path $out 'rig-player-probe.exe'
$playerFiles=@('rig_player.c','rig_player_probe.c','rig_action_pack.c','rig_scene.c','skinned_preview.c','skinned_target.c','skinned_composite.c')|ForEach-Object {Join-Path $n $_}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD @playerFiles @common -lbcrypt -luser32 -lgdi32 -lopengl32 -o $probe
if($LASTEXITCODE-ne0){throw 'Rig player GPU compilation failed'}
if($Gpu){
 & $probe|Tee-Object -FilePath (Join-Path $out 'owned-gpu.json');if($LASTEXITCODE-ne0){throw 'Owned rig GPU checks failed'}
 if($PrivateActionPack){& $probe @privateArgs (Join-Path $out 'inspect-middle.rgba')|Tee-Object -FilePath (Join-Path $out 'private-gpu.json');if($LASTEXITCODE-ne0){throw 'Private CS rig GPU checks failed'}}
}else{'{"compiled":true,"gpuExecution":"not-run","runtimeInstalled":false}'|Set-Content (Join-Path $out 'owned-gpu.json') -Encoding ascii}

