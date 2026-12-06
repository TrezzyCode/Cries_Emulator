Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
function Update-CriesRenderBootMode {
    [CmdletBinding()]
    param([Parameter(Mandatory)][AllowEmptyString()][string]$BootParameters,[ValidateSet(1,2)][int]$ExpectedMode,[ValidateSet(1,2)][int]$TargetMode)
    $pattern='(^|\s)GlMode=(?<mode>\d+)(?=\s|$)'
    $matches=[regex]::Matches($BootParameters,$pattern)
    if($matches.Count -ne 1){throw 'Exactly one GlMode boot parameter is required.'}
    if([int]$matches[0].Groups['mode'].Value -ne $ExpectedMode){throw 'GlMode boot state changed or is unsupported.'}
    $replacement=$matches[0].Groups[1].Value+'GlMode='+$TargetMode
    $BootParameters.Remove($matches[0].Index,$matches[0].Length).Insert($matches[0].Index,$replacement)
}
Export-ModuleMember -Function Update-CriesRenderBootMode
