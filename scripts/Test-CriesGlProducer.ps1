[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$build=(Resolve-Path -LiteralPath (Join-Path $root 'build\native-gl-producer-v1')).Path
$probe=(Resolve-Path -LiteralPath (Join-Path $build 'producer-probe.exe')).Path
if(-not $probe.StartsWith($build+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Probe outside owned build directory'}
$out=Join-Path $root ('inspect\gl-producer\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $out -Force|Out-Null
$protected=@((Join-Path $root 'runtime\BlueStacks_bgp64\Client\Bluestacks.exe'),(Join-Path $root 'runtime\BlueStacks_bgp64\Client\Cries.Desktop.dll'),(Join-Path $root 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'),'C:\Program Files\BlueStacks_bgp64\HD-Player.exe','C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll')
function Hashes{$result=[ordered]@{};foreach($path in $protected){$result[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash};return $result}
$before=Hashes
$sha=(Get-FileHash -LiteralPath $probe -Algorithm SHA256).Hash
function Invoke-OwnedProbe([string]$mode,[string]$arguments){
 if($arguments -and $arguments-notmatch'^[A-Fa-f0-9]{64}$'){throw 'Only a SHA256 argument is accepted'}
 $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=$probe;$info.Arguments=$arguments;$info.WorkingDirectory=$build;$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
 $taskProcess=[Diagnostics.Process]::Start($info)
 $stdout=$taskProcess.StandardOutput.ReadToEndAsync();$stderr=$taskProcess.StandardError.ReadToEndAsync()
 if(-not $taskProcess.WaitForExit(20000)){
  # This is only the process object just created for this exact owned QA path.
  $taskProcess.Kill();$taskProcess.WaitForExit();throw ('Owned QA probe timed out: '+$mode)
 }
 $text=$stdout.GetAwaiter().GetResult();$errors=$stderr.GetAwaiter().GetResult()
 $text|Set-Content -LiteralPath (Join-Path $out ($mode+'-stdout.txt')) -Encoding UTF8
 $errors|Set-Content -LiteralPath (Join-Path $out ($mode+'-stderr.txt')) -Encoding UTF8
 if($taskProcess.ExitCode-ne0){throw ('Owned QA probe failed: '+$mode+'; see '+$out)}
 $json=($text.Trim() -split "`r?`n"|Select-Object -Last 1)|ConvertFrom-Json
 if($json.writePlans-ne0-or$json.runtimeIntegrated){throw 'Unexpected write/runtime capability'}
 return $json
}
$direct=Invoke-OwnedProbe 'resolver' ''
$import=Invoke-OwnedProbe 'owned-import' $sha
$after=Hashes;foreach($path in $protected){if($after[$path]-ne$before[$path]){throw ('Protected file changed: '+$path)}}
$report=[ordered]@{utc=[DateTime]::UtcNow.ToString('o');status='passed';resolver=$direct;ownedImport=$import;probeSha256=$sha;protectedFilesUnchanged=$true;protectedSha256=$after;runtimeIntegrated=$false;hostBindingInstalled=$false;releaseEligible=$false;scope='Owned actual OpenGL resolver and self-import-table tests. No HD-Player/HD-Opengl-Native installation.'}
$report|ConvertTo-Json -Depth 7|Set-Content -LiteralPath (Join-Path $out 'report.json') -Encoding UTF8
Write-Output ('Resolver checks: '+$direct.passed+'; owned import checks: '+$import.passed)
Write-Output (Join-Path $out 'report.json')
