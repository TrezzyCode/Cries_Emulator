[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory)
if(Test-Path -LiteralPath $out){throw 'Fresh submitted-routing output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$producer=Join-Path $root 'src\Cries.GLProducer'
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$common=@('observer.c','viewmodel.c','reset_packet.c','program_gate.c')|ForEach-Object {Join-Path $native $_}
$argsBase=@('-std=c11','-O2','-Wall','-Wextra','-Werror',('-I'+$native))
$trace=@('-DCV_SUBMITTED_TRANSFORM_TRACE',(Join-Path $native 'submitted_transform.c'),(Join-Path $native 'submitted_record.c'))
$unit=Join-Path $out 'submitted-route-tests.exe'
& $zig cc @argsBase -DCRIES_VM_BUILD @trace (Join-Path $native 'submitted_route_tests.c') @common -lbcrypt -o $unit
if($LASTEXITCODE-ne0){throw 'Observer routing fixture compilation failed'}
& $unit | Tee-Object -FilePath (Join-Path $out 'observer-routing.json')
if($LASTEXITCODE-ne0){throw 'Observer routing checks failed'}
foreach($variant in @('default','trace')){
 $definitions=@();if($variant-eq'trace'){$definitions=$trace}
 $exe=Join-Path $out ('observer-existing-'+$variant+'.exe')
 & $zig cc @argsBase -DCRIES_VM_BUILD -DCV_TRAINING_PREVIEW -DCV_RELEASE_VIEWMODEL @definitions (Join-Path $native 'observer_tests.c') @common -lbcrypt -o $exe
 if($LASTEXITCODE-ne0){throw ('Existing observer compilation failed: '+$variant)}
 & $exe | Set-Content -LiteralPath (Join-Path $out ('observer-existing-'+$variant+'.txt'))
 if($LASTEXITCODE-ne0){throw ('Existing observer checks failed: '+$variant)}
 Get-Content -LiteralPath (Join-Path $out ('observer-existing-'+$variant+'.txt')) -Tail 1
}
$lib=Join-Path $out 'Cries.Submitted.Recorder.lib'
foreach($variant in @('default','trace')){
 $extra=@();$name='Cries.Default.Recorder.dll';if($variant-eq'trace'){$extra=$trace;$name='Cries.Submitted.Recorder.dll';$extra+=('-Wl,--out-implib,'+$lib)}
 & $zig cc @argsBase -shared -DCRIES_VM_BUILD @extra (Join-Path $producer 'producer.c') (Join-Path $producer 'import_binder.c') @common -lbcrypt -o (Join-Path $out $name)
 if($LASTEXITCODE-ne0){throw ('Producer build failed: '+$variant)}
}
$probe=Join-Path $out 'submitted-route-gpu.exe'
& $zig cc @argsBase ('-I'+$producer) -DCV_SUBMITTED_TRANSFORM_TRACE (Join-Path $producer 'submitted_route_gl_probe.c') $lib -lopengl32 -lgdi32 -luser32 -o $probe
if($LASTEXITCODE-ne0){throw 'Real resolver routing GPU fixture compilation failed'}
if($Gpu){
 Push-Location $out
 try{& $probe | Tee-Object -FilePath (Join-Path $out 'producer-routing-gpu.json');if($LASTEXITCODE-ne0){throw 'Real resolver routing checks failed'}}finally{Pop-Location}
}else{'{"compiled":true,"gpuExecution":"not-run","reason":"Opt in using -Gpu"}'|Set-Content -LiteralPath (Join-Path $out 'producer-routing-gpu.json')}
