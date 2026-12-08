"""Build a private, pinned CS-labelled arms/karambit animation resource.

No game access or installation. Input exports and output resource stay private.
Only clay geometry, weights and sampled palettes are included; not final skins.
"""
import argparse
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import re
import struct

CLIPS=('idle','draw','shoot','shoot2','heavy','inspect')
MAX_BYTES=64*1024*1024

def pinned(path,digest):
    path=Path(path)
    if not re.fullmatch('[a-fA-F0-9]{64}',digest) or path.is_symlink() or not path.is_file():
        raise ValueError('Explicit regular source export and SHA-256 required')
    if not 1<=path.stat().st_size<=256*1024*1024:
        raise ValueError('Source export size')
    actual=hashlib.sha256(path.read_bytes()).hexdigest()
    if actual!=digest.lower():
        raise ValueError('Source export hash mismatch')
    return path,actual

def assemble(scenes):
    if not 1<=len(scenes)<=6 or [s['id'] for s in scenes]!=sorted(set(s['id'] for s in scenes)) or scenes[0]['id']!=1:
        raise ValueError('Ordered unique action list with idle required')
    raw=bytearray(32+64*len(scenes));records=[]
    for s in scenes:
        if not 1<=s['id']<=6 or type(s['durationMs']) is not int or not 1<=s['durationMs']<=60000 or not isinstance(s['data'],bytes) or not 96<=len(s['data'])<=MAX_BYTES:
            raise ValueError('Bounded action resource')
        raw.extend(bytes((-len(raw))%16));offset=len(raw);raw.extend(s['data'])
        if len(raw)>MAX_BYTES:raise ValueError('Aggregate action resource capacity')
        digest=hashlib.sha256(s['data']).digest()
        records.append(struct.pack('<IIQII32sQ',s['id'],s['durationMs'],offset,len(s['data']),int(s['id']==1),digest,0))
    struct.pack_into('<IIIIQQ',raw,0,0x31504b43,1,len(scenes),64,len(raw),0)
    for i,r in enumerate(records):raw[32+i*64:96+i*64]=r
    return bytes(raw)

def build(args):
    sources=[pinned(getattr(args,key),getattr(args,key+'_sha256')) for key in ('arms','knife','animations')]
    out=Path(args.output)
    if out.exists() or out.is_symlink():raise ValueError('Fresh private output directory required')
    spec=importlib.util.spec_from_file_location('rig_builder',Path(__file__).with_name('Build-CriesSkinnedDiagnostic.py'))
    b=importlib.util.module_from_spec(spec);spec.loader.exec_module(b)
    models=[b.g.Gltf.read(p) for p,_ in sources];arms,knife,animations=models
    constraints=None;twist_sha=None
    if args.arm_twist:
        path=Path(args.arm_twist)
        if path.is_symlink() or not path.is_file() or path.stat().st_size>16384:raise ValueError('Bounded explicit twist hypothesis')
        value=path.read_bytes();constraints=json.loads(value.decode('utf-8-sig'));twist_sha=hashlib.sha256(value).hexdigest()
    entries=len(b.g.geometry(arms))+len(b.g.geometry(knife))
    if not 2<=entries<=8:raise ValueError('Combined arms and knife required')
    compiled=[];reports=[]
    for ident,name in enumerate(CLIPS,1):
        tracks,duration=b.g.tracks(animations,'knife/'+name)
        if not math.isfinite(duration) or not 0<duration<=9.98:raise ValueError('Bounded positive clip duration')
        frames=math.ceil(duration*60)+1
        if not 2<=frames<=600:raise ValueError('60 Hz frame capacity')
        times=[duration*i/(frames-1) for i in range(frames)]
        sampler=b.arm_twist.Sampler(b.g,arms,tracks,constraints) if constraints is not None else None
        arm_world=[sampler.globals_at(t) if sampler else b.g.globals_at(arms,tracks,t,True) for t in times]
        knife_world=[b.g.globals_at(knife,tracks,t,True) for t in times]
        inverse=b.g.source2_viewmodel_basis_inverse(arms,knife,tracks)
        data,parts=b.encode_scene(arms,[knife],arm_world,[knife_world],[inverse],720,480,70,[(1<<entries)-1]*frames)
        duration_ms=math.ceil(duration*1000)
        compiled.append(dict(id=ident,durationMs=duration_ms,data=data))
        reports.append(dict(id=ident,name=name,durationSeconds=duration,durationMs=duration_ms,frames=frames,loop=ident==1,
                            sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),parts=parts,
                            twist=sampler.report() if sampler else None))
    pack=assemble(compiled)
    out.mkdir(parents=True)
    for s,r in zip(compiled,reports):(out/(r['name']+'.cgs')).write_bytes(s['data'])
    (out/'cs-knife-actions.bin').write_bytes(pack)
    report=dict(schema=1,purpose='Private clay CS-labelled arms/karambit sampled action resource',clips=reports,
                sourceSha256={key:digest for key,(_,digest) in zip(('arms','knife','animations'),sources)},
                armTwistHypothesisSha256=twist_sha,bytes=len(pack),sha256=hashlib.sha256(pack).hexdigest(),
                gameActionSynchronization=False,finalMaterials=False,exactNativeCsIkVerified=False,
                gameFilesChanged=False,runtimeInstalled=False)
    (out/'resource.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    return dict(clips=[dict(name=r['name'],frames=r['frames'],durationMs=r['durationMs']) for r in reports],
                bytes=len(pack),sha256=report['sha256'],gameActionSynchronization=False,runtimeInstalled=False)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('arms','knife','animations'):
        p.add_argument('--'+name,required=True);p.add_argument('--'+name+'-sha256',required=True)
    p.add_argument('--output',required=True);p.add_argument('--arm-twist');args=p.parse_args()
    try:print(json.dumps(build(args)))
    except (ValueError,OSError,struct.error) as e:p.exit(1,'Refused: '+str(e)+'\n')
