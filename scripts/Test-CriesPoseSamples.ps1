[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh pose diagnostic output required'};New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe';$exe=Join-Path $out 'pose-sample-gpu.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCV_POSE_SAMPLE_TESTS (Join-Path $native 'mesh_capture.c') (Join-Path $native 'pose_sample.c') (Join-Path $native 'mesh_capture_gl_probe.c') -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Pose GPU probe compilation failed'}
if($Gpu){& $exe | Tee-Object -FilePath (Join-Path $out 'pose-gpu-report.json');if($LASTEXITCODE-ne0){throw 'Pose GPU probe failed'}}else{'{"compiled":true,"gpuExecution":"not-run","reason":"Opt in using -Gpu on OpenGL4.5 driver"}'|Set-Content -LiteralPath (Join-Path $out 'pose-gpu-report.json')}
