"""Offline, frame-local shader provenance. IDs are evidence, never runtime selectors."""
import hashlib
import json
from pathlib import Path
import re

ROOT=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-09')
text=(ROOT/'shader-links.txt').read_text(encoding='utf-8-sig')
headers=list(re.finditer(r'(?m)^(\d+) @([0-9a-fA-F]+) (\w+)\(',text))
sources={};attached={};linked={}
for i,h in enumerate(headers):
    call,thread,fn=int(h[1]),int(h[2],16),h[3]
    record=text[h.start():headers[i+1].start() if i+1<len(headers) else len(text)]
    if thread!=0x18 or call>=12461524:continue
    if fn=='glShaderSource':
        shader=int(re.search(r'shader = (\d+)',record)[1])
        source=re.search(r'string = &"(.*)", length = ',record,re.S)[1]
        sources[shader]={'call':call,'source':source,'sha256':hashlib.sha256(source.encode()).hexdigest()}
    elif fn=='glCreateProgram':
        program=int(re.search(r'= (\d+)',record)[1]);attached[program]=[]
    elif fn=='glAttachShader':
        program,shader=map(int,re.search(r'program = (\d+), shader = (\d+)',record).groups())
        attached[program].append(shader)
    elif fn=='glLinkProgram':
        program=int(re.search(r'program = (\d+)',record)[1])
        linked[program]={'linkCall':call,'shaders':[dict(sources[s],shaderId=s) for s in attached[program]]}

result={}
for program in (120,126,143,144,145):
    info=linked[program]
    output=[]
    for shader in info['shaders']:
        filename=f'program-{program}-source-{shader["call"]}.glsl'
        (ROOT/filename).write_text(shader['source'],encoding='utf-8')
        output.append({k:v for k,v in shader.items() if k!='source'}|{'file':filename})
    result[program]={'linkCall':info['linkCall'],'shaders':output}
(ROOT/'frame-local-shader-provenance.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
print(json.dumps(result,indent=2))

