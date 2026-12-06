"""Modify TWO shader definitions in a COPY of a captured host trace, offline only.

This is a manually verified single-frame visual experiment, not a runtime
classifier, not a product UI, and not a game file/memory patch.
"""
from pathlib import Path
import hashlib,json,subprocess

root=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-09')
exe=Path(r'D:\Cries.prj\.tools\apitrace\14.0\apitrace-14.0-win64\bin\apitrace.exe')
source=root/'Bluestacks.trace'
output=root/'offline-viewmodel-comfort.trace'
assert source.is_file() and not output.exists()
calls=[5006078,5006247]
replacement='    gl_Position.xy = 0.95 * gl_Position.xy + vec2(0.02, -0.10) * gl_Position.w;\n    return;'
args=[str(exe),'sed','--calls='+','.join(map(str,calls)),'-o',str(output)]
changes=[]
for program,call in zip((143,144),calls):
    before=root/f'program-{program}-source-{call}.glsl'
    original=before.read_text(encoding='utf-8')
    assert original.count('    return;')==1
    assert original.count('void main()')==1
    assert original.count('gl_Position =')==1
    modified=original.replace('    return;',replacement)
    after=root/f'comfort-program-{program}-proof.glsl'
    after.write_text(modified,encoding='utf-8')
    args+=['-e',f's|@file({before})|@file({after})|']
    changes.append({'call':call,'programEvidenceId':program,'originalSha256':hashlib.sha256(original.encode()).hexdigest(),'modifiedSha256':hashlib.sha256(modified.encode()).hexdigest()})
args+=[str(source)]
(root/'comfort-proof-plan.json').write_text(json.dumps({'scope':'Offline captured-host trace COPY only. Never deploy as a runtime selector.','changes':changes,'clipScale':0.95,'clipOffset':[0.02,-0.10],'sourceBytes':source.stat().st_size},indent=2),encoding='utf-8')
with (root/'comfort-sed.out').open('w') as out,(root/'comfort-sed.err').open('w') as err:
    subprocess.run(args,check=True,timeout=240,stdout=out,stderr=err)
print('Offline proof trace written; shader replacement and visual isolation still require verification.')

