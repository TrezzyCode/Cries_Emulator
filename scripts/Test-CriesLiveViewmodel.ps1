[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot;New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$exe=Join-Path $OutputDirectory 'live-tests.exe'
& $csc /nologo /target:exe /optimize+ /main:Cries.FovTraining.LiveViewmodelTests ('/out:'+$exe) /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.Viewmodel.Bridge\ProfileBridge.cs') (Join-Path $root 'src\Cries.Viewmodel.Bridge\LiveViewmodelProtocol.cs') (Join-Path $root 'src\Cries.FovTraining\LiveViewmodelServer.cs') (Join-Path $root 'src\Cries.FovTraining\LiveViewmodelTests.cs')
if($LASTEXITCODE-ne0){throw 'Live control fixture compile failed'}
& $exe;if($LASTEXITCODE-ne0){throw 'Live control fixture failed'}
