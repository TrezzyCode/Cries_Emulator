[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$archive=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip'
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Pinned compiler archive mismatch'}
$source=Join-Path $root 'src\Cries.Viewmodel.Native'
$output=Join-Path $root 'build\native-viewmodel-v1'
New-Item -ItemType Directory -Path $output -Force|Out-Null
$cache=Join-Path $root '.tools\zig\cache'
$previousGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$previousLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=$cache;$env:ZIG_LOCAL_CACHE_DIR=Join-Path $cache 'local'
 $common=@('-std=c11','-O2','-Wall','-Wextra','-Werror')
 $dll=Join-Path $output 'Cries.Viewmodel.Native.dll'
 $import=Join-Path $output 'Cries.Viewmodel.Native.lib'
 & $zig cc @common -shared -DCRIES_VM_BUILD (Join-Path $source 'viewmodel.c') -o $dll "-Wl,--out-implib,$import"
 if($LASTEXITCODE-ne0){throw 'Native viewmodel DLL build failed'}
 & $zig cc @common (Join-Path $source 'contract_tests.c') $import -o (Join-Path $output 'contract-tests.exe')
 if($LASTEXITCODE-ne0){throw 'Native contract build failed'}
 & $zig cc @common (Join-Path $source 'opengl_probe.c') $import -lopengl32 -lgdi32 -luser32 -o (Join-Path $output 'opengl-probe.exe')
 if($LASTEXITCODE-ne0){throw 'OpenGL probe build failed'}
 Write-Output ('Built research-only viewmodel module and probe: '+$output)
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$previousGlobal;$env:ZIG_LOCAL_CACHE_DIR=$previousLocal}
