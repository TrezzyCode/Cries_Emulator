"""Owned timeline/pose fixtures. Optional GPU mask test runs only explicitly."""
import argparse
import copy
import importlib.util
import json
import math
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

def load(name,file):
    spec=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file));module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);return module

b=load('sequence_builder','Build-CriesSkinnedDiagnostic.py');f=load('sequence_fixtures','Test-CriesArmTwist.py')


def fixture():
    source,_,config=f.fixture();doc=copy.deepcopy(source.doc);data=bytearray(source.data)
    def add(values,shape,components):
        offset=len(data);data.extend(struct.pack('<'+'f'*len(values),*values))
        doc['bufferViews'].append(dict(buffer=0,byteOffset=offset,byteLength=len(data)-offset))
        doc['accessors'].append(dict(bufferView=len(doc['bufferViews'])-1,componentType=5126,count=len(values)//components,type=shape))
        return len(doc['accessors'])-1
    doc['animations']=[]
    for name,start,end,angle_start,angle_end in [('a',0,1,0,120),('b',2,3,-60,60),('c',-1,0,90,0),('idle',.2,.2,0,0)]:
        p=add([start,0,0,end,0,0],'VEC3',3)
        r=add([x for a in (angle_start,angle_end) for x in (math.sin(math.radians(a)*.5),0,0,math.cos(math.radians(a)*.5))],'VEC4',4)
        time=6 if name!='idle' else add([0],'SCALAR',1)
        if name=='idle':
            p=add([start,0,0],'VEC3',3);r=add([0,0,0,1],'VEC4',4)
        doc['animations'].append(dict(name='owned/'+name,samplers=[dict(input=time,output=p),dict(input=time,output=r)],
            channels=[dict(sampler=0,target=dict(node=0,path='translation')),dict(sampler=1,target=dict(node=3,path='rotation'))]))
    doc['buffers'][0]['byteLength']=len(data)
    arms=b.g.Gltf(f.fixtures.glb(doc,bytes(data)));other_doc=copy.deepcopy(doc);other_doc['extras']={'owned':'second model'}
    other=b.g.Gltf(f.fixtures.glb(other_doc,bytes(data)));weapons={'a':arms,'b':other}
    config['modelSha256']=arms.content_sha256
    plan=dict(schema=1,mode='offline-authored-timeline',armsSha256=arms.content_sha256,animationsSha256=arms.content_sha256,
        weapons={name:dict(modelSha256=model.content_sha256,clips=['owned/'+n for n in ('a','b','c','idle')]) for name,model in weapons.items()},
        fps=60,frames=61,events=[event(0,'a','owned/a')])
    return arms,weapons,arms,plan,config


def event(at,weapon,clip,blend=0,loop=False):return dict(at=at,kind='clip',weapon=weapon,clip=clip,blend=blend,loop=loop)


class SequenceTests(unittest.TestCase):
    def test_interrupt_uses_current_blended_pose_not_old_clip(self):
        arms,weapons,animations,plan,config=fixture()
        plan['events'] += [event(.25,'a','owned/b',.2),event(.35,'a','owned/c',.2)]
        sequence=b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')
        at=sequence.pose_at(.35)['arm']
        self.assertAlmostEqual(at[0]['translation'][0],1.175)
        world=b.g.world_from_pose(arms,at)
        self.assertAlmostEqual(world[3][1][1],math.cos(math.radians(-9)),places=6)
        self.assertAlmostEqual(world[3][2][1],math.sin(math.radians(-9)),places=6)
        for point in (.25,.35):
            before=sequence.pose_at(point-1e-9)['arm'];after=sequence.pose_at(point)['arm']
            self.assertLess(math.dist(before[0]['translation'],after[0]['translation']),1e-7)
            self.assertGreater(abs(sum(x*y for x,y in zip(before[3]['rotation'],after[3]['rotation']))),1-1e-7)
        # A caller cannot mutate stored outgoing snapshots through a returned pose.
        at[0]['translation']=(999,0,0)
        self.assertAlmostEqual(sequence.pose_at(.35)['arm'][0]['translation'][0],1.175)

    def test_blend_preserves_rigid_rotation_instead_of_lerping_matrices(self):
        start=[dict(translation=(0,0,0),rotation=(0,0,0,1),scale=(1,1,1))]
        end=[dict(translation=(2,0,0),rotation=(0,0,1,0),scale=(1,1,1))]
        result=b.sequence.blend_pose(b.g,start,end,.5)[0]
        self.assertAlmostEqual(sum(x*x for x in result['rotation']),1)
        self.assertAlmostEqual(result['rotation'][2],math.sqrt(.5))
        self.assertEqual(result['translation'],(1,0,0));self.assertEqual(start[0]['translation'],(0,0,0))
        with self.assertRaises(ValueError):b.sequence.blend_pose(b.g,[dict(matrix=b.g.IDENTITY)],end,.5)

    def test_original_handoff_resets_weapon_pose_and_twist_state(self):
        arms,weapons,animations,plan,config=fixture()
        plan['events'] += [dict(at=.2,kind='original'),event(.3,'b','owned/b'),dict(at=.5,kind='original'),event(.6,'a','owned/a')]
        raw,report=b.compile_sequence(arms,weapons,animations,plan,720,480,70,'direct',config)
        self.assertEqual(struct.unpack_from('<8I',raw),(0x31534743,2,3,61,720,480,1,0))
        masks=struct.unpack_from('<61I',raw,96)
        self.assertEqual((masks[0],masks[12],masks[18],masks[30],masks[36]),(3,0,5,0,3))
        palette=96+61*4+16+3*56+3*4
        self.assertEqual(raw[palette:palette+192],raw[palette+36*192:palette+37*192])
        self.assertEqual(report['twistStateResets'],3)
        self.assertTrue(report['samples'][12]['originalRequested'])
        self.assertFalse(report['gameActionSynchronization']);self.assertFalse(report['runtimeChanged'])

    def test_model_cut_and_unknown_original_pose_cannot_blend(self):
        for second in (event(.2,'b','owned/b'),dict(at=.2,kind='original',blend=.1)):
            arms,weapons,animations,plan,config=fixture();plan['events'].append(second)
            with self.assertRaises(ValueError):b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')
        arms,weapons,animations,plan,config=fixture();plan['events']=[dict(at=0,kind='original'),event(.2,'a','owned/a',.1)]
        with self.assertRaises(ValueError):b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')

    def test_static_idle_and_completed_clip_hold_without_modulo_zero(self):
        arms,weapons,animations,plan,config=fixture();plan['events']=[event(0,'a','owned/idle',loop=True)]
        sequence=b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')
        self.assertEqual(sequence.pose_at(0)['arm'],sequence.pose_at(.9)['arm'])
        plan['frames']=121;plan['events']=[event(0,'a','owned/a')]
        sequence=b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')
        self.assertEqual(sequence.pose_at(1)['arm'],sequence.pose_at(2)['arm'])
        plan['events'][0]['loop']=True
        with self.assertRaisesRegex(ValueError,'Loop endpoint'):b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')

    def test_bounds_pins_and_event_admission(self):
        changes=[lambda p:p.update(frames=601),lambda p:p.update(fps=True),lambda p:p.update(fps=0),
                 lambda p:p.update(armsSha256='0'*64),lambda p:p.update(animationsSha256='0'*64),
                 lambda p:p.update(mode='live-keyboard'),lambda p:p.update(extra=True),
                 lambda p:p.update(events=[]),lambda p:p.update(events=p['events']*33),
                 lambda p:p['events'][0].update(at=.1),lambda p:p['events'][0].update(at=float('nan')),
                 lambda p:p['events'][0].update(at=10**1000),
                 lambda p:p['events'][0].update(clip='unknown'),lambda p:p['events'][0].update(blend=.6),
                 lambda p:p['events'][0].update(loop=1),lambda p:p['weapons']['a'].update(modelSha256='0'*64),
                 lambda p:p['events'].append(event(0,'a','owned/a'))]
        for change in changes:
            arms,weapons,animations,plan,config=fixture();change(plan)
            with self.assertRaises(ValueError):b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')
        arms,weapons,animations,plan,config=fixture();sequence=b.sequence.Sequence(b.g,arms,weapons,animations,plan,'direct')
        for time in (-1,float('nan'),float('inf'),True,1.1):
            with self.assertRaises(ValueError):sequence.pose_at(time)
        with self.assertRaises(ValueError):b.sequence.Sequence(b.g,arms,weapons,animations,plan)

    def test_bounded_cli_and_model_registry(self):
        arms,weapons,animations,plan,config=fixture()
        with tempfile.TemporaryDirectory(prefix='cries-owned-sequence-') as temporary:
            root=Path(temporary)
            for name,model in [('arms',arms),('other',weapons['b'])]:
                (root/(name+'.glb')).write_bytes(f.fixtures.glb(model.doc,model.data))
            timeline=root/'timeline.json';timeline.write_text(json.dumps(plan));twist=root/'twist.json';twist.write_text(json.dumps(config))
            args=[sys.executable,str(Path(__file__).with_name('Build-CriesViewmodelSequence.py')),
                '--arms',str(root/'arms.glb'),'--animations',str(root/'arms.glb'),
                '--weapon','a='+str(root/'arms.glb'),'--weapon','b='+str(root/'other.glb'),
                '--timeline',str(timeline),'--arm-twist',str(twist),'--attachment-basis','direct']
            result=subprocess.run(args+['--output',str(root/'accepted')],capture_output=True,text=True)
            self.assertEqual(result.returncode,0,result.stderr)
            report=json.loads((root/'accepted/scene.json').read_text())
            self.assertFalse(report['gameActionSynchronization']);self.assertEqual(report['frames'],61)
            result=subprocess.run(args+['--weapon','a='+str(root/'arms.glb'),'--output',str(root/'duplicate')],capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0);self.assertFalse((root/'duplicate').exists())
            timeline.write_bytes(b' '*65537)
            result=subprocess.run(args+['--output',str(root/'oversized')],capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0);self.assertIn('JSON size budget',result.stderr)
            self.assertFalse((root/'oversized').exists())


def gpu_fixture(executable,output):
    out=Path(output);out.mkdir(exist_ok=False)
    projection=b.column_major(b.g.IDENTITY);masks=[1,2,3,0]
    raw=bytearray(struct.pack('<8I16f',0x31534743,2,2,4,128,64,1,0,*projection)+struct.pack('<4I',*masks))
    for x,color in ((-.5,0xff5050),(.5,0x50ff50)):
        raw.extend(struct.pack('<4I',3,3,1,color))
        for px,py in ((x-.35,-.5),(x+.35,-.5),(x,.5)):
            raw.extend(struct.pack('<10f4I',px,py,0,0,0,1,1,0,0,0,0,0,0,0))
        raw.extend(struct.pack('<3I',0,1,2));raw.extend(struct.pack('<16f',*projection)*4)
    def run(name,data,success):
        folder=out/name;folder.mkdir();source=folder/'owned.cgs';source.write_bytes(data)
        result=subprocess.run([executable,str(source),str(folder)],capture_output=True,text=True)
        (folder/'stdout.txt').write_text(result.stdout);(folder/'stderr.txt').write_text(result.stderr)
        if (result.returncode==0)!=success:raise ValueError('GPU scene acceptance mismatch: '+name+' '+result.stderr)
        return folder
    valid=run('visible',raw,True);background=bytes((16,21,28,255));counts=[]
    for frame in range(4):
        data=(valid/f'frame-{frame:03}.rgba').read_bytes();halves=[0,0]
        for y in range(64):
            for x in range(128):
                if data[(y*128+x)*4:(y*128+x+1)*4]!=background:halves[x//64]+=1
        counts.append(halves)
    if not (counts[0][0]>50 and counts[0][1]==0 and counts[1][0]==0 and counts[1][1]>50
            and min(counts[2])>50 and counts[3]==[0,0]):raise ValueError('GPU visibility pixels disagree')
    legacy=bytearray(raw[:96]+raw[112:]);struct.pack_into('<I',legacy,4,1);struct.pack_into('<I',legacy,24,0)
    old=run('legacy',legacy,True)
    if (old/'frame-000.rgba').read_bytes()!=(valid/'frame-002.rgba').read_bytes():raise ValueError('Legacy scene changed')
    for name,offset,value in [('mask',96,4),('version',4,3),('flags',24,0)]:
        bad=bytearray(raw);struct.pack_into('<I',bad,offset,value);run(name,bad,False)
    run('truncated-mask',raw[:100],False)
    report=dict(ownedGpuVisibilityPixels=True,legacyExactlyEqual=True,invalidScenesRefused=4,counts=counts,gameRuntimeChanged=False)
    (out/'verification.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report))


if __name__=='__main__':
    if '--gpu-probe' in sys.argv:
        parser=argparse.ArgumentParser();parser.add_argument('--gpu-probe',required=True);parser.add_argument('--output',required=True)
        args=parser.parse_args();gpu_fixture(args.gpu_probe,args.output)
    else:unittest.main()
