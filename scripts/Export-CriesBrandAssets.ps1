[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputDirectory)
$ErrorActionPreference='Stop'
if([Threading.Thread]::CurrentThread.ApartmentState-ne'STA'){throw 'Run with Windows PowerShell -STA for WPF rendering'}
$project=Split-Path -Parent $PSScriptRoot
Add-Type -AssemblyName PresentationCore,WindowsBase,System.Drawing
$out=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory -Path $out -Force|Out-Null
[xml]$svg=Get-Content -LiteralPath (Join-Path $project 'assets\brand\cries-wordmark-c-v1.svg') -Raw
$paths=@($svg.SelectNodes('//*[local-name()="path"]')|ForEach-Object {[Windows.Media.Geometry]::Parse($_.d)})
if($paths.Count-ne5){throw 'Approved C wordmark source changed'}
function Render-Logo([int]$Width,[int]$Height,[string]$Kind){
 $visual=[Windows.Media.DrawingVisual]::new();$dc=$visual.RenderOpen();$white=[Windows.Media.BrushConverter]::new().ConvertFromString('#F3F0E9')
 try{
  if($Kind-eq'icon'){
   $dc.PushTransform([Windows.Media.ScaleTransform]::new($Width/256.0,$Height/256.0));$dc.DrawRoundedRectangle([Windows.Media.BrushConverter]::new().ConvertFromString('#0C0D10'),$null,[Windows.Rect]::new(0,0,256,256),52,52)
   $dc.PushTransform([Windows.Media.MatrixTransform]::new(.96,0,0,.96,-22.72,-20.96));$dc.DrawGeometry($white,$null,$paths[0]);$dc.Pop();$dc.Pop()
  }else{
   $selected=if($Kind-eq'wordmark'){$paths}else{@($paths[0])};$bounds=[Windows.Rect]::Empty;foreach($shape in $selected){$bounds.Union($shape.Bounds)}
   $scale=[Math]::Min($Width*.88/$bounds.Width,$Height*.82/$bounds.Height);$dx=($Width-$bounds.Width*$scale)/2-$bounds.Left*$scale;$dy=($Height-$bounds.Height*$scale)/2-$bounds.Top*$scale
   $dc.PushTransform([Windows.Media.MatrixTransform]::new($scale,0,0,$scale,$dx,$dy));foreach($shape in $selected){$dc.DrawGeometry($white,$null,$shape)};$dc.Pop()
  }
 }finally{$dc.Close()}
 $bitmap=[Windows.Media.Imaging.RenderTargetBitmap]::new($Width,$Height,96,96,[Windows.Media.PixelFormats]::Pbgra32);$bitmap.Render($visual)
 $encoder=[Windows.Media.Imaging.PngBitmapEncoder]::new();$encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($bitmap));$memory=[IO.MemoryStream]::new();try{$encoder.Save($memory);return ,$memory.ToArray()}finally{$memory.Dispose()}
}
function Write-Icon([string]$Path){
 $frames=@(16,24,32,48,64,128,256|ForEach-Object {[pscustomobject]@{size=$_;bytes=(Render-Logo $_ $_ 'icon')}})
 $stream=[IO.File]::Create($Path);$writer=[IO.BinaryWriter]::new($stream)
 try{$writer.Write([uint16]0);$writer.Write([uint16]1);$writer.Write([uint16]$frames.Count);$offset=6+16*$frames.Count;foreach($frame in $frames){$side=if($frame.size-eq256){0}else{$frame.size};$writer.Write([byte]$side);$writer.Write([byte]$side);$writer.Write([byte]0);$writer.Write([byte]0);$writer.Write([uint16]1);$writer.Write([uint16]32);$writer.Write([uint32]$frame.bytes.Length);$writer.Write([uint32]$offset);$offset+=$frame.bytes.Length};foreach($frame in $frames){$writer.Write([byte[]]$frame.bytes)}}finally{$writer.Dispose();$stream.Dispose()}
}
$client=Join-Path $project 'runtime\BlueStacks_bgp64\Client\Assets';$native='C:\Program Files\BlueStacks_bgp64'
$targets=@(
 @($client,'BlueStacks.ico','icon'),@($client,'BST.ico','icon'),@($client,'MultiInstanceManagerLogo.ico','icon'),@($client,'ProductLogo.ico','icon'),
 @($client,'bluestacks64logo.png','icon'),@($client,'bluestackslogo.png','icon'),@($client,'instancemanagerlogo.png','icon'),@($client,'logo.png','icon'),@($client,'ProductLogo.png','icon'),@($client,'appFrameIcon.png','icon'),@($client,'btv_logo_two.png','mark'),
 @($native,'BlueStacks.ico','icon'),@($native,'ProductLogo.ico','icon'),@($native,'ProductLogo.png','icon'),@($native,'WhiteLogo.png','mark'),@((Join-Path $native 'Assets'),'installer_logo.png','wordmark')
)
foreach($theme in @('anime-blue','anime-lineage','anime-pink')){$folder=Join-Path (Split-Path -Parent $client) $theme;$targets+=,@($folder,'ProductLogo.ico','icon');$targets+=,@($folder,'ProductLogo.png','icon');$targets+=,@($folder,'btv_logo_two.png','mark')}
$targets+=,@((Join-Path $native 'Assets'),'BlueStacks.ico','icon')
$entries=@();$index=0
foreach($target in $targets){$file=Join-Path $target[0] $target[1];if(-not(Test-Path -LiteralPath $file)){throw ('Missing expected brand asset: '+$file)};$image=[Drawing.Image]::FromFile($file);try{$width=$image.Width;$height=$image.Height}finally{$image.Dispose()};$name=('{0:d2}'-f$index)+[IO.Path]::GetExtension($file);$destination=Join-Path $out $name
 if([IO.Path]::GetExtension($file)-eq'.ico'){Write-Icon $destination}else{[IO.File]::WriteAllBytes($destination,(Render-Logo $width $height $target[2]))}
 $check=[Drawing.Image]::FromFile($destination);try{if($check.Width-ne$width-or$check.Height-ne$height){if([IO.Path]::GetExtension($file)-ne'.ico'){throw 'Logo dimensions changed'}}}finally{$check.Dispose()}
 $entries+=@{target=$file;payload=$name;before=(Get-FileHash -LiteralPath $file).Hash;after=(Get-FileHash -LiteralPath $destination).Hash;width=$width;height=$height;kind=$target[2]};$index++
}
Write-Icon (Join-Path $out 'Cries.ico')
[ordered]@{schema=1;purpose='cries-approved-c-brand-assets';source=(Get-FileHash -LiteralPath (Join-Path $project 'assets\brand\cries-wordmark-c-v1.svg')).Hash;embeddedExecutablesChanged=$false;files=$entries;iconSha256=(Get-FileHash -LiteralPath (Join-Path $out 'Cries.ico')).Hash}|ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $out 'manifest.json') -Encoding UTF8
[pscustomobject]@{status='exported';count=$entries.Count;directory=$out}|ConvertTo-Json -Compress
