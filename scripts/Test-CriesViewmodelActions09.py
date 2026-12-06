"""Validate a captured-host trace COPY; never modify emulator/game files."""
from pathlib import Path
from collections import Counter
import hashlib,json,re,subprocess
from PIL import Image,ImageChops,ImageDraw

r=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-09')
exe=Path(r'D:\Cries.prj\.tools\apitrace\14.0\apitrace-14.0-win64\bin\glretrace.exe')

def shader_hashes(path):
    text=path.read_text(encoding='utf-8-sig')
    headers=list(re.finditer(r'(?m)^(\d+) @([0-9a-fA-F]+) (\w+)\(',text))
    result=[]
    for n,h in enumerate(headers):
        if h[3]!='glShaderSource':continue
        rec=text[h.start():headers[n+1].start() if n+1<len(headers) else len(text)]
        source=re.search(r'string = &"(.*)", length = ',rec,re.S)[1]
        result.append(hashlib.sha256(source.encode()).hexdigest())
    return Counter(result)

before=shader_hashes(r/'shader-links.txt')
after=shader_hashes(r/'comfort-shaders.txt')
expected=before.copy()
plan=json.loads((r/'comfort-proof-plan.json').read_text())
for change in plan['changes']:
    assert expected[change['originalSha256']]==1
    expected[change['originalSha256']]-=1
    expected[change['modifiedSha256']]+=1
assert +expected==after, 'Unexpected shader definitions changed'
assert sum(before.values())==sum(after.values())==188

def swaps(path):
    return [(int(a),int(t,16)) for a,t in re.findall(r'(?m)^(\d+) @([0-9a-fA-F]+) wglSwapBuffers',path.read_text(encoding='utf-8-sig'))]
a,b=swaps(r/'frames.txt'),swaps(r/'frames-proof.txt')
assert len(a)==len(b) and [t for _,t in a]==[t for _,t in b], 'Swap ordering differs'
mapping={c:d for (c,_),(d,_) in zip(a,b)}
chosen=json.loads((r/'action-sample-calls.json').read_text())['calls']
pairs=[{'originalCall':c,'proofCall':mapping[c]} for c in chosen]
(r/'comfort-action-frame-map.json').write_text(json.dumps(pairs,indent=2),encoding='utf-8')
(r/'comfort-action-source-audit.json').write_text(json.dumps({'passed':True,'sourceDefinitions':188,'changedDefinitions':2,'swapEvents':len(a),'scope':'Two manually identified captured-frame shader definitions only; not a runtime classifier'},indent=2),encoding='utf-8')
with (r/'comfort-action-replay.out').open('w') as out,(r/'comfort-action-replay.err').open('w') as err:
    subprocess.run([str(exe),'--headless','--sb','-s',str(r/'comfort-action-'),'-S',','.join(str(p['proofCall']) for p in pairs),str(r/'offline-viewmodel-comfort.trace')],stdout=out,stderr=err,check=True,timeout=300)

# These regions are deliberately explicit; a failure remains visible in the report.
regions={'upperScene':(0,310,892,590),'crosshair':(430,650,460,680),'ammoHealth':(200,980,390,1024)}
scope_calls={11502451,11536591,11570011,11604167,11637951}
rows=[]
board=Image.new('RGB',(6*260,((len(pairs)+5)//6)*232),(22,24,28))
d=ImageDraw.Draw(board)
for n,p in enumerate(pairs):
    old=Image.open(r/f'action-{p["originalCall"]:010d}.png').convert('RGB')
    new=Image.open(r/f'comfort-action-{p["proofCall"]:010d}.png').convert('RGB')
    assert old.size==new.size==(1280,1024)
    diff=ImageChops.difference(old,new)
    checks={key:ImageChops.difference(old.crop(box),new.crop(box)).getbbox() is None for key,box in regions.items()}
    row=dict(p,differenceBounds=diff.getbbox(),protectedRegions=checks)
    if p['originalCall'] in scope_calls:row['scopedWholeFrameIdentical']=diff.getbbox() is None
    rows.append(row)
    new.thumbnail((256,208));x,y=(n%6)*260,(n//6)*232
    board.paste(new,(x,y+22));d.text((x+6,y+5),str(p['originalCall']),fill=(235,237,240))
board.save(r/'comfort-action-contact.png')
report={'sourceAuditPassed':True,'sampleCount':len(rows),'scopedFramesChecked':len(scope_calls),'frames':rows,
        'scope':'Offline static snapshots from one AWM action sequence. No runtime integration, universal classifier, full-animation or enemy acceptance.'}
(r/'comfort-action-pixel-audit.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
failures=[row for row in rows if not all(row['protectedRegions'].values()) or row.get('scopedWholeFrameIdentical') is False]
print(json.dumps({'samples':len(rows),'protectedRegionFailures':len(failures),'failures':failures},indent=2))
assert not failures, 'Pixel differences require investigation; do not mark accepted'
