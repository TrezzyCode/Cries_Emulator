[CmdletBinding()]
param([string]$ZigPath,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if(-not$ZigPath){$ZigPath=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'}
if(-not(Test-Path -LiteralPath $ZigPath)){throw 'Provide Zig0.15.2 via -ZigPath'}
foreach($script in Get-ChildItem -LiteralPath $PSScriptRoot -Filter '*.ps1'){
 $tokens=$null;$errors=$null;[void][System.Management.Automation.Language.Parser]::ParseFile($script.FullName,[ref]$tokens,[ref]$errors)
 if($errors.Count){throw ('PowerShell parse errors: '+$script.Name)}
}
$out=Join-Path $root 'build\source-check';New-Item -ItemType Directory -Path $out -Force|Out-Null
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $out 'zig-cache';$env:ZIG_LOCAL_CACHE_DIR=Join-Path $out 'zig-local'
$generatorPython=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe';if(-not(Test-Path -LiteralPath $generatorPython)){$generatorPython=(Get-Command python -ErrorAction Stop).Source}
& $generatorPython -X utf8 (Join-Path $PSScriptRoot 'Test-CriesProducerGenerated.py');if($LASTEXITCODE-ne0){throw 'Producer template parity failed'}
& $generatorPython -X utf8 (Join-Path $PSScriptRoot 'Test-CriesKnifeIdentity.py');if($LASTEXITCODE-ne0){throw 'Knife identity table parity failed'}
$native=Join-Path $root 'src\Cries.Viewmodel.Native'
$common=@('observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $native $_}
foreach($name in @('observer','catalog','session_snapshot','program_audit','mirror_transaction')){
 $files=@((Join-Path $native ($name+'_tests.c')));if($name-ne'session_snapshot'){$files+=$common};if($name-eq'catalog'){$files+=Join-Path $native 'training_policy.c'}
 $defines=@();if($name-eq'program_audit'){$files+=Join-Path $native 'training_policy.c';$files+=Join-Path $native 'program_audit.c';$defines+='-DCV_OWNED_AUDIT_BENCH'}
 if($name-eq'mirror_transaction'){$files+=Join-Path $native 'draw_apply.c'}
 $exe=Join-Path $out ($name+'.exe')
 & $ZigPath cc -std=c11 -O2 -Wall -Wextra -Werror -DCRIES_VM_BUILD -DCV_TRAINING_PREVIEW -DCV_RELEASE_VIEWMODEL @defines @files -lbcrypt -o $exe
 if($LASTEXITCODE-ne0){throw ('Compile failed: '+$name)}
 & $exe;if($LASTEXITCODE-ne0){throw ('Test failed: '+$name)}
}
& (Join-Path $PSScriptRoot 'Install-CriesCatalogEvidence.ps1') -PreflightOnly
& (Join-Path $PSScriptRoot 'Test-CriesInstanceBackend.ps1') -OutputDirectory (Join-Path $out 'instance-guards')
& (Join-Path $PSScriptRoot 'Test-CriesWindowEdges.ps1') -OutputDirectory (Join-Path $out 'window-edges')
& (Join-Path $PSScriptRoot 'Test-CriesInputRecovery.ps1')
& (Join-Path $PSScriptRoot 'Test-CriesLiveViewmodel.ps1') -OutputDirectory (Join-Path $out ('live-viewmodel-'+[guid]::NewGuid().ToString('N')))
& (Join-Path $PSScriptRoot 'Test-CriesRenderTexture.ps1')
& (Join-Path $PSScriptRoot 'Test-CriesDrawCensus.ps1') -OutputDirectory (Join-Path $out ('draw-census-'+[guid]::NewGuid().ToString('N')))
& (Join-Path $PSScriptRoot 'Test-CriesForegroundBatch.ps1') -OutputDirectory (Join-Path $out ('foreground-batch-'+[guid]::NewGuid().ToString('N')))
& (Join-Path $PSScriptRoot 'Test-CriesPoseSamples.ps1') -OutputDirectory (Join-Path $out ('pose-samples-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesSubmittedTransform.ps1') -OutputDirectory (Join-Path $out ('submitted-transform-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesSubmittedRouting.ps1') -OutputDirectory (Join-Path $out ('submitted-routing-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesSubmittedRecorder.ps1') -OutputDirectory (Join-Path $out ('submitted-recorder-'+[guid]::NewGuid().ToString('N')))
& (Join-Path $PSScriptRoot 'Test-CriesMaterialSamples.ps1') -OutputDirectory (Join-Path $out ('material-samples-'+[guid]::NewGuid().ToString('N')))
& (Join-Path $PSScriptRoot 'Test-CriesLocalMaterial.ps1') -OutputDirectory (Join-Path $out ('local-material-'+[guid]::NewGuid().ToString('N')))
& (Join-Path $PSScriptRoot 'Test-CriesLocalSkinPack.ps1') -OutputDirectory (Join-Path $out ('local-skin-pack-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesKnifePreview.ps1') -OutputDirectory (Join-Path $out ('knife-preview-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesKnifeMeshPolicy.ps1') -OutputDirectory (Join-Path $out ('knife-mesh-policy-'+[guid]::NewGuid().ToString('N')))
& (Join-Path $PSScriptRoot 'Test-CriesMeshCapture.ps1') -OutputDirectory (Join-Path $out ('mesh-capture-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesSkinnedPreview.ps1') -OutputDirectory (Join-Path $out ('skinned-preview-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesSkinnedTarget.ps1') -OutputDirectory (Join-Path $out ('skinned-target-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesSkinnedDirectGl.ps1') -OutputDirectory (Join-Path $out ('skinned-direct-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesSkinnedComposite.ps1') -OutputDirectory (Join-Path $out ('skinned-composite-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesRigPlayback.ps1') -OutputDirectory (Join-Path $out ('rig-playback-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesCsRigJoin.ps1') -OutputDirectory (Join-Path $out ('cs-rig-join-'+[guid]::NewGuid().ToString('N'))) -Gpu:$Gpu
& (Join-Path $PSScriptRoot 'Test-CriesRenderTrim.ps1')
& (Join-Path $PSScriptRoot 'Test-CriesPlayerSubsystems.ps1') -OutputDirectory (Join-Path $out ('player-subsystems-'+[guid]::NewGuid().ToString('N')))
$python=Get-Command python -ErrorAction SilentlyContinue;$pythonFallback=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
$pythonPath=if(Test-Path -LiteralPath $pythonFallback){$pythonFallback}elseif($python){$python.Source}else{throw 'Python required for frame-window checks'}
foreach($offlineTest in @('Test-CriesSkinSource.py','Test-CriesSource1Mesh.py','Test-CriesSource1Animation.py','Test-CriesAnimatedGltf.py','Test-CriesSkinnedDiagnostic.py','Test-CriesArmTwist.py','Test-CriesViewmodelSequence.py','Test-CriesKnifeTrial.py')){
 & $pythonPath -X utf8 (Join-Path $PSScriptRoot $offlineTest)
 if($LASTEXITCODE-ne0){throw ('Offline source checks failed: '+$offlineTest)}
}
& $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesDrawCensusAnalysis.py')
if($LASTEXITCODE-ne0){throw 'Draw census analysis checks failed'}
& $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesWeaponCensusAnalysis.py')
if($LASTEXITCODE-ne0){throw 'Weapon census analysis checks failed'}
& $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesMaterialSamplesAnalysis.py')
if($LASTEXITCODE-ne0){throw 'Material sample analysis checks failed'}
& $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesPoseSamplesAnalysis.py')
if($LASTEXITCODE-ne0){throw 'Pose sample analysis checks failed'}
& $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesPoseTrajectory.py')
if($LASTEXITCODE-ne0){throw 'Offline pose trajectory comparison checks failed'}
& $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesPosePrefix.py')
if($LASTEXITCODE-ne0){throw 'Offline prefix-only pose replay checks failed'}
& $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesTrimAnalysis.py')
if($LASTEXITCODE-ne0){throw 'Frame-window analysis checks failed'}
& (Join-Path $PSScriptRoot 'Build-CriesTrimBenchmark.ps1') -OutputDirectory (Join-Path $out ('trim-benchmark-'+[guid]::NewGuid().ToString('N')))
