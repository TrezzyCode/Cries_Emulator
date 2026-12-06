[CmdletBinding()]
param([int]$Seconds=12,[string]$OutputDirectory=(Join-Path $PSScriptRoot 'cpu-audit'))
$ErrorActionPreference='Stop'
if($Seconds -lt 2 -or $Seconds -gt 30){throw 'CPU observation is limited to 2–30 seconds.'}
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class CriesCpuReadOnly {
 [DllImport("kernel32.dll",SetLastError=true)] static extern bool GetLogicalProcessorInformationEx(int relation,IntPtr buffer,ref uint length);
 [DllImport("kernel32.dll",SetLastError=true)] static extern IntPtr OpenProcess(uint access,bool inherit,int processId);
 [DllImport("kernel32.dll",SetLastError=true)] static extern bool CloseHandle(IntPtr handle);
 [DllImport("kernel32.dll",SetLastError=true)] static extern bool IsProcessInJob(IntPtr process,IntPtr job,out bool result);
 [StructLayout(LayoutKind.Sequential)] public struct PowerState {public uint Version,ControlMask,StateMask;}
 [DllImport("kernel32.dll",SetLastError=true)] static extern bool GetProcessInformation(IntPtr process,int infoClass,ref PowerState info,uint size);
 public static int PhysicalCores(){uint length=0;GetLogicalProcessorInformationEx(0,IntPtr.Zero,ref length);if(length==0)return -1;IntPtr buffer=Marshal.AllocHGlobal((int)length);try{if(!GetLogicalProcessorInformationEx(0,buffer,ref length))return -1;int count=0;for(int offset=0;offset<length;){int size=Marshal.ReadInt32(buffer,offset+4);if(size<8)return -1;if(Marshal.ReadInt32(buffer,offset)==0)count++;offset+=size;}return count;}finally{Marshal.FreeHGlobal(buffer);}}
 public static object ProcessPolicies(int id){IntPtr handle=OpenProcess(0x1000,false,id);if(handle==IntPtr.Zero)return new {querySucceeded=false,error=Marshal.GetLastWin32Error()};try{var state=new PowerState{Version=1};bool power=GetProcessInformation(handle,4,ref state,12);int error=power?0:Marshal.GetLastWin32Error();bool inJob;bool job=IsProcessInJob(handle,IntPtr.Zero,out inJob);return new{querySucceeded=true,powerQuerySucceeded=power,powerQueryError=error,controlMask=state.ControlMask,stateMask=state.StateMask,jobQuerySucceeded=job,inAnyJob=inJob};}finally{CloseHandle(handle);}}
}
'@
$logical=[Environment]::ProcessorCount
$processes=@(Get-Process | Where-Object {$_.ProcessName -match '^(HD-Player|Bluestacks|HD-Agent|BstkSVC)$'})
$hostRecord=[ordered]@{cpu=(Get-ItemProperty -LiteralPath 'HKLM:\HARDWARE\DESCRIPTION\System\CentralProcessor\0').ProcessorNameString;physicalCores=[CriesCpuReadOnly]::PhysicalCores();logicalProcessors=$logical}
$configPath='HKLM:\SOFTWARE\BlueStacks_bgp64\Guests\Android_1\Config'
$registry=Get-ItemProperty -LiteralPath $configPath
[xml]$machine=Get-Content -LiteralPath 'D:\Cries.prj\runtime\BlueStacks_bgp64\Engine\Android_1\Android_1.bstk' -Raw
$machineCpu=$machine.SelectSingleNode('//*[local-name()="CPU"]')
$config=[ordered]@{instance='Android_1';registryVcpus=$registry.VCPUs;machineDescriptionCpuCount=[int]$machineCpu.count;highFps=$registry.EnableHighFPS;fps=$registry.FPS}
function Read-Snapshot {
 $records=@{}
 foreach($p in $processes){
  try{
   $p.Refresh();$threadTimes=@{}
   foreach($t in $p.Threads){try{$threadTimes[[string]$t.Id]=$t.TotalProcessorTime.TotalSeconds}catch{}}
   $records[[string]$p.Id]=@{cpuSeconds=$p.TotalProcessorTime.TotalSeconds;threads=$threadTimes}
  }catch{}
 }
 return $records
}
$policies=@(foreach($p in $processes){
 $info=[ordered]@{id=$p.Id;name=$p.ProcessName;policies=[CriesCpuReadOnly]::ProcessPolicies($p.Id)}
 foreach($property in 'ProcessorAffinity','PriorityClass'){try{$info[$property]=[string]$p.$property}catch{$info[$property]='unavailable'}}
 [pscustomobject]$info
})
$clock=[Diagnostics.Stopwatch]::StartNew()
$previous=Read-Snapshot;$lastAt=$clock.Elapsed.TotalSeconds
$samples=@()
for($i=0;$i -lt $Seconds;$i++){
 Start-Sleep -Milliseconds 1000
 $current=Read-Snapshot;$nowAt=$clock.Elapsed.TotalSeconds;$duration=$nowAt-$lastAt
 $entries=@(foreach($idKey in $current.Keys){
  if(-not $previous.ContainsKey($idKey)){continue}
  $threadEntries=@(foreach($tid in $current[$idKey].threads.Keys){
   if($previous[$idKey].threads.ContainsKey($tid)){
    $percent=100*($current[$idKey].threads[$tid]-$previous[$idKey].threads[$tid])/$duration
    [pscustomobject]@{threadId=[int]$tid;oneLogicalCpuPercent=[Math]::Round($percent,2)}
   }
  })
  $cpuDelta=$current[$idKey].cpuSeconds-$previous[$idKey].cpuSeconds
  [pscustomobject]@{processId=[int]$idKey;equivalentLogicalCpus=[Math]::Round($cpuDelta/$duration,3);hostCpuPercent=[Math]::Round(100*$cpuDelta/$duration/$logical,2);topThreads=@($threadEntries|Sort-Object oneLogicalCpuPercent -Descending|Select-Object -First 8)}
 })
 $samples+=@{elapsed=[Math]::Round($nowAt,3);intervalSeconds=$duration;processes=$entries}
 $previous=$current;$lastAt=$nowAt
}
$result=[ordered]@{schema=1;readOnly=$true;observedUtc=(Get-Date).ToUniversalTime().ToString('o');host=$hostRecord;configuration=$config;processPolicies=$policies;samples=$samples;limitations=@('Foreground scene/workload was not controlled or assumed.','Thread percentages use one logical CPU as 100%; host percentages use all logical CPUs.','In-job status does not disclose job CPU quota.','Clock speed, thermal throttling, CPU wait causes and GPU bottlenecks are not proven by CPU time alone.')}
$result|ConvertTo-Json -Depth 12|Set-Content -LiteralPath (Join-Path $OutputDirectory 'cpu-observation.json') -Encoding utf8
$summary=@(foreach($p in $processes){$observations=@($samples|ForEach-Object {$_.processes}|Where-Object {$_.processId -eq $p.Id});if($observations.Count){[pscustomobject]@{id=$p.Id;name=$p.ProcessName;meanHostCpuPercent=[Math]::Round(($observations|Measure-Object hostCpuPercent -Average).Average,2);peakHostCpuPercent=($observations|Measure-Object hostCpuPercent -Maximum).Maximum;meanEquivalentLogicalCpus=[Math]::Round(($observations|Measure-Object equivalentLogicalCpus -Average).Average,2);peakThreadPercent=($observations|ForEach-Object {$_.topThreads}|Measure-Object oneLogicalCpuPercent -Maximum).Maximum}}})
[ordered]@{host=$hostRecord;configuration=$config;policies=$policies;summary=$summary}|ConvertTo-Json -Depth 6
