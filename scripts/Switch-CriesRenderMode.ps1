[CmdletBinding()]
param([Parameter(Mandatory)][ValidateSet('Advanced','Baseline')][string]$Mode,[switch]$Execute,[switch]$NoLaunch)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
Import-Module (Join-Path $PSScriptRoot 'Cries.Render.psm1') -Force
$root=Split-Path -Parent $PSScriptRoot
$state=& (Join-Path $PSScriptRoot 'Get-CriesRenderSnapshot.ps1')
$inventory=Get-CriesRuntimeInventory
$launch=Get-CriesLaunchPlan -Inventory $inventory -Instance $state.Instance
if($launch.Status -ne 'Ready'){throw ('Unsupported runtime: '+$launch.Status)}
$target=if($Mode -eq 'Advanced'){2}else{1}
if($state.EngineMode -ne $state.BootEngineMode){throw 'Registry/boot renderer configuration differs; inspect before switching.'}
if($state.EngineMode -eq $target){[pscustomobject]@{Status='AlreadySelected';Instance=$state.Instance;Mode=$target};return}
if($state.EngineMode -notin @(1,2)){throw 'Unknown original renderer mode'}
if(-not $Execute){[pscustomobject]@{Status='PlanOnly';Instance=$state.Instance;From=$state.EngineMode;To=$target;RestartsOnlySelectedInstance=$true;ChangesWindowsSettings=$false};return}
$engineBefore=@(Get-Process -Name HD-Player -ErrorAction SilentlyContinue)
if($engineBefore.Count -gt 1){throw 'Multiple engines running; automatic test restart refused.'}
$backup=Join-Path $root ('inspect\performance\render-switch-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssZ')+'-'+[guid]::NewGuid().ToString('N').Substring(0,6)+'.json')
$record=[ordered]@{Status='Prepared';Instance=$state.Instance;Before=$state;TargetMode=$target;Changes=@('Config.GlMode','BootParameters.GlMode');RestartRequested=$false;SettingsWritten=$false;GameAutoLaunchRequested=$false}
function Save-Record {$record | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $backup -Encoding utf8}
function Start-Game {
    # The pinned 4.220 launch path uses fle_pkg (app_pkg is the pre-4.210 form).
    $payload=[Uri]::EscapeUriString('{"fle_pkg":"com.axlebolt.standoff2","source":"mim"}')
    $null=Start-Process -FilePath $launch.FilePath -ArgumentList @('-vmname',$state.Instance,'-json',$payload) -PassThru
    $record.RestartRequested=$true;$record.GameAutoLaunchRequested=$true
}
function Stop-OriginalInstance {
    Add-Type -AssemblyName System.Net.Http
    $h=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
    $k=$null;$c=$null;$handler=$null;$client=$null;$content=$null;$response=$null;$token=$null
    try{
        $k=$h.OpenSubKey('SOFTWARE\BlueStacks_bgp64',$false);$c=$k.OpenSubKey('Config',$false)
        $port=[int]$c.GetValue('AgentServerPort',0);$token=[string]$k.GetValue('ApiToken')
        if($port -lt 1 -or $port -gt 65535 -or [string]::IsNullOrWhiteSpace($token)){throw 'Installed agent configuration unavailable.'}
        $handler=[System.Net.Http.HttpClientHandler]::new();$handler.UseProxy=$false;$handler.AllowAutoRedirect=$false
        $client=[System.Net.Http.HttpClient]::new($handler);$client.Timeout=[TimeSpan]::FromSeconds(35)
        $null=$client.DefaultRequestHeaders.TryAddWithoutValidation('x_api_token',$token)
        $form=[System.Collections.Generic.Dictionary[string,string]]::new();$form.Add('vmname',$state.Instance);$form.Add('data','')
        $content=[System.Net.Http.FormUrlEncodedContent]::new($form)
        try{$response=$client.PostAsync(('http://127.0.0.1:'+$port+'/stopInstance'),$content).GetAwaiter().GetResult()}
        catch{
            # Stopping the last instance can close the native agent's connection before its response.
            # Never resend the stop: verify actual engine exit instead.
            $stopWait=[Diagnostics.Stopwatch]::StartNew()
            while(@(Get-Process -Name HD-Player -ErrorAction SilentlyContinue).Count -gt 0 -and $stopWait.Elapsed.TotalSeconds -lt 5){Start-Sleep -Milliseconds 100}
            if(@(Get-Process -Name HD-Player -ErrorAction SilentlyContinue).Count -eq 0){$record['StopConfirmedByProcessExit']=$true;Save-Record;return}
            throw
        }
        if(-not $response.IsSuccessStatusCode){throw 'Native stop request HTTP failure'}
        $body=$response.Content.ReadAsStringAsync().GetAwaiter().GetResult() | ConvertFrom-Json
        if($body.PSObject.Properties.Name -notcontains 'success' -or $body.success -isnot [bool] -or -not $body.success){throw 'Native stop request did not report success; no settings were changed.'}
    }finally{
        $token=$null
        if($null -ne $response){$response.Dispose()};if($null -ne $content){$content.Dispose()};if($null -ne $client){$client.Dispose()};if($null -ne $handler){$handler.Dispose()};if($null -ne $c){$c.Dispose()};if($null -ne $k){$k.Dispose()};$h.Dispose()
    }
}
$mutex=[Threading.Mutex]::new($false,'Local\Cries_RenderExperiment_bgp64');$locked=$false
try{
    $locked=$mutex.WaitOne(0);if(-not $locked){throw 'Another renderer switch is active.'}
    Save-Record
    if($engineBefore.Count -eq 1){Stop-OriginalInstance}
    $wait=[Diagnostics.Stopwatch]::StartNew()
    while(@(Get-Process -Name HD-Player -ErrorAction SilentlyContinue).Count -gt 0 -and $wait.Elapsed.TotalSeconds -lt 10){Start-Sleep -Milliseconds 250}
    if(@(Get-Process -Name HD-Player -ErrorAction SilentlyContinue).Count -gt 0){throw 'Engine did not stop; no settings were changed.'}
    $h=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
    $guest=$null;$config=$null
    try{
        $guest=$h.OpenSubKey(('SOFTWARE\BlueStacks_bgp64\Guests\'+$state.Instance),$true);$config=$guest.OpenSubKey('Config',$true)
        if([int]$config.GetValue('GlMode') -ne $state.EngineMode){throw 'Renderer setting changed before update'}
        if($config.GetValueKind('GlMode') -ne [Microsoft.Win32.RegistryValueKind]::DWord -or $guest.GetValueKind('BootParameters') -ne [Microsoft.Win32.RegistryValueKind]::String){throw 'Unexpected original registry value kind'}
        $boot=[string]$guest.GetValue('BootParameters')
        $changed=Update-CriesRenderBootMode -BootParameters $boot -ExpectedMode $state.EngineMode -TargetMode $target
        try{
            $config.SetValue('GlMode',$target,[Microsoft.Win32.RegistryValueKind]::DWord)
            $guest.SetValue('BootParameters',$changed,[Microsoft.Win32.RegistryValueKind]::String)
            $record.SettingsWritten=$true
        }catch{
            $config.SetValue('GlMode',$state.EngineMode,[Microsoft.Win32.RegistryValueKind]::DWord)
            $guest.SetValue('BootParameters',$boot,[Microsoft.Win32.RegistryValueKind]::String)
            throw
        }
    }finally{if($null -ne $config){$config.Dispose()};if($null -ne $guest){$guest.Dispose()};$h.Dispose()}
    $after=& (Join-Path $PSScriptRoot 'Get-CriesRenderSnapshot.ps1')
    foreach($p in $state.PSObject.Properties){if($p.Name -notin @('EngineMode','BootEngineMode','NativeBackend') -and [string]$p.Value -cne [string]$after.($p.Name)){throw ('Unexpected setting changed: '+$p.Name)}}
    if($after.EngineMode -ne $target -or $after.BootEngineMode -ne $target){throw 'Renderer switch verification failed'}
    $record.Status='ModeChanged';Save-Record
    if(-not $NoLaunch){Start-Game;$record.Status='LaunchRequested'}else{$record.Status='ModeChangedAwaitingNormalLaunch'}
    Save-Record
    [pscustomobject]@{Status=$record.Status;Instance=$state.Instance;Backend=$after.NativeBackend;Record=$backup;Rollback='Switch-CriesRenderMode.ps1 -Mode Baseline -Execute'}
}catch{
    $record.Status='Failed';Save-Record
    # Restore only the two owned mode values, and only while no engine is running.
    if(@(Get-Process -Name HD-Player -ErrorAction SilentlyContinue).Count -eq 0){
        try{
            if($record.SettingsWritten){
                $rh=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
                $rg=$null;$rc=$null
                try{
                    $rg=$rh.OpenSubKey(('SOFTWARE\BlueStacks_bgp64\Guests\'+$state.Instance),$true);$rc=$rg.OpenSubKey('Config',$true)
                    if([int]$rc.GetValue('GlMode') -ne $target){throw 'Out-of-band renderer change; automatic restore refused.'}
                    $originalBoot=Update-CriesRenderBootMode -BootParameters ([string]$rg.GetValue('BootParameters')) -ExpectedMode $target -TargetMode $state.EngineMode
                    $rc.SetValue('GlMode',$state.EngineMode,[Microsoft.Win32.RegistryValueKind]::DWord)
                    $rg.SetValue('BootParameters',$originalBoot,[Microsoft.Win32.RegistryValueKind]::String)
                }finally{if($null -ne $rc){$rc.Dispose()};if($null -ne $rg){$rg.Dispose()};$rh.Dispose()}
                $record.Status='FailedOriginalModeRestored';Save-Record
            }
            if($engineBefore.Count -eq 1 -and -not $NoLaunch){Start-Game;Save-Record}
        }catch{$record.Status='FailedNeedsInspection';Save-Record}
    }
    throw
}finally{if($locked){$mutex.ReleaseMutex()};$mutex.Dispose()}
