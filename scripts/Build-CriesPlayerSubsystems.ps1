[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh player package required'}
New-Item -ItemType Directory -Path $out|Out-Null
$lock=Get-Content (Join-Path $root 'tools.lock.json') -Raw|ConvertFrom-Json;$dnlib=Join-Path $root $lock.dnlib.dllPath
if((Get-FileHash $dnlib).Hash-ne$lock.dnlib.dllSha256){throw 'Analysis dependency differs'}
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$patcher=Join-Path $out 'PlayerSubsystemPatcher.exe'
& $csc /nologo /target:exe /optimize+ "/out:$patcher" "/reference:$dnlib" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.PlayerTuning\PlayerSubsystemPatcher.cs')
if($LASTEXITCODE-ne0){throw 'Player patcher compile failed'}
Copy-Item -LiteralPath $dnlib -Destination (Join-Path $out 'dnlib.dll')
$report=& $patcher (Join-Path $root 'base\extracted\pf\HD-Player.exe') (Join-Path $out 'HD-Player.exe')
if($LASTEXITCODE-ne0){throw 'Player patch verification failed'}
($report -join [Environment]::NewLine)|ConvertFrom-Json|ConvertTo-Json -Depth 8|Set-Content (Join-Path $out 'player-subsystems.json') -Encoding UTF8
Write-Output $out
