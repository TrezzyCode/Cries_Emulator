[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory)
if(Test-Path -LiteralPath $out){throw 'Fresh knife-policy output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$exe=Join-Path $out 'knife-mesh-policy-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'knife_mesh_policy.c') (Join-Path $native 'knife_mesh_policy_tests.c') -o $exe
if($LASTEXITCODE-ne0){throw 'Knife diagnostic policy compilation failed'}
& $exe | Tee-Object -FilePath (Join-Path $out 'policy.json')
if($LASTEXITCODE-ne0){throw 'Knife diagnostic policy checks failed'}
