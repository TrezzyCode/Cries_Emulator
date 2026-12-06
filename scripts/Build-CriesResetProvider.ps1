[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-reset-provider-v1')
$ErrorActionPreference='Stop'
if($BuildName-notmatch'^[A-Za-z0-9][A-Za-z0-9._-]*$'){throw 'Invalid build name'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path;$out=Join-Path $root ('build\'+$BuildName)
if(Test-Path -LiteralPath $out){throw 'Use a fresh reset provider build directory'}
New-Item -ItemType Directory -Path $out|Out-Null
$source=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip')).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$priorGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$priorLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $root '.tools\zig\cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 $flags=@('-std=c11','-O2','-Wall','-Wextra','-Werror')
 $library=Join-Path $out 'Cries.ResetProvider.lib'
 & $zig cc @flags -shared -DCRIES_VM_BUILD (Join-Path $source 'reset_packet.c') (Join-Path $source 'reset_reader.c') (Join-Path $source 'observer.c') (Join-Path $source 'viewmodel.c') (Join-Path $source 'program_gate.c') -lbcrypt -o (Join-Path $out 'Cries.ResetProvider.dll') "-Wl,--out-implib,$library"
 if($LASTEXITCODE-ne0){throw 'Reset reader/cache compilation failed'}
 & $zig cc @flags (Join-Path $source 'reset_packet_tests.c') $library -o (Join-Path $out 'reset-packet-tests.exe')
 if($LASTEXITCODE-ne0){throw 'Reset cache fixture compilation failed'}
 if(Test-Path -LiteralPath (Join-Path $source 'reset_gl_probe.c')){
  & $zig cc @flags (Join-Path $source 'reset_gl_probe.c') $library -lopengl32 -lgdi32 -luser32 -o (Join-Path $out 'reset-gl-probe.exe')
  if($LASTEXITCODE-ne0){throw 'Reset reader actual GPU fixture compilation failed'}
 }
 [ordered]@{purpose='reset reader/calibration candidate, no host application';nativeSha256=(Get-FileHash -LiteralPath (Join-Path $out 'Cries.ResetProvider.dll')).Hash;runtimeInstalled=$false;fovApplied=$false}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding UTF8
 Write-Output $out
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$priorGlobal;$env:ZIG_LOCAL_CACHE_DIR=$priorLocal}
