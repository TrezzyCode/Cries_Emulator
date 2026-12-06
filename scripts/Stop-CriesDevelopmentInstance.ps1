[CmdletBinding()]
param([ValidatePattern('^Android(?:_[0-9]+)?$')][string]$Instance='Android_1',[switch]$PreflightOnly)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Net.Http
$hive=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
$root=$hive.OpenSubKey('SOFTWARE\BlueStacks_bgp64',$false)
$guest=$root.OpenSubKey(('Guests\'+$Instance),$false)
if([string]$root.GetValue('Version') -ne '4.220.0.4001' -or [string]$guest.GetValue('BootParameters') -notmatch '(?:^|\s)abivalue=7(?=\s|$)'){throw 'Unexpected development target'}
if($PreflightOnly){$probe=[System.Net.Http.HttpClientHandler]::new();$probe.Dispose();$guest.Dispose();$root.Dispose();$hive.Dispose();[ordered]@{status='preflight-passed';httpDependencyLoaded=$true;stopRequested=$false;instance=$Instance}|ConvertTo-Json;return}
$config=$root.OpenSubKey('Config',$false)
$port=[int]$config.GetValue('AgentServerPort')
$token=[string]$root.GetValue('ApiToken')
$handler=[System.Net.Http.HttpClientHandler]::new();$handler.UseProxy=$false;$handler.AllowAutoRedirect=$false
$client=[System.Net.Http.HttpClient]::new($handler);$client.Timeout=[TimeSpan]::FromSeconds(10)
$null=$client.DefaultRequestHeaders.TryAddWithoutValidation('x_api_token',$token)
$form=[System.Collections.Generic.Dictionary[string,string]]::new();$form.Add('vmname',$Instance)
$body=[System.Net.Http.FormUrlEncodedContent]::new($form)
try{try{$response=$client.PostAsync(('http://127.0.0.1:'+$port+'/stopInstance'),$body).GetAwaiter().GetResult();if(-not $response.IsSuccessStatusCode){throw ('Native stop status '+[int]$response.StatusCode)}}catch [System.Net.Http.HttpRequestException]{}; $deadline=(Get-Date).AddSeconds(15);do{$running=@(Get-Process Bluestacks,HD-Player -ErrorAction SilentlyContinue);if(-not $running.Count){break};Start-Sleep -Milliseconds 300}while((Get-Date)-lt $deadline);if($running.Count){throw 'Native shutdown not complete; no forced process termination performed'};Write-Output ('Stopped existing development instance '+$Instance+' using original agent.')}finally{$body.Dispose();$client.Dispose();$handler.Dispose();$token=$null;$guest.Dispose();$config.Dispose();$root.Dispose();$hive.Dispose()}
