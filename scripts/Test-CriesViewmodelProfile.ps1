[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-viewmodel-apply-profile-v2b')
$ErrorActionPreference='Stop'
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$build=(Resolve-Path -LiteralPath (Join-Path $root ('build\'+$BuildName))).Path
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip')).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$source=Join-Path $root 'src\Cries.Viewmodel.Bridge';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$out=Join-Path $root ('inspect\viewmodel-profile\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $out|Out-Null
$state=Get-Content -LiteralPath (Get-Content -LiteralPath (Join-Path $root 'inspect\gl-live-host\last-journal.txt') -Raw).Trim() -Raw|ConvertFrom-Json
function CheckProtected{foreach($p in $state.protected.PSObject.Properties){if((Get-FileHash -LiteralPath $p.Name).Hash-ne$p.Value){throw ('Protected file differs: '+$p.Name)}}}
CheckProtected
$priorGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$priorLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $root '.tools\zig\cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 & $zig cc -std=c11 -O2 -Wall -Wextra -Werror -shared -DCV_PROFILE_BRIDGE_FIXTURE (Join-Path $native 'apply_opengl_probe.c') (Join-Path $source 'owned_gpu_entry.c') (Join-Path $build 'Cries.Viewmodel.Apply.lib') -lopengl32 -lgdi32 -luser32 -o (Join-Path $build 'Cries.OwnedProfileGpu.dll')
 if($LASTEXITCODE-ne0){throw 'Owned profile GPU library compilation failed'}
 $csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
 & $csc /nologo /utf8output /optimize+ /target:exe "/out:$build\profile-bridge-tests.exe" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $source 'ProfileBridge.cs') (Join-Path $source 'ProfileBridgeTests.cs') (Join-Path $root 'src\Cries.MacDesktop\ViewmodelSettings.cs')
 if($LASTEXITCODE-ne0){throw 'Managed profile pipeline compilation failed'}
 $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=Join-Path $build 'profile-bridge-tests.exe';$info.WorkingDirectory=$build;$info.Arguments='"'+$build+'" "'+$out+'"';$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
 $p=[Diagnostics.Process]::Start($info);$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
 if(-not $p.WaitForExit(20000)){$p.Kill();$p.WaitForExit();throw 'Only owned profile pipeline fixture timed out'}
 $text=$stdout.GetAwaiter().GetResult();$errors=$stderr.GetAwaiter().GetResult()
 $text|Set-Content -LiteralPath (Join-Path $out 'stdout.txt') -Encoding UTF8
 $errors|Set-Content -LiteralPath (Join-Path $out 'stderr.txt') -Encoding UTF8
 if($p.ExitCode-ne0){throw ('Owned profile pipeline failed: '+$errors+'; see '+$out)}
 # Native CRT stdout can flush after managed Console output at process exit.
 # Identify each report by its explicit fields, not whichever line happens last.
 $jsonRows=@($text-split"`r?`n"|Where-Object {$_.StartsWith('{')}|ForEach-Object {$_|ConvertFrom-Json})
 $pipeline=@($jsonRows|Where-Object {$_.PSObject.Properties.Name-contains'gameAccepted'})
 $gpu=@($jsonRows|Where-Object {$_.PSObject.Properties.Name-contains'restorationChecks'})
 if($pipeline.Count-ne1-or$gpu.Count-ne1){throw 'Expected one managed pipeline and one owned GPU report'}
 $result=$pipeline[0]
 CheckProtected
 [ordered]@{utc=[DateTime]::UtcNow.ToString('o');build=$BuildName;pipeline=$result;gpu=$gpu[0];nativeSha256=(Get-FileHash -LiteralPath (Join-Path $build 'Cries.Viewmodel.Apply.dll')).Hash;protectedFilesUnchanged=$true;runtimeInstalled=$false;gameAccepted=$false}|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'report.json') -Encoding UTF8
 Write-Output (Join-Path $out 'report.json')
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$priorGlobal;$env:ZIG_LOCAL_CACHE_DIR=$priorLocal}
