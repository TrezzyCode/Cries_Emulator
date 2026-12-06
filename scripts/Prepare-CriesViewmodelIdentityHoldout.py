"""Extract metadata and one verified full frame from an existing trace, offline."""
from pathlib import Path
import json,re,subprocess,sys

base=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203')
tag=sys.argv[1]
if tag=='host-09':
    root=base/tag
    frames=[int(c) for c in re.findall(r'(?m)^(\d+) @2 wglSwapBuffers',(root/'frames.txt').read_text(encoding='utf-8-sig'))]
    chosen=json.loads((root/'action-sample-calls.json').read_text())['calls']
    windows=[{'start':frames[frames.index(c)-1]+1,'end':c,'sample':'action' if c in chosen else 'early_control_unlabelled'} for c in sorted(set(chosen+[frames[100],frames[2000]]))]
else:
    start,end={'host-04':(23833426,23834995),'host-06':(14175389,14176179)}[tag]
    windows=[{'start':start,'end':end,'sample':'previously_reviewed_holdout'}]
source=base/tag/'Bluestacks.trace'
out=base/tag/('identity-audit-rebuild' if tag=='host-09' else 'identity-audit')
out.mkdir(exist_ok=True)
x=Path(r'D:\Cries.prj\.tools\apitrace\14.0\apitrace-14.0-win64\bin\apitrace.exe')
pattern='^(wgl(CreateContext|CreateContextAttribsARB|MakeCurrent|MakeContextCurrentARB|DeleteContext|ShareLists)|gl(CreateShader|DeleteShader|ShaderSource|CompileShader|GetShaderiv|ShaderBinary|SpecializeShader|SpecializeShaderARB|CreateProgram|DeleteProgram|AttachShader|DetachShader|LinkProgram|GetProgramiv|ProgramBinary|ProgramBinaryOES|CreateShaderProgramv))$'
selection=','.join(str(w['start'])+'-'+str(w['end']) for w in windows)
for name,selector in [('identity-lifecycle.txt','--grep='+pattern),('selected-frames.txt','--calls='+selection)]:
    with (out/name).open('w',encoding='utf-8') as stdout,(out/(name+'.err')).open('w') as stderr:
        subprocess.run([str(x),'dump','--color=never','--thread-ids=true',selector,str(source)],stdout=stdout,stderr=stderr,check=True,timeout=240)
for name in ['link-status.txt','additional-identity-events.txt','compile-lifecycle.txt']:(out/name).write_text('',encoding='utf-8')
(out/'selected-frame-ranges.json').write_text(json.dumps(windows),encoding='utf-8')
(out/'role-fingerprints.json').write_bytes((base/'host-09'/'role-fingerprints.json').read_bytes())
print('Prepared existing trace holdout:',tag)
