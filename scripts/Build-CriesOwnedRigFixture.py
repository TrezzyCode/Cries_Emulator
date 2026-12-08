"""Authored triangle action resource for owned renderer tests, without assets."""
import argparse,hashlib,importlib.util,json,struct
from pathlib import Path

def build():
    identity=[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]
    raw=bytearray(struct.pack('<8I16f',0x31534743,1,4,2,64,64,0,0,*identity))
    for part in range(4):
        raw.extend(struct.pack('<4I',3,3,1,0x77aacc+part))
        for pos in ((-.3,-.3,1),(.3,-.3,1),(0,.3,1)):
            raw.extend(struct.pack('<10f4I',*pos,0,0,1,1,0,0,0,0,0,0,0))
        raw.extend(struct.pack('<3I',0,1,2))
        raw.extend(struct.pack('<32f',*(identity+identity)))
    spec=importlib.util.spec_from_file_location('pack_builder',Path(__file__).with_name('Build-CriesKnifeActionPack.py'))
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    return module.assemble([dict(id=i,durationMs=1000,data=bytes(raw)) for i in range(1,7)])

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);args=p.parse_args()
    out=Path(args.output)
    if out.exists() or out.is_symlink():p.exit(1,'Fresh fixture file required\n')
    raw=build();out.write_bytes(raw)
    print(json.dumps(dict(sha256=hashlib.sha256(raw).hexdigest(),bytes=len(raw),authored=True,externalAssets=False)))
