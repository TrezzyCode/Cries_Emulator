[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu,[string]$PythonPath)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory -Path $out -Force|Out-Null
$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe';$native=Join-Path $root 'src\Cries.Viewmodel.Native';$exe=Join-Path $out 'mesh-capture-gpu.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror ('-I'+$native) (Join-Path $native 'mesh_capture.c') (Join-Path $native 'mesh_capture_gl_probe.c') -luser32 -lgdi32 -lopengl32 -o $exe
if($LASTEXITCODE-ne0){throw 'Mesh capture GPU compilation failed'}
if($Gpu){
 & $exe | Tee-Object -FilePath (Join-Path $out 'mesh-gpu-report.json');if($LASTEXITCODE-ne0){throw 'Mesh capture GPU checks failed'}
}else{
 '{"gpuExecution":"not-run","compiled":true,"reason":"Requires an OpenGL 4.5 driver; opt in with -Gpu"}' | Tee-Object -FilePath (Join-Path $out 'mesh-gpu-report.json')
}
$probe=Join-Path $out 'mesh-channel-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -municode -DCRIES_VM_BUILD ('-I'+$native) (Join-Path $native 'mesh_channel.c') (Join-Path $native 'observer.c') (Join-Path $native 'viewmodel.c') (Join-Path $native 'program_gate.c') (Join-Path $native 'reset_packet.c') (Join-Path $native 'mesh_channel_probe.c') -lbcrypt -o $probe
if($LASTEXITCODE-ne0){throw 'Mesh capture native transport compilation failed'}
$managed=Join-Path $out 'mesh-channel-tests.exe';$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /target:exe /optimize+ "/out:$managed" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.FovTraining\MeshCaptureChannel.cs') (Join-Path $root 'src\Cries.FovTraining\MeshCaptureTests.cs')
if($LASTEXITCODE-ne0){throw 'Mesh capture managed transport compilation failed'}
& $managed $probe (Join-Path $out 'transport') | Tee-Object -FilePath (Join-Path $out 'mesh-transport-report.json');if($LASTEXITCODE-ne0){throw 'Mesh capture transport checks failed'}
$previousPreference=$ErrorActionPreference;$ErrorActionPreference='Continue';$failureOutput=(& $managed --verify-failure-output 2>&1 | Out-String);$ErrorActionPreference=$previousPreference;if($LASTEXITCODE-ne1-or$failureOutput-notmatch'Owned fixture failure-path check'){throw 'Mesh fixture failure must exit through console handling'}
Write-Output '{"handledFixtureFailure":true}'
$capture=Get-ChildItem -LiteralPath (Join-Path $out 'transport') -Directory -Recurse | Where-Object {Test-Path -LiteralPath (Join-Path $_.FullName 'geometry.bin')} | Select-Object -First 1
if(-not$capture){throw 'Native mesh fixture did not export geometry'}
if(-not$PythonPath){$fallback=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe';$PythonPath=if(Test-Path -LiteralPath $fallback){$fallback}else{(Get-Command python -ErrorAction Stop).Source}}
& $PythonPath -X utf8 (Join-Path $root 'scripts\Export-CriesCapturedMesh.py') --capture $capture.FullName --output (Join-Path $out 'exported-primitive')
if($LASTEXITCODE-ne0){throw 'Mesh diagnostic export failed'}

& $PythonPath -X utf8 (Join-Path $root 'scripts\Export-CriesCapturedMesh.py') --capture $capture.Parent.FullName --output (Join-Path $out 'exported-parts')
if($LASTEXITCODE-ne0){throw 'Multi-part mesh diagnostic export failed'}
