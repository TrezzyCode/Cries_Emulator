[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
$approval=Get-Content (Join-Path $root 'assets\previews\react-liquid-obsidian-v5\preview.json') -Raw -Encoding UTF8|ConvertFrom-Json
if(-not$approval.approved){throw 'V5 visual approval required'}
$electricApproval=Get-Content (Join-Path $root 'assets\previews\electric-logo-v2\preview.json') -Raw -Encoding UTF8|ConvertFrom-Json
if(-not$electricApproval.approved){throw 'ElectricLogo V2 approval required'}
$thunderApproval=Get-Content (Join-Path $root 'assets\previews\electric-logo-thunder-v2\preview.json') -Raw -Encoding UTF8|ConvertFrom-Json
if(-not$thunderApproval.approved){throw 'Thunder V2 visual approval required'}
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Use a fresh output directory'}
New-Item -ItemType Directory -Path $out|Out-Null
$web=Join-Path $root 'src\Cries.WebUI';Push-Location $web
try{if(Test-Path -LiteralPath 'package-lock.json'){npm.cmd ci --ignore-scripts --no-audit --no-fund}else{npm.cmd install --ignore-scripts --no-audit --no-fund};if($LASTEXITCODE-ne0){throw 'UI dependency installation failed'};npm.cmd run build;if($LASTEXITCODE-ne0){throw 'React build failed'}}finally{Pop-Location}
$sdk=Join-Path $root 'build\webview-probe\sdk-1.0.4370.26';if(-not(Test-Path -LiteralPath $sdk)){& (Join-Path $PSScriptRoot 'Test-CriesWebView.ps1')}
$sdkArchive=Join-Path $root 'build\webview-probe\Microsoft.Web.WebView2.1.0.4370.26.nupkg'
if((Get-FileHash -LiteralPath $sdkArchive).Hash-ne'1C0DACAC84B70109B3FD42F90C53A0BA942ABC3A87590D7A4E0CCD86E4A06CF4'){throw 'WebView2 SDK hash differs'}
foreach($name in @('Microsoft.Web.WebView2.Core.dll','Microsoft.Web.WebView2.Wpf.dll')){Copy-Item -LiteralPath (Join-Path $sdk ('lib\net462\'+$name)) -Destination $out}
Copy-Item -LiteralPath (Join-Path $sdk 'runtimes\win-x64\native\WebView2Loader.dll') -Destination $out
Copy-Item -LiteralPath (Join-Path $web 'dist') -Destination (Join-Path $out 'ui') -Recurse
Copy-Item -LiteralPath (Join-Path $web 'licenses') -Destination (Join-Path $out 'licenses') -Recurse
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe';$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF'
$references=@('/reference:System.Core.dll','/reference:System.Web.Extensions.dll','/reference:System.Net.Http.dll','/reference:System.Management.dll','/reference:System.Drawing.dll','/reference:System.Xaml.dll','/reference:Microsoft.CSharp.dll',"/reference:$wpf\PresentationFramework.dll","/reference:$wpf\PresentationCore.dll","/reference:$wpf\WindowsBase.dll","/reference:$out\Microsoft.Web.WebView2.Core.dll","/reference:$out\Microsoft.Web.WebView2.Wpf.dll")
$iconTool=Join-Path $out 'RenderIcon.temp.exe';$icon=Join-Path $out 'Cries.ico'
& $csc /nologo /target:exe "/out:$iconTool" /reference:System.Xaml.dll "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" (Join-Path $root 'src\Cries.Desktop\RenderIcon.cs')
if($LASTEXITCODE-ne0){throw 'Icon exporter compilation failed'}
& $iconTool (Join-Path $out 'ui\app-icon.png') $icon;if($LASTEXITCODE-ne0){throw 'Icon export failed'};Remove-Item -LiteralPath $iconTool
$exe=Join-Path $out 'Cries.Instances.Host.exe';$sources=@('Program.cs','InstanceBackend.cs')|ForEach-Object {Join-Path $root ('src\Cries.WebHost\'+$_)}
$sources+=Join-Path $root 'src\Cries.MacDesktop\WindowEdgeSmoothing.cs'
& $csc /nologo /platform:x64 /target:winexe /optimize+ "/win32icon:$icon" "/out:$exe" @references $sources
if($LASTEXITCODE-ne0){throw 'Native React host compilation failed'}
& $csc /nologo /platform:x64 /target:library /optimize+ "/out:$out\Cries.BootWeb.dll" @references (Join-Path $root 'src\Cries.WebHost\StartupView.cs')
if($LASTEXITCODE-ne0){throw 'Scoped electric startup host compilation failed'}
& $csc /nologo /target:winexe /optimize+ "/win32icon:$icon" "/out:$out\Cries.Instances.exe" /reference:System.Core.dll /reference:System.Web.Extensions.dll (Join-Path $root 'src\Cries.WebHost\MimShim.cs')
if($LASTEXITCODE-ne0){throw 'Original manager entry replacement compilation failed'}
'<?xml version="1.0"?><configuration><startup><supportedRuntime version="v4.0" sku=".NETFramework,Version=v4.8"/></startup></configuration>'|Set-Content -LiteralPath ($exe+'.config') -Encoding utf8
$files=@(Get-ChildItem -LiteralPath $out -File -Recurse|ForEach-Object {[ordered]@{path=$_.FullName.Substring($out.Length+1);sha256=(Get-FileHash -LiteralPath $_.FullName).Hash}})
[ordered]@{schema=1;build='react-electric-loading-v6';assetRevision='transparent-thunder-v2';approved=$true;host='Cries.Instances.Host.exe';startup='Cries.BootWeb.dll';features=@('electric-logo-v2','transparent-logo','thunder-v2','passive-antialiased-corners');files=$files}|ConvertTo-Json -Depth 6|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding utf8
Write-Output $out
