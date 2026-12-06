Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Render.psm1') -Force
$checks=0
foreach($text in @('GlMode=1','abivalue=7 GlMode=1 GlTransport=3','otherGlMode=99 GlMode=1 x=2',"a=1`tGlMode=1`tb=2")){
    $changed=Update-CriesRenderBootMode -BootParameters $text -ExpectedMode 1 -TargetMode 2
    $restored=Update-CriesRenderBootMode -BootParameters $changed -ExpectedMode 2 -TargetMode 1
    if($restored -cne $text){throw 'Renderer transform is not exactly reversible'}
    $checks++
}
foreach($bad in @('','abivalue=7','GlMode=1 GlMode=1','GlMode=2','GlMode=10','XGlMode=1')){
    $rejected=$false
    try{$null=Update-CriesRenderBootMode -BootParameters $bad -ExpectedMode 1 -TargetMode 2}catch{$rejected=$true}
    if(-not $rejected){throw 'Accepted invalid or stale boot configuration'}
    $checks++
}
[pscustomobject]@{Passed=$checks;Scope='Boot token preservation, exact reversal and stale/ambiguous state refusal';RegistryChanged=$false}
