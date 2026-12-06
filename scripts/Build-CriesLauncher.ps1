[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$tools=Join-Path $root 'build\launcher-tools'
New-Item -ItemType Directory -Force -Path $tools|Out-Null
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF'
& $csc /nologo /target:exe "/out:$tools\RenderIcon.exe" /reference:System.Xaml.dll "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" (Join-Path $root 'src\Cries.Desktop\RenderIcon.cs')
if($LASTEXITCODE -ne 0){throw 'Icon exporter compilation failed'}
& "$tools\RenderIcon.exe" "$tools\icon.png" "$tools\icon.ico"
if($LASTEXITCODE -ne 0){throw 'Icon export failed'}
$entry=Join-Path $root 'Cries.exe'
if(Test-Path -LiteralPath $entry){$backup=Join-Path $tools ('Cries-'+(Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssfffZ')+'.exe');Copy-Item -LiteralPath $entry -Destination $backup}
& $csc /nologo /target:winexe /optimize+ "/out:$entry" "/win32icon:$tools\icon.ico" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.Desktop\Launcher.cs')
if($LASTEXITCODE -ne 0){throw 'Development entry compilation failed'}
$check=Start-Process -FilePath $entry -ArgumentList '--check' -WindowStyle Hidden -Wait -PassThru
if($check.ExitCode -ne 0){throw 'Existing-instance launch plan failed; inspect launcher.log'}
Get-Content -LiteralPath (Join-Path $root 'build\launcher-plan.json') -Raw
