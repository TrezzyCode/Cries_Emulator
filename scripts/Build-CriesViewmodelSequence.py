"""Build a disposable offline animation sequence, never a runtime skin pack."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path

spec=importlib.util.spec_from_file_location('builder',Path(__file__).with_name('Build-CriesSkinnedDiagnostic.py'))
b=importlib.util.module_from_spec(spec);spec.loader.exec_module(b)


def bounded_json(path,limit):
    with Path(path).open('rb') as file:data=file.read(limit+1)
    if len(data)>limit:raise ValueError('Diagnostic JSON size budget')
    return json.loads(data)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('arms','animations','timeline','output'):p.add_argument('--'+name,required=True)
    p.add_argument('--weapon',action='append',required=True,help='Explicit id=GLB path, at most four')
    p.add_argument('--arm-twist');p.add_argument('--attachment-basis',choices=('source2-export','direct'),default='source2-export')
    p.add_argument('--width',type=int,default=720);p.add_argument('--height',type=int,default=480);p.add_argument('--fov',type=float,default=70)
    args=p.parse_args()
    try:
        out=Path(args.output)
        if out.exists() or out.is_symlink():raise ValueError('Fresh private output directory required')
        if len(args.weapon)>4:raise ValueError('Diagnostic model budget')
        weapons={}
        for item in args.weapon:
            name,separator,path=item.partition('=')
            if not separator or name in weapons:raise ValueError('Explicit unique weapon id=path required')
            weapons[name]=b.g.Gltf.read(path)
        payload,report=b.compile_sequence(b.g.Gltf.read(args.arms),weapons,b.g.Gltf.read(args.animations),
            bounded_json(args.timeline,65536),args.width,args.height,args.fov,args.attachment_basis,
            bounded_json(args.arm_twist,16384) if args.arm_twist else None)
        report.update(bytes=len(payload),sha256=hashlib.sha256(payload).hexdigest())
        out.mkdir(parents=True);(out/'scene.cgs').write_bytes(payload)
        (out/'scene.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        print(json.dumps(dict(sha256=report['sha256'],frames=report['frames'],runtimeChanged=False)))
    except (ValueError,KeyError,TypeError,OSError) as error:p.exit(1,f'Refused: {error}\n')
