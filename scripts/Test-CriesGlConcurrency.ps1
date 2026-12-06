[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='native-gl-host-local-v4',[ValidateSet('local','strict','serial')][string]$Policy='local',[switch]$IncludeForwarding)
$ErrorActionPreference='Stop'
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$build=(Resolve-Path -LiteralPath (Join-Path $root ('build\'+$BuildName))).Path
$manifest=Get-Content -LiteralPath (Join-Path $build 'manifest.json') -Raw|ConvertFrom-Json
if([bool]$manifest.contextLocalOverlaps-ne($Policy-eq'local')){throw 'Policy/build mismatch'}
if([bool]$manifest.serialPreview-ne($Policy-eq'serial')){throw 'Serial policy/build mismatch'}
$dll=Join-Path $build 'Cries.GLHost.dll'
if((Get-FileHash -LiteralPath $dll).Hash-ne$manifest.dllSha256){throw 'Native test payload mismatch'}
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
if((Get-FileHash -LiteralPath (Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2.zip')).Hash-ne'3A0ED1E8799A2F8CE2A6E6290A9FF22E6906F8227865911FB7DDEDC3CC14CB0C'){throw 'Compiler archive mismatch'}
$source=Join-Path $root 'src\Cries.GLProducer';$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$out=Join-Path $root ('inspect\gl-concurrency\'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ'));New-Item -ItemType Directory -Path $out|Out-Null
$journal=Get-Content -LiteralPath (Join-Path $root 'inspect\gl-live-host\last-journal.txt') -Raw
$protected=(Get-Content -LiteralPath $journal.Trim() -Raw|ConvertFrom-Json).protected
function CheckProtected{foreach($p in $protected.PSObject.Properties){if((Get-FileHash -LiteralPath $p.Name).Hash-ne$p.Value){throw ('Protected file differs: '+$p.Name)}}}
CheckProtected
$priorGlobal=$env:ZIG_GLOBAL_CACHE_DIR;$priorLocal=$env:ZIG_LOCAL_CACHE_DIR
try{
 $env:ZIG_GLOBAL_CACHE_DIR=Join-Path $root '.tools\zig\cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $env:ZIG_GLOBAL_CACHE_DIR 'local'
 $flags=@('-std=c11','-O2','-Wall','-Wextra','-Werror',('-I'+$source),('-I'+$native))
 $lib=Join-Path $build 'Cries.GLHost.lib'
 function Compile([string]$inputFile,[string]$name){
  & $zig cc @flags (Join-Path $source $inputFile) $lib -lopengl32 -lgdi32 -luser32 -o (Join-Path $build $name)
  if($LASTEXITCODE-ne0){throw ('Fixture compilation failed: '+$inputFile)}
 }
 function Run([string]$name,[string]$arguments,[string]$label){
  $path=Join-Path $build $name
  if((Resolve-Path -LiteralPath $path).Path-ne$path){throw 'Fixture path mismatch'}
  $info=[Diagnostics.ProcessStartInfo]::new();$info.FileName=$path;$info.Arguments=$arguments;$info.WorkingDirectory=$build;$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true
  $p=[Diagnostics.Process]::Start($info);$stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
  if(-not $p.WaitForExit(20000)){$p.Kill();$p.WaitForExit();throw ('Only owned fixture timed out: '+$label)}
  $text=$stdout.GetAwaiter().GetResult();$errors=$stderr.GetAwaiter().GetResult()
  $text|Set-Content -LiteralPath (Join-Path $out ($label+'-stdout.txt')) -Encoding UTF8
  $errors|Set-Content -LiteralPath (Join-Path $out ($label+'-stderr.txt')) -Encoding UTF8
  if($p.ExitCode-ne0){throw ('Owned fixture failed: '+$label+'; '+$errors+'; see '+$out)}
  return (($text.Trim()-split"`r?`n"|Select-Object -Last 1)|ConvertFrom-Json)
 }
 if($Policy-eq'serial'){
  Compile 'submission_probe.c' 'submission-probe.exe'
  $overlap=Run 'submission-probe.exe' '' 'submission'
 }else{
  Compile 'context_overlap_probe.c' 'context-overlap-probe.exe'
  $overlap=Run 'context-overlap-probe.exe' $Policy 'context-overlap'
 }
 $result=[ordered]@{utc=[DateTime]::UtcNow.ToString('o');build=$BuildName;dllSha256=$manifest.dllSha256;overlap=$overlap;runtimeInstalled=$false;fovApplied=$false;writePlans=0}
 if($IncludeForwarding){
  Compile 'typed_extra_probe.c' 'typed-extra-probe.exe';$result.typedAbi=Run 'typed-extra-probe.exe' '' 'typed-abi'
  Compile 'producer_probe.c' 'producer-probe.exe';$result.resolver=Run 'producer-probe.exe' '' 'resolver'
  $sha=(Get-FileHash -LiteralPath (Join-Path $build 'producer-probe.exe')).Hash;$result.ownedIat=Run 'producer-probe.exe' $sha 'owned-iat'
 }
 CheckProtected;$result.protectedFilesUnchanged=$true
 $result|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'report.json') -Encoding UTF8
 Write-Output (Join-Path $out 'report.json')
}finally{$env:ZIG_GLOBAL_CACHE_DIR=$priorGlobal;$env:ZIG_LOCAL_CACHE_DIR=$priorLocal}
