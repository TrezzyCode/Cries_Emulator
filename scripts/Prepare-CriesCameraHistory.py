"""Extract existing host trace uniform/state history; never start a capture."""
from pathlib import Path
import subprocess,sys
tag=sys.argv[1]
base=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203')
assert tag in ('host-04','host-06','host-09')
root=base/tag
out=root if tag=='host-09' else root/'identity-audit'
exe=Path(r'D:\Cries.prj\.tools\apitrace\14.0\apitrace-14.0-win64\bin\apitrace.exe')
if tag=='host-09':
    filename='render-state-history.txt'
    functions='BindFramebuffer|BindFramebufferEXT|Viewport|Enable|Disable|DepthFunc|DepthMask|ColorMask'
else:
    filename='uniform-events.txt'
    functions='GetUniformLocation|UseProgram|Uniform4fv|Uniform4f|UniformMatrix4fv|ProgramUniform4fv|ProgramUniformMatrix4fv|BindFramebuffer|BindFramebufferEXT|Viewport|Enable|Disable|DepthFunc|DepthMask|ColorMask'
with (out/filename).open('wb') as stdout,(out/(filename+'.err')).open('wb') as stderr:
    subprocess.run([str(exe),'dump','--color=never','--thread-ids=true','--grep=^gl('+functions+')$',str(root/'Bluestacks.trace')],stdout=stdout,stderr=stderr,timeout=240,check=True)
if tag!='host-09':(out/'uniform-locations.txt').write_text('',encoding='utf-8')
print(tag,filename,(out/filename).stat().st_size)
