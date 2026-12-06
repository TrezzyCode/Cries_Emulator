[CmdletBinding()]
param([Parameter(Mandatory)][string]$DesktopDll,[Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null;$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF';$exe=Join-Path $out 'early-boot-tests.exe'
& $csc /nologo /platform:x64 /target:winexe /optimize+ "/out:$exe" /reference:System.Xaml.dll "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" (Join-Path $root 'src\Cries.WebHost\EarlyBootTests.cs')
if($LASTEXITCODE-ne0){throw 'Early boot fixture build failed'}
$p=Start-Process -FilePath $exe -ArgumentList @(('"'+(Resolve-Path -LiteralPath $DesktopDll).Path+'"'),('"'+$out+'"')) -WindowStyle Hidden -PassThru
if(-not$p.WaitForExit(12000)){throw 'Early boot fixture did not complete'}
if($p.ExitCode-ne0){if(Test-Path (Join-Path $out 'failure.txt')){Get-Content (Join-Path $out 'failure.txt')};throw 'Early boot check failed'}
Get-Content (Join-Path $out 'report.json')
