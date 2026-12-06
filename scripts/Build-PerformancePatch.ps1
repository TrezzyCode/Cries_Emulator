[CmdletBinding()]
param([ValidatePattern('^[A-Za-z0-9][A-Za-z0-9._-]{0,60}$')][string]$BuildName='perf-input-ipc-v1')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$lock=Get-Content -LiteralPath (Join-Path $root 'tools.lock.json') -Raw | ConvertFrom-Json
$dll=Join-Path $root $lock.dnlib.dllPath
if((Get-FileHash -LiteralPath $dll).Hash -ne $lock.dnlib.dllSha256){throw 'dnlib hash mismatch'}
$out=Join-Path $root ('build\'+$BuildName)
if(Test-Path -LiteralPath $out){throw 'Build exists; choose another BuildName'}
$null=New-Item -ItemType Directory -Path $out -Force
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$tool=Join-Path $out 'PatchInputIpc.exe'
& $csc /nologo /target:exe /optimize+ ('/reference:'+$dll) /reference:System.Core.dll ('/out:'+$tool) (Join-Path $root 'src\Cries.Performance\PatchInputIpc.cs')
if($LASTEXITCODE -ne 0){throw 'Patch tool compilation failed'}
Copy-Item -LiteralPath $dll -Destination (Join-Path $out 'dnlib.dll')
$original='C:\Program Files\BlueStacks_bgp64\HD-Player.exe'
$payload=Join-Path $out 'HD-Player.exe'
Copy-Item -LiteralPath $original -Destination (Join-Path $out 'HD-Player.original.exe')
& $tool patch $original $payload
if($LASTEXITCODE -ne 0){throw 'Patch failed'}
$diff=Join-Path $out 'semantic-diff.json'
& (Join-Path $root 'build\analysis-tools\CompareManaged.exe') $original $payload $diff
if($LASTEXITCODE -ne 0){throw 'Semantic comparison failed'}
$d=Get-Content -LiteralPath $diff -Raw | ConvertFrom-Json
if(@($d.changedMethods).Count -ne 2 -or @($d.addedMethods).Count -ne 1 -or @($d.removedMethods).Count -ne 0 -or @($d.resourceChanges).Count -ne 0 -or @($d.fieldChanges).Count -ne 0 -or @($d.addedAssemblyReferences).Count -ne 0){throw 'Unexpected semantic changes'}
$expected=@('VMWindow_MouseMove','FullScreenStateChanged')
foreach($m in $d.changedMethods){if(@($expected | Where-Object {$m.method -match ('::'+$_+'\(')}).Count -ne 1){throw 'Unexpected changed method'}}
& $csc /nologo /target:exe /optimize+ /reference:System.Web.Extensions.dll ('/out:'+(Join-Path $out 'GateTests.template.exe')) (Join-Path $root 'src\Cries.Performance\GateTests.cs')
if($LASTEXITCODE -ne 0){throw 'Fixture compilation failed'}
$fixture=Join-Path $out 'GateTests.exe'
& $tool fixture $payload $fixture
if($LASTEXITCODE -ne 0){throw 'Fixture extraction failed'}
$result=& $fixture
if($LASTEXITCODE -ne 0){throw 'Gate regression tests failed'}
$tests=$result | ConvertFrom-Json
$tests | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $out 'gate-tests.json') -Encoding utf8
& $csc /nologo /target:exe /optimize+ /reference:System.Web.Extensions.dll ('/out:'+(Join-Path $out 'PipelineTests.template.exe')) (Join-Path $root 'src\Cries.Performance\PipelineTests.cs')
if($LASTEXITCODE -ne 0){throw 'Pipeline fixture compilation failed'}
$pipeline=Join-Path $out 'PipelineTests.exe'
& $tool pipeline $payload $pipeline
if($LASTEXITCODE -ne 0){throw 'Pipeline fixture extraction failed'}
$pipelineResult=& $pipeline
if($LASTEXITCODE -ne 0){throw 'Actual handler pipeline tests failed'}
$pipelineTests=$pipelineResult | ConvertFrom-Json
$pipelineTests | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $out 'pipeline-tests.json') -Encoding utf8
[ordered]@{Patch='cries-input-ipc-v1';Target='HD-Player.exe';OriginalSha256=(Get-FileHash -LiteralPath $original).Hash;PayloadSha256=(Get-FileHash -LiteralPath $payload).Hash;Scope='Fullscreen edge repeated show notifications; 8ms refresh gate';UiLayoutChanged=$false;Installed=$false;LiveRuntimeVerified=$false;FpsImprovementVerified=$false;TestReport='gate-tests.json'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding utf8
$tests | ConvertTo-Json -Depth 6
$pipelineTests | ConvertTo-Json -Depth 6
Write-Output ('Performance experiment built: '+$out)
