Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Mapping comes from Constants..cctor in the pinned original HD-Common.dll.
# This describes the BS4 mode, not the full list of ABIs advertised by Android.
function Get-CriesRuntimeInventory {
    [CmdletBinding()]
    param()
    $hive = [Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine, [Microsoft.Win32.RegistryView]::Registry64)
    $root = $null
    try {
        $root = $hive.OpenSubKey('SOFTWARE\BlueStacks_bgp64', $false)
        if ($null -eq $root) {
            return [pscustomobject]@{ Installed=$false; Version=$null; ClientPath=$null; ClientSha256=$null; DataDirectory=$null; Instances=@(); ReservedNames=@() }
        }
        $dataDirectory = [string]$root.GetValue('DataDir')
        $userDirectory = [string]$root.GetValue('UserDefinedDir')
        if ([string]::IsNullOrWhiteSpace($dataDirectory) -or [string]::IsNullOrWhiteSpace($userDirectory)) { throw 'Installed BS4 has incomplete directory configuration.' }
        $clientPath = Join-Path $userDirectory 'Client\Bluestacks.exe'
        $clientHash = if (Test-Path -LiteralPath $clientPath -PathType Leaf) { (Get-FileHash -LiteralPath $clientPath -Algorithm SHA256).Hash } else { $null }
        $guests = $root.OpenSubKey('Guests', $false)
        try {
            $instances = @(if ($null -ne $guests) {
                foreach ($name in $guests.GetSubKeyNames()) {
                    $guest = $guests.OpenSubKey($name, $false)
                    $config = $null
                    try {
                        $config = $guest.OpenSubKey('Config', $false)
                        $abiTokens = @([regex]::Matches([string]$guest.GetValue('BootParameters'), '(?:^|\s)abivalue=(\d+)(?=\s|$)'))
                        $abi = if ($abiTokens.Count -eq 1) { [int]$abiTokens[0].Groups[1].Value } else { $null }
                        $validName = $name -cmatch '^Android(?:_[0-9]+)?$'
                        $vmPath = if ($validName) { Join-Path $dataDirectory ($name+'\'+$name+'.bstk') } else { $null }
                        [pscustomobject]@{
                            Name=$name; Oem='bgp64'; AbiValue=$abi
                            Mode=if ($abi -eq 7) {'Android N-64 (32 bit apps)'} elseif ($abi -eq 15) {'Android N-64'} else {'Unknown'}
                            VmConfigPresent=($null -ne $vmPath -and (Test-Path -LiteralPath $vmPath -PathType Leaf))
                            DisplayName=if ($null -ne $config) {[string]$config.GetValue('DisplayName')} else {$null}
                            MemoryMB=$guest.GetValue('Memory')
                            VCPUs=if ($null -ne $config) {$config.GetValue('VCPUs')} else {$null}
                            ConfiguredFPS=if ($null -ne $config) {$config.GetValue('FPS')} else {$null}
                            EnableHighFPS=if ($null -ne $config) {$config.GetValue('EnableHighFPS')} else {$null}
                        }
                    } finally { if ($null -ne $config) {$config.Dispose()}; if ($null -ne $guest) {$guest.Dispose()} }
                }
            })
        } finally { if ($null -ne $guests) {$guests.Dispose()} }
        [pscustomobject]@{
            Installed=$true; Version=[string]$root.GetValue('Version')
            ClientPath=$clientPath; ClientSha256=$clientHash; DataDirectory=$dataDirectory; Instances=$instances
            ReservedNames=@(Get-ChildItem -LiteralPath $dataDirectory -Directory | Where-Object Name -CMatch '^Android(?:_[0-9]+)?$' | Select-Object -ExpandProperty Name)
        }
    } finally { if ($null -ne $root) {$root.Dispose()}; $hive.Dispose() }
}

function Test-CriesApprovedClientBuild {
    param([string]$ClientPath,[string]$ClientSha)
    if($ClientSha -eq '6187F9507D454B6E804E7DE09C7C5ACDCC068C791F9F0EC4BBB4389057FE8DAA'){return $true}
    try {
        $projectRoot=Split-Path -Parent $PSScriptRoot
        $record=Get-Content -LiteralPath (Join-Path $projectRoot 'docs\runtime-build.json') -Raw|ConvertFrom-Json
        if($record.status -ne 'applied' -or $record.build -notmatch '^[A-Za-z0-9._-]+$'){return $false}
        $canonicalClient=Join-Path $projectRoot 'runtime\BlueStacks_bgp64\Client'
        if([IO.Path]::GetFullPath($ClientPath) -ne [IO.Path]::GetFullPath((Join-Path $canonicalClient 'Bluestacks.exe'))){return $false}
        $approval=Get-Content -LiteralPath (Join-Path $projectRoot 'docs\ui-approvals.json') -Raw|ConvertFrom-Json
        if($approval.surfaces.mainClient.approved -ne $true -or $approval.surfaces.clientSettings.approved -ne $true){return $false}
        $manifest=Get-Content -LiteralPath (Join-Path $projectRoot ('build\'+$record.build+'\manifest.json')) -Raw|ConvertFrom-Json
        if($manifest.patchId -notin @('cries-desktop-v2-first','cries-desktop-v3') -or $manifest.baseVersion -ne '4.220.0.4001'){return $false}
        $files=@($manifest.files);$allowed=@('Bluestacks.exe','HD-Common.dll','Cries.Desktop.dll','Cries\wordmark.png','Cries\icon.png')
        if($manifest.patchId -eq 'cries-desktop-v3'){
            if($approval.macosV3.approved -ne $true -or $approval.macosV3.completeUIApproved -ne $true){return $false}
            $allowed+=@('Cries\wallpaper.png')
        }
        if($files.Count -ne $allowed.Count -or @($files|Select-Object -ExpandProperty relativePath -Unique).Count -ne $allowed.Count){return $false}
        $entry=@($files|Where-Object relativePath -eq 'Bluestacks.exe')
        if($entry.Count -ne 1 -or $entry[0].sha256 -ne $ClientSha){return $false}
        foreach($file in $files){if($file.relativePath -notin $allowed -or (Get-FileHash -LiteralPath (Join-Path $canonicalClient $file.relativePath) -Algorithm SHA256).Hash -ne $file.sha256){return $false}}
        return $true
    } catch {return $false}
}

function Get-CriesLaunchPlan {
    [CmdletBinding()]
    param([Parameter(Mandatory)]$Inventory, [string]$Instance)
    $result = [ordered]@{ Status=$null; Instance=$null; FilePath=$null; Arguments=@(); CreatesInstance=$false; ChangesConfiguration=$false }
    if (-not $Inventory.Installed) { $result.Status='BaseNotInstalled' }
    elseif ($Inventory.Version -ne '4.220.0.4001') { $result.Status='UnsupportedVersion' }
    elseif (-not $Inventory.ClientPath -or -not $Inventory.ClientSha256) { $result.Status='MissingClient' }
    elseif (-not (Test-CriesApprovedClientBuild -ClientPath $Inventory.ClientPath -ClientSha $Inventory.ClientSha256)) { $result.Status='ClientHashMismatch' }
    else {
        $candidates = @($Inventory.Instances | Where-Object { $_.Oem -eq 'bgp64' -and $_.AbiValue -eq 7 })
        if ($Instance) { $candidates = @($candidates | Where-Object Name -CEQ $Instance) }
        if ($candidates.Count -eq 0) { $result.Status='CleanProvisionRequired' }
        elseif ($candidates.Count -gt 1) { $result.Status='AmbiguousTarget' }
        elseif ($candidates[0].Name -cnotmatch '^Android(?:_[0-9]+)?$') { $result.Status='InvalidInstanceName' }
        elseif (-not $candidates[0].VmConfigPresent) { $result.Status='MissingVmConfiguration' }
        else {
            $result.Status='Ready'; $result.Instance=$candidates[0].Name
            $result.FilePath=$Inventory.ClientPath
            $result.Arguments=@('-vmname', $result.Instance)
        }
    }
    [pscustomobject]$result
}

function Get-CriesBootstrapPlan {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory)]$Inventory, [string]$Instance,
        [ValidateRange(1,8)][int]$Cpu=2,
        [ValidateRange(1024,8192)][int]$MemoryMB=2048,
        [ValidateRange(640,3840)][int]$Width=1920,
        [ValidateRange(480,2160)][int]$Height=1080,
        [ValidateSet(160,240,320)][int]$Dpi=240
    )
    $launch=Get-CriesLaunchPlan -Inventory $Inventory -Instance $Instance
    $plan=[ordered]@{Status=$launch.Status;Action='None';Instance=$launch.Instance;Launch=$launch;Request=$null;CleanFactoryRuntimeVerified=$false}
    if ($launch.Status -eq 'Ready') { $plan.Action='ReuseInstance' }
    elseif ($launch.Status -eq 'CleanProvisionRequired') {
        # An explicit instance name is a selection, never permission to create or overwrite it.
        if ($Instance) { $plan.Status='RequestedInstanceUnavailable' }
        else {
            $reserved=@($Inventory.Instances | ForEach-Object {$_.Name})
            if ($Inventory.PSObject.Properties.Name -contains 'ReservedNames') { $reserved+=@($Inventory.ReservedNames) }
            $id=1
            while (('Android_'+$id) -in $reserved -and $id -le 1024) { $id++ }
            if ($id -gt 1024) { $plan.Status='NoFreeInstanceSlot' }
            else {
                $plan.Status='Ready'; $plan.Action='CreateFresh'; $plan.Instance='Android_'+$id
                $settings=[ordered]@{cpu=$Cpu;ram=$MemoryMB;dpi=$Dpi;abi=7;resolutionwidth=$Width;resolutionheight=$Height}
                $plan.Request=[ordered]@{vmtype='fresh';vmname=$plan.Instance;settings=($settings | ConvertTo-Json -Compress)}
            }
        }
    }
    [pscustomobject]$plan
}

function Test-CriesFactoryBase {
    [CmdletBinding()]
    param([Parameter(Mandatory)]$Inventory)
    $expected=[ordered]@{
        'Data.vdi'='120DDC1345A3E9DBA8A1616D894D172CA9E10960D791248EDBB9FCB8FF2A9636'
        'Root.vdi'='964425A92DBBCD0D058D096B4FDD607DBDD67AB147382E254169300D6705A386'
        'fastboot.vdi'='7E3212B405E6FF12FECD750768898233DAB4DE156D0ABC445B827B07E42FE913'
    }
    if(-not $Inventory.Installed -or $Inventory.Version -ne '4.220.0.4001'){throw 'Factory base version is not supported.'}
    $files=@(foreach($name in $expected.Keys){
        $path=Join-Path $Inventory.DataDirectory ('Android\'+$name)
        if(-not (Test-Path -LiteralPath $path -PathType Leaf)){throw ('Factory disk missing: '+$name)}
        $hash=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
        if($hash -ne $expected[$name]){throw ('Factory disk differs from the original installer: '+$name)}
        [pscustomobject]@{File=$name;Sha256=$hash;MatchesOriginal=$true}
    })
    [pscustomobject]@{Passed=$true;Files=$files;Scope='Original base disks only; user differencing disks are excluded'}
}

function Invoke-CriesAgentRequest {
    [CmdletBinding()]
    param([Parameter(Mandatory)][ValidateSet('ping','createInstance')][string]$Route, [System.Collections.IDictionary]$Data)
    # Follow the installed client's x_api_token authentication. Never persist or return it.
    Add-Type -AssemblyName System.Net.Http
    $hive=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
    $root=$null; $config=$null; $handler=$null; $client=$null; $response=$null; $content=$null; $token=$null
    try {
        $root=$hive.OpenSubKey('SOFTWARE\BlueStacks_bgp64',$false)
        if ($null -eq $root) { throw 'Installed BS4 was not found.' }
        $config=$root.OpenSubKey('Config',$false)
        if ($null -eq $config) { throw 'Agent configuration was not found.' }
        $port=[int]$config.GetValue('AgentServerPort',0)
        if ($port -lt 1 -or $port -gt 65535) { throw 'Installed agent port is invalid.' }
        $token=[string]$root.GetValue('ApiToken')
        if ([string]::IsNullOrWhiteSpace($token)) { throw 'Installed API credential unavailable.' }
        $handler=[System.Net.Http.HttpClientHandler]::new()
        $handler.UseProxy=$false; $handler.AllowAutoRedirect=$false
        $client=[System.Net.Http.HttpClient]::new($handler)
        $client.Timeout=[TimeSpan]::FromSeconds($(if($Route -eq 'ping'){5}else{120}))
        if (-not $client.DefaultRequestHeaders.TryAddWithoutValidation('x_api_token',$token)) { throw 'Could not set agent credential.' }
        $uri='http://127.0.0.1:'+ $port+'/'+$Route
        if ($Route -eq 'ping') {
            $response=$client.GetAsync($uri).GetAwaiter().GetResult()
        } else {
            if ($null -eq $Data -or $Data['vmtype'] -ne 'fresh' -or $Data['vmname'] -cnotmatch '^Android_[1-9][0-9]*$') { throw 'Only a named fresh instance request is allowed.' }
            $keys=@($Data.Keys)
            if ($keys.Count -ne 3 -or @($keys | Where-Object {$_ -notin @('vmtype','vmname','settings')}).Count -gt 0) { throw 'Unexpected createInstance fields.' }
            $settings=$Data['settings'] | ConvertFrom-Json
            if ($settings.abi -ne 7) { throw 'Fresh instance must use ABI 7.' }
            $inventory=Get-CriesRuntimeInventory
            $null=Test-CriesFactoryBase -Inventory $inventory
            $reserved=@($inventory.Instances | ForEach-Object {$_.Name})+@($inventory.ReservedNames)
            if($Data['vmname'] -in $reserved){throw 'Requested instance name is already reserved.'}
            $installDirectory=[string]$root.GetValue('InstallDir')
            $expectedTools=@{
                'HD-Agent.exe'='2437845CB73608EB5F91B1E5D065D206B7A82203827BB4C99508E25A2C0465FC'
                'HD-VmManager.exe'='754A165B54EC57FD25195A8461FBDC6183C0A201B9A3E106EB44605B26FB0E18'
            }
            foreach($name in $expectedTools.Keys){
                if((Get-FileHash -LiteralPath (Join-Path $installDirectory $name) -Algorithm SHA256).Hash -ne $expectedTools[$name]){throw ('Installed creation tool hash differs: '+$name)}
            }
            $form=[System.Collections.Generic.Dictionary[string,string]]::new()
            foreach($key in $keys) { $form.Add([string]$key,[string]$Data[$key]) }
            $content=[System.Net.Http.FormUrlEncodedContent]::new($form)
            try { $response=$client.PostAsync($uri,$content).GetAwaiter().GetResult() }
            catch { throw 'Creation outcome is unknown. Inspect current instances before any retry; the request was not retried.' }
        }
        if (-not $response.IsSuccessStatusCode) { throw ('Agent HTTP status '+[int]$response.StatusCode) }
        $body=$response.Content.ReadAsStringAsync().GetAwaiter().GetResult() | ConvertFrom-Json
        if ($body.PSObject.Properties.Name -notcontains 'success' -or $body.success -isnot [bool] -or -not $body.success) {
            throw 'Agent rejected the request. No automatic retry was attempted.'
        }
        # Do not expose full vmconfig or error bodies: they can contain identifiers.
        [pscustomobject]@{Success=$true;Route=$Route}
    } finally {
        $token=$null
        if($null -ne $content){$content.Dispose()}; if($null -ne $response){$response.Dispose()}
        if($null -ne $client){$client.Dispose()}; if($null -ne $handler){$handler.Dispose()}
        if($null -ne $config){$config.Dispose()}; if($null -ne $root){$root.Dispose()}; $hive.Dispose()
    }
}

Export-ModuleMember -Function Get-CriesRuntimeInventory,Get-CriesLaunchPlan,Get-CriesBootstrapPlan,Test-CriesFactoryBase,Invoke-CriesAgentRequest
