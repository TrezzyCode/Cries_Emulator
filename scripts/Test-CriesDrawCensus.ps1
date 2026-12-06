[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory -Path $out -Force|Out-Null
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$exe=Join-Path $out 'draw-census-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'draw_census.c') (Join-Path $native 'draw_census_tests.c') -o $exe
if($LASTEXITCODE-ne0){throw 'Census core compilation failed'}
& $exe;if($LASTEXITCODE-ne0){throw 'Census core checks failed'}
$transport=Join-Path $out 'draw-census-transport.exe';$payload=Join-Path $out 'native-payload.bin'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_DRAW_CENSUS (Join-Path $native 'draw_census.c') (Join-Path $native 'program_audit.c') (Join-Path $native 'draw_census_transport_probe.c') -o $transport
if($LASTEXITCODE-ne0){throw 'Census native transport compilation failed'}
& $transport $payload|Tee-Object -FilePath (Join-Path $out 'native-transport-report.json');if($LASTEXITCODE-ne0){throw 'Census native transport checks failed'}
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$managed=Join-Path $out 'draw-census-wire-tests.exe'
$sources=@('ProgramAudit.cs','DrawCensusWire.cs','DrawCensusWireTests.cs')|ForEach-Object {Join-Path $root ('src\Cries.FovTraining\'+$_)}
& $csc /nologo /target:exe /optimize+ "/out:$managed" /reference:System.Core.dll /reference:System.Web.Extensions.dll $sources
if($LASTEXITCODE-ne0){throw 'Census wire compilation failed'}
& $managed $payload;if($LASTEXITCODE-ne0){throw 'Census wire checks failed'}
