[CmdletBinding()]
param([string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if(-not$OutputDirectory){$OutputDirectory=Join-Path $root ('build\texture-check-'+[guid]::NewGuid().ToString('N'))}
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$files=@('render_texture.c','observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $native $_}
$probe=if($Gpu){'render_texture_gl_probe'}else{'render_texture_tests'};$exe=Join-Path $OutputDirectory ($probe+'.exe')
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD @files (Join-Path $native ($probe+'.c')) -lbcrypt -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Texture fixture compilation failed'}
& $exe;if($LASTEXITCODE-ne0){throw 'Texture fixture failed'}
if(-not$Gpu){
 $csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$managed=Join-Path $OutputDirectory 'texture-audit.exe'
 & $csc /nologo /target:exe /optimize+ "/out:$managed" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\ProgramAudit.cs') (Join-Path $root 'src\Cries.FovTraining\DrawCensusWire.cs') (Join-Path $root 'src\Cries.FovTraining\RenderTextureAuditTests.cs')
 if($LASTEXITCODE-ne0){throw 'Texture transport fixture compile failed'}
 & $managed;if($LASTEXITCODE-ne0){throw 'Texture transport fixture failed'}
}
