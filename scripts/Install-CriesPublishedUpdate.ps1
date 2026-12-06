[CmdletBinding()]
param([switch]$PreflightOnly)
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Install-CriesCatalogEvidence.ps1') -SourceDirectory (Join-Path $PSScriptRoot 'catalog\reviews') -PreflightOnly:$PreflightOnly
& (Join-Path $PSScriptRoot 'Install-CriesViewmodelRuntime.ps1') -PackageRoot $PSScriptRoot -Upgrade -PreflightOnly:$PreflightOnly
