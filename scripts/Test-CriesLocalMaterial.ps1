[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory -Path $out -Force|Out-Null
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$test=if($Gpu){'local_material_gl_probe'}else{'local_material_tests'};$exe=Join-Path $out ($test+'.exe')
$sources=@('local_material.c');if($Gpu){$sources+=@('draw_apply.c','viewmodel.c','program_gate.c')}
$files=@($sources|ForEach-Object {Join-Path $native $_})
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD @files (Join-Path $native ($test+'.c')) -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Local material compilation failed'}
& $exe|Tee-Object -FilePath (Join-Path $out 'report.json');if($LASTEXITCODE-ne0){throw 'Local material checks failed'}
if(-not$Gpu){
 $policy=Join-Path $out 'local-material-policy.exe'
 & $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD (Join-Path $native 'local_material_policy.c') (Join-Path $native 'render_trim.c') (Join-Path $native 'local_material_policy_tests.c') -o $policy
 if($LASTEXITCODE-ne0){throw 'Local material policy compilation failed'}
 & $policy|Tee-Object -FilePath (Join-Path $out 'policy-report.json');if($LASTEXITCODE-ne0){throw 'Local material policy checks failed'}
 $transport=Join-Path $out 'local-material-transport.exe';$payload=Join-Path $out 'native-payload.bin'
 & $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_DRAW_CENSUS -DCV_LOCAL_MATERIAL_PREVIEW (Join-Path $native 'draw_census.c') (Join-Path $native 'program_audit.c') (Join-Path $native 'draw_census_transport_probe.c') -o $transport
 if($LASTEXITCODE-ne0){throw 'Local material transport compilation failed'}
 & $transport $payload;if($LASTEXITCODE-ne0){throw 'Local material transport checks failed'}
 $csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$managed=Join-Path $out 'local-material-audit.exe'
 & $csc /nologo /target:exe /optimize+ "/out:$managed" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\ProgramAudit.cs') (Join-Path $root 'src\Cries.FovTraining\DrawCensusWire.cs') (Join-Path $root 'src\Cries.FovTraining\LocalMaterialAuditTests.cs')
 if($LASTEXITCODE-ne0){throw 'Local material audit compilation failed'}
 & $managed ($payload+'.local');if($LASTEXITCODE-ne0){throw 'Local material audit checks failed'}
}
