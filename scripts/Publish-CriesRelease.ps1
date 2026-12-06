[CmdletBinding()]
param([Parameter(Mandatory)][string]$Version,[Parameter(Mandatory)][string]$Archive,[Parameter(Mandatory)][string]$BodyFile)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($Version-notmatch'^[A-Za-z0-9._-]+$'-or-not(Test-Path $Archive)-or-not(Test-Path ($Archive+'.sha256'))){throw 'Prepared ZIP and checksum required'}
$sum=(Get-Content ($Archive+'.sha256') -Raw).Trim().Split(' ')[0];if((Get-FileHash $Archive).Hash.ToLowerInvariant()-ne$sum){throw 'Archive checksum differs'}
$sha=git -C $root rev-parse HEAD;if($LASTEXITCODE-ne0){throw 'No source commit'}
$remote=(git -C $root ls-remote origin refs/heads/main)-split'\s+'|Select-Object -First 1
if($LASTEXITCODE-ne0-or$remote-ne$sha){throw 'Source commit must be synced before release'}
$lines=@('protocol=https','host=github.com','')|git credential fill;if($LASTEXITCODE-ne0){throw 'GitHub credential manager failed'}
$credential=@{};foreach($line in $lines){$i=$line.IndexOf('=');if($i-gt0){$credential[$line.Substring(0,$i)]=$line.Substring($i+1)}}
$headers=@{Authorization=('Bearer '+$credential['password']);Accept='application/vnd.github+json';'X-GitHub-Api-Version'='2022-11-28';'User-Agent'='Cries-Repository-Sync'}
try{
 $api='https://api.github.com/repos/TrezzyCode/Cries_Emulator/releases';$tag='v'+$Version
 try{$existing=Invoke-RestMethod -Uri ($api+'/tags/'+$tag) -Headers $headers;throw 'This release exists; use a new version'}catch{if(-not$_.Exception.Response-or[int]$_.Exception.Response.StatusCode-ne404){throw}}
 $body=@{tag_name=$tag;target_commitish=$sha;name=('Cries '+$Version);body=[IO.File]::ReadAllText((Resolve-Path $BodyFile));draft=$false;prerelease=$true}|ConvertTo-Json
 $release=Invoke-RestMethod -Uri $api -Method Post -Headers $headers -ContentType 'application/json' -Body ([Text.Encoding]::UTF8.GetBytes($body))
 foreach($file in @($Archive,($Archive+'.sha256'))){
  $url=($release.upload_url-replace'\{\?name,label\}','')+'?name='+[Uri]::EscapeDataString((Split-Path $file -Leaf))
  $asset=Invoke-RestMethod -Uri $url -Method Post -Headers $headers -ContentType 'application/octet-stream' -InFile (Resolve-Path $file)
  Write-Output $asset.browser_download_url
 }
 Write-Output $release.html_url
}finally{$headers.Clear();$credential.Clear();$lines=$null}
