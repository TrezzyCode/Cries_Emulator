[CmdletBinding()]
param([Parameter(Mandatory)][string]$UiPackage,[Parameter(Mandatory)][string]$RuntimePackage,[Parameter(Mandatory)][string]$BaselineBuild,[Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop';$root=Split-Path -Parent $PSScriptRoot
if($BaselineBuild-notmatch'^[A-Za-z0-9._-]+$'){throw 'Invalid baseline name'}
$out=[IO.Path]::GetFullPath($OutputDirectory);if(Test-Path -LiteralPath $out){throw 'Use fresh package output'}
New-Item -ItemType Directory -Path $out|Out-Null
Copy-Item -LiteralPath (Resolve-Path -LiteralPath $UiPackage).Path -Destination (Join-Path $out 'manager') -Recurse
Copy-Item -LiteralPath (Resolve-Path -LiteralPath $RuntimePackage).Path -Destination (Join-Path $out 'runtime') -Recurse
$baseline=Join-Path $root ('build\'+$BaselineBuild);New-Item -ItemType Directory -Path (Join-Path $out 'baseline')|Out-Null
Copy-Item -LiteralPath (Join-Path $baseline 'manifest.json') -Destination (Join-Path $out 'baseline\manifest.json')
Copy-Item -LiteralPath (Join-Path $baseline 'payload') -Destination (Join-Path $out 'baseline\payload') -Recurse
foreach($name in @('Install-CriesReactDesktop.ps1','ViewmodelRuntimeTransaction.ps1')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $out}
$files=@(Get-ChildItem -LiteralPath $out -File -Recurse|ForEach-Object {[ordered]@{path=$_.FullName.Substring($out.Length+1);sha256=(Get-FileHash -LiteralPath $_.FullName).Hash}})
$runtime=Get-Content (Join-Path $out 'runtime\manifest.json') -Raw|ConvertFrom-Json
$ui=Get-Content (Join-Path $out 'manager\manifest.json') -Raw|ConvertFrom-Json
[ordered]@{schema=1;build=$ui.build;baseline=$BaselineBuild;runtime=$runtime.installBuild;managerFolder='apps\instances-v5';files=$files}|ConvertTo-Json -Depth 6|Set-Content -LiteralPath (Join-Path $out 'deployment.json') -Encoding utf8
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /target:winexe /optimize+ "/out:$out\Install-Cries.exe" "/win32icon:$out\manager\Cries.ico" (Join-Path $root 'src\Cries.WebHost\UpdateBootstrap.cs')
if($LASTEXITCODE-ne0){throw 'Update launcher compile failed'}
Write-Output $out
