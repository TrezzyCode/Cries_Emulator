[CmdletBinding()]
param([string]$OutputDirectory,[switch]$WindowLifecycle)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot;if(-not$OutputDirectory){$OutputDirectory=Join-Path $root 'build\window-edge-checks'}
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null;$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF';$exe=Join-Path $out 'window-edges.exe'
& $csc /nologo /platform:x64 /target:exe /optimize+ "/out:$exe" /reference:System.Core.dll /reference:System.Xaml.dll "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" (Join-Path $root 'src\Cries.MacDesktop\WindowEdgeSmoothing.cs') (Join-Path $root 'src\Cries.WebHost\WindowEdgeTests.cs')
if($LASTEXITCODE-ne0){throw 'Window-edge fixture compile failed'}
if($WindowLifecycle){$report=Join-Path $out 'window-lifecycle.json';& $exe $report;if($LASTEXITCODE-ne0){if(Test-Path $report){Get-Content $report};throw 'Window lifecycle check failed'};Get-Content $report}else{& $exe --raster-only;if($LASTEXITCODE-ne0){throw 'Alpha edge check failed'}}
