"""Reject eager or delay-loaded graphics imports in an authored PE64 renderer."""
import argparse, json, struct
from pathlib import Path

def imports(path):
    raw=Path(path).read_bytes()
    if not 128<=len(raw)<=64*1024*1024: raise ValueError('PE byte budget')
    pe=struct.unpack_from('<I',raw,60)[0]
    if raw[:2]!=b'MZ' or raw[pe:pe+4]!=b'PE\0\0': raise ValueError('PE signature')
    machine,sections=struct.unpack_from('<HH',raw,pe+4)
    optional=pe+24;optional_size=struct.unpack_from('<H',raw,pe+20)[0]
    if machine!=0x8664 or not 1<=sections<=96 or optional_size<224 or struct.unpack_from('<H',raw,optional)[0]!=0x20b: raise ValueError('PE64 layout')
    table=optional+optional_size;segments=[]
    for i in range(sections):
        _,address,size,offset=struct.unpack_from('<IIII',raw,table+i*40+8)
        if offset+size>len(raw): raise ValueError('PE raw section bounds')
        segments.append((address,size,offset))
    def at(rva,size):
        for address,length,offset in segments:
            if address<=rva and rva+size<=address+length: return offset+rva-address
        raise ValueError('Unbacked PE RVA')
    rva,size=struct.unpack_from('<II',raw,optional+120)
    delay,delay_size=struct.unpack_from('<II',raw,optional+112+13*8)
    if delay or delay_size: raise ValueError('Delay imports are not admitted')
    result=[]
    if not rva and not size: return result
    if not rva or not 20<=size<=65536: raise ValueError('Import directory bounds')
    start=at(rva,size)
    for i in range(size//20):
        entry=struct.unpack_from('<IIIII',raw,start+i*20)
        if not any(entry): return result
        pos=at(entry[3],1);end=raw.find(b'\0',pos,min(pos+257,len(raw)))
        if end<0: raise ValueError('Import module name')
        name=raw[pos:end].decode('ascii').lower()
        if '/' in name or '\\' in name: raise ValueError('Import module path')
        result.append(name)
    raise ValueError('Unterminated import directory')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('file');args=p.parse_args()
    try:
        modules=imports(args.file)
        if any('opengl' in s or s.startswith(('vulkan','d3d','dxgi')) for s in modules): raise ValueError('Eager graphics import')
        print(json.dumps(dict(noGraphicsImports=True,modules=modules,runtimeInstalled=False)))
    except (ValueError,OSError,UnicodeError,struct.error) as error: p.exit(1,f'Refused: {error}\n')
