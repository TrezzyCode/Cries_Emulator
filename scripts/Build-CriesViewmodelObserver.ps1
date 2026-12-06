[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-viewmodel-observer-v1')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip') -Algorithm SHA256).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$source=Join-Path $root 'src\Cries.Viewmodel.Native'
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$out=Join-Path $root ('build\'+$BuildName)
New-Item -ItemType Directory -Path $out -Force|Out-Null
$globalBefore=$env:ZIG_GLOBAL_CACHE_DIR;$localBefore=$env:ZIG_LOCAL_CACHE_DIR
try {
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $root '.tools\zig\cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 $flags=@('-std=c11','-O2','-Wall','-Wextra','-Werror')
 $library=Join-Path $out 'Cries.Viewmodel.Observer.lib'
 & $zig cc @flags -shared -DCRIES_VM_BUILD (Join-Path $source 'viewmodel.c') (Join-Path $source 'observer.c') (Join-Path $source 'reset_packet.c') (Join-Path $source 'program_gate.c') -lbcrypt -o (Join-Path $out 'Cries.Viewmodel.Observer.dll') "-Wl,--out-implib,$library"
 if($LASTEXITCODE-ne0){throw 'Observer DLL compilation failed'}
 foreach($target in @(@('contract_tests.c','contract-tests.exe'),@('observer_tests.c','observer-tests.exe'))){
  if(Test-Path -LiteralPath (Join-Path $source $target[0])){
   & $zig cc @flags (Join-Path $source $target[0]) $library -o (Join-Path $out $target[1])
   if($LASTEXITCODE-ne0){throw ('Compilation failed: '+$target[0])}
  }
 }
 if(Test-Path -LiteralPath (Join-Path $source 'observer_opengl_probe.c')){
  & $zig cc @flags (Join-Path $source 'observer_opengl_probe.c') $library -lopengl32 -lgdi32 -luser32 -o (Join-Path $out 'observer-opengl-probe.exe')
  if($LASTEXITCODE-ne0){throw 'Observed OpenGL probe compilation failed'}
 }
 Write-Output $out
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$globalBefore;$env:ZIG_LOCAL_CACHE_DIR=$localBefore}
