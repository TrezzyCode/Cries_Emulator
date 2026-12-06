[CmdletBinding()]
param([string]$BuildName = '0.1.0-dev1')
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ($BuildName -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,60}$') { throw 'BuildName must be a simple directory name.' }
$lock = Get-Content -LiteralPath (Join-Path $root 'tools.lock.json') -Raw | ConvertFrom-Json
$package = Join-Path $root '.tools\dnlib\4.5.0\dnlib.4.5.0.nupkg'
if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne $lock.dnlib.packageSha256) { throw 'dnlib cache hash mismatch.' }
$dll = Join-Path $root $lock.dnlib.dllPath
if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $lock.dnlib.dllSha256) { throw 'dnlib assembly hash mismatch.' }
$out = Join-Path $root ('build\' + $BuildName)
if (Test-Path -LiteralPath $out) { throw 'Build directory already exists. Use a new BuildName to preserve previous results.' }
$bin = Join-Path $out 'tools'
$payload = Join-Path $out 'payload'
New-Item -ItemType Directory -Path $bin,$payload -Force | Out-Null
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $compiler)) { throw '.NET Framework C# compiler was not found.' }
$patcher = Join-Path $bin 'Cries.Patcher.exe'
& $compiler '/nologo' '/target:exe' '/optimize+' ('/out:' + $patcher) ('/reference:' + $dll) '/reference:System.Core.dll' '/reference:System.Web.Extensions.dll' (Join-Path $root 'src\Cries.Patcher\Program.cs')
if ($LASTEXITCODE -ne 0) { throw 'Patcher compilation failed.' }
Copy-Item -LiteralPath $dll -Destination (Join-Path $bin 'dnlib.dll')
$original = Join-Path $root 'base\extracted\pd\Client\Bluestacks.exe'
$patched = Join-Path $payload 'Bluestacks.exe'
$rawReport = & $patcher 'patch' $original $patched
if ($LASTEXITCODE -ne 0) { throw 'Title patch or semantic verification failed.' }
$verification = ($rawReport -join "`n") | ConvertFrom-Json
$verification | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath (Join-Path $out 'verification.json') -Encoding utf8
$manifest = [ordered]@{
    product = 'Cries'
    build = $BuildName
    patchId = 'cries-title-v1'
    baseVersion = '4.220.0.4001'
    androidArchitecture = '64-bit'
    sourceInstallerSha256 = '21F7BD552839B327B1F9437D067E0E5E2C282A7EB2D893A09DEB7FAD3281979A'
    files = @([ordered]@{ relativePath = 'Bluestacks.exe'; originalSha256 = $verification.originalSha256; patchedSha256 = $verification.patchedSha256; payload = 'payload/Bluestacks.exe' })
    runtimeVerified = $false
    gameCompatibilityVerified = $false
    note = 'Development title patch only. Requires a matching installed client. Original input is preserved.'
}
$manifest | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding utf8
Write-Output "Cries build ready: $out"
Write-Output ("Verified methods: {0}; changed: {1}; preserved embedded resources: {2}" -f $verification.comparedMethods,$verification.changedMethods,$verification.embeddedResourcesPreserved)
