[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory)
if(Test-Path -LiteralPath $out){throw 'Fresh submitted-transform check directory required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$unit=Join-Path $out 'submitted-transform-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'submitted_transform.c') (Join-Path $native 'submitted_transform_tests.c') -o $unit
if($LASTEXITCODE-ne0){throw 'Submitted-transform logic probe compilation failed'}
& $unit | Tee-Object -FilePath (Join-Path $out 'logic-report.json')
if($LASTEXITCODE-ne0){throw 'Submitted-transform logic probe failed'}
$probe=Join-Path $out 'submitted-transform-gpu.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'submitted_transform.c') (Join-Path $native 'submitted_transform_gl_probe.c') -luser32 -lgdi32 -lopengl32 -o $probe
if($LASTEXITCODE-ne0){throw 'Submitted-transform GPU probe compilation failed'}
if($Gpu){
 & $probe | Tee-Object -FilePath (Join-Path $out 'gpu-report.json')
 if($LASTEXITCODE-ne0){throw 'Submitted-transform GPU probe failed'}
}else{
 '{"compiled":true,"gpuExecution":"not-run","reason":"Opt in using -Gpu on a capable OpenGL driver"}' | Set-Content -LiteralPath (Join-Path $out 'gpu-report.json')
}
