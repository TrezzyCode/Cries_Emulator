[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[string]$PrivateKnifeGeometry)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory)
if(Test-Path -LiteralPath $out){throw 'Fresh knife-policy output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$exe=Join-Path $out 'knife-mesh-policy-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'knife_mesh_policy.c') (Join-Path $native 'knife_mesh_policy_tests.c') -o $exe
if($LASTEXITCODE-ne0){throw 'Knife diagnostic policy compilation failed'}
& $exe | Tee-Object -FilePath (Join-Path $out 'policy.json')
if($LASTEXITCODE-ne0){throw 'Knife diagnostic policy checks failed'}
$relation=Join-Path $out 'knife-rig-relation-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'knife_rig_relation.c') (Join-Path $native 'knife_rig_relation_tests.c') -o $relation
if($LASTEXITCODE-ne0){throw 'Knife/arm read relation compilation failed'}
& $relation | Tee-Object -FilePath (Join-Path $out 'rig-relation.json')
if($LASTEXITCODE-ne0){throw 'Knife/arm read relation checks failed'}$producer=Join-Path $root 'src\Cries.GLProducer'
$mechanism=Join-Path $out 'knife-rig-capture-probe.exe'
$files=@('knife_rig_capture_probe.c','knife_rig_relation.c','knife_mesh_policy.c','mesh_capture.c','observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $native $_}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_KNIFE_MESH_DIAGNOSTIC -DCV_KNIFE_RIG_DIAGNOSTIC ('-I'+$native) ('-I'+$producer) @files -lbcrypt -o $mechanism
if($LASTEXITCODE-ne0){throw 'Knife/arm capture mechanism compilation failed'}
$fixtureArgs=@();if($PrivateKnifeGeometry){$fixtureArgs+=(Resolve-Path -LiteralPath $PrivateKnifeGeometry).Path}
& $mechanism @fixtureArgs | Tee-Object -FilePath (Join-Path $out 'rig-capture-mechanism.json')
if($LASTEXITCODE-ne0){throw 'Knife/arm capture mechanism checks failed'}