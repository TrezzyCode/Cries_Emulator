[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory -Path $out -Force|Out-Null
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$test=if($Gpu){'material_binding_gl_probe'}else{'material_samples_tests'};$exe=Join-Path $out ($test+'.exe')
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'material_samples.c') (Join-Path $native 'material_binding.c') (Join-Path $native ($test+'.c')) -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Material sample compilation failed'}
& $exe;if($LASTEXITCODE-ne0){throw 'Material sample checks failed'}
if(-not$Gpu){
 $transport=Join-Path $out 'material-transport.exe';$payload=Join-Path $out 'native-payload.bin'
 & $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_DRAW_CENSUS -DCV_MATERIAL_SAMPLES (Join-Path $native 'draw_census.c') (Join-Path $native 'program_audit.c') (Join-Path $native 'draw_census_transport_probe.c') -o $transport
 if($LASTEXITCODE-ne0){throw 'Material transport compilation failed'}
 & $transport $payload;if($LASTEXITCODE-ne0){throw 'Material transport checks failed'}
 $csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$managed=Join-Path $out 'material-wire-tests.exe'
 & $csc /nologo /target:exe /optimize+ "/out:$managed" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\DrawCensusWire.cs') (Join-Path $root 'src\Cries.FovTraining\MaterialSampleWireTests.cs')
 if($LASTEXITCODE-ne0){throw 'Material wire compilation failed'}
 & $managed ($payload+'.material');if($LASTEXITCODE-ne0){throw 'Material wire checks failed'}
}
