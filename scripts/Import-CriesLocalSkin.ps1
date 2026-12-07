[CmdletBinding()]
param([Parameter(Mandatory)][string]$SourceDirectory,[string]$ProjectRoot='D:\Cries.prj',[switch]$Select,[switch]$ValidateOnly)
$ErrorActionPreference='Stop'
if($PSVersionTable.PSVersion.Major-gt5){
 $forward=@('-NoProfile','-ExecutionPolicy','Bypass','-File',$PSCommandPath,'-SourceDirectory',$SourceDirectory,'-ProjectRoot',$ProjectRoot)
 if($Select){$forward+='-Select'};if($ValidateOnly){$forward+='-ValidateOnly'}
 & "$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" @forward
 if($LASTEXITCODE-ne0){throw 'Local skin importer failed'};return
}
$source=Join-Path (Split-Path -Parent $PSScriptRoot) 'src\Cries.FovTraining\LocalSkinPack.cs'
if(-not('Cries.FovTraining.LocalSkinPack' -as [type])){Add-Type -Path $source -ReferencedAssemblies System,System.Core,System.Drawing,System.Web.Extensions}
$result=if($ValidateOnly){[Cries.FovTraining.LocalSkinPack]::Validate([IO.Path]::GetFullPath($SourceDirectory))}else{[Cries.FovTraining.LocalSkinPack]::Import([IO.Path]::GetFullPath($ProjectRoot),[IO.Path]::GetFullPath($SourceDirectory),[bool]$Select)}
$result|ConvertTo-Json -Depth 5
