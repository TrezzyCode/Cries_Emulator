[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory -Path $out -Force|Out-Null
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe';$native=Join-Path $root 'src\Cries.Viewmodel.Native';$probe=Join-Path $out 'local-skin-channel.exe'
$sources=@('local_skin_channel.c','local_skin_channel_probe.c','observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $native $_}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -municode @sources -lbcrypt -o $probe
if($LASTEXITCODE-ne0){throw 'Local skin channel compilation failed'}
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$managed=Join-Path $out 'local-skin-pack-tests.exe'
$managedSources=@('LocalSkinPack.cs','LocalSkinChannel.cs','LocalSkinPackTests.cs')|ForEach-Object {Join-Path $root ('src\Cries.FovTraining\'+$_)}
& $csc /nologo /target:exe /optimize+ "/out:$managed" /reference:System.Core.dll /reference:System.Drawing.dll /reference:System.Web.Extensions.dll $managedSources
if($LASTEXITCODE-ne0){throw 'Local skin pack checks compilation failed'}
& $managed (Join-Path $root 'assets\local-skins\cries-uv-demo-v1') (Join-Path $out 'fixtures') $probe|Tee-Object -FilePath (Join-Path $out 'report.txt')
if($LASTEXITCODE-ne0){throw 'Local skin pack checks failed'}
$gpuExe=Join-Path $out 'local-skin-gpu.exe';$gpuSources=@('local_material.c','local_material_gl_probe.c','draw_apply.c','viewmodel.c','program_gate.c')|ForEach-Object {Join-Path $native $_}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD @gpuSources -luser32 -lgdi32 -lopengl32 -o $gpuExe
if($LASTEXITCODE-ne0){throw 'Local skin GPU fixture compilation failed'}
if($Gpu){
 & $gpuExe (Join-Path $out 'fixtures\native-rgba.bin')|Tee-Object -FilePath (Join-Path $out 'gpu-report.json');if($LASTEXITCODE-ne0){throw 'Local skin GPU fixture failed'}
}else{
 '{"gpuExecution":"not-run","compiled":true,"reason":"Requires an OpenGL 4.5 driver; opt in with -Gpu"}' | Tee-Object -FilePath (Join-Path $out 'gpu-report.json')
}
$transport=Join-Path $out 'skin-audit-transport.exe';$payload=Join-Path $out 'audit-payload.bin'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_DRAW_CENSUS -DCV_LOCAL_MATERIAL_PREVIEW -DCV_LOCAL_SKIN_PACKS (Join-Path $native 'draw_census.c') (Join-Path $native 'local_skin_channel.c') (Join-Path $native 'program_audit.c') (Join-Path $native 'draw_census_transport_probe.c') -o $transport
if($LASTEXITCODE-ne0){throw 'Skin audit transport compilation failed'}
& $transport $payload;if($LASTEXITCODE-ne0){throw 'Skin audit native writer failed'}
$audit=Join-Path $out 'skin-audit-tests.exe'
& $csc /nologo /target:exe /optimize+ "/out:$audit" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\ProgramAudit.cs') (Join-Path $root 'src\Cries.FovTraining\DrawCensusWire.cs') (Join-Path $root 'src\Cries.FovTraining\LocalSkinAuditTests.cs')
if($LASTEXITCODE-ne0){throw 'Skin audit reader compilation failed'}
& $audit ($payload+'.skin');if($LASTEXITCODE-ne0){throw 'Skin audit reader failed'}
