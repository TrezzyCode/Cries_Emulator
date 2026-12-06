[CmdletBinding()]
param([Parameter(Mandatory)][string]$UiPackage,[Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot;$package=(Resolve-Path -LiteralPath $UiPackage).Path
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null;$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
foreach($file in @('Microsoft.Web.WebView2.Core.dll','Microsoft.Web.WebView2.Wpf.dll')){Copy-Item -LiteralPath (Join-Path $package $file) -Destination $out -Force}
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF';$exe=Join-Path $out 'electric-startup-tests.exe'
& $csc /nologo /platform:x64 /target:winexe /optimize+ "/out:$exe" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Drawing.dll /reference:System.Xaml.dll "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" "/reference:$package\Microsoft.Web.WebView2.Core.dll" "/reference:$package\Microsoft.Web.WebView2.Wpf.dll" (Join-Path $root 'src\Cries.WebHost\StartupView.cs') (Join-Path $root 'src\Cries.WebHost\StartupViewTests.cs')
if($LASTEXITCODE-ne0){throw 'Electric startup fixture compilation failed'}
'<?xml version="1.0"?><configuration><startup><supportedRuntime version="v4.0" sku=".NETFramework,Version=v4.8"/></startup></configuration>'|Set-Content -LiteralPath ($exe+'.config') -Encoding utf8
$p=Start-Process -FilePath $exe -ArgumentList @(('"'+$root+'"'),('"'+$package+'"'),('"'+$out+'"')) -WindowStyle Hidden -PassThru
if(-not$p.WaitForExit(30000)){throw 'Owned electric-startup test timed out; inspect before retrying'}
if($p.ExitCode-ne0){if(Test-Path (Join-Path $out 'failure.txt')){Get-Content (Join-Path $out 'failure.txt')};throw 'Owned electric-startup check failed'}
Get-Content -LiteralPath (Join-Path $out 'report.json')
