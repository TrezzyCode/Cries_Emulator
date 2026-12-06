"""Bounded Windows-host GL trace; native shutdown and ordinary-launch restoration.

No game files/preferences/memory operations, resolution changes, global hooks,
or forced process termination. A stop.request file ends the diagnostic early.
"""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time
import winreg

ROOT=Path(__file__).resolve().parent.parent
parser=argparse.ArgumentParser()
parser.add_argument('--run-directory',required=True)
parser.add_argument('--powershell',required=True)
parser.add_argument('--player-pid',type=int,required=True)
parser.add_argument('--seconds',type=int,default=300)
parser.add_argument('--max-mib',type=int,default=4096)
args=parser.parse_args()
run=Path(args.run_directory).resolve()
assert run.is_relative_to((ROOT/'inspect/renderer-feasibility').resolve())
assert 30<=args.seconds<=420 and 64<=args.max_mib<=4096
run.mkdir(parents=True,exist_ok=True)
state_file=run/'state.json'
if state_file.exists():
    raise RuntimeError('Capture run already has state; use a fresh run directory')
lock_path=ROOT/'inspect/renderer-feasibility/host-capture.lock'
lock=lock_path.open('x',encoding='utf-8')
lock.write(str(os.getpid()));lock.flush()
state={'status':'preparing','watcherPid':os.getpid(),'runDirectory':str(run),
       'startedUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
       'timeLimitSeconds':args.seconds,'fileLimitMiB':args.max_mib,
       'scope':'Windows HD-Player host GL only; no Android-game injection or data changes.'}
def save():
    temp=state_file.with_suffix('.tmp')
    temp.write_text(json.dumps(state,indent=2),encoding='utf-8')
    os.replace(temp,state_file)
def shell(script):
    with (run/'lifecycle.log').open('ab') as log:
        subprocess.run([args.powershell,'-NoProfile','-File',str(script)],cwd=ROOT,
                       stdout=log,stderr=log,check=True,timeout=35)
def launch_client():
    with (run/'lifecycle.log').open('ab') as log:
        subprocess.run([args.powershell,'-NoProfile','-File',str(ROOT/'scripts/Start-Cries.ps1'),'-Instance','Android_1','-Execute'],
                       cwd=ROOT,stdout=log,stderr=log,check=True,timeout=35)
def player_ids():
    script='@((Get-Process -Name HD-Player -ErrorAction SilentlyContinue).Id) | ConvertTo-Json -Compress'
    result=subprocess.run([args.powershell,'-NoProfile','-Command',script],capture_output=True,text=True,check=True,timeout=12)
    value=json.loads(result.stdout) if result.stdout.strip() else []
    values=value if isinstance(value,list) else [value]
    return [value for value in values if isinstance(value,int) and value>0]
def registry_snapshot():
    base=r'SOFTWARE\BlueStacks_bgp64'
    def read(path,field):
        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,path,0,winreg.KEY_READ|winreg.KEY_WOW64_64KEY) as key:
                return winreg.QueryValueEx(key,field)[0]
        except FileNotFoundError:return None
    assert read(base,'Version')=='4.220.0.4001'
    guest=base+r'\Guests\Android_1'
    boot=read(guest,'BootParameters') or ''
    assert 'abivalue=7' in boot.split()
    fields={
      'cpu':(guest+r'\Config','VCPUs'),'memory':(guest,'Memory'),
      'glMode':(guest+r'\Config','GlMode'),'glRenderMode':(guest+r'\Config','GlRenderMode'),
      'fps':(guest+r'\Config','FPS'),'highFps':(guest+r'\Config','EnableHighFPS'),
      'width':(guest+r'\FrameBuffer\0','GuestWidth'),'height':(guest+r'\FrameBuffer\0','GuestHeight'),
      'dpi':(guest+r'\FrameBuffer\0','DPI')}
    return {name:read(*spec) for name,spec in fields.items()}
protected=[ROOT/'runtime/BlueStacks_bgp64/Client/Bluestacks.exe',
           ROOT/'runtime/BlueStacks_bgp64/Engine/UserData/InputMapper/UserFiles/com.axlebolt.standoff2.cfg',
           Path(r'C:\Program Files\BlueStacks_bgp64\HD-Player.exe'),
           Path(r'C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll')]
