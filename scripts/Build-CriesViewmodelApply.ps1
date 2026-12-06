[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-viewmodel-apply-v1')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip')).Hash -ne '3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$source=Join-Path $root 'src\Cries.Viewmodel.Native'
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$out=Join-Path $root ('build\'+$BuildName)
New-Item -ItemType Directory -Path $out -Force|Out-Null
$beforeGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$beforeLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $root '.tools\zig\cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 $flags=@('-std=c11','-O2','-Wall','-Wextra','-Werror')
 $library=Join-Path $out 'Cries.Viewmodel.Apply.lib'
 & $zig cc @flags -shared -DCRIES_VM_BUILD (Join-Path $source 'viewmodel.c') (Join-Path $source 'observer.c') (Join-Path $source 'program_gate.c') (Join-Path $source 'program_router.c') (Join-Path $source 'draw_apply.c') (Join-Path $source 'runtime_profile.c') (Join-Path $source 'reset_packet.c') (Join-Path $source 'reset_reader.c') -lbcrypt -o (Join-Path $out 'Cries.Viewmodel.Apply.dll') "-Wl,--out-implib,$library"
 if($LASTEXITCODE-ne0){throw 'Draw application compilation failed'}
 & $zig cc @flags (Join-Path $source 'apply_gate_tests.c') $library -o (Join-Path $out 'apply-gate-tests.exe')
 if($LASTEXITCODE-ne0){throw 'Program gate tests compilation failed'}
 & $zig cc @flags (Join-Path $source 'program_router_tests.c') $library -o (Join-Path $out 'program-router-tests.exe')
 if($LASTEXITCODE-ne0){throw 'Program router tests compilation failed'}
 & $zig cc @flags (Join-Path $source 'apply_opengl_probe.c') $library -lopengl32 -lgdi32 -luser32 -o (Join-Path $out 'apply-opengl-probe.exe')
 if($LASTEXITCODE-ne0){throw 'Draw application GPU fixture compilation failed'}
 Write-Output $out
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$beforeGlobal;$env:ZIG_LOCAL_CACHE_DIR=$beforeLocal}
