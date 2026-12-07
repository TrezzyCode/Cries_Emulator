[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh model composite output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$exe=Join-Path $out 'skinned-composite-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'skinned_preview.c') (Join-Path $native 'skinned_target.c') (Join-Path $native 'skinned_composite.c') (Join-Path $native 'skinned_composite_probe.c') -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Owned model compositor compilation failed'}
if($Gpu){
 & $exe | Tee-Object -FilePath (Join-Path $out 'composite-gpu.json')
 if($LASTEXITCODE-ne0){throw 'Owned model compositor checks failed'}
}else{'{"compiled":true,"gpuExecution":"not-run","reason":"Opt in using -Gpu on OpenGL4.5 driver","runtimeInstalled":false}'|Set-Content -LiteralPath (Join-Path $out 'composite-gpu.json')}
