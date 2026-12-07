"""Owned knife projection/scene checks; no downloaded assets or emulator."""
import copy
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

def load(name,file):
    s=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file));m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m

k=load('knife_trial','Build-CriesKnifeTrial.py')
fixtures=load('knife_fixture','Test-CriesSkinnedDiagnostic.py')
BASE=dict(id='neutral',fov=70,x=0,y=0,z=0,left=False)

def models():
    arms,knife,animations=fixtures.export_scene()
    doc=copy.deepcopy(animations.doc);doc['animations'][0]['name']='knife/idle'
    return arms,knife,k.b.g.Gltf(fixtures.fixtures.glb(doc,animations.data))


class KnifeTrialTests(unittest.TestCase):
    def test_neutral_projection_matches_existing_probe(self):
        self.assertEqual(k.view_projection(720,480,BASE),k.b.projection(720,480,70))

    def test_left_mirrors_entire_clip_x_only(self):
        right=k.view_projection(720,480,dict(BASE,x=.3,y=-.2,z=.5))
        left=k.view_projection(720,480,dict(BASE,x=.3,y=-.2,z=.5,left=True))
        self.assertEqual(left,[-v if i%4==0 else v for i,v in enumerate(right)])

    def test_xy_shifts_are_constant_in_ndc(self):
        base=k.view_projection(720,480,dict(BASE,z=.25))
        moved=k.view_projection(720,480,dict(BASE,x=.37,y=-.272,z=.25))
        for xyz in ([.1,.2,1],[1,-2,4],[-1,.3,2]):
            v=list(xyz)+[1];a=[sum(base[r+4*c]*v[c] for c in range(4)) for r in range(4)]
            b=[sum(moved[r+4*c]*v[c] for c in range(4)) for r in range(4)]
            self.assertAlmostEqual(b[0]/b[3]-a[0]/a[3],.37)
            self.assertAlmostEqual(b[1]/b[3]-a[1]/a[3],-.272)

    def test_fov_and_z_do_not_invent_native_game_units(self):
        near=k.view_projection(720,480,dict(BASE,z=1));far=k.view_projection(720,480,dict(BASE,z=-1))
        self.assertEqual(near[15],-.25);self.assertEqual(far[15],.25)
        wide=k.view_projection(720,480,dict(BASE,fov=120));tight=k.view_projection(720,480,dict(BASE,fov=35))
        self.assertLess(wide[5],tight[5])

    def test_scene_only_changes_projection_not_geometry_or_palettes(self):
        inputs=models();original=[json.dumps(m.doc,sort_keys=True) for m in inputs]
        raw,report=k.compile_trial(*inputs,'knife/idle',2,720,480,BASE)
        changed,other=k.compile_trial(*inputs,'knife/idle',2,720,480,dict(BASE,fov=120,x=.4,y=-.2,z=.2,left=True))
        self.assertEqual(raw[:32],changed[:32]);self.assertEqual(raw[96:],changed[96:]);self.assertNotEqual(raw[32:96],changed[32:96])
        self.assertEqual(original,[json.dumps(m.doc,sort_keys=True) for m in inputs])
        self.assertTrue(other['geometryAndPalettesUnchanged']);self.assertFalse(other['gameRuntimeChanged']);self.assertFalse(other['installable']);self.assertFalse(other['finalMaterials'])

    def test_bad_views_or_nonknife_clips_refuse(self):
        for field,value in [('fov',121),('fov',float('nan')),('fov',True),('x',1.01),('y',float('inf')),('z',-1.01),('left',1),('id','../bad')]:
            with self.subTest(field=field),self.assertRaises(ValueError):k.view_projection(720,480,dict(BASE,**{field:value}))
        with self.assertRaises(ValueError):k.view_projection(720,480,dict(BASE,unexpected=True))
        with self.assertRaises(ValueError):k.compile_trial(*models(),'m4a1/reload',2,720,480,BASE)

    def test_cli_writes_private_scene_and_refuses_overwrite(self):
        with tempfile.TemporaryDirectory(prefix='cries-owned-knife-') as temporary:
            root=Path(temporary);paths=[]
            for name,m in zip(('arms','knife','animations'),models()):
                path=root/(name+'.glb');path.write_bytes(fixtures.fixtures.glb(m.doc,m.data));paths.append(str(path))
            views=root/'views.json';views.write_text(json.dumps([BASE]));out=root/'out'
            args=[sys.executable,str(Path(__file__).with_name('Build-CriesKnifeTrial.py')),'--arms',paths[0],'--knife',paths[1],'--animations',paths[2],'--views',str(views),'--clip','knife/idle','--frames','2','--output',str(out)]
            run=subprocess.run(args,capture_output=True,text=True);self.assertEqual(run.returncode,0,run.stderr)
            report=json.loads((out/'trial.json').read_text());self.assertFalse(report['installable']);self.assertEqual(len(report['scenes']),1)
            scene=out/report['scenes'][0]['id']/'scene.cgs';raw=scene.read_bytes();run=subprocess.run(args,capture_output=True,text=True)
            self.assertNotEqual(run.returncode,0);self.assertEqual(raw,scene.read_bytes())


if __name__=='__main__':unittest.main()
