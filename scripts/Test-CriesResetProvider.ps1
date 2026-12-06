[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-reset-provider-v1b')
$ErrorActionPreference='Stop'
if($BuildName-notmatch'^[A-Za-z0-9][A-Za-z0-9._-]*$'){throw 'Invalid build name'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path;$build=(Resolve-Path -LiteralPath (Join-Path $root ('build\'+$BuildName))).Path
$manifest=Get-Content -LiteralPath (Join-Path $build 'manifest.json') -Raw|ConvertFrom-Json
if((Get-FileHash -LiteralPath (Join-Path $build 'Cries.ResetProvider.dll')).Hash-ne$manifest.nativeSha256){throw 'Reset candidate hash mismatch'}
$out=Join-Path $root ('inspect\reset-provider\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $out|Out-Null
$journal=Get-Content -LiteralPath (Get-Content -LiteralPath (Join-Path $root 'inspect\gl-live-host\last-journal.txt') -Raw).Trim() -Raw|ConvertFrom-Json
function Protected{foreach($p in $journal.protected.PSObject.Properties){if((Get-FileHash -LiteralPath $p.Name).Hash-ne$p.Value){throw ('Protected file differs: '+$p.Name)}}}
Protected
$shaders=Join-Path $root 'inspect\viewmodel-apply\reset-shader-inspection'
$vs=Join-Path $shaders '7db9274c0811a2231cd74c12db2cc5adf7430da6cfe83ffc7c5812bb2d78797b.glsl'
$fs=Join-Path $shaders '9272d753d11adb72cbe675c55033fdcd61404853f29d64405955df88925e1b76.glsl'
function Run([string]$name,[string]$arguments){
 $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=Join-Path $build ($name+'.exe');$info.WorkingDirectory=$build;$info.Arguments=$arguments;$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
 $p=[Diagnostics.Process]::Start($info);$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
 if(-not $p.WaitForExit(20000)){$p.Kill();$p.WaitForExit();throw ('Only owned reset fixture timed out: '+$name)}
 $text=$stdout.GetAwaiter().GetResult();$errors=$stderr.GetAwaiter().GetResult()
 $text|Set-Content -LiteralPath (Join-Path $out ($name+'-stdout.txt')) -Encoding UTF8
 $errors|Set-Content -LiteralPath (Join-Path $out ($name+'-stderr.txt')) -Encoding UTF8
 if($p.ExitCode-ne0){throw ('Owned reset fixture failed: '+$name+'; '+$errors+'; see '+$out)}
 return (($text.Trim()-split"`r?`n"|Select-Object -Last 1)|ConvertFrom-Json)
}
$contracts=Run 'reset-packet-tests' ''
$gpu=Run 'reset-gl-probe' ('"'+$vs+'" "'+$fs+'"')
Protected
[ordered]@{utc=[DateTime]::UtcNow.ToString('o');build=$BuildName;nativeSha256=$manifest.nativeSha256;contracts=$contracts;gpu=$gpu;protectedFilesUnchanged=$true;runtimeInstalled=$false;gameAccepted=$false;steadyDepthReadbackInstalled=$false;scope='Owned reset calibration and current GL packet capture, not actual host coverage or game FPS acceptance'}|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'report.json') -Encoding UTF8
Write-Output (Join-Path $out 'report.json')
