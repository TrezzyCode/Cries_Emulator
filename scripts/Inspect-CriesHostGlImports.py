"""Read original host PE import routes only; never loads or patches the modules."""
from pathlib import Path
import struct,hashlib,json,datetime

def inspect(path):
    raw=path.read_bytes();pe=struct.unpack_from('<I',raw,0x3c)[0]
    assert raw[:2]==b'MZ' and raw[pe:pe+4]==b'PE\0\0'
    machine,sections,_,_,_,optional_size,_=struct.unpack_from('<HHIIIHH',raw,pe+4)
    optional=pe+24;magic=struct.unpack_from('<H',raw,optional)[0];assert magic in (0x10b,0x20b)
    width=8 if magic==0x20b else 4;directory=optional+(112 if width==8 else 96)
    import_rva=struct.unpack_from('<I',raw,directory+8)[0]
    table=optional+optional_size;segments=[]
    for n in range(sections):
        entry=table+n*40;virtual_size,address,raw_size,pointer=struct.unpack_from('<IIII',raw,entry+8)
        segments.append((address,raw_size,pointer,virtual_size))
    def offset(rva):
        for address,size,pointer,_ in segments:
            if address<=rva<address+size:return pointer+rva-address
        if rva<struct.unpack_from('<I',raw,optional+60)[0]:return rva
        raise ValueError(f'RVA has no raw backing: {rva:x}')
    def string(rva):
        start=offset(rva);end=raw.index(b'\0',start);assert end-start<4096
        return raw[start:end].decode('ascii')
    imports=[];descriptor=offset(import_rva)
    for n in range(4096):
        original,timestamp,forward,name,first=struct.unpack_from('<IIIII',raw,descriptor+n*20)
        if not any((original,timestamp,forward,name,first)):break
        module=string(name);thunk=offset(original or first)
        for index in range(65536):
            value=struct.unpack_from('<Q' if width==8 else '<I',raw,thunk+index*width)[0]
            if not value:break
            symbol=f'ordinal:{value&0xffff}' if value>>(width*8-1) else string(value+2)
            if symbol.startswith(('wgl','gl')) or symbol in ('GetProcAddress','LoadLibraryA','LoadLibraryW','LoadLibraryExA','LoadLibraryExW','SwapBuffers'):
                imports.append({'module':module,'symbol':symbol,'iatRva':hex(first+index*width)})
    cli_rva=struct.unpack_from('<I',raw,directory+14*8)[0]
    cli_flags=struct.unpack_from('<I',raw,offset(cli_rva)+16)[0] if cli_rva else None
    return {'path':str(path),'sha256':hashlib.sha256(raw).hexdigest().upper(),'machine':hex(machine),'peMagic':hex(magic),'cliFlags':hex(cli_flags) if cli_flags is not None else None,'imports':imports}

root=Path(r'D:\Cries.prj');out=root/'inspect'/'gl-producer'/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
out.mkdir(parents=True,exist_ok=True)
paths=[Path(r'C:\Program Files\BlueStacks_bgp64\HD-Player.exe'),Path(r'C:\Program Files\BlueStacks_bgp64\HD-Opengl-Native.dll')]
data={'scope':'Static on-disk import routes; not executed call coverage or loaded-module evidence. No patch.','modules':[inspect(p) for p in paths]}
(out/'host-import-routes.json').write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8')
print(out/'host-import-routes.json')
for row in data['modules']:print(json.dumps({'module':Path(row['path']).name,'imports':row['imports']}))
