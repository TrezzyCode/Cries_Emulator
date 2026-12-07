[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory)
if(Test-Path -LiteralPath $out){throw 'Fresh submitted-recorder output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$exe=Join-Path $out 'submitted-record-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'submitted_record.c') (Join-Path $native 'submitted_record_tests.c') -o $exe
if($LASTEXITCODE-ne0){throw 'Submitted-recorder core compilation failed'}
& $exe | Tee-Object -FilePath (Join-Path $out 'recorder-core.json')
if($LASTEXITCODE-ne0){throw 'Submitted-recorder core checks failed'}
