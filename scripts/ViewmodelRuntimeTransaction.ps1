# File transactions shared by the guarded installer and owned filesystem tests.
function Get-CriesRuntimeHash([string]$Path){if(Test-Path -LiteralPath $Path){return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash};return $null}
function Save-CriesRuntimeJson([string]$Path,$Value){$temp=$Path+'.'+[guid]::NewGuid().ToString('N')+'.tmp';$Value|ConvertTo-Json -Depth 10|Set-Content -LiteralPath $temp -Encoding UTF8;if(Test-Path -LiteralPath $Path){[IO.File]::Replace($temp,$Path,[NullString]::Value)}else{[IO.File]::Move($temp,$Path)}}
function Set-CriesRuntimeFile([string]$Source,[string]$Target,[string]$Expected){
 if((Get-CriesRuntimeHash $Source)-ne$Expected){throw 'Source hash differs'}
 $temp=$Target+'.cries-'+[guid]::NewGuid().ToString('N')+'.tmp'
 try{Copy-Item -LiteralPath $Source -Destination $temp;if((Get-CriesRuntimeHash $temp)-ne$Expected){throw 'Staged hash differs'};if(Test-Path -LiteralPath $Target){[IO.File]::Replace($temp,$Target,[NullString]::Value)}else{[IO.File]::Move($temp,$Target)}}finally{if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp -Force}}
 if((Get-CriesRuntimeHash $Target)-ne$Expected){throw 'Installed hash differs'}
}
function Restore-CriesRuntimeFiles($State){
 # Never replace another editor's/user's changes with a historical snapshot.
 foreach($entry in @($State.files)){
  $actual=Get-CriesRuntimeHash $entry.target
  if($actual-eq$entry.originalSha){continue}
  if($actual-ne$entry.installedSha){throw ('Changed target preserved: '+$entry.target)}
  if($entry.originalSha){if((Get-CriesRuntimeHash $entry.backup)-ne$entry.originalSha){throw 'Backup hash differs'};Set-CriesRuntimeFile $entry.backup $entry.target $entry.originalSha}else{Remove-Item -LiteralPath $entry.target -Force}
 }
}
