"""Compile a private offline GPU diagnostic, not a loadable Cries skin pack.

Explicit GLB inputs only. Pre-samples a selected clip's small bone palettes;
original geometry stays immutable. No emulator/game access or runtime install.
"""
import argparse
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import struct

spec=importlib.util.spec_from_file_location('gltf',Path(__file__).with_name('Inspect-CriesAnimatedGltf.py'))
g=importlib.util.module_from_spec(spec);spec.loader.exec_module(g)
twist_spec=importlib.util.spec_from_file_location('arm_twist',Path(__file__).with_name('Sample-CriesArmTwist.py'))
arm_twist=importlib.util.module_from_spec(twist_spec);twist_spec.loader.exec_module(arm_twist)
sequence_spec=importlib.util.spec_from_file_location('sequence',Path(__file__).with_name('Sample-CriesViewmodelSequence.py'))
sequence=importlib.util.module_from_spec(sequence_spec);sequence_spec.loader.exec_module(sequence)


def column_major(matrix):
    return tuple(matrix[i][j] for j in range(4) for i in range(4))


def projection(width,height,degrees):
    if not 64 <= width <= 1920 or not 64 <= height <= 1080 or not 35 <= degrees <= 120:
        raise ValueError('Diagnostic viewport/lens bounds')
    # Source-derived camera space: +Z forward. glTF image remains +Y up.
    focal=1/math.tan(math.radians(degrees)*.5)
    near,far=.025,20
    return [-focal*height/width,0,0,0, 0,focal,0,0,
            0,0,(far+near)/(far-near),1, 0,0,-2*far*near/(far-near),0]


