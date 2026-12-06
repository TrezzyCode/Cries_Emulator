[CmdletBinding()]
param([string]$Instance, [switch]$Execute)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
$inventory=Get-CriesRuntimeInventory
$plan=Get-CriesLaunchPlan -Inventory $inventory -Instance $Instance
if ($Execute) {
    if ($plan.Status -ne 'Ready') { throw ('Cries cannot launch: '+$plan.Status) }
    # Names are validated above; no shell command, custom JSON, or guessed flags.
    $process=Start-Process -FilePath $plan.FilePath -ArgumentList $plan.Arguments -PassThru
    [pscustomobject]@{ Status='LaunchRequested'; Instance=$plan.Instance; ProcessId=$process.Id; RuntimeVerified=$false }
} else {
    $plan
}
