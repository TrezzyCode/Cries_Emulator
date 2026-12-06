[CmdletBinding()]
param([Parameter(Mandatory)][string]$PackageRoot,[switch]$PreflightOnly)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'ReviewedCatalogTransaction.ps1')
Install-CriesCatalogRevision -Project 'D:\Cries.prj' -Package $PackageRoot -PreflightOnly:$PreflightOnly | ConvertTo-Json -Depth 6
