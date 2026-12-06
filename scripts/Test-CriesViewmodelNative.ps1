[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$build=Join-Path $root 'build\native-viewmodel-v1'
$run=Join-Path $root ('inspect\viewmodel-native-v1\runs\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'))
New-Item -ItemType Directory -Path $run -Force|Out-Null
$protected=@(
 (Join-Path $root 'runtime\BlueStacks_bgp64\Client\Bluestacks.exe'),
 (Join-Path $root 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'),
 'C:\Program Files\BlueStacks_bgp64\HD-Player.exe',
 'C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll'
)
function Get-ProtectedHashes {
 $result=[ordered]@{}
 foreach($file in $protected){$result[$file]=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash}
 return $result
}
$before=Get-ProtectedHashes
$contractText=& (Join-Path $build 'contract-tests.exe') 2> (Join-Path $run 'contract-stderr.txt')
if($LASTEXITCODE-ne0){throw ('Native contract failed; see '+$run)}
$contractText|Set-Content -LiteralPath (Join-Path $run 'contract.json') -Encoding UTF8
$contract=($contractText -join "`n")|ConvertFrom-Json
$glText=& (Join-Path $build 'opengl-probe.exe') $run 2> (Join-Path $run 'opengl-stderr.txt')
if($LASTEXITCODE-ne0){throw ('Owned OpenGL probe failed; see '+$run)}
$glText|Set-Content -LiteralPath (Join-Path $run 'opengl.json') -Encoding UTF8
$gl=($glText -join "`n")|ConvertFrom-Json
$after=Get-ProtectedHashes
foreach($file in $protected){if($before[$file]-ne$after[$file]){throw ('Protected file changed: '+$file)}}
$report=[ordered]@{
 schema=1;utc=[DateTime]::UtcNow.ToString('o');status='passed'
 contract=$contract;opengl=$gl;protectedFilesUnchanged=$true;protectedSha256=$after
 runtimeIntegrated=$false;releaseEligible=$false
 scope='Owned native synthetic fixtures. No emulator interception, game acceptance or performance result.'
 outputs=$run
}
$report|ConvertTo-Json -Depth 7|Set-Content -LiteralPath (Join-Path $run 'report.json') -Encoding UTF8
Write-Output ('Native contract: '+$contract.passed+'; owned OpenGL: '+$gl.passed+'; runtime integrated: false')
Write-Output (Join-Path $run 'report.json')
