"""Private OFFLINE knife pose/FOV trial, never an installable skin pack.

Explicit local source exports only. Uses the existing dedicated-context clay
renderer format. No game access, native animation detection or host admission.
"""
import argparse
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import re
import struct

s=importlib.util.spec_from_file_location('knife_builder',Path(__file__).with_name('Build-CriesSkinnedDiagnostic.py'))
b=importlib.util.module_from_spec(s);s.loader.exec_module(b)
CLIPS={'knife/idle','knife/draw','knife/shoot','knife/shoot2','knife/heavy','knife/inspect'}


def view_projection(width,height,view):
    if (type(view) is not dict or set(view)!={'id','fov','x','y','z','left'}
            or type(view['id']) is not str or not re.fullmatch('[a-z][a-z0-9-]{0,31}',view['id'])
            or type(view['left']) is not bool):raise ValueError('Explicit bounded diagnostic view required')
    for key,lo,hi in [('fov',35,120),('x',-1,1),('y',-1,1),('z',-1,1)]:
        value=view[key]
        if type(value) not in (float,int) or not math.isfinite(value) or not lo<=value<=hi:raise ValueError('Diagnostic view bounds')
    projection=b.projection(width,height,view['fov'])
    # Mirror the existing NDC X/Y semantics in this explicit +Z diagnostic
    # camera. Z uses THIS probe's .025 near plane, not an inferred SO2 unit.
    dz=view['z']*.25
    projection[14]-=projection[10]*dz;projection[15]-=dz
    for col in range(4):
        projection[4*col]+=view['x']*projection[4*col+3]
        if view['left']:projection[4*col]=-projection[4*col]
        projection[4*col+1]+=view['y']*projection[4*col+3]
    return projection


def compile_trial(arms,knife,animations,clip,frames,width,height,view,constraints=None):
    if clip not in CLIPS:raise ValueError('Explicit knife candidate clip required')
    projection=view_projection(width,height,view)
    raw,report=b.compile_scene(arms,knife,animations,clip,frames,width,height,70,'source2-export',constraints)
    changed=bytearray(raw);changed[32:96]=struct.pack('<16f',*projection)
    if raw[:32]!=changed[:32] or raw[96:]!=changed[96:]:raise ValueError('Unexpected geometry/palette edit')
    report.update(view=view,projectionDegrees=view['fov'],projectionConvention='Private +Z diagnostic, negative export X; Z near=.025',
                  geometryAndPalettesUnchanged=True,finalMaterials=False,gameActionSynchronization=False,
                  gameRuntimeChanged=False,installable=False,sha256=hashlib.sha256(changed).hexdigest())
    return bytes(changed),report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('arms','knife','animations','views','output'):p.add_argument('--'+name,required=True)
    p.add_argument('--clip',choices=sorted(CLIPS),action='append');p.add_argument('--frames',type=int,default=24)
    p.add_argument('--width',type=int,default=720);p.add_argument('--height',type=int,default=480);p.add_argument('--arm-twist');args=p.parse_args()
    try:
        out=Path(args.output)
        if out.exists() or out.is_symlink():raise ValueError('Fresh private output directory required')
        views_path=Path(args.views)
        if views_path.is_symlink() or views_path.stat().st_size>16384:raise ValueError('Bounded explicit view JSON required')
        views=json.loads(views_path.read_text(encoding='utf-8-sig'))
        if type(views) is not list or not 1<=len(views)<=4:raise ValueError('At most four diagnostic views')
        ids=[]
        for view in views:view_projection(args.width,args.height,view);ids.append(view['id'])
        if len(set(ids))!=len(ids):raise ValueError('Unique diagnostic view IDs required')
        clips=args.clip or ['knife/idle','knife/inspect']
        if len(clips)>6 or len(set(clips))!=len(clips):raise ValueError('Unique bounded clip list required')
        constraints=None
        if args.arm_twist:
            path=Path(args.arm_twist)
            if path.is_symlink() or path.stat().st_size>16384:raise ValueError('Bounded arm hypothesis required')
            constraints=json.loads(path.read_text(encoding='utf-8-sig'))
        models=[b.g.Gltf.read(path) for path in (args.arms,args.knife,args.animations)]
        compiled=[];total_bytes=0
        for clip in clips:
            for view in views:
                raw,report=compile_trial(*models,clip,args.frames,args.width,args.height,view,constraints)
                total_bytes+=len(raw)
                if total_bytes>256*1024*1024:raise ValueError('Aggregate private diagnostic budget')
                compiled.append((clip.replace('/','-')+'-'+view['id'],raw,report))
        out.mkdir(parents=True)
        records=[]
        for name,raw,report in compiled:
            folder=out/name;folder.mkdir();(folder/'scene.cgs').write_bytes(raw)
            (folder/'scene.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
            records.append(dict(id=name,sha256=report['sha256'],bytes=len(raw),view=report['view']))
        summary=dict(schema=1,scope='Offline clay knife/FOV trial only',resourceSha256=[m.content_sha256 for m in models],scenes=records,
                     finalMaterials=False,gameActionSynchronization=False,installable=False,gameRuntimeChanged=False)
        (out/'trial.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8')
        print(json.dumps(summary))
    except (ValueError,KeyError,TypeError,OSError,struct.error) as error:p.exit(1,f'Refused: {error}\n')
