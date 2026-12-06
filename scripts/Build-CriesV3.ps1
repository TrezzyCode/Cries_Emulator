[CmdletBinding()]
param([Parameter(Mandatory)][string]$BuildName)
$ErrorActionPreference='Stop'
if($BuildName -notmatch '^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$root=Split-Path -Parent $PSScriptRoot
$out=Join-Path $root ('build\'+$BuildName)
if(Test-Path -LiteralPath $out){throw 'Build exists; use a fresh name'}
$payload=Join-Path $out 'payload'
$tools=Join-Path $out 'tools'
New-Item -ItemType Directory -Path $payload,$tools -Force|Out-Null
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF'
$desktop=Join-Path $payload 'Cries.Desktop.dll'
$sources=@(Get-ChildItem -LiteralPath (Join-Path $root 'src\Cries.MacDesktop') -Filter '*.cs'|Select-Object -ExpandProperty FullName)
& $csc /nologo /target:library /optimize+ "/out:$desktop" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Xaml.dll "/resource:$root\assets\brand\cries-wordmark-c-v1.svg,Cries.Wordmark.svg" "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" "/reference:$wpf\UIAutomationProvider.dll" "/reference:$wpf\UIAutomationTypes.dll" $sources
if($LASTEXITCODE -ne 0){throw 'Desktop compilation failed'}
$lock=Get-Content -LiteralPath (Join-Path $root 'tools.lock.json') -Raw|ConvertFrom-Json
$dnlib=Join-Path $root $lock.dnlib.dllPath
if((Get-FileHash -LiteralPath $dnlib -Algorithm SHA256).Hash -ne $lock.dnlib.dllSha256){throw 'Analysis dependency mismatch'}
$patcher=Join-Path $tools 'V3Patcher.exe'
& $csc /nologo /target:exe /optimize+ "/out:$patcher" "/reference:$dnlib" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.Patcher\V3Patcher.cs')
if($LASTEXITCODE -ne 0){throw 'Patcher compilation failed'}
Copy-Item -LiteralPath $dnlib -Destination (Join-Path $tools 'dnlib.dll')
$report=& $patcher (Join-Path $root 'base\extracted\pd\Client\Bluestacks.exe') (Join-Path $root 'base\extracted\pd\Client\HD-Common.dll') $payload
if($LASTEXITCODE -ne 0){throw 'Patch verification failed'}
$data=($report -join "`n")|ConvertFrom-Json
$data|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'verification.json') -Encoding utf8
$assets=Join-Path $payload 'Cries'
New-Item -ItemType Directory -Path $assets -Force|Out-Null
Copy-Item -LiteralPath (Join-Path $root 'assets\brand\cries-wordmark-c-vector-v1.png') -Destination (Join-Path $assets 'wordmark.png')
$iconTool=Join-Path $tools 'RenderIcon.exe'
& $csc /nologo /target:exe "/out:$iconTool" /reference:System.Xaml.dll "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" (Join-Path $root 'src\Cries.Desktop\RenderIcon.cs')
if($LASTEXITCODE -ne 0){throw 'Brand export tool compilation failed'}
& $iconTool (Join-Path $assets 'icon.png')
if($LASTEXITCODE -ne 0){throw 'Brand export failed'}
Copy-Item -LiteralPath (Join-Path $root 'assets\desktop\macos-charcoal-v3.png') -Destination (Join-Path $assets 'wallpaper.png')
$files=@(Get-ChildItem -LiteralPath $payload -File -Recurse|ForEach-Object{[ordered]@{relativePath=$_.FullName.Substring($payload.Length+1);sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}})
[ordered]@{patchId='cries-desktop-v3';build=$BuildName;baseVersion='4.220.0.4001';normalFpsMax=60;highFpsMax=1000;fullscreenTopbarPreview='fullscreen-topbar-v1';titlebarAnimationPreview='titlebar-ice-v2';wordmarkEdgePreview='wordmark-vector-edge-v1';gameplayFixesPreview='three-fixes-v1';yAxisPreview='y-axis-calibration-v1';viewmodelPreview='viewmodel-compact-v2';viewmodelRuntimeIntegrated=$false;files=$files;runtimeVerified=$false;nativeOver240Verified=$false}|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding utf8
Write-Output $out