def encode_scene(arms,weapons,arm_world,weapon_world,inverse_bases,width,height,degrees,visibility=None):
    frames=len(arm_world);version=1 if visibility is None else 2
    if not 2<=frames<=(120 if version==1 else 600):raise ValueError('Diagnostic frame budget')
    anchor=[i for i,n in enumerate(arms.doc['nodes']) if n.get('name')=='wpn']
    if len(anchor)!=1:raise ValueError('Explicit animated arms wpn attachment required')
    entries=[]
    for index,model in enumerate([arms]+weapons):
        entries.extend((model,index,part) for part in g.geometry(model))
    if len(entries)>8:raise ValueError('Diagnostic part budget')
    if visibility is not None and (len(visibility)!=frames or any(type(m) is not int or not 0<=m<(1<<len(entries)) for m in visibility)):
        raise ValueError('Bounded frame visibility masks required')
    payload=bytearray(struct.pack('<8I16f',0x31534743,version,len(entries),frames,width,height,version-1,0,*projection(width,height,degrees)))
    if visibility is not None:payload.extend(struct.pack('<'+'I'*frames,*visibility))
    report=[]
    for index,(owner,asset,part) in enumerate(entries):
        is_weapon=asset>0;vertices,indices=part['positions'],part['indices'];bones=len(part['jointNodes'])
        if len(vertices)>65536 or len(indices)>196608:raise ValueError('Diagnostic draw budget')
        primitive=owner.doc['meshes'][owner.doc['nodes'][part['node']]['mesh']]['primitives'][part['primitive']]
        normal=owner.accessor(primitive['attributes']['NORMAL'],'VEC3',262144)
        if len(normal)!=len(vertices):raise ValueError('Diagnostic normal/primitive correspondence')
        color=0x9ed8f2 if is_weapon else (0x8293a8,0x9caac0,0x71859a)[index%3]
        payload.extend(struct.pack('<4I',len(vertices),len(indices),bones,color))
        for p,n,w,j in zip(vertices,normal,part['weights'],part['joints']):
            g.finite(n,2);payload.extend(struct.pack('<10f4I',*p,*n,*w,*j))
        payload.extend(struct.pack('<'+'I'*len(indices),*indices))
        for frame in range(frames):
            world=weapon_world[asset-1][frame] if is_weapon else arm_world[frame]
            attach=g.pose_math.multiply(arm_world[frame][anchor[0]],inverse_bases[asset-1]) if is_weapon else None
            for matrix in g.skin_matrices(part,world,attach):payload.extend(struct.pack('<16f',*column_major(matrix)))
        if len(payload)>64*1024*1024:raise ValueError('Diagnostic aggregate capacity')
        report.append(dict(part=index+1,weapon=is_weapon,vertices=len(vertices),triangles=len(indices)//3,bones=bones))
    return bytes(payload),report


def compile_scene(arms,weapon,animations,clip,frames,width,height,degrees,attachment_basis='source2-export',arm_constraints=None):
    if not 2 <= frames <= 120:
        raise ValueError('Diagnostic frame budget')
    tracks,duration=g.tracks(animations,clip)
    if attachment_basis not in ('source2-export','direct'):
        raise ValueError('Explicit diagnostic attachment convention required')
    inverse_basis=g.source2_viewmodel_basis_inverse(arms,weapon,tracks) if attachment_basis=='source2-export' else g.IDENTITY
    arm_parts,weapon_parts=g.geometry(arms),g.geometry(weapon)
    if len(arm_parts)+len(weapon_parts)>8:
        raise ValueError('Diagnostic part budget')
    anchor=[i for i,n in enumerate(arms.doc['nodes']) if n.get('name')=='wpn']
    if len(anchor)!=1:
        raise ValueError('Explicit animated arms wpn attachment required')
    times=[duration*i/(frames-1) for i in range(frames)]
    sampler=arm_twist.Sampler(g,arms,tracks,arm_constraints) if arm_constraints is not None else None
    arm_world=[sampler.globals_at(t) if sampler else g.globals_at(arms,tracks,t,True) for t in times]
    weapon_world=[g.globals_at(weapon,tracks,t,True) for t in times]
    payload,report=encode_scene(arms,[weapon],arm_world,[weapon_world],[inverse_basis],width,height,degrees)
    return bytes(payload),dict(schema=1,clip=clip,durationSeconds=duration,frames=frames,parts=report,
                               width=width,height=height,projectionDegrees=degrees,
                               attachmentBasis=attachment_basis,basisInverse=inverse_basis,
                               armTwist=sampler.report() if sampler else None,
                               geometryUpload='Once',perFrameUpload='Bone matrices only',
                               scope='Private diagnostic, sampled clip palettes; no game action synchronization, full IK or final materials',runtimeChanged=False)


def compile_sequence(arms,weapons,animations,plan,width,height,degrees,attachment_basis='source2-export',arm_constraints=None):
    timeline=sequence.Sequence(g,arms,weapons,animations,plan,attachment_basis)
    if arm_constraints is not None:
        for tracks,duration in timeline.library.values():arm_twist.Sampler(g,arms,tracks,arm_constraints)
    arm_world=[];weapon_world=[[] for name in timeline.order];masks=[];samples=[]
    arm_count=len(g.geometry(arms));offset=arm_count;ranges={}
    for name in timeline.order:
        count=len(g.geometry(weapons[name]));ranges[name]=((1<<count)-1)<<offset;offset+=count
    if offset>8:raise ValueError('Diagnostic part budget')
    sampler=None;generation=None;reset_count=0;twist_report=None
    for frame in range(timeline.frames):
        time=frame/timeline.fps;pose=timeline.pose_at(time)
        if pose['weapon'] is None:
            sampler=None;generation=None
            world=g.world_from_pose(arms,pose['arm']);mask=0
        else:
            if arm_constraints is not None and generation!=pose['generation']:
                event=next(s for s in timeline.states if s['generation']==pose['generation'] and s['kind']=='clip')
                sampler=arm_twist.Sampler(g,arms,timeline.library[event['clip']][0],arm_constraints)
                generation=pose['generation'];reset_count+=1
            world=sampler.pose_globals_at(time,pose['arm']) if sampler else g.world_from_pose(arms,pose['arm'])
            if sampler:twist_report=sampler.report()
            mask=((1<<arm_count)-1)|ranges[pose['weapon']]
        arm_world.append(world);masks.append(mask)
        samples.append(dict(time=time,weapon=pose['weapon'],generation=pose['generation'],visibility=mask,originalRequested=pose['originalRequested']))
        for index,name in enumerate(timeline.order):weapon_world[index].append(g.world_from_pose(weapons[name],pose['weapons'][name]))
    payload,parts=encode_scene(arms,[weapons[n] for n in timeline.order],arm_world,weapon_world,[timeline.bases[n] for n in timeline.order],width,height,degrees,masks)
    return payload,dict(schema=2,timeline=timeline.report(),parts=parts,frames=timeline.frames,width=width,height=height,
                        projectionDegrees=degrees,armTwist=twist_report,twistStateResets=reset_count,samples=samples,
                        originalRenderInProbe='No original renderer: original-request samples are blank diagnostic frames',
                        gameActionSynchronization=False,runtimeChanged=False)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('arms','weapon','animations','clip','output'):
        p.add_argument('--'+name,required=True)
    p.add_argument('--frames',type=int,default=32)
    p.add_argument('--width',type=int,default=720)
    p.add_argument('--height',type=int,default=480)
    p.add_argument('--fov',type=float,default=70)
    p.add_argument('--attachment-basis',choices=('source2-export','direct'),default='source2-export')
    p.add_argument('--arm-twist',help='Explicit private model-pinned diagnostic hypothesis JSON, not native CS constraints')
    args=p.parse_args()
    try:
        out=Path(args.output)
        if out.exists() or out.is_symlink():
            raise ValueError('New private output directory required')
        constraints=None
        if args.arm_twist:
            with Path(args.arm_twist).open('rb') as file:
                data=file.read(16*1024+1)
            if len(data)>16*1024:raise ValueError('Arm diagnostic configuration budget')
            constraints=json.loads(data)
        payload,report=compile_scene(g.Gltf.read(args.arms),g.Gltf.read(args.weapon),g.Gltf.read(args.animations),args.clip,args.frames,args.width,args.height,args.fov,args.attachment_basis,constraints)
        report.update(bytes=len(payload),sha256=hashlib.sha256(payload).hexdigest())
        out.mkdir(parents=True)
        (out/'scene.cgs').write_bytes(payload)
        (out/'scene.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        print(json.dumps(report))
    except (ValueError,KeyError,TypeError,OSError,struct.error) as error:
        p.exit(1,f'Refused: {error}\n')
