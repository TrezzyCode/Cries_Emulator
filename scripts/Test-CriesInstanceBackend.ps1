[CmdletBinding()]
param([string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if(-not$OutputDirectory){$OutputDirectory=Join-Path $root 'build\instance-guards'}
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$exe=Join-Path $OutputDirectory 'instance-guards.exe'
& $csc /nologo /target:exe /optimize+ "/out:$exe" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Management.dll /reference:System.Net.Http.dll /reference:Microsoft.CSharp.dll (Join-Path $root 'src\Cries.WebHost\InstanceBackend.cs') (Join-Path $root 'src\Cries.WebHost\InstanceBackendTests.cs')
if($LASTEXITCODE-ne0){throw 'Instance guard test compilation failed'}
& $exe;if($LASTEXITCODE-ne0){throw 'Owned instance guards failed'}
