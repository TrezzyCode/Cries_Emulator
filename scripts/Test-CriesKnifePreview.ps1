[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu,[string]$PrivateGeometry,[string]$PrivateModelResource)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if([bool]$PrivateGeometry-ne[bool]$PrivateModelResource-or(($PrivateGeometry-or$PrivateModelResource)-and-not$Gpu)){throw 'Explicit private geometry/resource pair requires GPU opt-in'}
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh knife preview QA output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$channel=Join-Path $out 'knife-channel-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'knife_preview_channel_tests.c') -o $channel
if($LASTEXITCODE-ne0){throw 'Knife control compilation failed'}
& $channel | Tee-Object -FilePath (Join-Path $out 'channel.json');if($LASTEXITCODE-ne0){throw 'Knife control checks failed'}
$shared=@('knife_resource.c','knife_mount.c','skinned_preview.c','skinned_direct_gl.c','observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $native $_}
$resourceTest=Join-Path $out 'knife-resource-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_SKIN_DIRECT_GL @shared (Join-Path $native 'knife_resource_tests.c') -lbcrypt -o $resourceTest
if($LASTEXITCODE-ne0){throw 'Rigid resource checks compilation failed'}
& $resourceTest | Tee-Object -FilePath (Join-Path $out 'resource.json');if($LASTEXITCODE-ne0){throw 'Rigid resource checks failed'}
$probe=Join-Path $out 'knife-channel-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -municode (Join-Path $native 'knife_preview_channel.c') (Join-Path $native 'knife_preview_channel_probe.c') -o $probe
if($LASTEXITCODE-ne0){throw 'Knife channel probe compilation failed'}
$managed=Join-Path $out 'knife-transport-tests.exe'
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /optimize+ /main:Cries.FovTraining.KnifePreviewTests "/out:$managed" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\KnifePreviewChannel.cs') (Join-Path $root 'src\Cries.FovTraining\KnifePreviewTests.cs')
if($LASTEXITCODE-ne0){throw 'Knife managed transport compilation failed'}
& $managed $probe $out | Tee-Object -FilePath (Join-Path $out 'transport.json');if($LASTEXITCODE-ne0){throw 'Knife managed transport failed'}
$selectionTest=Join-Path $out 'local-skin-selection-tests.exe'
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /optimize+ /main:Cries.FovTraining.LocalSkinSelectionTests "/out:$selectionTest" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\LocalSkinSelection.cs') (Join-Path $root 'src\Cries.FovTraining\LocalSkinSelectionTests.cs')
if($LASTEXITCODE-ne0){throw 'Local skin selection compilation failed'}
& $selectionTest | Tee-Object -FilePath (Join-Path $out 'local-skin-selection.json');if($LASTEXITCODE-ne0){throw 'Local skin selection checks failed'}
if($PrivateModelResource){$raw=[IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $PrivateModelResource).Path);if($raw.Length-gt1048576){throw 'Private resource capacity'}}else{
 # Authored triangle, without external models or game data.
 $raw=New-Object byte[] 308;[Buffer]::BlockCopy([uint32[]]@(0x314d4b43,1,3,3,180,0,0,0),0,$raw,0,32)
 [Buffer]::BlockCopy([single[]]@(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1),0,$raw,32,64)
 for($i=0;$i-lt3;$i++){$x=if($i-eq1){[single].2}else{[single]0};$y=if($i-eq2){[single].2}else{[single]0};[Buffer]::BlockCopy([single[]]@($x,$y,0,0,0,1,1,0,0,0),0,$raw,(128+$i*56),40)}
 [Buffer]::BlockCopy([uint32[]]@(0,1,2),0,$raw,296,12);$sha=[Security.Cryptography.SHA256]::Create();try{$digest=$sha.ComputeHash($raw,128,180)}finally{$sha.Dispose()};[Buffer]::BlockCopy($digest,0,$raw,96,32)
}
$resource=Join-Path $out 'owned_knife_resource.c'
('#include <stdint.h>'+[Environment]::NewLine+'const uint32_t CvKnifeResourceBytes='+$raw.Length+';'+[Environment]::NewLine+'const unsigned char CvKnifeResourceData[] __attribute__((aligned(16)))={0x'+[BitConverter]::ToString($raw).Replace('-',',0x')+'};')|Set-Content -LiteralPath $resource -Encoding ASCII
$gpuProbe=Join-Path $out 'knife-gpu-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_SKIN_DIRECT_GL ('-I'+$native) ('-I'+(Join-Path $root 'src\Cries.GLProducer')) @shared (Join-Path $native 'mesh_capture.c') (Join-Path $native 'knife_preview_channel.c') (Join-Path $native 'knife_preview_gpu_probe.c') $resource -luser32 -lgdi32 -lopengl32 -lbcrypt -o $gpuProbe
if($LASTEXITCODE-ne0){throw 'Owned knife producer GPU compilation failed'}
if($Gpu){$argsForProbe=@();if($PrivateGeometry){$argsForProbe+=(Resolve-Path -LiteralPath $PrivateGeometry).Path};& $gpuProbe @argsForProbe|Tee-Object -FilePath (Join-Path $out 'producer-gpu.json');if($LASTEXITCODE-ne0){throw 'Owned knife producer GPU checks failed'}}else{'{"compiled":true,"gpuExecution":"not-run","runtimeInstalled":false}'|Set-Content -LiteralPath (Join-Path $out 'producer-gpu.json')}
