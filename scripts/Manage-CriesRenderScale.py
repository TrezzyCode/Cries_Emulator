"""Reversible emulator OS display-size experiment; never edit game data."""
import argparse
import hashlib
import importlib.util
import json
import re
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(r'D:\Cries.prj')
STATE = ROOT / 'inspect/performance/render-scale-20261203/state.json'
TARGET = (960, 768)
spec = importlib.util.spec_from_file_location('cries_android', ROOT/'scripts/Manage-CriesAndroidLite.py')
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


def save(data):
    temp = STATE.with_suffix('.tmp')
    temp.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding='utf-8')
    temp.replace(STATE)


def display(android):
    text = android.run('shell', 'wm', 'size')
    physical = re.search(r'^Physical size: (\d+)x(\d+)\s*$', text, re.M)
    override = re.search(r'^Override size: (\d+)x(\d+)\s*$', text, re.M)
    if not physical:
        raise ValueError('No recognized physical display size')
    return dict(physical=list(map(int, physical.groups())),
                override=list(map(int, override.groups())) if override else None)


def protected(android):
    guest = m.REG + r'\Guests\Android_1'
    config = guest + r'\Config'
    frame = guest + r'\FrameBuffer\0'
    result = {n:m.readreg(config,n) for n in ('FPS','EnableHighFPS','VCPUs','GlMode','GlRenderMode')}
    result.update(memory=m.readreg(guest,'Memory'), width=m.readreg(frame,'GuestWidth'),
                  height=m.readreg(frame,'GuestHeight'),
                  density=android.run('shell','wm','density').strip(),
                  keymapSha256=hashlib.sha256((ROOT/'runtime/BlueStacks_bgp64/Engine/UserData/InputMapper/UserFiles/com.axlebolt.standoff2.cfg').read_bytes()).hexdigest(),
                  guestFps=android.run('shell','getprop','bst.config.fps').strip())
    return result


def set_size(android, value):
    argument = 'reset' if value is None else str(value[0])+'x'+str(value[1])
    reply = android.run('shell','wm','size',argument)
    if re.search(r'error|exception|permission|denied', reply, re.I):
        raise RuntimeError('OS display request rejected: '+reply[:400])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode',choices=('apply','restore','inspect'))
    args=parser.parse_args()
    android=m.Android(ROOT,'Android_1')
    if args.mode=='inspect':
        print(json.dumps(dict(display=display(android),protected=protected(android))))
        return
    if args.mode=='apply':
        if STATE.exists():
            raise ValueError('An experiment snapshot exists; inspect/restore it first')
        before=display(android)
        if before['physical']!=[1280,1024] or before['override'] is not None:
            raise ValueError('This reviewed experiment requires physical 1280x1024 with no existing override')
        guard=protected(android)
        if (guard['width'],guard['height'])!=(1280,1024):
            raise ValueError('Physical and registered framebuffer differ')
        data=dict(schema=1,instance='Android_1',root=str(ROOT),
                  createdUtc=datetime.now(timezone.utc).isoformat(),before=before,
                  target=list(TARGET),protectedBefore=guard,status='applying',
                  scope='Android OS logical display size only; physical output/density/keymap unchanged')
        save(data)
        try:
            set_size(android,TARGET)
            after=display(android)
            if after!=dict(physical=[1280,1024],override=list(TARGET)):
                raise ValueError('Logical display readback mismatch')
            if protected(android)!=guard:
                raise ValueError('Protected emulator settings/keymap changed')
            data.update(status='applied',after=after)
            save(data)
        except Exception:
            # Revert only the state owned by this experiment; do not overwrite
            # an unrelated display override selected concurrently by the user.
            current=display(android)
            if current['physical']==before['physical'] and current['override']==list(TARGET):
                set_size(android,before['override'])
            data['status']='failed'
            save(data)
            raise
    else:
        data=json.loads(STATE.read_text(encoding='utf-8'))
        if data['schema']!=1 or data['root']!=str(ROOT) or data['instance']!='Android_1' or data['target']!=list(TARGET):
            raise ValueError('Snapshot does not match the fixed experiment')
        current=display(android)
        if current['physical']!=data['before']['physical']:
            raise ValueError('Physical display changed; manual review required')
        if current!=data['before'] and current['override']!=data['target']:
            raise ValueError('Unrelated display override; refusing to overwrite')
        if current!=data['before']:
            set_size(android,data['before']['override'])
        if display(android)!=data['before']:
            raise ValueError('Restore readback mismatch')
        data['status']='restored'
        data['restoredUtc']=datetime.now(timezone.utc).isoformat()
        save(data)
    print(json.dumps(dict(status=data['status'],display=display(android),snapshot=str(STATE))))


if __name__=='__main__':
    main()
