[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
function Guest([string]$Name,[int]$Abi=7,[bool]$Exists=$true){[pscustomobject]@{Name=$Name;Oem='bgp64';AbiValue=$Abi;VmConfigPresent=$Exists}}
function Inventory($Guests){[pscustomobject]@{Installed=$true;Version='4.220.0.4001';ClientPath='C:\Fixture\Bluestacks.exe';ClientSha256='6187F9507D454B6E804E7DE09C7C5ACDCC068C791F9F0EC4BBB4389057FE8DAA';Instances=@($Guests);ReservedNames=@()}}
$checks=0
function Check($InputInventory,[string]$Status,[string]$Action,[string]$Selected,[string]$Requested){
    $p=Get-CriesBootstrapPlan -Inventory $InputInventory -Instance $Requested
    if($p.Status -ne $Status -or $p.Action -ne $Action -or [string]$p.Instance -cne $Selected){throw ('Unexpected bootstrap plan: '+($p | ConvertTo-Json -Compress -Depth 6))}
    if($Action -eq 'CreateFresh'){
        if($p.Request.vmtype -ne 'fresh' -or $p.Request.Keys -contains 'clonefromvm' -or ($p.Request.settings | ConvertFrom-Json).abi -ne 7){throw 'Fresh-mode request is invalid'}
    }
    $script:checks++
    return $p
}
$null=Check (Inventory @((Guest 'Android'))) 'Ready' 'ReuseInstance' 'Android'
$null=Check (Inventory @((Guest 'Android' 15),(Guest 'Android_1'))) 'Ready' 'ReuseInstance' 'Android_1'
$p=Check (Inventory @((Guest 'Android' 15))) 'Ready' 'CreateFresh' 'Android_1'
$settings=$p.Request.settings | ConvertFrom-Json
if($settings.cpu -ne 2 -or $settings.ram -ne 2048 -or $settings.dpi -ne 240 -or $settings.resolutionwidth -ne 1920 -or $settings.resolutionheight -ne 1080){throw 'Factory defaults differ from pinned BS4 defaults'}
$null=Check (Inventory @()) 'Ready' 'CreateFresh' 'Android_1'
$stale=Inventory @((Guest 'Android' 15));$stale.ReservedNames=@('Android_1','Android_2')
$null=Check $stale 'Ready' 'CreateFresh' 'Android_3'
$null=Check (Inventory @((Guest 'Android'),(Guest 'Android_1'))) 'AmbiguousTarget' 'None' $null
$null=Check (Inventory @((Guest 'Android'),(Guest 'Android_1'))) 'Ready' 'ReuseInstance' 'Android_1' 'Android_1'
$null=Check (Inventory @((Guest 'Android' 15))) 'RequestedInstanceUnavailable' 'None' $null 'Android'
$null=Check (Inventory @()) 'RequestedInstanceUnavailable' 'None' $null 'Android_2'
$null=Check (Inventory @((Guest 'Android' 7 $false))) 'MissingVmConfiguration' 'None' $null
$bad=Inventory @();$bad.ClientSha256='modified'
$null=Check $bad 'ClientHashMismatch' 'None' $null
$bad=Inventory @();$bad.Version='4.140.12.1002'
$null=Check $bad 'UnsupportedVersion' 'None' $null
$bad=Inventory @();$bad.Installed=$false
$null=Check $bad 'BaseNotInstalled' 'None' $null
$before=$stale | ConvertTo-Json -Depth 7 -Compress
$one=Get-CriesBootstrapPlan -Inventory $stale
$two=Get-CriesBootstrapPlan -Inventory $stale
if(($one | ConvertTo-Json -Depth 7 -Compress) -cne ($two | ConvertTo-Json -Depth 7 -Compress) -or ($stale | ConvertTo-Json -Depth 7 -Compress) -cne $before){throw 'Planner is not deterministic or mutated input'}
$checks++
[pscustomobject]@{Passed=$checks;Scope='Isolated bootstrap planning';AgentRequestsSent=0;CreatedInstances=0}
