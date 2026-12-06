[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
function New-Guest([string]$Name='Android',[int]$Abi=7,[bool]$Present=$true) {
    [pscustomobject]@{Name=$Name;Oem='bgp64';AbiValue=$Abi;VmConfigPresent=$Present}
}
function New-Inventory($Guests) {
    [pscustomobject]@{Installed=$true;Version='4.220.0.4001';ClientPath='C:\Fixture\Bluestacks.exe';ClientSha256='6187F9507D454B6E804E7DE09C7C5ACDCC068C791F9F0EC4BBB4389057FE8DAA';Instances=@($Guests)}
}
$checks=0
function Assert-Status($Inventory,[string]$Expected,[string]$Instance) {
    $p=Get-CriesLaunchPlan -Inventory $Inventory -Instance $Instance
    if($p.Status -ne $Expected){throw ('Expected '+$Expected+', received '+$p.Status)}
    if($p.CreatesInstance -or $p.ChangesConfiguration){throw 'Planner requested a mutation'}
    $script:checks++
    return $p
}
$p=Assert-Status (New-Inventory @((New-Guest))) 'Ready'
if($p.Instance -ne 'Android' -or ($p.Arguments -join ' ') -ne '-vmname Android'){throw 'Primary instance selection failed'}
$p=Assert-Status (New-Inventory @((New-Guest 'Android' 15),(New-Guest 'Android_1'))) 'Ready'
if($p.Instance -ne 'Android_1'){throw 'Selected ordinary N-64'}
$null=Assert-Status (New-Inventory @((New-Guest 'Android' 15))) 'CleanProvisionRequired'
$null=Assert-Status (New-Inventory @()) 'CleanProvisionRequired'
$two=New-Inventory @((New-Guest),(New-Guest 'Android_1'))
$null=Assert-Status $two 'AmbiguousTarget'
$null=Assert-Status $two 'Ready' 'Android_1'
$null=Assert-Status $two 'CleanProvisionRequired' 'Android_99'
$null=Assert-Status (New-Inventory @((New-Guest 'Android -json evil'))) 'InvalidInstanceName'
$null=Assert-Status (New-Inventory @((New-Guest 'Android' 7 $false))) 'MissingVmConfiguration'
$bad=New-Inventory @((New-Guest)); $bad.Version='4.140.12.1002'
$null=Assert-Status $bad 'UnsupportedVersion'
$bad=New-Inventory @((New-Guest)); $bad.ClientSha256='unverified'
$null=Assert-Status $bad 'ClientHashMismatch'
$bad=New-Inventory @((New-Guest)); $bad.ClientSha256=$null
$null=Assert-Status $bad 'MissingClient'
$bad=New-Inventory @(); $bad.Installed=$false
$null=Assert-Status $bad 'BaseNotInstalled'
$bad=New-Inventory @((New-Guest)); $bad.Instances[0].Oem='bgp'
$null=Assert-Status $bad 'CleanProvisionRequired'
$before=($two | ConvertTo-Json -Depth 8 -Compress)
$null=Assert-Status $two 'Ready' 'Android_1'
$null=Assert-Status $two 'Ready' 'Android_1'
if(($two | ConvertTo-Json -Depth 8 -Compress) -ne $before){throw 'Repeated planning modified inventory'}
[pscustomobject]@{Passed=$checks;ExecutedRuntime=$false;RegistryChanged=$false;DiskImageTouched=$false}
