"""Feed an EXISTING lifecycle metadata subset to the real native observer.

No GPU replay, new game capture, source/mode permission, or inferred missing
glUseProgram events. This checks lifecycle/capacity compatibility of the subset.
"""
from pathlib import Path
import ctypes as C
import json
import re
import sys

dll, metadata, output = map(Path, sys.argv[1:4])
lib = C.CDLL(str(dll.resolve()))

def bind(name, args, restype=None):
    f = getattr(lib, name)
    f.argtypes, f.restype = args, restype
    return f

ptr, u, q, integer = C.c_void_p, C.c_uint32, C.c_uint64, C.c_int
create = bind('CvObserverCreate', [ptr, C.c_size_t], ptr)
healthy = bind('CvObserverHealthy', [ptr], integer)
reason = bind('CvObserverLossName', [ptr], C.c_char_p)
destroy = bind('CvObserverDestroy', [ptr])
cc = bind('CvContextCreate', [ptr, q, q])
cs = bind('CvContextShare', [ptr, q, q, integer])
cd = bind('CvContextDelete', [ptr, q, integer])
mc = bind('CvMakeCurrent', [ptr, q, q, integer])
sc = bind('CvShaderCreate', [ptr, q, u, u])
sd = bind('CvShaderDelete', [ptr, q, u])
pc = bind('CvProgramCreate', [ptr, q, u])
pd = bind('CvProgramDelete', [ptr, q, u])
pa = bind('CvProgramAttach', [ptr, q, u, u, integer])
observer = create(None, 0)
if not observer:
    raise RuntimeError('Observer allocation failed')
count, first_failure, threads = 0, None, set()
try:
    for line in metadata.read_text(encoding='utf-8-sig').splitlines():
        match = re.match(r'^(\d+) @([0-9a-fA-F]+) (\w+)\((.*)\)(?: = (.*))?$', line)
        if not match:
            continue
        call, thread, name, args, result = match.groups()
        # apitrace prints the thread index in HEX even without a 0x prefix.
        thread = int(thread, 16) + 1

        def value(key):
            found = re.search(r'\b' + key + r' = (NULL|0x[\da-fA-F]+|\d+)', args)
            if not found:
                raise ValueError('Missing parameter: ' + key + ' in ' + line)
            return 0 if found[1] == 'NULL' else int(found[1], 0)

        returned = lambda: int(result, 0) if result and result != 'NULL' else 0
        if name == 'wglCreateContext':
            cc(observer, returned(), 0)
        elif name == 'wglCreateContextAttribsARB':
            cc(observer, returned(), value('hShareContext'))
        elif name == 'wglShareLists':
            cs(observer, value('hglrc1'), value('hglrc2'), result == 'TRUE')
        elif name == 'wglDeleteContext':
            cd(observer, value('hglrc'), result == 'TRUE')
        elif name == 'wglMakeCurrent':
            mc(observer, thread, value('hglrc'), result == 'TRUE')
            threads.add(thread)
        elif name == 'glCreateShader':
            sc(observer, thread, returned(), 0x8b31 if 'GL_VERTEX_SHADER' in args else 0x8b30)
        elif name == 'glDeleteShader':
            sd(observer, thread, value('shader'))
        elif name == 'glCreateProgram':
            pc(observer, thread, returned())
        elif name == 'glDeleteProgram':
            pd(observer, thread, value('program'))
        elif name in ('glAttachShader', 'glDetachShader'):
            pa(observer, thread, value('program'), value('shader'), name == 'glAttachShader')
        else:
            continue
        count += 1
        if not healthy(observer):
            first_failure = dict(call=int(call), thread=thread, event=line,
                                 reason=reason(observer).decode())
            break
finally:
    destroy(observer)
report = dict(scope='Existing lifecycle subset only; no GPU/new capture/actual preview replay',
              metadata=str(metadata.resolve()), eventsFed=count,
              observedThreadIds=len(threads), firstFailure=first_failure)
output.write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps(report))
