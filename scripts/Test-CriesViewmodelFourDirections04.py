"""Four-axis OFFLINE replay experiment for manually verified host-04 only.

No runtime/game operations. Captured IDs below are single-frame evidence,
never live selectors. Each temporary trace is owned by its case directory.
"""
from collections import Counter
from pathlib import Path
import json,os,re,subprocess,time
from PIL import Image,ImageChops,ImageFilter,ImageStat

ROOT=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-04')
OUT=ROOT/'four-directions-v1'
TOOLS=Path(r'D:\Cries.prj\.tools\apitrace\14.0\apitrace-14.0-win64\bin')
SOURCE=ROOT/'Bluestacks.trace'
CASES={'left':(-0.08,0.0),'right':(0.08,0.0),'up':(0.0,0.08),'down':(0.0,-0.08)}
CALLS=(18384818,18384987)
OUT.mkdir(exist_ok=True)
assert SOURCE.is_file() and SOURCE.stat().st_size==4203117568
state={'scope':'Offline frozen host trace only; no live feature or runtime classifier.',
       'status':'preparing','pid':os.getpid(),'results':{},'scale':1.0,'offsetUnit':'NDC'}
def save():
    tmp=OUT/'state.tmp';tmp.write_text(json.dumps(state,indent=2),encoding='utf-8');tmp.replace(OUT/'state.json')
def progress(message):
    state['phase']=message;save();print(message,flush=True)
def run(args,folder,label,timeout):
    with (folder/f'{label}.out').open('w',encoding='utf-8') as out,(folder/f'{label}.err').open('w',encoding='utf-8') as err:
        subprocess.run(list(map(str,args)),check=True,timeout=timeout,stdout=out,stderr=err)
def shader_sources(path):
    text=path.read_text(encoding='utf-8-sig')
    h=list(re.finditer(r'(?m)^(\d+) @([0-9a-fA-F]+) (\w+)\(',text))
    result={}
    for i,m in enumerate(h):
        if m[3]!='glShaderSource':continue
        record=text[m.start():h[i+1].start() if i+1<len(h) else len(text)]
        result[int(m[1])]=re.search(r'string = &"(.*)", length = ',record,re.S)[1]
    return result
sources=shader_sources(ROOT/'shader-links.txt')
assert len(sources)==164
scene=Image.open(ROOT/'draw-0023833867.png').convert('RGB')
base=Image.open(ROOT/'draw-0023833984.png').convert('RGB')
hud=Image.open(ROOT/'training-0023834995.png').convert('RGB')
base_box=ImageChops.difference(scene,base).getbbox()
assert base_box and scene.size==base.size==hud.size==(1280,1024)
regions={'scene_top':(0,310,892,650),'scene_left':(0,650,490,970),
         'ammo_health_HUD':(185,970,385,1024),'crosshair':(430,650,463,682),
         'top_HUD':(0,310,892,548)}
def foreground_interior(image):
    channels=ImageChops.difference(scene,image).split()
    maximum=ImageChops.lighter(ImageChops.lighter(channels[0],channels[1]),channels[2])
    return maximum.point(lambda v:255 if v>2 else 0).filter(ImageFilter.MinFilter(5))
base_interior=foreground_interior(base)
def registered_shift(image,predicted):
    # A translated, previously clipped arm can expose a new silhouette extremum.
    # Compare corresponding opaque interiors, not bounding-box width/left edge.
    interior=foreground_interior(image)
    px,py=map(round,predicted)
    scores=[]
    for dx in range(px-1,px+2):
        for dy in range(py-1,py+2):
            overlap=ImageChops.multiply(ImageChops.offset(base_interior,dx,dy),interior)
            difference=ImageChops.difference(ImageChops.offset(base,dx,dy),image)
            count=sum(overlap.histogram()[1:])
            if count<100000:continue
            mean=ImageStat.Stat(difference,overlap).mean
            scores.append({'shift':[dx,dy],'overlapPixels':count,'meanAbsoluteRGBError':mean,'score':sum(mean)/3})
    assert scores, 'Insufficient corresponding visible gun/arm pixels'
    best=min(scores,key=lambda entry:entry['score'])
    assert best['shift']==[px,py] and best['score']<1.0, best
    return best
