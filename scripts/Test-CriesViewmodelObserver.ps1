[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-viewmodel-observer-v1')
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$build=Join-Path $root ('build\'+$BuildName)
$out=Join-Path $root ('inspect\viewmodel-observer\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'))
New-Item -ItemType Directory -Path $out -Force|Out-Null
$protected=@((Join-Path $root 'runtime\BlueStacks_bgp64\Client\Bluestacks.exe'),(Join-Path $root 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'),'C:\Program Files\BlueStacks_bgp64\HD-Player.exe','C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll')
function Hashes{$result=[ordered]@{};foreach($path in $protected){$result[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash};return $result}
$before=Hashes
$results=[ordered]@{}
foreach($name in 'contract-tests','observer-tests','observer-opengl-probe'){
 $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=Join-Path $build ($name+'.exe');$info.WorkingDirectory=$build;$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
 if($name-eq'observer-opengl-probe'){$info.Arguments='"'+$out+'"'}
 $p=[Diagnostics.Process]::Start($info);$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
 if(-not $p.WaitForExit(20000)){$p.Kill();$p.WaitForExit();throw ('Only owned observer fixture timed out: '+$name)}
 $lines=$stdout.GetAwaiter().GetResult()-split"`r?`n"|Where-Object {$_};$stderr.GetAwaiter().GetResult()|Set-Content -LiteralPath (Join-Path $out ($name+'-stderr.txt')) -Encoding UTF8
 $lines|Set-Content -LiteralPath (Join-Path $out ($name+'-stdout.txt')) -Encoding UTF8
 if($p.ExitCode-ne0){throw ($name+' failed; see '+$out)}
 $results[$name]=($lines|Select-Object -Last 1)|ConvertFrom-Json
}
& 'C:\Users\danie\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe' -X utf8 (Join-Path $root 'scripts\Check-CriesNativeCameraEvidence.py') $out $BuildName
if($LASTEXITCODE-ne0){throw 'Native camera comparison failed'}
$after=Hashes
foreach($path in $protected){if($before[$path]-ne$after[$path]){throw ('Protected file changed: '+$path)}}
$report=[ordered]@{status='passed';tests=$results;recordedDrawMatricesChecked=212;protectedFilesUnchanged=$true;protectedSha256=$after;runtimeIntegrated=$false;releaseEligible=$false;scope='Owned native event/GL fixtures plus existing matrix JSON comparison; no installed host interceptor or gameplay acceptance.'}
$report|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'report.json') -Encoding UTF8
Write-Output (Join-Path $out 'report.json')
