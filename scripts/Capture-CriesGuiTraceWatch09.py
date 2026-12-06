"""Bound an externally launched host-only GL diagnostic; never launch/kill the player."""
import ctypes
import datetime
import json
from pathlib import Path
import subprocess
import time

ROOT = Path(r'D:\Cries.prj')
RUN = ROOT / 'inspect/renderer-feasibility/capture-20261203/host-09'
PS = r'C:\Users\danie\.cache\codex-runtimes\codex-primary-runtime\dependencies\native\powershell\pwsh.exe'
STATE = RUN / 'watch-state.json'
def ids():
    result = subprocess.run([PS, '-NoProfile', '-Command', '@((Get-Process HD-Player -ErrorAction SilentlyContinue).Id) | ConvertTo-Json -Compress'], capture_output=True, text=True, timeout=12, check=True)
    value = json.loads(result.stdout) if result.stdout.strip() else []
    return sorted(v for v in (value if isinstance(value, list) else [value]) if isinstance(v, int) and v > 0)
def save():
    temporary = STATE.with_suffix('.tmp')
    temporary.write_text(json.dumps(state, indent=2), encoding='utf-8')
    temporary.replace(STATE)
assert RUN.is_dir() and not STATE.exists()
assert not ids(), 'Player already running; refusing ambiguous capture ownership'
state = {'status':'armed', 'startedUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(), 'secondsLimit':300, 'preparationSecondsLimit':180, 'timing':'Player budget starts only at first unique HD-Player PID; preparation has an independent timeout', 'bytesLimit':4*1024**3, 'scope':'Host GL diagnostic only; no game file/memory operations', 'normalRestore':'Agent must launch ordinary Cries through desktop after capture'}
save()
armed_at = time.monotonic()
player_started_at = None
bound = None
try:
    while True:
        current = ids()
        traces = list(RUN.glob('*.trace'))
        size = sum(p.stat().st_size for p in traces)
        state.update(traceBytes=size, elapsedSeconds=round(time.monotonic() - (player_started_at if player_started_at is not None else armed_at), 1))
        if bound is None and current:
            if len(current) != 1:
                raise RuntimeError('Multiple players appeared; no automatic stop attempted')
            bound = current[0]
            player_started_at = time.monotonic()
            state.update(status='observing', playerPid=bound)
        if bound is not None and not current:
            state['status']='player-exited'
            break
        if bound is not None and current != [bound]:
            raise RuntimeError('Player identity changed; no automatic stop attempted')
        reason = 'stop-request' if (RUN/'stop.request').exists() else 'size-limit' if size >= state['bytesLimit'] else 'time-limit' if player_started_at is not None and time.monotonic() - player_started_at >= 300 else 'prepare-timeout' if player_started_at is None and time.monotonic() - armed_at >= 180 else None
        if reason:
            state['stopReason']=reason
            if bound is not None:
                with (RUN/'native-stop.log').open('w', encoding='utf-8') as log:
                    subprocess.run([PS, '-NoProfile', '-File', str(ROOT/'scripts/Stop-CriesDevelopmentInstance.ps1')], stdout=log, stderr=log, timeout=35, check=True)
            state['status']='capture-ended'
            break
        save()
        time.sleep(1)
except Exception as error:
    state.update(status='needs-attention', error=str(error))
finally:
    state['endedUtc']=datetime.datetime.now(datetime.timezone.utc).isoformat()
    save()




