"""Owned arm/bind/rotation fixtures; no downloaded model or native constraints."""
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
    spec=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file))
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);return module

b=load('builder_twist','Build-CriesSkinnedDiagnostic.py')
fixtures=load('fixtures_twist','Test-CriesAnimatedGltf.py')


def fixture(angles=(0,180),rotation_axis=(1,0,0)):
    binary=bytearray();views=[];accessors=[]
    def add(values,fmt,shape,components):
        while len(binary)%4:binary.append(0)
        start=len(binary);binary.extend(struct.pack('<'+fmt*len(values),*values))
        views.append(dict(buffer=0,byteOffset=start,byteLength=len(binary)-start))
        accessors.append(dict(bufferView=len(views)-1,componentType={'f':5126,'H':5123}[fmt],count=len(values)//components,type=shape))
        return len(accessors)-1
    p=add([0,0,0,1,0,0,0,1,0],'f','VEC3',3)
    js=add([1,0,0,0]*3,'H','VEC4',4)
    ws=add([1,0,0,0]*3,'f','VEC4',4)
    ix=add([0,1,2],'H','SCALAR',1)
    normals=add([0,0,1]*3,'f','VEC3',3)
    inverse=[]
    for position in (0,-.4,-1):
        m=copy.deepcopy(b.g.IDENTITY);m[0][3]=position;inverse.extend(b.column_major(m))
    ib=add(inverse,'f','MAT4',16)
    times=add(list(range(len(angles))),'f','SCALAR',1)
    translations=add([v for i in range(len(angles)) for v in (i,0,0)],'f','VEC3',3)
    quaternions=[]
    for degrees in angles:
        radians=math.radians(degrees)*.5
        quaternions.extend([x*math.sin(radians) for x in rotation_axis]+[math.cos(radians)])
    rotations=add(quaternions,'f','VEC4',4)
    j=dict(asset=dict(version='2.0'),buffers=[dict(byteLength=len(binary))],bufferViews=views,accessors=accessors,
        nodes=[dict(name='wpn',children=[2,3]),dict(name='mesh',mesh=0,skin=0),
               dict(name='twist',translation=[.4,.05,0],rotation=[0,0,math.sin(.2),math.cos(.2)]),
               dict(name='hand',translation=[1,0,0])],
        skins=[dict(joints=[0,2,3],inverseBindMatrices=ib)],
        meshes=[dict(primitives=[dict(attributes=dict(POSITION=p,NORMAL=normals,JOINTS_0=js,WEIGHTS_0=ws),indices=ix)])],
        animations=[dict(name='owned/twist',samplers=[dict(input=times,output=translations),dict(input=times,output=rotations)],
            channels=[dict(sampler=0,target=dict(node=0,path='translation')),dict(sampler=1,target=dict(node=3,path='rotation'))])])
    model=b.g.Gltf(fixtures.glb(j,bytes(binary)))
    config=dict(schema=1,mode='inferred-forearm-diagnostic',modelSha256=model.content_sha256,
                constraints=[dict(bone='twist',target='hand',axis=[1,0,0],weight=.5)])
    return model,b.g.tracks(model,'owned/twist')[0],config


class ArmTwistTests(unittest.TestCase):
    def test_bind_reconciliation_and_weighted_rotation(self):
        model,tracks,config=fixture();original=copy.deepcopy(model.doc)
        sampler=b.arm_twist.Sampler(b.g,model,tracks,config)
        world=sampler.globals_at(0)
        self.assertTrue(b.arm_twist.close(b.g.skin_matrices(b.g.geometry(model)[0],world)[1],b.g.IDENTITY))
        world=sampler.globals_at(.5)
        # Hand turns 90 degrees; explicit half weight turns the forearm 45.
        self.assertAlmostEqual(world[2][1][1],math.sqrt(.5),places=6)
        self.assertAlmostEqual(world[2][2][1],math.sqrt(.5),places=6)
        self.assertAlmostEqual(world[2][0][3],.9,places=6)
        source=b.g.globals_at(model,tracks,.5,True)
        self.assertEqual(world[0],source[0]);self.assertEqual(world[3],source[3])
        self.assertEqual(model.doc,original)
        self.assertFalse(sampler.report()['sourceNativeConstraintList'])

    def test_crossing_pi_and_quaternion_signs_remain_continuous(self):
        model,tracks,config=fixture((170,190,210))
        first=b.arm_twist.Sampler(b.g,model,tracks,config)
        alternate=copy.deepcopy(tracks)
        alternate[('hand','rotation')][1][1]=tuple(-x for x in alternate[('hand','rotation')][1][1])
        second=b.arm_twist.Sampler(b.g,model,alternate,config)
        for time,degrees in ((0,85),(.5,90),(1,95),(2,105)):
            world=first.globals_at(time)
            self.assertTrue(b.arm_twist.close(world[2],second.globals_at(time)[2]))
            self.assertAlmostEqual(world[2][1][1],math.cos(math.radians(degrees)),places=6)
            self.assertAlmostEqual(world[2][2][1],math.sin(math.radians(degrees)),places=6)
        with self.assertRaises(ValueError):first.globals_at(1)
        for bad in (-1,float('nan'),float('inf'),601,True):
            with self.assertRaises(ValueError):first.globals_at(bad)

    def test_strict_bounded_model_pinned_configuration(self):
        model,tracks,config=fixture()
        changes=[lambda c:c.update(schema=True),lambda c:c.update(mode='native'),
                 lambda c:c.update(modelSha256='0'*64),lambda c:c.update(extra=True),
                 lambda c:c.update(constraints=[]),lambda c:c.update(constraints=c['constraints']*9),
                 lambda c:c['constraints'].append(copy.deepcopy(c['constraints'][0]))]
        for key,values in (('axis',([0,0,0],[2,0,0],[float('nan'),0,0],[True,0,0])),
                           ('weight',(-1,2,True,float('nan'))),('bone',('unknown','hand',[])),
                           ('target',('unknown','twist',[]))):
            changes.extend(lambda c,k=key,v=value:c['constraints'][0].update({k:v}) for value in values)
        for change in changes:
            candidate=copy.deepcopy(config);change(candidate)
            with self.subTest(config=candidate),self.assertRaises(ValueError):
                b.arm_twist.Sampler(b.g,model,tracks,candidate)

    def test_authored_leaf_and_reference_guards(self):
        for change in (lambda m,t:m.doc['nodes'][2].update(children=[3]),
                       lambda m,t:m.parents.__setitem__(3,-1),
                       lambda m,t:m.doc['nodes'][3].update(scale=[2,1,1]),
                       lambda m,t:m.doc['nodes'][0].update(scale=[2,1,1]),
                       lambda m,t:t.update({('twist','rotation'):t[('hand','rotation')]}),
                       lambda m,t:t.pop(('hand','rotation')),
                       lambda m,t:m.doc['nodes'][3].update(translation=[2,0,0])):
            model,tracks,config=fixture();change(model,tracks)
            with self.assertRaises(ValueError):b.arm_twist.Sampler(b.g,model,tracks,config)

    def test_singular_pose_does_not_commit_partial_sampler_state(self):
        model,tracks,config=fixture((0,180),(0,1,0))
        sampler=b.arm_twist.Sampler(b.g,model,tracks,config);sampler.globals_at(0)
        angles=sampler.angles.copy()
        with self.assertRaises(ValueError):sampler.globals_at(1)
        self.assertEqual(sampler.last_time,0);self.assertEqual(sampler.angles,angles)

    def test_exported_identity_scale_track_is_allowed_without_admitting_scale_animation(self):
        model,tracks,config=fixture()
        tracks[('hand','scale')]=([0,1],[(1,1,1),(1,1,1)],'LINEAR')
        b.arm_twist.Sampler(b.g,model,tracks,config).globals_at(.5)
        tracks[('hand','scale')][1][1]=(1.01,1,1)
        with self.assertRaises(ValueError):b.arm_twist.Sampler(b.g,model,tracks,config)

    def test_nonidentity_target_rest_rotation_uses_parent_space_delta(self):
        source,tracks,config=fixture()
        doc=copy.deepcopy(source.doc);data=bytearray(source.data)
        half=.3;sine,cosine=math.sin(half),math.cos(half)
        doc['nodes'][3]['rotation']=[0,0,sine,cosine]
        bind=b.g.pose_math.pose_matrix([1,0,0,0,0,sine,cosine])
        inverse=b.arm_twist.inverse_rigid(b.g,bind)
        at=doc['bufferViews'][5]['byteOffset']+2*64
        struct.pack_into('<16f',data,at,*b.column_major(inverse))
        # q_current = q_x_delta * q_z_rest, not the reverse multiplication.
        rotations=[]
        for angle in (0,math.pi):
            sx,cx=math.sin(angle*.5),math.cos(angle*.5)
            rotations.extend((sx*cosine,-sx*sine,cx*sine,cx*cosine))
        struct.pack_into('<8f',data,doc['bufferViews'][8]['byteOffset'],*rotations)
        model=b.g.Gltf(fixtures.glb(doc,bytes(data)));config['modelSha256']=model.content_sha256
        sampler=b.arm_twist.Sampler(b.g,model,b.g.tracks(model,'owned/twist')[0],config)
        world=sampler.globals_at(.5)
        self.assertAlmostEqual(world[2][1][1],math.sqrt(.5),places=6)
        self.assertAlmostEqual(world[2][2][1],math.sqrt(.5),places=6)

    def test_conflicting_primitive_binds_refuse(self):
        source,tracks,config=fixture();doc=copy.deepcopy(source.doc);data=bytearray(source.data)
        original=doc['bufferViews'][5]['byteOffset'];offset=len(data)
        data.extend(data[original:original+3*64])
        struct.pack_into('<f',data,offset+64+12*4,-.5)
        doc['bufferViews'].append(dict(buffer=0,byteOffset=offset,byteLength=3*64))
        doc['accessors'].append(dict(bufferView=len(doc['bufferViews'])-1,componentType=5126,count=3,type='MAT4'))
        doc['skins'].append(dict(joints=[0,2,3],inverseBindMatrices=len(doc['accessors'])-1))
        doc['nodes'].append(dict(name='other-mesh',mesh=0,skin=1));doc['buffers'][0]['byteLength']=len(data)
        model=b.g.Gltf(fixtures.glb(doc,bytes(data)));config['modelSha256']=model.content_sha256
        with self.assertRaisesRegex(ValueError,'Inconsistent inverse binds'):
            b.arm_twist.Sampler(b.g,model,b.g.tracks(model,'owned/twist')[0],config)

    def test_explicit_compiler_option_and_original_geometry(self):
        model,tracks,config=fixture()
        raw,report=b.compile_scene(model,model,model,'owned/twist',2,720,480,70,'direct',config)
        previous,old=b.compile_scene(model,model,model,'owned/twist',2,720,480,70,'direct')
        palette=96+16+3*56+3*4
        self.assertEqual(raw[:palette],previous[:palette])
        self.assertNotEqual(raw[palette+64:palette+128],previous[palette+64:palette+128])
        expected=b.column_major(b.g.IDENTITY)
        self.assertEqual(struct.unpack_from('<16f',raw,palette+64),expected)
        self.assertEqual(report['armTwist']['mode'],'inferred-forearm-diagnostic')
        self.assertIsNone(old['armTwist'])
        self.assertFalse(report['runtimeChanged'])

    def test_cli_accepts_explicit_hypothesis_and_refuses_oversized_input_without_output(self):
        model,tracks,config=fixture()
        with tempfile.TemporaryDirectory(prefix='cries-owned-twist-') as temporary:
            root=Path(temporary);source=root/'owned.glb';source.write_bytes(fixtures.glb(model.doc,model.data))
            original=source.read_bytes();setting=root/'hypothesis.json';setting.write_text(json.dumps(config))
            args=[sys.executable,str(Path(__file__).with_name('Build-CriesSkinnedDiagnostic.py')),
                  '--arms',str(source),'--weapon',str(source),'--animations',str(source),
                  '--clip','owned/twist','--frames','2','--attachment-basis','direct','--arm-twist',str(setting)]
            result=subprocess.run(args+['--output',str(root/'accepted')],capture_output=True,text=True)
            self.assertEqual(result.returncode,0,result.stderr)
            report=json.loads((root/'accepted/scene.json').read_text())
            self.assertFalse(report['armTwist']['sourceNativeConstraintList'])
            setting.write_bytes(b' '*16385)
            result=subprocess.run(args+['--output',str(root/'refused')],capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0)
            self.assertIn('configuration budget',result.stderr)
            self.assertFalse((root/'refused').exists());self.assertEqual(source.read_bytes(),original)


if __name__=='__main__':unittest.main()
