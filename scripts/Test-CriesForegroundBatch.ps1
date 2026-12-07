[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Use fresh foreground diagnostic directory'};New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$tests=Join-Path $out 'foreground-batch-tests.exe';$probe=Join-Path $out 'foreground-channel-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD (Join-Path $native 'foreground_batch.c') (Join-Path $native 'foreground_batch_tests.c') -o $tests
if($LASTEXITCODE-ne0){throw 'Foreground collector compilation failed'}
& $tests | Tee-Object -FilePath (Join-Path $out 'collector-report.json');if($LASTEXITCODE-ne0){throw 'Foreground collector checks failed'}
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD (Join-Path $native 'foreground_batch.c') (Join-Path $native 'foreground_channel.c') (Join-Path $native 'foreground_channel_probe.c') -o $probe
if($LASTEXITCODE-ne0){throw 'Foreground wire compilation failed'}
$managed=Join-Path $out 'foreground-managed-tests.exe';$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /target:exe /optimize+ /main:Cries.FovTraining.ForegroundBatchTests "/out:$managed" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\ForegroundBatchChannel.cs') (Join-Path $root 'src\Cries.FovTraining\ForegroundBatchTests.cs')
if($LASTEXITCODE-ne0){throw 'Foreground managed checks compilation failed'}
& $managed $probe (Join-Path $out 'owned-transport') | Tee-Object -FilePath (Join-Path $out 'managed-report.json');if($LASTEXITCODE-ne0){throw 'Foreground managed/transport checks failed'}
$poseProbe=Join-Path $out 'foreground-pose-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_FOREGROUND_POSE_SAMPLES (Join-Path $native 'foreground_batch.c') (Join-Path $native 'foreground_channel.c') (Join-Path $native 'foreground_channel_probe.c') -o $poseProbe
if($LASTEXITCODE-ne0){throw 'Foreground pose wire compilation failed'}
& $managed $poseProbe (Join-Path $out 'owned-pose-transport') poses | Tee-Object -FilePath (Join-Path $out 'pose-managed-report.json');if($LASTEXITCODE-ne0){throw 'Foreground pose transport checks failed'}