def hashes():return {str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in protected}
trace_process=None
native_stopped=False
captured_pid=None
restoration_error=None
save()
try:
    # A task-launched .NET 4 child may not have the same HTTP API support as a
    # normally launched desktop app. Reject before touching the running session.
    probe=subprocess.run([str(ROOT/'build/render-capture/HostEnvironmentProbe.exe')],
                         capture_output=True,text=True,timeout=10)
    state['launchEnvironmentProbe']=json.loads(probe.stdout) if probe.stdout.strip() else {'exitCode':probe.returncode}
    save()
    if probe.returncode!=0:
        raise RuntimeError('Launch environment cannot initialize required .NET HTTP API; current session left running')
    if player_ids()!=[args.player_pid]:raise RuntimeError('Expected exactly the observed development player')
    metadata=subprocess.run([str(ROOT/'build/render-capture/ProcessLaunchMetadata.exe'),str(args.player_pid)],
                            capture_output=True,text=True,check=True,timeout=10)
    launch=json.loads(metadata.stdout)
    if launch['argv']!=[str(protected[2]),'Android_1','-h']:raise RuntimeError('Original launch arguments differ; no launch performed')
    state['originalLaunch']=launch
    state['registryBefore']=registry_snapshot();state['hashesBefore']=hashes();save()
    shell(ROOT/'scripts/Stop-CriesDevelopmentInstance.ps1')
    native_stopped=True
    state['status']='starting-trace';save()
    tool=ROOT/'.tools/apitrace/14.0/apitrace-14.0-win64/bin/apitrace.exe'
    trace=run/'host.trace'
    environment=os.environ.copy();environment['FLUSH_EVERY_MS']='1000'
    output=(run/'trace-output.txt').open('wb');errors=(run/'trace-error.txt').open('wb')
    trace_process=subprocess.Popen([str(tool),'trace','--api','gl','--output',str(trace),*launch['argv']],
                                   cwd=str(protected[2].parent),env=environment,
                                   stdout=output,stderr=errors,creationflags=subprocess.CREATE_NO_WINDOW)
    state['traceSupervisorPid']=trace_process.pid;state['traceFile']=str(trace);save()
    for _ in range(10):
        ids=player_ids()
        if len(ids)==1:captured_pid=ids[0];break
        if trace_process.poll() is not None:raise RuntimeError('Trace launcher exited before the player appeared')
        time.sleep(1)
    if captured_pid is None:raise RuntimeError('No unique traced player appeared')
    state['capturePlayerPid']=captured_pid
    launch_client()
    state['status']='capturing';save()
    deadline=time.monotonic()+args.seconds
    while True:
        if (run/'stop.request').exists():state['stopReason']='requested';break
        if trace_process.poll() is not None:state['stopReason']='trace-process-exited';break
        size=trace.stat().st_size if trace.exists() else 0
        state['traceBytes']=size
        if size>args.max_mib*1024*1024:state['stopReason']='file-limit';break
        if time.monotonic()>=deadline:state['stopReason']='time-limit';break
        save();time.sleep(2)
except Exception as error:
    state['error']=str(error)
finally:
    if native_stopped:
        state['status']='restoring';save()
        try:
            ids=player_ids()
            if ids:
                if captured_pid is None or captured_pid not in ids:
                    raise RuntimeError('Player identity changed; refusing to stop another session')
                shell(ROOT/'scripts/Stop-CriesDevelopmentInstance.ps1')
            if trace_process is not None:
                trace_process.wait(timeout=15)
            launch_client()
            state['registryAfter']=registry_snapshot();state['hashesAfter']=hashes()
            state['protectedStateUnchanged']=state['registryBefore']==state['registryAfter'] and state['hashesBefore']==state['hashesAfter']
            state['status']='normal-launch-requested' if state['protectedStateUnchanged'] else 'normal-launch-guard-mismatch'
        except Exception as error:
            restoration_error=str(error);state['restoreError']=restoration_error;state['status']='restore-incomplete'
    else:
        state['status']='not-started'
    state['finishedUtc']=datetime.datetime.now(datetime.timezone.utc).isoformat();save()
    lock.close();lock_path.unlink()
