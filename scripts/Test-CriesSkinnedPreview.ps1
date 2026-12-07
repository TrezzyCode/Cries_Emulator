[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Use a fresh diagnostic output directory'};New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe';$exe=Join-Path $out 'skinned-preview-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'skinned_preview.c') (Join-Path $native 'skinned_preview_probe.c') -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Skinned diagnostic compilation failed'}
& $exe --logic | Tee-Object -FilePath (Join-Path $out 'logic-report.json');if($LASTEXITCODE-ne0){throw 'Skinned diagnostic bounds checks failed'}
if($Gpu){& $exe | Tee-Object -FilePath (Join-Path $out 'gpu-report.json');if($LASTEXITCODE-ne0){throw 'Owned GPU skinning fixture failed'}}else{'{"gpuExecution":"not-run","compiled":true,"reason":"Opt in with -Gpu on OpenGL 4.5 driver"}' | Set-Content -LiteralPath (Join-Path $out 'gpu-report.json')}
if($Gpu){
 $pythonFallback=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
 $pythonPath=if(Test-Path -LiteralPath $pythonFallback){$pythonFallback}else{(Get-Command python -ErrorAction Stop).Source}
 & $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesViewmodelSequence.py') --gpu-probe $exe --output (Join-Path $out 'visibility')
 if($LASTEXITCODE-ne0){throw 'Owned GPU sequence visibility/legacy checks failed'}
}
