[CmdletBinding()]
param([ValidateRange(5,30)][int]$Seconds=10,[ValidatePattern('^[A-Za-z0-9][A-Za-z0-9._-]{0,60}$')][string]$RunName=('baseline-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssZ')))
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
$root=Split-Path -Parent $PSScriptRoot
$output=Join-Path $root ('inspect\baseline\'+$RunName+'.json')
if(Test-Path -LiteralPath $output){throw 'Baseline report already exists; choose another RunName.'}
$inventory=Get-CriesRuntimeInventory
$plan=Get-CriesLaunchPlan -Inventory $inventory
if($plan.Status -ne 'Ready'){throw ('Cannot resolve baseline instance: '+$plan.Status)}
$guest=@($inventory.Instances | Where-Object Name -CEQ $plan.Instance)[0]
$started=[DateTime]::UtcNow.ToString('o')
$before=@(Get-Process -Name 'HD-Player' -ErrorAction Stop | ForEach-Object {[pscustomobject]@{Id=$_.Id;CpuSeconds=$_.TotalProcessorTime.TotalSeconds}})
$timer=[Diagnostics.Stopwatch]::StartNew()
Start-Sleep -Seconds $Seconds
$after=@(Get-Process -Name 'HD-Player' -ErrorAction Stop)
$elapsed=$timer.Elapsed.TotalSeconds
$samples=@(foreach($item in $before){
    $p=@($after | Where-Object Id -EQ $item.Id)
    if($p.Count -ne 1){throw 'An engine process changed during measurement; discard this run.'}
    [pscustomobject]@{ProcessId=$item.Id;AverageCpuCoresUsed=[Math]::Round(($p[0].TotalProcessorTime.TotalSeconds-$item.CpuSeconds)/$elapsed,3);WorkingSetMB=[Math]::Round($p[0].WorkingSet64/1MB,1)}
})
if($before.Count -ne $after.Count){throw 'Engine process count changed during measurement; discard this run.'}
$record=[ordered]@{
    StartedUtc=$started;ElapsedSeconds=[Math]::Round($elapsed,3)
    BaseVersion=$inventory.Version;Instance=$plan.Instance;Mode=$guest.Mode
    Configuration=[ordered]@{MemoryMB=$guest.MemoryMB;VCPUs=$guest.VCPUs;ConfiguredFPS=$guest.ConfiguredFPS;EnableHighFPS=$guest.EnableHighFPS}
    HostEngineProcesses=$samples
    ProcessMeasurementScope='Host HD-Player processes; no per-guest attribution. 1.0 CPU cores used means one logical core on average. Working set is host resident memory, not total VM allocation.'
    ActualGameFPS=$null;InputLatencyMs=$null
    PerformanceImprovementVerified=$false
    Limitations=@('No before/after optimization comparison.','Android game SurfaceFlinger history returned zero/unusable timestamps. Configured FPS is not measured FPS.','Scene is the user-entered training ground; player actions are not scripted or held constant.')
    RuntimeConfigurationModified=$false
}
$null=New-Item -ItemType Directory -Path (Split-Path -Parent $output) -Force
$record | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath $output -Encoding utf8
Write-Output ('Baseline saved: '+$output)
$record
