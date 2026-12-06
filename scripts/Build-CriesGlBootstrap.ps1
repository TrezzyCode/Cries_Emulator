[CmdletBinding()]
param([string]$ProjectRoot='D:\Cries.prj',[string]$BuildName='gl-bootstrap-audit-v1',[string]$NativeDiagnosticDll)
$ErrorActionPreference='Stop'
if($BuildName-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid build name'}
$root=(Resolve-Path -LiteralPath $ProjectRoot).Path
$out=Join-Path $root ('build\'+$BuildName);if(Test-Path -LiteralPath $out){throw 'Use a fresh build name'}
$tools=Join-Path $out 'tools';$payload=Join-Path $out 'payload';$original=Join-Path $out 'fixture-original'
New-Item -ItemType Directory -Path $tools,$payload,$original -Force|Out-Null
$source=Join-Path $root 'src\Cries.GlBootstrap';$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$dependency=Join-Path $root '.tools\dnlib\4.5.0\package\lib\net45\dnlib.dll'
if((Get-FileHash -LiteralPath $dependency -Algorithm SHA256).Hash-ne'97EF5328D1D1703924C48D9CD1D45B7227FE3836E116DCDED623B6A0DBD52C23'){throw 'Metadata dependency mismatch'}
$hostSource=Join-Path $root 'src\Cries.GLHost\HostDiagnostic.cs'
$nativeHash=if($NativeDiagnosticDll){(Get-FileHash -LiteralPath (Resolve-Path -LiteralPath $NativeDiagnosticDll).Path -Algorithm SHA256).Hash}else{'UNCONFIGURED'}
$hostGenerated=Join-Path $tools 'HostDiagnostic.cs'
$hostText=Get-Content -LiteralPath $hostSource -Raw
if($hostText -notmatch 'const string NativeHash="[^"]+";'){throw 'Native hash source marker missing'}
$hostText=[regex]::Replace($hostText,'const string NativeHash="[^"]+";',('const string NativeHash="'+$nativeHash+'";'))
$hostText|Set-Content -LiteralPath $hostGenerated -Encoding UTF8
& $csc /nologo /utf8output /optimize+ /target:library "/out:$payload\Cries.GlBootstrap.dll" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $source 'BootstrapEntry.cs') $hostGenerated
if($LASTEXITCODE-ne0){throw 'Companion compilation failed'}
& $csc /nologo /utf8output /optimize+ /define:TRACE /target:library "/out:$tools\BootstrapTemplate.dll" (Join-Path $source 'BootstrapTemplate.cs')
if($LASTEXITCODE-ne0){throw 'Template compilation failed'}
& $csc /nologo /utf8output /optimize+ /target:exe "/out:$tools\PatchGlBootstrap.exe" "/reference:$dependency" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $source 'PatchGlBootstrap.cs')
if($LASTEXITCODE-ne0){throw 'Guarded patcher compilation failed'}
Copy-Item -LiteralPath $dependency -Destination $tools
& "$tools\PatchGlBootstrap.exe" patch 'C:\Program Files\BlueStacks_bgp64\HD-Player.exe' "$payload\HD-Player.audit-candidate.exe" "$tools\BootstrapTemplate.dll" "$payload\Cries.GlBootstrap.dll" "$out\player-patch-report.json"
if($LASTEXITCODE-ne0){throw 'Player isolated patch or verification failed'}
& $csc /nologo /utf8output /optimize+ /target:exe "/out:$original\bootstrap-fixture.exe" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $source 'BootstrapFixture.cs')
if($LASTEXITCODE-ne0){throw 'Owned managed fixture compilation failed'}
& "$tools\PatchGlBootstrap.exe" fixture "$original\bootstrap-fixture.exe" "$out\bootstrap-fixture.exe" "$tools\BootstrapTemplate.dll" "$payload\Cries.GlBootstrap.dll" "$out\fixture-patch-report.json"
if($LASTEXITCODE-ne0){throw 'Owned fixture patch verification failed'}
Write-Output $out
