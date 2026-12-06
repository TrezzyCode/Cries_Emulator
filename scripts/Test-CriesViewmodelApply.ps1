[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-viewmodel-apply-v1')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$build=Join-Path $root ('build\'+$BuildName)
$out=Join-Path $root ('inspect\viewmodel-apply\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'))
New-Item -ItemType Directory -Path $out -Force|Out-Null
$protected=@('C:\Program Files\BlueStacks_bgp64\HD-Player.exe','C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll',(Join-Path $root 'runtime\BlueStacks_bgp64\Client\Bluestacks.exe'),(Join-Path $root 'runtime\BlueStacks_bgp64\Client\Cries.Desktop.dll'),(Join-Path $root 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'))
function Hashes{$values=[ordered]@{};foreach($path in $protected){$values[$path]=(Get-FileHash -LiteralPath $path).Hash};return $values}
$before=Hashes
function OwnedFixture([string]$name,[string]$argument){
 $path=Join-Path $build ($name+'.exe')
 $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=$path;$info.WorkingDirectory=$build;$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
 if($argument){$info.Arguments='"'+$argument+'"'}
 $taskProcess=[Diagnostics.Process]::Start($info);$stdout=$taskProcess.StandardOutput.ReadToEndAsync();$stderr=$taskProcess.StandardError.ReadToEndAsync()
 if(-not $taskProcess.WaitForExit(20000)){$taskProcess.Kill();$taskProcess.WaitForExit();throw ('Owned fixture timeout: '+$name)}
 $text=$stdout.GetAwaiter().GetResult();$errors=$stderr.GetAwaiter().GetResult()
 $text|Set-Content -LiteralPath (Join-Path $out ($name+'-stdout.txt')) -Encoding UTF8
 $errors|Set-Content -LiteralPath (Join-Path $out ($name+'-stderr.txt')) -Encoding UTF8
 if($taskProcess.ExitCode-ne0){Write-Output $errors;throw ('Owned fixture failed: '+$name+'; report '+$out)}
 return (($text.Trim() -split "`r?`n"|Select-Object -Last 1)|ConvertFrom-Json)
}
$gates=OwnedFixture 'apply-gate-tests' ''
$routes=OwnedFixture 'program-router-tests' ''
$gpu=OwnedFixture 'apply-opengl-probe' $out
$after=Hashes;foreach($path in $protected){if($after[$path]-ne$before[$path]){throw ('Protected file changed: '+$path)}}
$report=[ordered]@{utc=[DateTime]::UtcNow.ToString('o');gates=$gates;routes=$routes;gpu=$gpu;protectedFilesUnchanged=$true;protectedSha256=$after;nativeDllSha256=(Get-FileHash -LiteralPath (Join-Path $build 'Cries.Viewmodel.Apply.dll')).Hash;runtimeIntegrated=$false;gameAccepted=$false;scope='Owned identity-keyed routing, resource coordination and actual OpenGL draw application; not installed in HD-Player'}
$report|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'report.json') -Encoding UTF8
Write-Output ('Program-gate checks: '+$gates.passed+'; program-route checks: '+$routes.passed+'; native application GPU checks: '+$gpu.passed)
Write-Output (Join-Path $out 'report.json')
