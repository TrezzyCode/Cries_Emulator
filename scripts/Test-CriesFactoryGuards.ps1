[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
$root=Split-Path -Parent $PSScriptRoot
$fixture=Join-Path $root ('qa\fixtures\factory-guards-'+[guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path (Join-Path $fixture 'Android') -Force
$inventory=[pscustomobject]@{Installed=$true;Version='4.220.0.4001';DataDirectory=$fixture}
$checks=0
function Expect-Refusal([string]$Message){
    $rejected=$false
    try{$null=Test-CriesFactoryBase -Inventory $inventory}
    catch{if($_.Exception.Message -notlike ($Message+'*')){throw};$rejected=$true}
    if(-not $rejected){throw 'Factory preflight accepted an invalid base'}
    $script:checks++
}
Expect-Refusal 'Factory disk missing:'
$fake=Join-Path $fixture 'Android\Data.vdi'
[IO.File]::WriteAllText($fake,'Fixture only: this is not a factory image.')
$before=(Get-FileHash -LiteralPath $fake).Hash
Expect-Refusal 'Factory disk differs from the original installer:'
if((Get-FileHash -LiteralPath $fake).Hash -ne $before){throw 'Preflight modified an input'}
$inventory.Version='4.140.12.1002'
Expect-Refusal 'Factory base version is not supported.'
[pscustomobject]@{Passed=$checks;Scope='Missing, modified and wrong-version factory bases rejected';Fixture=$fixture;RuntimeModified=$false;AgentRequestsSent=0}
