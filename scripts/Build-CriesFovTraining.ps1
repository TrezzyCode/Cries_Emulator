[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[string]$CacheDirectory)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot 'Build-CriesGlProxy.ps1') -ProjectRoot $root -SerialPreview -ResetDiagnostic -ViewmodelApplication -TrainingPreview -OutputDirectory $OutputDirectory -CacheDirectory $CacheDirectory
if($LASTEXITCODE-ne0){throw 'Training proxy build failed'}
$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$controllerSha=(Get-FileHash -LiteralPath (Join-Path $out 'Cries.FovTraining.exe')).Hash
('namespace Cries.Desktop { internal static class TrainingPreviewTrust { public const string ControllerSha256="'+$controllerSha+'"; } }')|Set-Content -LiteralPath (Join-Path $out 'TrainingPreviewTrust.cs') -Encoding ascii
$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF'
$sources=@(Get-ChildItem -LiteralPath (Join-Path $root 'src\Cries.MacDesktop') -Filter '*.cs'|Select-Object -ExpandProperty FullName)
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:library /optimize+ /define:CRIES_FOV_TRAINING "/out:$out\Cries.Desktop.dll" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Xaml.dll "/resource:$root\assets\brand\cries-wordmark-c-v1.svg,Cries.Wordmark.svg" "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" "/reference:$wpf\UIAutomationProvider.dll" "/reference:$wpf\UIAutomationTypes.dll" $sources (Join-Path $out 'TrainingPreviewTrust.cs')
if($LASTEXITCODE-ne0){throw 'Training desktop compilation failed'}
$m=Get-Content -LiteralPath (Join-Path $out 'manifest.json') -Raw|ConvertFrom-Json
$m|Add-Member -NotePropertyName desktopSha256 -NotePropertyValue (Get-FileHash -LiteralPath (Join-Path $out 'Cries.Desktop.dll')).Hash
$m|Add-Member -NotePropertyName baseline -NotePropertyValue '0.3.0-macos-v3-30'
foreach($name in @('Run-CriesFovTraining.ps1','Start-CriesFovTraining.ps1')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination (Join-Path $out $name)}
$m|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding utf8
Write-Output $out
