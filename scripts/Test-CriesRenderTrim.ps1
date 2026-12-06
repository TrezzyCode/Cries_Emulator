[CmdletBinding()]
param([string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if(-not$OutputDirectory){$OutputDirectory=Join-Path $root ('build\trim-check-'+[guid]::NewGuid().ToString('N'))}
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$probe=if($Gpu){'render_trim_gl_probe'}else{'render_trim_tests'};$exe=Join-Path $OutputDirectory ($probe+'.exe')
$extra=@();if($Gpu){$extra=@('observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object{Join-Path $native $_}}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD (Join-Path $native 'render_trim.c') (Join-Path $native 'render_trim_raw.c') (Join-Path $native ($probe+'.c')) @extra -lbcrypt -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Render trim fixture compilation failed'}
& $exe;if($LASTEXITCODE-ne0){throw 'Render trim fixture failed'}
if(-not$Gpu){
 $attachmentExe=Join-Path $OutputDirectory 'render_trim_attachment_tests.exe'
 & $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD (Join-Path $native 'render_trim_raw.c') (Join-Path $native 'render_trim_attachment_tests.c') -luser32 -lgdi32 -lopengl32 -o $attachmentExe
 if($LASTEXITCODE-ne0){throw 'Attachment boundary compilation failed'}
 & $attachmentExe;if($LASTEXITCODE-ne0){throw 'Attachment boundary fixture failed'}
}
