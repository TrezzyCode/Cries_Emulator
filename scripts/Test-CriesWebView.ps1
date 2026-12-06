[CmdletBinding()]
param([string]$OutputDirectory,[switch]$Run)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=Join-Path $root 'src\Cries.WebViewProbe'
if(-not$OutputDirectory){$OutputDirectory=Join-Path $root 'build\webview-probe'}
New-Item -ItemType Directory -Path $OutputDirectory -Force|Out-Null
$out=(Resolve-Path -LiteralPath $OutputDirectory).Path
$npm=Get-Command npm.cmd -ErrorAction SilentlyContinue
if(-not$npm){throw 'Node.js and npm.cmd are required for this developer fixture only'}
Push-Location $source
try{
 & $npm.Source ci --ignore-scripts --no-audit --no-fund
 if($LASTEXITCODE-ne0){throw 'Pinned React/Vite dependency installation failed'}
 & $npm.Source run build
 if($LASTEXITCODE-ne0){throw 'React production build failed'}
}finally{Pop-Location}
$version='1.0.4370.26';$sdk=Join-Path $out ('sdk-'+$version)
$archive=Join-Path $out ('Microsoft.Web.WebView2.'+$version+'.nupkg')
if(-not(Test-Path -LiteralPath $archive)){
 Invoke-WebRequest -UseBasicParsing -Uri ('https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/'+$version+'/microsoft.web.webview2.'+$version+'.nupkg') -OutFile $archive
}
if((Get-FileHash -LiteralPath $archive).Hash-ne'1C0DACAC84B70109B3FD42F90C53A0BA942ABC3A87590D7A4E0CCD86E4A06CF4'){throw 'WebView2 SDK archive hash mismatch'}
if(-not(Test-Path -LiteralPath $sdk)){
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 [IO.Compression.ZipFile]::ExtractToDirectory($archive,$sdk)
}
$hostDir=Join-Path $out 'host';New-Item -ItemType Directory -Path $hostDir -Force|Out-Null
foreach($name in @('Microsoft.Web.WebView2.Core.dll','Microsoft.Web.WebView2.Wpf.dll')){Copy-Item -LiteralPath (Join-Path $sdk ('lib\net462\'+$name)) -Destination $hostDir -Force}
Copy-Item -LiteralPath (Join-Path $sdk 'runtimes\win-x64\native\WebView2Loader.dll') -Destination $hostDir -Force
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$wpf=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\WPF'
$exe=Join-Path $hostDir 'WebViewProbe.exe'
& $csc /nologo /platform:x64 /target:winexe /optimize+ "/out:$exe" /reference:System.Core.dll /reference:System.Web.Extensions.dll /reference:System.Xaml.dll "/reference:$wpf\PresentationFramework.dll" "/reference:$wpf\PresentationCore.dll" "/reference:$wpf\WindowsBase.dll" "/reference:$hostDir\Microsoft.Web.WebView2.Core.dll" "/reference:$hostDir\Microsoft.Web.WebView2.Wpf.dll" (Join-Path $source 'WebViewProbe.cs')
if($LASTEXITCODE-ne0){throw 'Owned WPF/WebView2 host compilation failed'}
'<?xml version="1.0"?><configuration><startup><supportedRuntime version="v4.0" sku=".NETFramework,Version=v4.8"/></startup></configuration>'|Set-Content -LiteralPath ($exe+'.config') -Encoding utf8
if($Run){
 $result=Join-Path $out 'probe-report.json';if(Test-Path -LiteralPath $result){Remove-Item -LiteralPath $result}
 $assets=(Join-Path $source 'dist')
 $process=Start-Process -FilePath $exe -ArgumentList @(('"'+$assets+'"'),('"'+$result+'"')) -WindowStyle Hidden -PassThru
 if(-not$process.WaitForExit(30000)){throw 'Owned WebView2 probe timed out; inspect its process before retrying'}
 if(-not(Test-Path -LiteralPath $result)){throw 'Owned WebView2 probe produced no result'}
 $report=Get-Content -LiteralPath $result -Raw|ConvertFrom-Json
 if($process.ExitCode-ne0-or-not$report.success){throw ('Owned WebView2 probe failed: '+$report.error)}
 $report|ConvertTo-Json -Depth 10
}else{Write-Output ('Compiled isolated fixture: '+$exe)}
