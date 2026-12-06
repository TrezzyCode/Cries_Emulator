[CmdletBinding()]
param([switch]$Execute)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
$root=Split-Path -Parent $PSScriptRoot
$before=Get-CriesRuntimeInventory
$existing=Get-CriesLaunchPlan -Inventory $before
if($existing.Status -ne 'Ready'){throw 'QA creation requires one existing verified instance, to protect the development session.'}
$reserved=@($before.Instances | ForEach-Object {$_.Name})+@($before.ReservedNames)
$id=1
while(('Android_'+$id) -in $reserved -and $id -le 1024){$id++}
if($id -gt 1024){throw 'No free QA instance slot.'}
$name='Android_'+$id
$settings=[ordered]@{cpu=2;ram=2048;dpi=240;abi=7;resolutionwidth=1920;resolutionheight=1080}
$request=[ordered]@{vmtype='fresh';vmname=$name;settings=($settings | ConvertTo-Json -Compress)}
if(-not $Execute){[pscustomobject]@{Status='PlanOnly';CreatesTemporaryInstance=$name;Request=$request;CleanupAfterTest=$true;BootsInstance=$false};return}
$leasePath=Join-Path $root ('qa\fresh-creation-'+[guid]::NewGuid().ToString('N')+'.json')
$engineBefore=@(Get-Process -Name 'HD-Player' | ForEach-Object {$_.Id} | Sort-Object)
$report=[ordered]@{Instance=$name;OriginalInstance=$existing.Instance;Created=$false;AbiVerified=$false;Booted=$false;CleanupVerified=$false;OriginalEnginePreserved=$false;FreshWindowsTest=$false;Outcome='Pending'}
function Save-Report {
    $null=New-Item -ItemType Directory -Path (Split-Path -Parent $leasePath) -Force
    $report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $leasePath -Encoding utf8
}
Save-Report
$created=$false
try {
    $null=Invoke-CriesAgentRequest -Route ping
    $null=Invoke-CriesAgentRequest -Route createInstance -Data $request
    $after=Get-CriesRuntimeInventory
    $new=@($after.Instances | Where-Object Name -CEQ $name)
    if($new.Count -ne 1 -or $new[0].AbiValue -ne 7 -or -not $new[0].VmConfigPresent){throw 'Expected QA instance is not ready. Preserve lease and inspect manually.'}
    $created=$true;$report.Created=$true;$report.AbiVerified=$true
    $report.Outcome='CreatedAndVerified';Save-Report
} finally {
    if($created){
        # Delete only the additional unbooted fixture whose creation succeeded in this invocation.
        $current=Get-CriesRuntimeInventory
        $extras=@($current.Instances | Where-Object {$_.Name -notin @($before.Instances | ForEach-Object {$_.Name})})
        $engineNow=@(Get-Process -Name 'HD-Player' | ForEach-Object {$_.Id} | Sort-Object)
        $dataRoot=[IO.Path]::GetFullPath($before.DataDirectory).TrimEnd('\','/')+[IO.Path]::DirectorySeparatorChar
        $qaPath=[IO.Path]::GetFullPath((Join-Path $dataRoot $name))
        if($name -in $reserved -or $extras.Count -ne 1 -or $extras[0].Name -cne $name -or $qaPath -eq $dataRoot -or -not $qaPath.StartsWith($dataRoot,[StringComparison]::OrdinalIgnoreCase) -or ($engineNow -join ',') -ne ($engineBefore -join ',')){
            $report.Outcome='CleanupRefusedStateChanged';Save-Report;throw 'QA cleanup refused because owning state changed.'
        }
        $hive=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
        $key=$null;$config=$null;$handler=$null;$client=$null;$content=$null;$response=$null;$token=$null
        try {
            $key=$hive.OpenSubKey('SOFTWARE\BlueStacks_bgp64',$false)
            $config=$key.OpenSubKey('Config',$false)
            $port=[int]$config.GetValue('AgentServerPort',0)
            if($port -lt 1 -or $port -gt 65535){throw 'Invalid local agent port.'}
            $token=[string]$key.GetValue('ApiToken')
            if([string]::IsNullOrWhiteSpace($token)){throw 'Installed API credential unavailable.'}
            $handler=[System.Net.Http.HttpClientHandler]::new();$handler.UseProxy=$false;$handler.AllowAutoRedirect=$false
            $client=[System.Net.Http.HttpClient]::new($handler);$client.Timeout=[TimeSpan]::FromSeconds(120)
            $null=$client.DefaultRequestHeaders.TryAddWithoutValidation('x_api_token',$token)
            $form=[System.Collections.Generic.Dictionary[string,string]]::new();$form.Add('vmname',$name);$form.Add('data','')
            $content=[System.Net.Http.FormUrlEncodedContent]::new($form)
            $response=$client.PostAsync(('http://127.0.0.1:'+ $port+'/deleteInstance'),$content).GetAwaiter().GetResult()
            if(-not $response.IsSuccessStatusCode){throw 'Native QA cleanup HTTP request failed.'}
            $body=$response.Content.ReadAsStringAsync().GetAwaiter().GetResult() | ConvertFrom-Json
            if($body.PSObject.Properties.Name -notcontains 'success' -or $body.success -isnot [bool] -or -not $body.success){throw 'Native QA cleanup reported failure.'}
        } finally {
            $token=$null
            if($null -ne $response){$response.Dispose()};if($null -ne $content){$content.Dispose()};if($null -ne $client){$client.Dispose()};if($null -ne $handler){$handler.Dispose()}
            if($null -ne $config){$config.Dispose()};if($null -ne $key){$key.Dispose()};$hive.Dispose()
        }
        $final=Get-CriesRuntimeInventory
        # The native manager leaves an empty directory after unregistering/deleting disks.
        # Remove only this owned, empty fixture directory; never recurse or remove files.
        if(@($final.Instances | Where-Object Name -CEQ $name).Count -eq 0 -and (Test-Path -LiteralPath $qaPath)){
            $directory=Get-Item -LiteralPath $qaPath -Force
            if(($directory.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw 'QA directory became a reparse point; cleanup refused.'}
            if(@(Get-ChildItem -LiteralPath $qaPath -Force).Count -eq 0){[IO.Directory]::Delete($qaPath,$false)}
        }
        $report.CleanupVerified=(@($final.Instances | Where-Object Name -CEQ $name).Count -eq 0 -and -not (Test-Path -LiteralPath $qaPath))
        $report.OriginalEnginePreserved=((@(Get-Process -Name 'HD-Player' | ForEach-Object {$_.Id} | Sort-Object) -join ',') -eq ($engineBefore -join ','))
        $originalNames=@($before.Instances | ForEach-Object {$_.Name} | Sort-Object) -join ','
        $finalNames=@($final.Instances | ForEach-Object {$_.Name} | Sort-Object) -join ','
        if(-not $report.CleanupVerified -or -not $report.OriginalEnginePreserved -or $originalNames -ne $finalNames){$report.Outcome='CleanupOrPreservationCheckFailed';Save-Report;throw 'Final QA preservation checks failed.'}
        $report.Outcome='PassedCreationAndCleanup';Save-Report
    }
}
$report
Write-Output ('Report: '+$leasePath)
