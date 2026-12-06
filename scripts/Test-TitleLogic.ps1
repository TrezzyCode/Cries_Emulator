[CmdletBinding()]
param([string]$BuildDirectory)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $BuildDirectory) { $BuildDirectory = Join-Path $root 'build\0.1.0-dev1' }
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$out = Join-Path $root ('qa\title-logic-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $out | Out-Null
$framework = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319'
$compiler = Join-Path $framework 'csc.exe'
$dll = Join-Path $root '.tools\dnlib\4.5.0\package\lib\net45\dnlib.dll'
Copy-Item -LiteralPath $dll -Destination $out
$builder = Join-Path $out 'FixtureBuilder.exe'
$template = Join-Path $out 'TitleSmokeTemplate.exe'
& $compiler '/nologo' '/target:exe' ('/out:' + $builder) ('/reference:' + $dll) '/reference:System.Core.dll' (Join-Path $root 'src\Cries.TitleSmoke\FixtureBuilder.cs')
if ($LASTEXITCODE -ne 0) { throw 'Fixture builder compilation failed.' }
$references = @('WindowsBase.dll','PresentationCore.dll','PresentationFramework.dll') | ForEach-Object { '/reference:' + (Join-Path $framework ('WPF\' + $_)) }
& $compiler '/nologo' '/target:exe' ('/out:' + $template) '/reference:System.Xaml.dll' @references (Join-Path $root 'src\Cries.TitleSmoke\Program.cs')
if ($LASTEXITCODE -ne 0) { throw 'WPF fixture compilation failed.' }
$originalFixture = Join-Path $out 'OriginalTitleSmoke.exe'
$patchedFixture = Join-Path $out 'CriesTitleSmoke.exe'
& $builder (Join-Path $root 'base\extracted\pd\Client\Bluestacks.exe') $template $originalFixture
if ($LASTEXITCODE -ne 0) { throw 'Original fixture creation failed.' }
& $builder (Join-Path $build 'payload\Bluestacks.exe') $template $patchedFixture
if ($LASTEXITCODE -ne 0) { throw 'Patched fixture creation failed.' }
& $originalFixture 'original'
if ($LASTEXITCODE -ne 0) { throw 'Original title logic smoke test failed.' }
& $patchedFixture 'patched'
if ($LASTEXITCODE -ne 0) { throw 'Patched title logic smoke test failed.' }
[ordered]@{ passed=$true; cases=6; kind='actual method IL transplanted into isolated WPF fixture'; realWpfObjects=$true; emulatorServices='stubbed'; emulatorRuntimeVerified=$false; directory=$out } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $build 'title-logic-tests.json') -Encoding utf8
