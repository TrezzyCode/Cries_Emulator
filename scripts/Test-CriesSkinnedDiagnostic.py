"""Authored diagnostic pack fixtures; no downloaded/game resources."""
import copy
import importlib.util
from pathlib import Path
import struct
import unittest

def load(name,file):
    spec=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file))
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);return module

builder=load('builder','Build-CriesSkinnedDiagnostic.py')
fixtures=load('fixtures','Test-CriesAnimatedGltf.py')


def scene():
    j,b=fixtures.fixture()
    j['meshes'][0]['primitives'][0]['attributes']['NORMAL']=0
    j['nodes'][0]['name']='wpn'
    arms=builder.g.Gltf(fixtures.glb(j,b))
    weapon_doc=copy.deepcopy(j);weapon_doc['nodes'][0]['name']='weapon'
    weapon=builder.g.Gltf(fixtures.glb(weapon_doc,b))
    return arms,weapon,arms


def export_scene():
    """Owned independent rigs with one duplicated export rotation and offsets."""
    j,b=fixtures.fixture()
    j['meshes'][0]['primitives'][0]['attributes']['NORMAL']=0
    j['nodes']=[dict(name='root_motion',children=[2]),dict(name='mesh',mesh=0,skin=0),
                dict(name='wpn',children=[3],translation=[0,.25,.5]),dict(name='hand_R')]
    j['skins'][0]['joints']=[2]
    b=bytearray(b)
    struct.pack_into('<8f',b,j['bufferViews'][7]['byteOffset'],*([-.5,-.5,-.5,.5]*2))
    arms=builder.g.Gltf(fixtures.glb(j,bytes(b)))
    weapon_doc=copy.deepcopy(j)
    weapon_doc['nodes']=[dict(name='weapon',children=[2]),dict(name='mesh',mesh=0,skin=0),
                         dict(name='weapon_offset',translation=[.2,0,0])]
    weapon_binary=bytearray(b)
    struct.pack_into('<3f',weapon_binary,j['bufferViews'][4]['byteOffset']+12*4,-.1,-.2,-.3)
    weapon=builder.g.Gltf(fixtures.glb(weapon_doc,bytes(weapon_binary)))
    animation_doc=copy.deepcopy(j)
    animation_doc['nodes'].append(dict(name='weapon'))
    animation_doc['animations'][0]['channels'].append(dict(sampler=1,target=dict(node=4,path='rotation')))
    return arms,weapon,builder.g.Gltf(fixtures.glb(animation_doc,bytes(b)))


