[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$project = Get-Content -LiteralPath (Join-Path $projectRoot 'project.json') -Raw | ConvertFrom-Json
$installer = Join-Path $projectRoot $project.paths.installer
$digest = (Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash
if ($digest -ne $project.base.installerSha256) {
    throw 'Base installer hash does not match the pinned Cries project input.'
}

$inputFiles = @(
    (Join-Path $projectRoot 'base\extracted\pd\Client\Bluestacks.exe'),
    (Join-Path $projectRoot 'base\extracted\pf\HD-Common.dll'),
    (Join-Path $projectRoot 'base\extracted\pd\Client\HD-Common.dll')
)
& (Join-Path $PSScriptRoot 'Inspect-Assembly.ps1') -InputFiles $inputFiles -OutputFile (Join-Path $projectRoot 'inspect\client-methods.json')
Write-Output ('Cries base verified: ' + $project.base.version + ', ' + $project.base.androidArchitecture + ' Android')
