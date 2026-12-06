[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip') -Algorithm SHA256).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$source=Join-Path $root 'src\Cries.GLProducer';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$out=Join-Path $root 'build\native-gl-producer-v1';New-Item -ItemType Directory -Path $out -Force|Out-Null
$priorGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$priorLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $root '.tools\zig\cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 $flags=@('-std=c11','-O2','-Wall','-Wextra','-Werror',('-I'+$native))
 $library=Join-Path $out 'Cries.GLRecorder.lib'
 & $zig cc @flags -shared -DCRIES_VM_BUILD (Join-Path $source 'producer.c') (Join-Path $source 'import_binder.c') (Join-Path $native 'observer.c') (Join-Path $native 'viewmodel.c') (Join-Path $native 'reset_packet.c') (Join-Path $native 'program_gate.c') -lbcrypt -o (Join-Path $out 'Cries.GLRecorder.dll') "-Wl,--out-implib,$library"
 if($LASTEXITCODE-ne0){throw 'Read-only GL producer compilation failed'}
 if(Test-Path -LiteralPath (Join-Path $source 'producer_probe.c')){
  & $zig cc @flags (Join-Path $source 'producer_probe.c') $library -lopengl32 -lgdi32 -luser32 -o (Join-Path $out 'producer-probe.exe')
  if($LASTEXITCODE-ne0){throw 'Read-only producer probe compilation failed'}
 }
 Write-Output $out
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$priorGlobal;$env:ZIG_LOCAL_CACHE_DIR=$priorLocal}
