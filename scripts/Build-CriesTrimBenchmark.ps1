[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if(Test-Path -LiteralPath $OutputDirectory){throw 'Use a fresh benchmark output'}
New-Item -ItemType Directory -Path $OutputDirectory|Out-Null
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$sources=@('CaptureRender.cs','CaptureTrimFrames.cs')|ForEach-Object{Join-Path $root ('src\Cries.Performance\'+$_)}
$trust=Join-Path $OutputDirectory 'TrimPhaseTrust.cs'
('namespace Cries.Performance {internal static class TrimPhaseTrust {internal const string Sha256="'+(Get-FileHash (Join-Path $root 'scripts\Measure-CriesTrimAB.ps1')).Hash+'";}}')|Set-Content -LiteralPath $trust -Encoding ascii
$sources+=$trust
$common=@('/nologo','/optimize+','/main:Cries.Performance.CaptureTrimFrames','/reference:System.Core.dll','/reference:System.Web.Extensions.dll')
& $csc @common /target:exe ('/out:'+(Join-Path $OutputDirectory 'preflight.exe')) @sources
if($LASTEXITCODE-ne0){throw 'Benchmark preflight compile failed'}
& $csc @common /target:winexe ('/out:'+(Join-Path $OutputDirectory 'Cries-Trim-Frame-Capture.exe')) ('/win32manifest:'+(Join-Path $root 'src\Cries.Performance\CaptureRender.manifest')) @sources
if($LASTEXITCODE-ne0){throw 'Benchmark collector compile failed'}
Write-Output $OutputDirectory
