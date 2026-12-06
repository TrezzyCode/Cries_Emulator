[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-opengl-proxy-v1b',[string]$OutputDirectory,[string]$ReportDirectory,[string]$CacheDirectory,[switch]$PbufferFixture,[switch]$CoreFixture,[switch]$LegacyFixture)
$ErrorActionPreference='Stop'
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path;$build=(Resolve-Path -LiteralPath $(if($OutputDirectory){$OutputDirectory}else{Join-Path $root ('build\'+$BuildName)})).Path
$manifest=Get-Content -LiteralPath (Join-Path $build 'manifest.json') -Raw|ConvertFrom-Json
if((Get-FileHash -LiteralPath (Join-Path $build 'opengl32.dll')).Hash-ne$manifest.dllSha256){throw 'Proxy hash mismatch'}
$out=if($ReportDirectory){[IO.Path]::GetFullPath($ReportDirectory)}else{Join-Path $root ('inspect\opengl-proxy\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'))};New-Item -ItemType Directory -Path $out|Out-Null
$journal=Get-Content -LiteralPath (Get-Content -LiteralPath (Join-Path $root 'inspect\gl-live-host\last-journal.txt') -Raw).Trim() -Raw|ConvertFrom-Json
$currentKeymap=Join-Path $root 'runtime\BlueStacks_bgp64\Engine\UserData\InputMapper\UserFiles\com.axlebolt.standoff2.cfg'
$currentKeymapHash=(Get-FileHash -LiteralPath $currentKeymap).Hash
# The user may edit their mature keymap between trials. Preserve CURRENT bytes;
# never restore/pin the historical imported mapping over those user changes.
function Protected{
 $overlay=$null;$pointer=Join-Path $root 'docs\viewmodel-runtime.json'
 if(Test-Path -LiteralPath $pointer){$record=Get-Content -LiteralPath $pointer -Raw|ConvertFrom-Json;if($record.status-ne'applied'-or$record.build-notmatch'^[A-Za-z0-9._-]+$'){throw 'Incomplete runtime overlay'};$file=Join-Path $root ('build\'+$record.build+'\manifest.json');if((Get-FileHash -LiteralPath $file).Hash-ne$record.manifestSha256){throw 'Runtime overlay manifest differs'};$overlay=Get-Content -LiteralPath $file -Raw|ConvertFrom-Json;if($overlay.purpose-ne'persistent-viewmodel-runtime'-or-not$overlay.releaseViewmodel-or$overlay.ownedApplicationFixture){throw 'Invalid runtime overlay'}}
 $uiHashes=@{};$uiRecordPath=Join-Path $root 'docs\runtime-build.json'
 if(Test-Path $uiRecordPath){
  $uiRecord=Get-Content $uiRecordPath -Raw|ConvertFrom-Json;if($uiRecord.status-ne'applied'-or$uiRecord.build-notmatch'^[A-Za-z0-9._-]+$'){throw 'Incomplete current UI baseline'}
  $uiManifest=Get-Content (Join-Path $root ('build\'+$uiRecord.build+'\manifest.json')) -Raw|ConvertFrom-Json
  if($uiManifest.build-ne$uiRecord.build-or($overlay-and$overlay.baseline-ne$uiRecord.build)){throw 'Mismatched current UI/runtime records'}
  $allow=@('Bluestacks.exe','HD-Common.dll','Cries.Desktop.dll','Cries\wordmark.png','Cries\icon.png','Cries\wallpaper.png')
  foreach($file in $uiManifest.files){if($file.relativePath-notin$allow){throw 'Unexpected current UI target'};$path=Join-Path $root ('runtime\BlueStacks_bgp64\Client\'+$file.relativePath);$value=if($overlay-and$file.relativePath-eq'Cries.Desktop.dll'){$overlay.desktopSha256}else{$file.sha256};if((Get-FileHash $path).Hash-ne$value){throw 'Current UI payload differs'};$uiHashes[$path]=$value}
 }
 foreach($p in $journal.protected.PSObject.Properties){$expected=if($p.Name-eq$currentKeymap){$currentKeymapHash}elseif($uiHashes.ContainsKey($p.Name)){$uiHashes[$p.Name]}elseif($overlay-and$overlay.playerSha256-and$p.Name-eq'C:\Program Files\BlueStacks_bgp64\HD-Player.exe'){$overlay.playerSha256}else{$p.Value};if((Get-FileHash -LiteralPath $p.Name).Hash-ne$expected){throw ('Protected file differs: '+$p.Name)}}
}
Protected
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip')).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$priorGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$priorLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=if($CacheDirectory){[IO.Path]::GetFullPath($CacheDirectory)}else{Join-Path $root '.tools\zig\cache'};$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 & $zig cc -std=c11 -O2 -Wall -Wextra -Werror ('-I'+(Join-Path $root 'src\Cries.GLProducer')) ('-I'+(Join-Path $root 'src\Cries.Viewmodel.Native')) (Join-Path $root 'src\Cries.GLProxy\proxy_probe.c') -lgdi32 -luser32 -o (Join-Path $build 'proxy-probe.exe')
 if($LASTEXITCODE-ne0){throw 'Proxy GPU fixture compilation failed'}
 $python=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
 $verification=& $python -X utf8 (Join-Path $root 'src\Cries.GLProxy\verify_proxy.py') $build
 if($LASTEXITCODE-ne0){throw 'Proxy export/import verification failed'}
 $exports=$verification|ConvertFrom-Json
 function Run([string]$mode){
  $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=Join-Path $build $(if($mode-eq'reset'){'proxy-reset-probe.exe'}elseif($mode-eq'pbuffer'){'proxy-pbuffer-probe.exe'}elseif($mode-eq'application'){'proxy-application-probe.exe'}else{'proxy-probe.exe'});$info.Arguments=$(if($mode-in@('reset','application','pbuffer')){''}else{$mode});$info.WorkingDirectory=$build;$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
  $p=[Diagnostics.Process]::Start($info);$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
  $timedOut=-not$p.WaitForExit(20000)
  if($timedOut){$p.Kill();$p.WaitForExit()}
  $text=$stdout.GetAwaiter().GetResult();$errors=$stderr.GetAwaiter().GetResult()
  $text|Set-Content -LiteralPath (Join-Path $out ($mode+'-stdout.txt')) -Encoding utf8
  $errors|Set-Content -LiteralPath (Join-Path $out ($mode+'-stderr.txt')) -Encoding utf8
  if($timedOut){throw ('Only owned proxy fixture timed out: '+$mode+'; see '+$out)}
  if($p.ExitCode-ne0){throw ('Owned proxy fixture failed: '+$mode+'; exit='+$p.ExitCode+'; '+$errors+'; see '+$out)}
  return (($text.Trim()-split"`r?`n"|Select-Object -Last 1)|ConvertFrom-Json)
 }
 $baseline=Run 'baseline';$proxy=Run 'proxy'
 $baselineImage=(Get-FileHash -LiteralPath (Join-Path $build 'baseline.rgba')).Hash
 $proxyImage=(Get-FileHash -LiteralPath (Join-Path $build 'proxy.rgba')).Hash
 if($baselineImage-ne$proxyImage){throw 'Actual proxy GPU pixels differ from original baseline'}
 if($baseline.firstCallLastError-ne$proxy.firstCallLastError){throw 'First-call last-error differs from original baseline'}
 $reset=$null
 if($manifest.resetDiagnostic){
  & $zig cc -std=c11 -O2 -Wall -Wextra -Werror ('-I'+(Join-Path $root 'src\Cries.Viewmodel.Native')) ('-I'+(Join-Path $root 'src\Cries.GLProducer')) (Join-Path $root 'src\Cries.GLProxy\proxy_reset_probe.c') -lgdi32 -luser32 -o (Join-Path $build 'proxy-reset-probe.exe')
  if($LASTEXITCODE-ne0){throw 'Proxy reset fixture compilation failed'}
  # Reuse the bounded runner without renaming or replacing either executable.
  $reset=Run 'reset'
 }
 $pbuffer=$null
 if($PbufferFixture){
  $fixtureFlags=@('-DCV_PBUFFER_FIXTURE_PROBE');if($CoreFixture){$fixtureFlags+='-DCV_CORE_PROFILE_FIXTURE_PROBE'}
  if($LegacyFixture){$fixtureFlags+='-DCV_LEGACY_PROFILE_FIXTURE_PROBE'}
  & $zig cc -std=c11 -O2 -Wall -Wextra -Werror @fixtureFlags ('-I'+(Join-Path $root 'src\Cries.Viewmodel.Native')) ('-I'+(Join-Path $root 'src\Cries.GLProducer')) (Join-Path $root 'src\Cries.GLProxy\proxy_reset_probe.c') -lgdi32 -luser32 -o (Join-Path $build 'proxy-pbuffer-probe.exe')
  if($LASTEXITCODE-ne0){throw 'Pbuffer fixture compilation failed'}
  $pbuffer=Run 'pbuffer'
 }
 $application=$null
 if($manifest.ownedApplicationFixture){
  if((Get-FileHash -LiteralPath (Join-Path $build 'proxy-application-probe.exe')).Hash-ne$manifest.fixtureProbeSha256){throw 'Owned application fixture image no longer matches baked admission pin'}
  $application=Run 'application'
 }
 Protected
 [ordered]@{utc=[DateTime]::UtcNow.ToString('o');build=$BuildName;dllSha256=$manifest.dllSha256;exports=$exports;baseline=$baseline;proxy=$proxy;reset=$reset;pbuffer=$pbuffer;application=$application;gpuPixelsExactlyEqual=$true;rgbaSha256=$proxyImage;protectedFilesUnchanged=$true;runtimeInstalled=$false;fovApplied=$false;gdiSwapBuffersRoutedInOwnedProbe=[bool]$proxy.gdiReachedProxyWglSwap;scope='Owned application-local proxy loading, original export ABI and actual GPU transparency; not BS4 runtime or game FOV acceptance'}|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'report.json') -Encoding utf8
 Write-Output (Join-Path $out 'report.json')
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$priorGlobal;$env:ZIG_LOCAL_CACHE_DIR=$priorLocal}
