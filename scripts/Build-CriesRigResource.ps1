[CmdletBinding()]
param([Parameter(Mandatory)][string]$Resource,[Parameter(Mandatory)][ValidatePattern('^[a-fA-F0-9]{64}$')][string]$Sha256,[Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop'
$source=(Resolve-Path -LiteralPath $Resource).Path;$item=Get-Item -LiteralPath $source
if($item.PSIsContainer-or($item.Attributes-band[IO.FileAttributes]::ReparsePoint)-or$item.Length-lt96-or$item.Length-gt67108864-or(Get-FileHash -LiteralPath $source).Hash-ne$Sha256){throw 'Private rig resource pin/size differs'}
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh resource embedding directory required'}
if($out.Contains('"')-or$out.Contains("`r")-or$out.Contains("`n")){throw 'Unsupported assembly resource path'}
New-Item -ItemType Directory -Path $out|Out-Null
$copy=Join-Path $out 'cs-knife-actions.bin';Copy-Item -LiteralPath $source -Destination $copy
if((Get-FileHash -LiteralPath $copy).Hash-ne$Sha256-or(Get-Item -LiteralPath $copy).Length-ne$item.Length){throw 'Copied resource differs'}
$assembly=Join-Path $out 'cs_knife_actions.S';$incbin=$copy.Replace('\','/')
@('.section .rdata,"dr"','.balign 16','.global CvCsKnifeActionData','CvCsKnifeActionData:',('.incbin "'+$incbin+'"'),'.balign 4','.global CvCsKnifeActionBytes','CvCsKnifeActionBytes:',('.long '+$item.Length))|Set-Content -LiteralPath $assembly -Encoding ascii
$proof=[pscustomobject]@{schema=1;assembly=$assembly;resource=$copy;bytes=$item.Length;sha256=$Sha256.ToUpperInvariant();runtimeInstalled=$false}
$proof|ConvertTo-Json|Set-Content (Join-Path $out 'embedding.json') -Encoding UTF8
$proof

