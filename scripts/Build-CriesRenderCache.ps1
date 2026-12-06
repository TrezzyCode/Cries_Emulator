[CmdletBinding()]
param(
    [string]$ProjectRoot='D:\Cries.prj',
    [string]$CompilerCache=''
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$archive=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip'
if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C') { throw 'Pinned compiler archive mismatch' }
$output=Join-Path $root 'build\native-render-cache'
New-Item -ItemType Directory -Force -Path $output | Out-Null
if(-not $CompilerCache) { $CompilerCache=Join-Path $root '.tools\zig\cache' }
New-Item -ItemType Directory -Force -Path $CompilerCache | Out-Null
$localCache=Join-Path $CompilerCache 'local'
New-Item -ItemType Directory -Force -Path $localCache | Out-Null
$previousGlobal=$env:ZIG_GLOBAL_CACHE_DIR; $previousLocal=$env:ZIG_LOCAL_CACHE_DIR
try {
    $env:ZIG_GLOBAL_CACHE_DIR=$CompilerCache; $env:ZIG_LOCAL_CACHE_DIR=$localCache
    $source=Join-Path $root 'src\Cries.RenderCache'
    $common=@('-std=c11','-O2','-Wall','-Wextra','-Werror')
    $dll=Join-Path $output 'Cries.RenderCache.dll'
    $import=Join-Path $output 'Cries.RenderCache.lib'
    & $zig cc @common -shared -DCRIES_CACHE_BUILD (Join-Path $source 'binding_cache.c') -o $dll "-Wl,--out-implib,$import"
    if($LASTEXITCODE -ne 0) { throw 'Cache DLL build failed' }
    & $zig cc @common -DCRIES_TEST_SHARED (Join-Path $source 'tests\cache_contract_tests.c') $import -o (Join-Path $output 'cache-contract-tests.exe')
    if($LASTEXITCODE -ne 0) { throw 'Contract executable build failed' }
    & $zig cc @common -DCRIES_TEST_SHARED (Join-Path $source 'tests\opengl_driver_tests.c') $import -o (Join-Path $output 'opengl-driver-tests.exe') -lopengl32 -lgdi32 -luser32
    if($LASTEXITCODE -ne 0) { throw 'Driver executable build failed' }
    Write-Output ('Built standalone native cache and tests: '+$output)
} finally {
    $env:ZIG_GLOBAL_CACHE_DIR=$previousGlobal; $env:ZIG_LOCAL_CACHE_DIR=$previousLocal
}