try:
    for name,(x,y) in CASES.items():
        folder=OUT/name;folder.mkdir(exist_ok=True)
        acceptance=folder/'acceptance.json'
        if acceptance.exists():
            old=json.loads(acceptance.read_text())
            assert old['passed'] and old['offset']==[x,y]
            if 'registeredInteriorShift' in old:
                state['results'][name]=old;continue
        trace=folder/'temporary-replay.trace'
        args=[TOOLS/'apitrace.exe','sed','--calls='+','.join(map(str,CALLS)),'-o',trace]
        expected=Counter(sources.values())
        for call in CALLS:
            original=sources[call]
            assert original.count('    return;')==1
            insertion=f'    gl_Position.xy += vec2({x:.8f}, {y:.8f}) * gl_Position.w;\n    return;'
            modified=original.replace('    return;',insertion)
            before=folder/f'original-{call}.glsl';after=folder/f'modified-{call}.glsl'
            before.write_text(original,encoding='utf-8');after.write_text(modified,encoding='utf-8')
            expected[original]-=1;expected[modified]+=1
            args+=['-e',f's|@file({before})|@file({after})|']
        evidence=[folder/'image-0023833984.png',folder/'image-0023834995.png',folder/'sources.out']
        if not all(path.exists() for path in evidence):
            assert not trace.exists(), 'Incomplete case trace retained; inspect before rerunning'
            progress(name+': building isolated trace copy')
            run(args+[SOURCE],folder,'sed',240)
            progress(name+': replaying real captured draws')
            run([TOOLS/'glretrace.exe','--headless','--sb','-s',str(folder/'image-'),'-S','23833984,23834995',trace],folder,'replay',240)
            progress(name+': checking source isolation')
            run([TOOLS/'apitrace.exe','dump','--color=never','--thread-ids=true','--grep=^glShaderSource$',trace],folder,'sources',120)
        actual=shader_sources(folder/'sources.out')
        assert len(actual)==164 and Counter(actual.values())==+expected
        rendered=Image.open(folder/'image-0023833984.png').convert('RGB')
        rendered_hud=Image.open(folder/'image-0023834995.png').convert('RGB')
        assert rendered.size==rendered_hud.size==base.size
        box=ImageChops.difference(scene,rendered).getbbox()
        dx,dy=box[0]-base_box[0],box[1]-base_box[1]
        predicted=[x*base.width/2,-y*base.height/2]
        registration=registered_shift(rendered,predicted)
        checks={key:ImageChops.difference(hud.crop(rect),rendered_hud.crop(rect)).getbbox() is None for key,rect in regions.items()}
        assert all(checks.values()), (name,checks)
        result={'passed':True,'offset':[x,y],'focalScale':1.0,'baselineGunBox':base_box,'gunBox':box,
                'silhouetteLeftTopShiftPixels':[dx,dy],'predictedShiftPixels':predicted,
                'registeredInteriorShift':registration,
                'protectedRegionsIdentical':checks,'sourceCount':164,'onlyTwoExpectedSourceChanges':True,
                'scope':'One frozen rifle/skin training sample; no ADS/reload/enemy/runtime guarantee.'}
        acceptance.write_text(json.dumps(result,indent=2),encoding='utf-8')
        state['results'][name]=result
        # Only remove our successfully verified disposable COPY, never source captures.
        assert trace.resolve().parent==folder.resolve() and trace.name=='temporary-replay.trace'
        if trace.exists():trace.unlink()
        progress(name+': verified; disposable trace copy removed')
    state['status']='complete';save();print('All four offline direction checks passed.',flush=True)
except Exception as error:
    state.update(status='failed',error=str(error));save();raise
