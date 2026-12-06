[CmdletBinding()]
param([Parameter(Mandatory)][string]$PackageRoot,[switch]$PreflightOnly,[switch]$ApplyInternal)
$ErrorActionPreference='Stop';$project='D:\Cries.prj';$native='C:\Program Files\BlueStacks_bgp64';$client=Join-Path $project 'runtime\BlueStacks_bgp64\Client\Assets'
. (Join-Path $PSScriptRoot 'ViewmodelRuntimeTransaction.ps1')
$package=[IO.Path]::GetFullPath($PackageRoot)
if(-not$package.StartsWith($project+'\build\',[StringComparison]::OrdinalIgnoreCase)){throw 'Brand package must be in the local build directory'}
$manifest=Get-Content -LiteralPath (Join-Path $package 'manifest.json') -Raw|ConvertFrom-Json
if($manifest.schema-ne1-or$manifest.purpose-ne'cries-approved-c-brand-assets'-or$manifest.embeddedExecutablesChanged-or$manifest.source-ne(Get-CriesRuntimeHash (Join-Path $project 'assets\brand\cries-wordmark-c-v1.svg'))){throw 'Unexpected brand package'}
$allowed=@(@('BlueStacks.ico','BST.ico','MultiInstanceManagerLogo.ico','ProductLogo.ico','bluestacks64logo.png','bluestackslogo.png','instancemanagerlogo.png','logo.png','ProductLogo.png','appFrameIcon.png','btv_logo_two.png')|ForEach-Object {Join-Path $client $_})+@(@('BlueStacks.ico','ProductLogo.ico','ProductLogo.png','WhiteLogo.png')|ForEach-Object {Join-Path $native $_})+@(Join-Path $native 'Assets\installer_logo.png')
foreach($theme in @('anime-blue','anime-lineage','anime-pink')){foreach($name in @('ProductLogo.ico','ProductLogo.png','btv_logo_two.png')){$allowed+=Join-Path (Join-Path (Split-Path -Parent $client) $theme) $name}}
$allowed+=Join-Path $native 'Assets\BlueStacks.ico'
if(@($manifest.files).Count-ne$allowed.Count-or@($manifest.files.target|Select-Object -Unique).Count-ne$allowed.Count){throw 'Unexpected brand target count'}
foreach($entry in $manifest.files){if($entry.target-notin$allowed-or$entry.payload-notmatch'^\d{2}\.(png|ico)$'-or$entry.before-notmatch'^[A-F0-9]{64}$'-or$entry.after-notmatch'^[A-F0-9]{64}$'){throw 'Unexpected asset identity'};if((Get-CriesRuntimeHash (Join-Path $package $entry.payload))-ne$entry.after-or(Get-CriesRuntimeHash $entry.target)-ne$entry.before){throw ('Asset changed: '+$entry.target)}}
if((Get-CriesRuntimeHash (Join-Path $package 'Cries.ico'))-ne$manifest.iconSha256){throw 'Icon payload differs'}
$icon=Join-Path $project 'assets\brand\cries-app-v1.ico';$entryPoint=Join-Path $project 'Cries.exe'
$shortcutSources=@('C:\Users\Public\Desktop\BlueStacks (64-bit).lnk','C:\ProgramData\Microsoft\Windows\Start Menu\Programs\BlueStacks (64-bit).lnk')
$shell=New-Object -ComObject WScript.Shell;$links=@()
try{
 foreach($source in $shortcutSources){if(-not(Test-Path -LiteralPath $source)){continue};$link=$shell.CreateShortcut($source);try{if($link.TargetPath-ine(Join-Path $project 'runtime\BlueStacks_bgp64\Client\Bluestacks.exe')){throw 'Original shortcut belongs to another installation'}}finally{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($link)};$destination=Join-Path (Split-Path -Parent $source) 'Cries.lnk';if(Test-Path -LiteralPath $destination){throw 'Replacement shortcut already exists; preserved'};$links+=@{source=$source;destination=$destination;before=(Get-CriesRuntimeHash $source)}}
 $uninstall='HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\BlueStacks_bgp64';$oldRegistry=Get-ItemProperty -LiteralPath $uninstall
 if($oldRegistry.DisplayName-notin@('BlueStacks (64-bit)','Cries')){throw 'Unexpected uninstall entry'}
 if($PreflightOnly){[ordered]@{status='preflight-passed';assets=$manifest.files.Count;shortcuts=$links.Count;uninstallIcon=$true;embeddedExecutablesChanged=$false;adminRequired=$true}|ConvertTo-Json;return}
 $admin=([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
 if(-not$admin){if($ApplyInternal){throw 'Windows elevation not granted'};$child=Start-Process -FilePath "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -ArgumentList @('-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+$PSCommandPath+'"'),'-PackageRoot',('"'+$package+'"'),'-ApplyInternal') -Verb RunAs -WindowStyle Hidden -PassThru -Wait;if($child.ExitCode-ne0){throw 'Brand installation failed; see inspect\brand-install-result.json'};return}
 if(@(Get-Process Bluestacks,HD-Player,Cries.Instances.Host -ErrorAction SilentlyContinue).Count){throw 'Close Cries normally before applying the brand assets'}
 $stamp=[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ');$backup=Join-Path $project ('backups\brand-assets\'+$stamp);New-Item -ItemType Directory -Path $backup -Force|Out-Null
 $state=[ordered]@{status='prepared';files=@();links=$links;registry=@{path=$uninstall;DisplayName=$oldRegistry.DisplayName;DisplayIcon=$oldRegistry.DisplayIcon}}
 $protected=@((Join-Path $project 'profiles\crosshair\Android_1.json'),(Join-Path $project 'profiles\viewmodel\Android_1\com.axlebolt.standoff2.json'),(Join-Path $project 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'),(Join-Path $native 'HD-Player.exe'),(Join-Path $native 'opengl32.dll'),(Join-Path $native 'HD-Opengl-Native.dll'),(Join-Path $project 'runtime\BlueStacks_bgp64\Client\Cries.Desktop.dll'),$entryPoint);$hashes=@{};foreach($file in $protected){$hashes[$file]=Get-CriesRuntimeHash $file}
 foreach($item in $manifest.files){$saved=Join-Path $backup ('asset-'+$item.payload);Copy-Item -LiteralPath $item.target -Destination $saved;if((Get-CriesRuntimeHash $saved)-ne$item.before){throw 'Backup differs'};$state.files+=@{target=$item.target;backup=$saved;originalSha=$item.before;installedSha=$item.after;source=(Join-Path $package $item.payload)}}
 $iconBefore=Get-CriesRuntimeHash $icon;$saved=Join-Path $backup 'previous-Cries.ico';if($iconBefore){Copy-Item -LiteralPath $icon -Destination $saved};$state.files+=@{target=$icon;backup=$saved;originalSha=$iconBefore;installedSha=$manifest.iconSha256;source=(Join-Path $package 'Cries.ico')}
 $index=0;foreach($item in $links){$item.backup=Join-Path $backup ('shortcut-'+$index+'.lnk');Copy-Item -LiteralPath $item.source -Destination $item.backup;$item.staged=Join-Path $backup ('replacement-'+$index+'.lnk');$link=$shell.CreateShortcut($item.staged);try{$link.TargetPath=$entryPoint;$link.WorkingDirectory=$project;$link.IconLocation=$icon+',0';$link.Description='Cries Emulator';$link.Save()}finally{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($link)};$item.after=Get-CriesRuntimeHash $item.staged;$index++}
 Save-CriesRuntimeJson (Join-Path $backup 'state.json') $state
 try{
  foreach($item in $state.files){if((Get-CriesRuntimeHash $item.target)-ne$item.originalSha){throw 'Asset changed after backup'};Set-CriesRuntimeFile $item.source $item.target $item.installedSha}
  foreach($item in $links){if((Get-CriesRuntimeHash $item.source)-ne$item.before-or(Test-Path -LiteralPath $item.destination)){throw 'Shortcut changed after backup'};Copy-Item -LiteralPath $item.staged -Destination $item.destination;if((Get-CriesRuntimeHash $item.destination)-ne$item.after){throw 'Shortcut copy differs'};Remove-Item -LiteralPath $item.source}
  Set-ItemProperty -LiteralPath $uninstall -Name DisplayName -Value 'Cries';Set-ItemProperty -LiteralPath $uninstall -Name DisplayIcon -Value $icon
  foreach($file in $protected){if((Get-CriesRuntimeHash $file)-ne$hashes[$file]){throw ('Protected runtime or profile changed: '+$file)}}
  $check=Get-ItemProperty -LiteralPath $uninstall;if($check.DisplayName-ne'Cries'-or$check.DisplayIcon-ne$icon){throw 'Uninstall icon readback differs'}
  $state.status='applied';Save-CriesRuntimeJson (Join-Path $backup 'state.json') $state
  [ordered]@{status='applied';assets=$manifest.files.Count;shortcuts=$links.Count;registryIconUpdated=$true;nativeRuntimeAndProfilesPreserved=$true;snapshot=$backup;manifestSha256=(Get-CriesRuntimeHash (Join-Path $package 'manifest.json'))}|ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $project 'inspect\brand-install-result.json') -Encoding UTF8
  Add-Type -TypeDefinition 'using System;using System.Runtime.InteropServices;public static class CriesIconRefresh{[DllImport("shell32.dll")]public static extern void SHChangeNotify(uint e,uint f,IntPtr a,IntPtr b);}'
  [CriesIconRefresh]::SHChangeNotify(0x08000000,0,[IntPtr]::Zero,[IntPtr]::Zero)
 }catch{
  $failure=$_.Exception.Message;foreach($item in $links){if($item.after-and(Get-CriesRuntimeHash $item.destination)-eq$item.after){Remove-Item -LiteralPath $item.destination};if(-not(Test-Path -LiteralPath $item.source)){Copy-Item -LiteralPath $item.backup -Destination $item.source}}
  Set-ItemProperty -LiteralPath $uninstall -Name DisplayName -Value $state.registry.DisplayName;Set-ItemProperty -LiteralPath $uninstall -Name DisplayIcon -Value $state.registry.DisplayIcon;Restore-CriesRuntimeFiles $state;$state.status='rolled-back';Save-CriesRuntimeJson (Join-Path $backup 'state.json') $state
  [ordered]@{status='rolled-back';reason=$failure;snapshot=$backup}|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $project 'inspect\brand-install-result.json') -Encoding UTF8;throw
 }
}finally{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($shell)}