class DiagnosticTests(unittest.TestCase):
    def test_bounded_frame_palette_and_immutable_mesh(self):
        raw,report=builder.compile_scene(*scene(),'owned/turn',2,720,480,70,'direct')
        self.assertEqual(struct.unpack_from('<8I',raw),(0x31534743,1,2,2,720,480,0,0))
        self.assertEqual(len(raw),744)
        first=struct.unpack_from('<4I',raw,96)
        self.assertEqual(first[:3],(3,3,1))
        palettes=96+16+3*56+3*4
        self.assertEqual(struct.unpack_from('<16f',raw,palettes),tuple(1 if i%5==0 else 0 for i in range(16)))
        self.assertAlmostEqual(struct.unpack_from('<16f',raw,palettes+64)[12],1)
        second=96+16+3*56+3*4+2*64
        # Same immutable geometry, different precomputed attachment palettes.
        self.assertEqual(raw[112:112+168],raw[second+16:second+16+168])
        self.assertEqual(report['geometryUpload'],'Once')
        self.assertFalse(report['runtimeChanged'])

    def test_explicit_attachment_required(self):
        arms,weapon,animations=scene()
        arms.doc['nodes'][0]['name']='other'
        with self.assertRaises(ValueError):
            builder.compile_scene(arms,weapon,animations,'owned/turn',2,720,480,70,'direct')

    def test_independent_export_basis_cancelled_once(self):
        arms,weapon,animations=export_scene()
        raw,report=builder.compile_scene(arms,weapon,animations,'owned/turn',2,720,480,70)
        # Source rotations/inverse binds remain unchanged. The mount alone cancels B.
        tracks,_=builder.g.tracks(animations,'owned/turn')
        self.assertEqual(tracks[('weapon','rotation')][1][0],(-.5,-.5,-.5,.5))
        inverse_bind=builder.g.geometry(weapon)[0]['inverseBind'][0]
        for axis,value in enumerate((-.1,-.2,-.3)):self.assertAlmostEqual(inverse_bind[axis][3],value)
        inverse=report['basisInverse']
        basis=builder.g.pose_math.pose_matrix([0,0,0,-.5,-.5,-.5,.5])
        self.assertEqual(builder.g.pose_math.multiply(basis,inverse),builder.g.IDENTITY)
        # Parsed palette equals T_root * B * T_wpn * T_offset * inverse_bind,
        # with no second B. Nonzero joint translations detect order mistakes.
        palette_offset=96+(16+3*56+3*4+2*64)+(16+3*56+3*4)
        expected_translation=(.05,.2,.1)
        for frame in (0,1):
            palette=struct.unpack_from('<16f',raw,palette_offset+frame*64)
            expected=builder.column_major(basis)
            for i in (0,1,2,4,5,6,8,9,10):self.assertAlmostEqual(palette[i],expected[i])
            for axis,value in enumerate(expected_translation):
                self.assertAlmostEqual(palette[12+axis],value+(frame if axis==0 else 0),places=6)
        old,_=builder.compile_scene(arms,weapon,animations,'owned/turn',2,720,480,70,'direct')
        self.assertNotEqual(raw[palette_offset:palette_offset+64],old[palette_offset:palette_offset+64])

    def test_basis_requires_matched_static_tracks(self):
        arms,weapon,animations=export_scene()
        tracks,_=builder.g.tracks(animations,'owned/turn')
        opposite=copy.deepcopy(tracks)
        opposite[('weapon','rotation')][1][1]=(.5,.5,.5,-.5)
        self.assertEqual(builder.g.source2_viewmodel_basis_inverse(arms,weapon,tracks),
                         builder.g.source2_viewmodel_basis_inverse(arms,weapon,opposite))
        for name in ('root_motion','weapon'):
            missing=copy.deepcopy(tracks);del missing[(name,'rotation')]
            changed=copy.deepcopy(tracks);changed[(name,'rotation')][1][1]=(0,0,0,1)
            # Even a small moving basis must refuse, rather than misposition the mesh.
            moving=copy.deepcopy(tracks)
            moving[(name,'rotation')][1][1]=builder.g.unit([-.5,-.5,-.49,.5])
            for candidate in (missing,changed,moving):
                with self.subTest(name=name), self.assertRaises(ValueError):
                    builder.g.source2_viewmodel_basis_inverse(arms,weapon,candidate)
        with self.assertRaises(ValueError):
            builder.compile_scene(*scene(),'owned/turn',2,720,480,70)
        with self.assertRaises(ValueError):
            builder.compile_scene(*scene(),'owned/turn',2,720,480,70,'guess')

    def test_viewport_frames_and_clip_validation(self):
        for frames,width,height,fov in ((1,720,480,70),(121,720,480,70),(2,0,480,70),
                                        (2,720,4000,70),(2,720,480,0),(2,720,480,float('nan'))):
            with self.subTest(frames=frames,width=width,height=height,fov=fov), self.assertRaises(ValueError):
                builder.compile_scene(*scene(),'owned/turn',frames,width,height,fov,'direct')
        with self.assertRaises(ValueError):
            builder.compile_scene(*scene(),'missing',2,720,480,70,'direct')

    def test_projection_column_convention(self):
        projection=builder.projection(720,480,70)
        self.assertLess(projection[0],0)
        self.assertGreater(projection[5],0)
        self.assertEqual(projection[11],1)
        self.assertEqual(projection[15],0)
        self.assertEqual(builder.column_major([[r*4+c for c in range(4)] for r in range(4)]),
                         (0,4,8,12,1,5,9,13,2,6,10,14,3,7,11,15))


if __name__=='__main__':unittest.main()
