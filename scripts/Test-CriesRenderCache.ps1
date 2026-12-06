[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$build=Join-Path $root 'build\native-render-cache'
$report=Join-Path $root 'inspect\renderer-feasibility\native-cache-implementation-20261203'
New-Item -ItemType Directory -Force -Path $report | Out-Null
& (Join-Path $build 'cache-contract-tests.exe') > (Join-Path $report 'contract-results.txt')
if($LASTEXITCODE -ne 0) { throw 'Native cache contract failure' }
& (Join-Path $build 'opengl-driver-tests.exe') > (Join-Path $report 'opengl-results.json') 2> (Join-Path $report 'opengl-tests.txt')
if($LASTEXITCODE -ne 0) { throw ('OpenGL driver test failure; see '+$report) }
$result=Get-Content -LiteralPath (Join-Path $report 'opengl-results.json') -Raw | ConvertFrom-Json
$contract=Get-Content -LiteralPath (Join-Path $report 'contract-results.txt')
if($contract[-1] -ne 'RESULT 28 passed' -or $result.driverTestsPassed -ne 8) { throw 'Unexpected test coverage count' }
$gate=[ordered]@{
    status='standalone-tested'
    runtimeIntegrated=$false
    runtimeBinaryModified=$false
    contractTestsPassed=28
    driverTestsPassed=$result.driverTestsPassed
    benchmarkScope=$result.scope
    originalNs=$result.medianNsPerBinding.original
    verifiedNs=$result.medianNsPerBinding.verified
    verifiedVsOriginalPercent=$result.verifiedVsOriginalPercent
    performanceGatePassed=($result.medianNsPerBinding.verified -lt $result.medianNsPerBinding.original)
    automaticDeployment=$false
}
$gate | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $report 'acceptance.json') -Encoding utf8
$gate | ConvertTo-Json -Depth 4
Write-Output 'These tests never load the cache into HD-Player or change game/emulator settings.'
