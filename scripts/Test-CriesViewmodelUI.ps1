[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$out=Join-Path $root ('inspect\viewmodel-ui\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'))
New-Item -ItemType Directory -Path $out -Force|Out-Null
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF'
$sources=@(Get-ChildItem -LiteralPath (Join-Path $root 'src\Cries.MacDesktop') -Filter '*.cs'|Select-Object -ExpandProperty FullName)
$sources+=Join-Path $root 'src\Cries.MacDesktop.Tests\PreviewHarness.cs'
$sources+=Join-Path $root 'src\Cries.MacDesktop.Tests\ViewmodelTests.cs'
$test=Join-Path $out 'ViewmodelTests.exe'
& $csc /nologo /target:exe /main:ViewmodelTests /optimize+ "/out:$test" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Xaml.dll "/resource:$root\assets\brand\cries-wordmark-c-v1.svg,Cries.Wordmark.svg" "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" "/reference:$wpf\UIAutomationProvider.dll" "/reference:$wpf\UIAutomationTypes.dll" $sources
if($LASTEXITCODE-ne0){throw 'Viewmodel UI tests compilation failed'}
$lines=& $test 2> (Join-Path $out 'stderr.txt')
$lines|Set-Content -LiteralPath (Join-Path $out 'stdout.txt') -Encoding UTF8
if($LASTEXITCODE-ne0){$lines|Select-Object -Last 4|Write-Output;Get-Content -LiteralPath (Join-Path $out 'stderr.txt')|Write-Output;throw ('Viewmodel UI tests failed: '+$out)}
$lines|Select-Object -Last 1|Set-Content -LiteralPath (Join-Path $out 'result.json') -Encoding UTF8
Write-Output ($lines|Select-Object -Last 1)
Write-Output $out
