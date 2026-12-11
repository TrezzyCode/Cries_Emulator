[CmdletBinding()]
param(
    [Parameter(Mandatory)][string[]]$Labels,
    [ValidateRange(1,4)][int]$CapturesPerLabel = 2,
    [string]$Session = 'weapon-census'
)
# Creator-side guided weapon census (phase 1, identify only).
# For each label the creator holds that weapon in the training ground; the script asks the
# running controller for one 12.5 s foreground-batch capture per round and records which
# capture directory belongs to which label. It writes nothing to the game, does not touch
# profiles/keymap, and never installs anything. Requires the foregroundBatchTrace build and
# local skin switched OFF (an active CS lease blocks the capture request by design).
$ErrorActionPreference = 'Stop'
# powershell -File passes 'a,b,c' as ONE string, so split commas ourselves and validate each label.
$Labels = @($Labels | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
if ($Labels.Count -lt 1 -or $Labels.Count -gt 64) { throw 'Give 1 to 64 labels.' }
foreach ($l in $Labels) { if ($l -notmatch '^[A-Za-z0-9._-]{1,48}$') { throw "Bad label '$l' (letters, digits, . _ - only, max 48)." } }
$root = 'D:\Cries.prj'
$inspect = Join-Path $root 'inspect\viewmodel-runtime'
$request = Join-Path $inspect 'capture-foreground-batches.request'
$last = Join-Path $inspect 'foreground-batch-last.json'
$skin = Join-Path $root 'profiles\localskin\Android_1.json'
if (-not (Test-Path (Join-Path $inspect 'active-session.json'))) { throw 'Cries is not running (no active session).' }
if (Test-Path $skin) {
    $selection = Get-Content -LiteralPath $skin -Raw | ConvertFrom-Json
    if ($selection.enabled) { throw 'Turn the local skin switch OFF first; an active CS lease blocks the capture.' }
}
$stamp = [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssZ')
$manifestPath = Join-Path $inspect ("$Session-$stamp.manifest.json")
$entries = @()
foreach ($label in $Labels) {
    $captures = @()
    for ($round = 1; $round -le $CapturesPerLabel; $round++) {
        Write-Host ''
        Write-Host ("[{0}] round {1}/{2}: hold this weapon, stand still, then fire/reload/inspect during the 12 s window." -f $label, $round, $CapturesPerLabel)
        Write-Host 'Press Enter when the weapon is in hand and ready.'
        [void][Console]::ReadLine()
        $before = if (Test-Path $last) { (Get-Content -LiteralPath $last -Raw | ConvertFrom-Json).request } else { 0 }
        Set-Content -LiteralPath $request -Value ([DateTime]::UtcNow.ToString('o')) -Encoding ASCII
        $deadline = (Get-Date).AddSeconds(20)
        $result = $null
        while ((Get-Date) -lt $deadline) {
            Start-Sleep -Milliseconds 500
            if (Test-Path $last) {
                $state = Get-Content -LiteralPath $last -Raw | ConvertFrom-Json
                if ($state.request -ne $before -and $state.status -ne 'collecting') { $result = $state; break }
            }
        }
        if (-not $result) { Write-Warning "No capture finished for $label round $round (lease blocked or game not in a qualified view)."; continue }
        if ($result.status -ne 'captured-cohorts') { Write-Warning ("{0} round {1}: {2}" -f $label, $round, $result.status); continue }
        $captures += (Split-Path -Leaf $result.directory)
        Write-Host ("  captured {0} cohorts" -f $result.cohorts)
    }
    $entries += [ordered]@{ label = $label; captures = $captures }
}
$manifest = [ordered]@{ schema = 1; labels = @($entries | Where-Object { $_.captures.Count -gt 0 }) }
$manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Write-Host ''
Write-Host "Manifest: $manifestPath"
Write-Host "Analyze:  python -X utf8 scripts\Analyze-CriesWeaponCensus.py `"$manifestPath`" `"$inspect\$Session-$stamp.report.json`""
