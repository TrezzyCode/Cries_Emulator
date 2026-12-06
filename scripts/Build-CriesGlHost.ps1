[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-gl-host-v2',[switch]$TypedExtras,[switch]$ContextLocalOverlaps,[switch]$SerialPreview)
$ErrorActionPreference='Stop'
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
if($SerialPreview-and$ContextLocalOverlaps){throw 'Serial preview and independent overlaps are mutually exclusive'}
if($SerialPreview-and-not$TypedExtras){throw 'Serial diagnostic requires compiler-typed extra API forwarding'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$out=Join-Path $root ('build\'+$BuildName)
if(Test-Path -LiteralPath $out){throw 'Use a fresh host build directory'}
New-Item -ItemType Directory -Path $out|Out-Null
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip')).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$hostSource=Join-Path $root 'src\Cries.GLHost';$producer=Join-Path $root 'src\Cries.GLProducer';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$priorGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$priorLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $root '.tools\zig\cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 $flags=@('-std=c11','-O2','-Wall','-Wextra','-Werror',('-I'+$hostSource),('-I'+$producer),('-I'+$native))
 $extraObjects=@()
 if($ContextLocalOverlaps){$flags+='-DCV_CONTEXT_LOCAL_OVERLAP'}
 if($SerialPreview){$flags+='-DCV_SERIAL_HOST_PREVIEW'}
 if($TypedExtras){
  $object=Join-Path $out 'typed_extras.obj'
  & $zig c++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -c (Join-Path $producer 'typed_extras.cpp') -o $object
  if($LASTEXITCODE-ne0){throw 'Compiler-typed extra API forwarding compilation failed'}
  $flags+='-DCV_TYPED_EXTRA_CALLS';$extraObjects+=$object
 }
 # This is the read-only diagnostic host, not the separate draw-application DLL.
 & $zig cc @flags -shared -DCRIES_VM_BUILD (Join-Path $producer 'producer.c') (Join-Path $producer 'import_binder.c') (Join-Path $hostSource 'host_binder.c') (Join-Path $hostSource 'host_bootstrap.c') (Join-Path $native 'observer.c') (Join-Path $native 'viewmodel.c') (Join-Path $native 'reset_packet.c') (Join-Path $native 'program_gate.c') @extraObjects -lbcrypt -o (Join-Path $out 'Cries.GLHost.dll') "-Wl,--out-implib,$out\Cries.GLHost.lib"
 if($LASTEXITCODE-ne0){throw 'Read-only native host compilation failed'}
 [ordered]@{purpose='read-only-host-diagnostic';dllSha256=(Get-FileHash -LiteralPath (Join-Path $out 'Cries.GLHost.dll')).Hash;typedExtras=[bool]$TypedExtras;contextLocalOverlaps=[bool]$ContextLocalOverlaps;serialPreview=[bool]$SerialPreview;runtimeInstalled=$false;fovApplied=$false;drawApplicationLinked=$false}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding UTF8
 Write-Output $out
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$priorGlobal;$env:ZIG_LOCAL_CACHE_DIR=$priorLocal}
