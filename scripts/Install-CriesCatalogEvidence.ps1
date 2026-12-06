[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$SourceDirectory=(Join-Path (Split-Path -Parent $PSScriptRoot) 'catalog\reviews'),[switch]$PreflightOnly)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath($ProjectRoot);$target=Join-Path $root 'inspect\viewmodel-runtime'
$files=@(Get-ChildItem -LiteralPath $SourceDirectory -File -Filter '*-review-*.json')
if(-not$files.Count){throw 'No reviewed catalog evidence supplied'}
foreach($file in $files){
 $review=Get-Content -LiteralPath $file.FullName -Raw|ConvertFrom-Json
 if($review.schema-ne1-or$review.reviewed-ne$true-or-not$review.sourcePairs){throw ('Invalid review summary: '+$file.Name)}
 foreach($pair in $review.sourcePairs){if($pair.Vertex-notmatch'^[a-f0-9]{64}$'-or$pair.Fragment-notmatch'^[a-f0-9]{64}$'-or$pair.Reviewed-ne$true){throw 'Invalid exact source pair'}}
 if(-not$PreflightOnly){
  New-Item -ItemType Directory -Path $target -Force|Out-Null
  $to=Join-Path $target $file.Name
  # Existing private/full reviews take precedence. Never overwrite captured evidence.
  if(-not(Test-Path -LiteralPath $to)){Copy-Item -LiteralPath $file.FullName -Destination $to}
 }
}
Write-Output ('Validated '+$files.Count+' sanitized review summaries')
