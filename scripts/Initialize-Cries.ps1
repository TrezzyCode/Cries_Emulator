[CmdletBinding()]
param(
    [string]$Instance,
    [ValidateRange(1,8)][int]$Cpu=2,
    [ValidateRange(1024,8192)][int]$MemoryMB=2048,
    [ValidateRange(640,3840)][int]$Width=1920,
    [ValidateRange(480,2160)][int]$Height=1080,
    [ValidateSet(160,240,320)][int]$Dpi=240,
    [switch]$Execute,[switch]$NoLaunch
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
$options=@{Instance=$Instance;Cpu=$Cpu;MemoryMB=$MemoryMB;Width=$Width;Height=$Height;Dpi=$Dpi}
$inventory=Get-CriesRuntimeInventory
$plan=Get-CriesBootstrapPlan -Inventory $inventory @options
if(-not $Execute){$plan; return}
if($plan.Status -ne 'Ready'){throw ('Cries initialization refused: '+$plan.Status)}
$mutex=[Threading.Mutex]::new($false,'Local\Cries_Bootstrap_bgp64')
$locked=$false
try {
    $locked=$mutex.WaitOne(0)
    if(-not $locked){throw 'Another Cries initialization is active.'}
    $freshInventory=Get-CriesRuntimeInventory
    $checked=Get-CriesBootstrapPlan -Inventory $freshInventory @options
    if($checked.Status -ne 'Ready' -or $checked.Action -ne $plan.Action -or $checked.Instance -cne $plan.Instance){throw 'Instance state changed. Reinspect before initializing.'}
    if($plan.Action -eq 'CreateFresh'){
        $null=Invoke-CriesAgentRequest -Route ping
        $null=Invoke-CriesAgentRequest -Route createInstance -Data $plan.Request
        # Read owning state after creation; HTTP 200 alone never establishes success.
        $inventory=Get-CriesRuntimeInventory
        $launch=Get-CriesLaunchPlan -Inventory $inventory -Instance $plan.Instance
        if($launch.Status -ne 'Ready'){throw 'Creation returned success but the expected ABI-7 instance is not ready. Do not retry blindly.'}
    } else {$launch=$checked.Launch}
    if(-not $NoLaunch){
        $process=Start-Process -FilePath $launch.FilePath -ArgumentList $launch.Arguments -PassThru
        $processId=$process.Id
    } else {$processId=$null}
    [pscustomobject]@{Status='Initialized';Action=$plan.Action;Instance=$plan.Instance;LaunchRequested=(-not $NoLaunch);ProcessId=$processId;CleanFactoryRuntimeVerified=$false}
} finally {if($locked){$mutex.ReleaseMutex()};$mutex.Dispose()}
