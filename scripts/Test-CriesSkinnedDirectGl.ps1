[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory,[switch]$Gpu)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Fresh direct renderer output required'}
New-Item -ItemType Directory -Path $out|Out-Null
$native=Join-Path $root 'src\Cries.Viewmodel.Native';$zig=Join-Path $root '.tools\zig\zig-x86_64-windows-0.15.2\zig.exe'
$pythonFallback=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
$python=if(Test-Path -LiteralPath $pythonFallback){$pythonFallback}else{(Get-Command python -ErrorAction Stop).Source}
$exe=Join-Path $out 'direct-gl-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'skinned_direct_gl.c') (Join-Path $native 'skinned_direct_gl_tests.c') -o $exe
if($LASTEXITCODE-ne0){throw 'Direct GL dispatch compilation failed'}
& $exe | Tee-Object -FilePath (Join-Path $out 'dispatch.json');if($LASTEXITCODE-ne0){throw 'Direct dispatch checks failed'}
$mount=Join-Path $out 'knife-mount-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'knife_mount.c') (Join-Path $native 'knife_mount_tests.c') -o $mount
if($LASTEXITCODE-ne0){throw 'Knife mount compilation failed'}
& $mount | Tee-Object -FilePath (Join-Path $out 'mount.json');if($LASTEXITCODE-ne0){throw 'Knife mount checks failed'}
$camera=Join-Path $out 'rig-camera-tests.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror (Join-Path $native 'rig_camera.c') (Join-Path $native 'rig_camera_tests.c') -o $camera
if($LASTEXITCODE-ne0){throw 'Rig camera compilation failed'}
& $camera | Tee-Object -FilePath (Join-Path $out 'camera.json');if($LASTEXITCODE-ne0){throw 'Rig camera checks failed'}
$files=@('knife_mount.c','skinned_preview.c','skinned_target.c','skinned_composite.c','skinned_direct_gl.c')|ForEach-Object {Join-Path $native $_}
$dll=Join-Path $out 'direct-link.dll'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCV_SKIN_DIRECT_GL -shared @files (Join-Path $native 'skinned_direct_link_probe.c') -o $dll
if($LASTEXITCODE-ne0){throw 'Renderer without OpenGL import compilation failed'}
& $python (Join-Path $PSScriptRoot 'Check-CriesRendererImports.py') $dll | Tee-Object -FilePath (Join-Path $out 'imports.json')
if($LASTEXITCODE-ne0){throw 'Renderer eager graphics import check failed'}
$probe=Join-Path $out 'direct-composite-probe.exe'
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -DCV_SKIN_DIRECT_GL @files (Join-Path $native 'skinned_composite_probe.c') -luser32 -lgdi32 -lopengl32 -o $probe
if($LASTEXITCODE-ne0){throw 'Direct GPU compositor compilation failed'}
# The owned window/context provider intentionally links system OpenGL. This is
# a negative import fixture: unlike the renderer DLL it MUST be rejected.
$previousPreference=$ErrorActionPreference;$ErrorActionPreference='Continue'
& $python (Join-Path $PSScriptRoot 'Check-CriesRendererImports.py') $probe *> (Join-Path $out 'negative-import.txt')
$negativeExit=$LASTEXITCODE;$ErrorActionPreference=$previousPreference;$global:LASTEXITCODE=$negativeExit
if($LASTEXITCODE-ne1){throw 'Graphics import negative fixture not rejected'}
$global:LASTEXITCODE=0
if($Gpu){& $probe | Tee-Object -FilePath (Join-Path $out 'direct-gpu.json');if($LASTEXITCODE-ne0){throw 'Direct GPU compositor checks failed'}}else{'{"compiled":true,"gpuExecution":"not-run","runtimeInstalled":false}'|Set-Content -LiteralPath (Join-Path $out 'direct-gpu.json')}
