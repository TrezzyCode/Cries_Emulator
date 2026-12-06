"""Read-only host trace replay; no runtime or game changes."""
from pathlib import Path
import json,re,subprocess
from PIL import Image,ImageDraw

root=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-09')
exe=Path(r'D:\Cries.prj\.tools\apitrace\14.0\apitrace-14.0-win64\bin\glretrace.exe')
swaps=[int(c) for c,t in re.findall(r'(?m)^(\d+) @([0-9a-fA-F]+) wglSwapBuffers', (root/'frames.txt').read_text(encoding='utf-8-sig')) if int(t,16)==2]
assert len(swaps)>3000
selected=sorted(set(swaps[-3000:-20:80]+[swaps[-21]]))
(root/'action-sample-calls.json').write_text(json.dumps({'scope':'Unmodified trace snapshots; action labels require visual review','calls':selected},indent=2),encoding='utf-8')
with (root/'action-replay.out').open('w') as out,(root/'action-replay.err').open('w') as err:
    subprocess.run([str(exe),'--headless','--sb','-s',str(root/'action-'),'-S',','.join(map(str,selected)),str(root/'Bluestacks.trace')],stdout=out,stderr=err,timeout=300,check=True)
files=[root/f'action-{call:010d}.png' for call in selected]
assert all(p.exists() for p in files)
w,h=260,232
board=Image.new('RGB',(w*6,h*((len(files)+5)//6)),(22,24,28))
d=ImageDraw.Draw(board)
for n,p in enumerate(files):
    with Image.open(p) as source:
        source.thumbnail((256,208))
        x,y=(n%6)*w,(n//6)*h
        board.paste(source,(x,y+22))
        d.text((x+6,y+5),str(selected[n]),fill=(235,237,240))
board.save(root/'action-contact.png')
print(json.dumps({'snapshots':len(files),'contact':str(root/'action-contact.png')}))
