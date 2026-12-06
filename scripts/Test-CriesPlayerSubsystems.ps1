[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null;$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$lock=Get-Content (Join-Path $root 'tools.lock.json') -Raw|ConvertFrom-Json;$dnlib=Join-Path $root $lock.dnlib.dllPath
if((Get-FileHash $dnlib).Hash-ne$lock.dnlib.dllSha256){throw 'Analysis dependency differs'}
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$source=Join-Path $root 'src\Cries.PlayerTuning'
$patcher=Join-Path $out 'patcher.exe'
& $csc /nologo /target:exe /optimize+ "/out:$patcher" "/reference:$dnlib" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $source 'PlayerSubsystemPatcher.cs')
if($LASTEXITCODE-ne0){throw 'Owned patcher compile failed'}
Copy-Item -LiteralPath $dnlib -Destination (Join-Path $out 'dnlib.dll') -Force
$original=Join-Path $out 'Cries.PlayerTuning.OwnedFixture.exe';$patched=Join-Path $out 'owned-patched.exe'
& $csc /nologo /target:exe /optimize+ "/out:$original" /reference:System.Web.Extensions.dll (Join-Path $source 'OwnedFixture.cs')
if($LASTEXITCODE-ne0){throw 'Owned fixture compile failed'}
$report=& $patcher --owned-fixture $original $patched
if($LASTEXITCODE-ne0){throw 'Owned patch failed'}
($report -join [Environment]::NewLine)|Set-Content (Join-Path $out 'patch.json') -Encoding UTF8
$cases=@(@{vm='Android_1';gate='1';off=$true},@{vm='Android_2';gate='1';off=$false},@{vm='Android_10';gate='1';off=$false},@{vm='Android_1';gate='0';off=$false},@{vm='Android_1';gate='';off=$false},@{vm='Android_1';gate='true';off=$false},@{vm='';gate='1';off=$false});$passed=0
foreach($case in $cases){
 $info=[Diagnostics.ProcessStartInfo]::new($patched);$info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.RedirectStandardOutput=$true;$info.RedirectStandardError=$true;$info.Arguments=$case.vm;$info.EnvironmentVariables['CRIES_HOST_ACCELEROMETER_POLLING']=$case.gate
 $p=[Diagnostics.Process]::Start($info);$text=$p.StandardOutput.ReadToEnd();$errorText=$p.StandardError.ReadToEnd();if(-not$p.WaitForExit(3000)){throw 'Owned worker timeout'};if($p.ExitCode-ne0){throw $errorText};$data=$text|ConvertFrom-Json
 if($data.input-ne71-or$data.orientation-ne93){throw 'Companion input/orientation body changed'}
 if($case.off){if($data.ticks-ne0-or$data.disabled-ne1){throw 'Scoped worker did not stop'}}else{if($data.ticks-lt1-or$data.disabled-ne0){throw 'Original worker fallback did not run'}};$passed++
}
$policyExe=Join-Path $out 'policy.exe'
& $csc /nologo /target:exe /optimize+ "/out:$policyExe" /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\PlayerSubsystemPolicy.cs') (Join-Path $source 'PolicyTests.cs')
if($LASTEXITCODE-ne0){throw 'Policy fixture compile failed'};& $policyExe;if($LASTEXITCODE-ne0){throw 'Policy fixture failed'}
@{passed=$passed;scope='Owned actual managed worker execution: scoped gate stops polling, other modes/instances preserve original worker and input/orientation sentinels'}|ConvertTo-Json|Set-Content (Join-Path $out 'report.json') -Encoding UTF8
Get-Content (Join-Path $out 'report.json')
