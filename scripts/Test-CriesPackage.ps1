[CmdletBinding()]
param([string]$BuildDirectory)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $BuildDirectory) { $BuildDirectory = Join-Path $root 'build\0.1.0-dev1' }
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$original = Join-Path $root 'base\extracted\pd\Client\Bluestacks.exe'
$fixture = Join-Path $root ('qa\fixtures\roundtrip-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $fixture | Out-Null
$target = Join-Path $fixture 'Bluestacks.exe'
Copy-Item -LiteralPath $original -Destination $target
$apply = Join-Path $PSScriptRoot 'Apply-CriesPatch.ps1'
$checks = [Collections.Generic.List[string]]::new()
& (Join-Path $build 'tools\Cries.Patcher.exe') 'verify' $original (Join-Path $build 'payload\Bluestacks.exe') | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Semantic verification failed.' }
$checks.Add('exactly one method changed; all other method bodies and embedded WPF resources preserved')
& $apply -ClientDirectory $fixture -BuildDirectory $build -FileFixture
$checks.Add('patch application and backup checksums')
$refused = $false
try { & $apply -ClientDirectory $fixture -BuildDirectory $build -FileFixture } catch { $refused = $true }
if (-not $refused) { throw 'Already-patched target was not refused.' }
$checks.Add('already-patched target refused')
& $apply -ClientDirectory $fixture -BuildDirectory $build -FileFixture -Restore
$checks.Add('restored original SHA256 matches pinned input')
$bytes = [IO.File]::ReadAllBytes($target)
$bytes[0] = $bytes[0] -bxor 1
[IO.File]::WriteAllBytes($target,$bytes)
$beforeRefusal = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
$refused = $false
try { & $apply -ClientDirectory $fixture -BuildDirectory $build -FileFixture } catch { $refused = $true }
if (-not $refused -or (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $beforeRefusal) { throw 'Wrong-base refusal failed or altered target.' }
$checks.Add('wrong-base target refused without altering it')
# Preserve the fixture in a known original state; no executable is run by this test.
Copy-Item -LiteralPath $original -Destination $target -Force
$result = [ordered]@{ passed = $true; checks = @($checks); fixture = $fixture; targetExecution = $false; emulatorRuntimeVerified = $false }
$result | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $build 'package-tests.json') -Encoding utf8
Write-Output ($result | ConvertTo-Json -Depth 6)
