"""Bake an explicit local knife idle pose for a private, static grip trial.

No textures, game assets, animation playback or game file access. The output
is private candidate data and must never enter the public source repository.
"""
import argparse, hashlib, importlib.util, json, math, struct
from pathlib import Path
s=importlib.util.spec_from_file_location('builder',Path(__file__).with_name('Build-CriesSkinnedDiagnostic.py'));b=importlib.util.module_from_spec(s);s.loader.exec_module(b)

def bake(arms,knife,animations,grip):
    if type(grip) is not list or len(grip)!=16 or any(type(v) not in (int,float) or not math.isfinite(v) or abs(v)>1000 for v in grip): raise ValueError('Explicit column-major grip matrix')
    if any(abs(grip[i])>1e-7 for i in (3,7,11)) or grip[15]!=1: raise ValueError('Affine resource grip')
    tracks,duration=b.g.tracks(animations,'knife/idle');basis=b.g.source2_viewmodel_basis_inverse(arms,knife,tracks);world=b.g.globals_at(knife,tracks,0,True)
    parts=b.g.geometry(knife)
    if len(parts)!=1: raise ValueError('Single reviewed rigid knife primitive required')
    part=parts[0]
    if part['weightedBones']!=['weapon_offset']: raise ValueError('Rigid weapon_offset weights required')
    n,indices=len(part['positions']),part['indices']
    if not 1<=n<=16384 or not 3<=len(indices)<=65536 or len(indices)%3: raise ValueError('Rigid knife capacity')
    primitive=knife.doc['meshes'][knife.doc['nodes'][part['node']]['mesh']]['primitives'][part['primitive']]
    normals=knife.accessor(primitive['attributes']['NORMAL'],'VEC3',16384)
    if len(normals)!=n: raise ValueError('Normal correspondence')
    palettes=b.g.skin_matrices(part,world,basis);payload=bytearray();points=[]
    for p,normal,w,j in zip(part['positions'],normals,part['weights'],part['joints']):
        matrix=[[sum(w[k]*palettes[j[k]][r][c] for k in range(4)) for c in range(4)] for r in range(4)]
        q=[sum(matrix[r][c]*(*p,1)[c] for c in range(4)) for r in range(3)]
        vector=[sum(matrix[r][c]*normal[c] for c in range(3)) for r in range(3)];length=math.sqrt(sum(v*v for v in vector))
        if length<1e-8 or any(not math.isfinite(v) or abs(v)>10 for v in q): raise ValueError('Rigid knife coordinate/normal')
        vector=[v/length for v in vector];points.append(q)
        payload.extend(struct.pack('<10f4I',*q,*vector,1,0,0,0,0,0,0,0))
    payload.extend(struct.pack('<'+'I'*len(indices),*indices))
    if len(payload)+128>1048576 or max(indices)>=n: raise ValueError('Rigid blob bounds')
    header=struct.pack('<8I16f',0x314d4b43,1,n,len(indices),len(payload),0,0,0,*grip)+hashlib.sha256(payload).digest()
    return header+payload,dict(vertices=n,indices=len(indices),grip=grip,boundsMin=[min(p[a] for p in points) for a in range(3)],boundsMax=[max(p[a] for p in points) for a in range(3)],sourceHashes=[m.content_sha256 for m in (arms,knife,animations)],staticPose='knife/idle at time 0; SO2 original actions, not CS animation playback',privateCandidateOnly=True,gameFilesChanged=False)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('arms','knife','animations','grip','output'):p.add_argument('--'+name,required=True)
    args=p.parse_args()
    try:
        out=Path(args.output)
        if out.exists() or out.is_symlink(): raise ValueError('Fresh private output required')
        path=Path(args.grip)
        if path.is_symlink() or path.stat().st_size>4096: raise ValueError('Bounded grip JSON')
        grip=json.loads(path.read_text(encoding='utf-8-sig'));models=[b.g.Gltf.read(path) for path in (args.arms,args.knife,args.animations)]
        raw,report=bake(*models,grip);out.mkdir(parents=True);(out/'knife-model.bin').write_bytes(raw)
        report.update(bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest(),runtimeInstalled=False)
        (out/'knife-model.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report))
    except (ValueError,KeyError,TypeError,OSError,struct.error) as error:p.exit(1,f'Refused: {error}\n')
