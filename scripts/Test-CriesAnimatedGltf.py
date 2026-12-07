"""Authored GLB/skin/animation fixtures; no downloaded models."""
import copy
import importlib.util
import json
import math
from pathlib import Path
import struct
import unittest

spec=importlib.util.spec_from_file_location('gltf',Path(__file__).with_name('Inspect-CriesAnimatedGltf.py'))
g=importlib.util.module_from_spec(spec);spec.loader.exec_module(g)


def fixture():
    binary=bytearray();views=[];accessors=[]
    def add(values,fmt,shape,components):
        while len(binary)%4:binary.append(0)
        start=len(binary);binary.extend(struct.pack('<'+fmt*len(values),*values))
        views.append(dict(buffer=0,byteOffset=start,byteLength=len(binary)-start))
        accessors.append(dict(bufferView=len(views)-1,componentType={'f':5126,'H':5123}[fmt],count=len(values)//components,type=shape))
        return len(accessors)-1
    p=add([0,0,0,1,0,0,0,1,0],'f','VEC3',3)
    js=add([0]*12,'H','VEC4',4)
    w=add([1,0,0,0]*3,'f','VEC4',4)
    ix=add([0,1,2],'H','SCALAR',1)
    ib=add([1 if i%5==0 else 0 for i in range(16)],'f','MAT4',16)
    t=add([0,1],'f','SCALAR',1)
    tr=add([0,0,0,1,0,0],'f','VEC3',3)
    qr=add([0,0,0,1,0,0,1,0],'f','VEC4',4)
    j=dict(asset=dict(version='2.0'),buffers=[dict(byteLength=len(binary))],bufferViews=views,accessors=accessors,
           nodes=[dict(name='root'),dict(name='mesh',mesh=0,skin=0)],skins=[dict(joints=[0],inverseBindMatrices=ib)],
           meshes=[dict(primitives=[dict(attributes=dict(POSITION=p,JOINTS_0=js,WEIGHTS_0=w),indices=ix)])],
           animations=[dict(name='owned/turn',samplers=[dict(input=t,output=tr),dict(input=t,output=qr)],
                            channels=[dict(sampler=0,target=dict(node=0,path='translation')),
                                      dict(sampler=1,target=dict(node=0,path='rotation'))])])
    return j,bytes(binary)


def glb(doc,binary):
    text=json.dumps(doc).encode();text+=b' '*(-len(text)%4);binary+=b'\0'*(-len(binary)%4)
    chunks=struct.pack('<II',len(text),0x4e4f534a)+text+struct.pack('<II',len(binary),0x004e4942)+binary
    return struct.pack('<4sII',b'glTF',2,len(chunks)+12)+chunks


class AnimatedGltfTests(unittest.TestCase):
    def test_pose_and_explicit_attachment(self):
        model=g.Gltf(glb(*fixture()));animation,duration=g.tracks(model,'owned/turn');self.assertEqual(duration,1)
        world=g.globals_at(model,animation,.5);part=g.geometry(model)[0]
        attachment=copy.deepcopy(g.IDENTITY);attachment[0][3]=10
        palette=g.skin_matrices(part,world,attachment)[0]
        self.assertAlmostEqual(palette[0][3],10.5)
        self.assertAlmostEqual(palette[0][0],0)
        self.assertAlmostEqual(palette[1][0],1)
        report=g.inspect(model,model,'owned/turn');self.assertEqual(report['triangles'],1)
        self.assertEqual(report['weightedBonesWithoutDirectTrack'],[])
        self.assertFalse(report['runtimeChanged'])

    def test_slerp_antipodal_and_clamping(self):
        track=([0,1],[(0,0,0,1),(0,0,0,-1)],'LINEAR')
        self.assertEqual(g.sample(track,.5,True),(0,0,0,1))
        self.assertEqual(g.sample(track,-1,True),(0,0,0,1))
        self.assertEqual(g.sample(track,2,True),(0,0,0,-1))
        step=([0,1],[(1,2,3),(4,5,6)],'STEP');self.assertEqual(g.sample(step,.7),(1,2,3))

    def test_bad_glb_structure(self):
        for change in (lambda j:j['buffers'][0].update(uri='https://example.invalid/mesh'),
                       lambda j:j.update(extensionsUsed=['EXT_meshopt_compression']),
                       lambda j:j.update(extensionsRequired=['KHR_materials_clearcoat']),
                       lambda j:j['nodes'][1].update(name='root'),
                       lambda j:j['nodes'][0].update(children=[0]),
                       lambda j:j['buffers'][0].update(byteLength=999999)):
            j,b=fixture();change(j)
            with self.assertRaises(ValueError):g.Gltf(glb(j,b))

    def test_sampler_failures(self):
        for change in (lambda j:j['animations'][0]['samplers'][0].update(interpolation='CUBICSPLINE'),
                       lambda j:j['animations'][0]['channels'].append(j['animations'][0]['channels'][0]),
                       lambda j:j['accessors'][5].update(sparse={}),
                       lambda j:j['accessors'][5].update(count=20000),
                       lambda j:j['accessors'][6].update(componentType=5123)):
            j,b=fixture();change(j)
            with self.assertRaises(ValueError):g.tracks(g.Gltf(glb(j,b)),'owned/turn')
        j,b=fixture();b=bytearray(b);struct.pack_into('<f',b,j['bufferViews'][5]['byteOffset']+4,0)
        with self.assertRaises(ValueError):g.tracks(g.Gltf(glb(j,b)),'owned/turn')

    def test_bad_skin_weight_and_index(self):
        for view,fmt,value in ((1,'H',1),(2,'f',.5),(3,'H',3)):
            j,b=fixture();b=bytearray(b);struct.pack_into('<'+fmt,b,j['bufferViews'][view]['byteOffset'],value)
            with self.assertRaises(ValueError):g.geometry(g.Gltf(glb(j,b)))

    def test_materials_are_ignored_not_claimed_as_rendered(self):
        j,b=fixture();j['extensionsUsed']=['KHR_materials_clearcoat'];model=g.Gltf(glb(j,b))
        self.assertEqual(g.inspect(model,model,'owned/turn')['ignoredMaterialExtensions'],['KHR_materials_clearcoat'])

    def test_matrix_animation_and_normalization(self):
        j,b=fixture();j['nodes'][0]['matrix']=[1 if i%5==0 else 0 for i in range(16)];model=g.Gltf(glb(j,b));animation,_=g.tracks(model,'owned/turn')
        with self.assertRaises(ValueError):g.globals_at(model,animation,.5)
        j,b=fixture();j['nodes'].append(dict(name='normalization',children=[0,1],translation=[10,0,0]));model=g.Gltf(glb(j,b));animation,_=g.tracks(model,'owned/turn')
        self.assertAlmostEqual(g.globals_at(model,animation,.5)[0][0][3],10.5)
        self.assertAlmostEqual(g.globals_at(model,animation,.5,True)[0][0][3],.5)


if __name__=='__main__':unittest.main()
