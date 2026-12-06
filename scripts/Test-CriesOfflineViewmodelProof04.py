"""Verify source isolation and pixel isolation of a frozen host-trace experiment."""
from collections import Counter
from pathlib import Path
import json,re
from PIL import Image,ImageChops

root=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-04')
def sources(name):
    text=(root/name).read_text(encoding='utf-8-sig')
    headers=list(re.finditer(r'(?m)^(\d+) @([0-9a-fA-F]+) (\w+)\(',text))
    result={}
    for i,m in enumerate(headers):
        if m[3]!='glShaderSource':continue
        record=text[m.start():headers[i+1].start() if i+1<len(headers) else len(text)]
        result[int(m[1])]=re.search(r'string = &"(.*)", length = ',record,re.S)[1]
    return result

before,after=sources('shader-links.txt'),sources('offline-shaders.txt')
expected=Counter(before.values())
for call in (18384818,18384987):
    original=before[call]
    expected[original]-=1
    expected[original.replace('    return;','    gl_Position.xy = 0.85 * gl_Position.xy + vec2(0.06, -0.08) * gl_Position.w;\n    return;')]+=1
assert len(before)==164 and len(before)==len(after)
assert +expected==Counter(after.values()), 'Unexpected shader source change'

a=Image.open(root/'training-0023834995.png').convert('RGB')
b=Image.open(root/'proof-0023834995.png').convert('RGB')
assert a.size==b.size==(1280,1024)
regions={'scene_top':(0,310,892,690),'scene_left':(0,690,500,970),
         'ammo_health_HUD':(185,970,385,1024),'crosshair':(430,650,463,682),
         'top_HUD':(0,310,892,548)}
checks={name:ImageChops.difference(a.crop(box),b.crop(box)).getbbox() is None for name,box in regions.items()}
assert all(checks.values()), 'Protected scene/HUD region changed'
box=ImageChops.difference(a,b).getbbox()
assert box==(538,711,892,1024), 'Unexpected frozen-frame difference region'
result={'scope':'Frozen captured-host replay only; never a runtime classifier or release acceptance.',
        'shaderSources':len(before),'expectedModifiedSources':2,'sourceCheckPassed':True,
        'snapshotCall':23834995,'differenceBoundingBox':box,'identicalRegions':checks,
        'limits':['One rifle, one skin, static training only.',
                  'Single-buffer replay has warnings; no complete driver equivalence claim.',
                  'True camera-space forward/back offset and actual FOV degrees unverified.',
                  'No runtime integration, live FPS gain, enemy/ADS/reload/skin compatibility claim.']}
(root/'offline-proof-acceptance.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
print(json.dumps(result,indent=2))
