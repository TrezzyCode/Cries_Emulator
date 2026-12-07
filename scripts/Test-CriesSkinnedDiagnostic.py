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


class DiagnosticTests(unittest.TestCase):
    def test_bounded_frame_palette_and_immutable_mesh(self):
        raw,report=builder.compile_scene(*scene(),'owned/turn',2,720,480,70)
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
            builder.compile_scene(arms,weapon,animations,'owned/turn',2,720,480,70)

    def test_viewport_frames_and_clip_validation(self):
        for frames,width,height,fov in ((1,720,480,70),(121,720,480,70),(2,0,480,70),
                                        (2,720,4000,70),(2,720,480,0),(2,720,480,float('nan'))):
            with self.subTest(frames=frames,width=width,height=height,fov=fov), self.assertRaises(ValueError):
                builder.compile_scene(*scene(),'owned/turn',frames,width,height,fov)
        with self.assertRaises(ValueError):
            builder.compile_scene(*scene(),'missing',2,720,480,70)

    def test_projection_column_convention(self):
        projection=builder.projection(720,480,70)
        self.assertLess(projection[0],0)
        self.assertGreater(projection[5],0)
        self.assertEqual(projection[11],1)
        self.assertEqual(projection[15],0)
        self.assertEqual(builder.column_major([[r*4+c for c in range(4)] for r in range(4)]),
                         (0,4,8,12,1,5,9,13,2,6,10,14,3,7,11,15))


if __name__=='__main__':unittest.main()
