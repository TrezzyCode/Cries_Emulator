[CmdletBinding()]
param([Parameter(Mandatory)][string]$Message,[switch]$LocalOnly)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Push-Location $root
try{
 $remote=git remote get-url origin;if($LASTEXITCODE-ne0-or$remote-ne'https://github.com/TrezzyCode/Cries_Emulator.git'){throw 'Unexpected GitHub remote'}
 $branch=git branch --show-current;if($LASTEXITCODE-ne0-or$branch-ne'main'){throw 'Sync requires the reviewed main checkout'}
 if(Test-Path .git\MERGE_HEAD){throw 'Finish the current merge before syncing'}
 $python=Get-Command python -ErrorAction SilentlyContinue;$fallback=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
 $pythonPath=if(Test-Path $fallback){$fallback}elseif($python){$python.Source}else{throw 'Python3 required'}
 git add -A -- .gitignore .gitattributes README.md PRODUCT.md project.json tools.lock.json src scripts assets catalog docs profiles .github
 if($LASTEXITCODE-ne0){throw 'Git staging failed'}
 & $pythonPath -X utf8 (Join-Path $PSScriptRoot 'Test-CriesRepository.py') --index
 if($LASTEXITCODE-ne0){throw 'Publication check failed; nothing committed or pushed'}
 git diff --cached --quiet
 if($LASTEXITCODE-eq1){git commit -m $Message;if($LASTEXITCODE-ne0){throw 'Commit failed'}}elseif($LASTEXITCODE-ne0){throw 'Diff check failed'}
 if(-not$LocalOnly){
  git fetch origin main;if($LASTEXITCODE-ne0){throw 'Fetch failed'}
  git merge-base --is-ancestor origin/main HEAD;if($LASTEXITCODE-ne0){throw 'Integrate remote changes before syncing; no force push performed'}
  git push origin main;if($LASTEXITCODE-ne0){throw 'Push failed'}
  $local=git rev-parse HEAD;$remoteHead=(git ls-remote origin refs/heads/main)-split'\s+'|Select-Object -First 1
  if($LASTEXITCODE-ne0-or$local-ne$remoteHead){throw 'Remote commit verification failed'}
  Write-Output ('Synced '+$local)
 }
}finally{Pop-Location}
