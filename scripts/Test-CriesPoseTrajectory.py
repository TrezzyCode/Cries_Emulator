"""Owned coordinate/phase-comparison fixtures, with explicit negative controls."""
import copy
import importlib.util
import json
import math
from pathlib import Path
import tempfile
import subprocess
import sys
import unittest

s=importlib.util.spec_from_file_location('trajectory',Path(__file__).with_name('Match-CriesPoseTrajectory.py'))
t=importlib.util.module_from_spec(s);s.loader.exec_module(t)


def fixture(frames=29,waiting=5,camera=False,static=False):
    cohorts=[]
    for i in range(frames):
        phase=max(0,min(1,(i-waiting)/max(1,frames-2*waiting-1)))
        motion=0 if static or phase in (0,1) else math.sin(math.pi*phase)
        angle=.07*i if camera else 0;c,s=math.cos(angle),math.sin(angle)
        matrix=[c,0,-s,0,0,1,0,0,s,0,c,0, .3*i if camera else 0,-.1*i if camera else 0,1 if camera else 0,1]
        draws=[]
        for part,(role,count) in enumerate(((1,300),(2,60),(2,30))):
            points=[[j*.1,0,0] for j in range(8)]
            if role==2:
                points=[[j*.07,part*.2+motion*(.3+.01*j),j*.02+motion*motion*(j+1)*.01] for j in range(8)]
            pose=dict(valid=True,attempted=True,reason=0,samples=8,indices=list(range(8)),points=points,
                positionStride=20,positionRelativeOffset=0,objectToWorldColumns=matrix[:])
            draws.append(dict(draw=i*10+3+part,tick=1000+i*200,role=role,mode=4,count=count,indexed=True,
                vertexSourceSha256=('a' if role==1 else 'b')*64,fragmentSourceSha256='c'*64,candidateMatrix=matrix[:],pose=pose))
        cohorts.append(dict(schema=2,nativePid=22,contextGeneration=2,shareGroup=1,request=9,ordinal=i+1,deadline=10000,
            scene=i*10+1,reset=i*10+2,firstDraw=i*10+3,lastDraw=i*10+5,started=1000+i*200,ended=1001+i*200,
            count=3,draws=draws,actionEvidence=False,completeFrameCoverage=False))
    return cohorts


class TrajectoryTests(unittest.TestCase):
    def test_camera_transform_cancels_in_weapon_local_frame(self):
        still=t.extract(fixture());moving=t.extract(fixture(camera=True),still['definition'])
        self.assertEqual(still['definition'],moving['definition'])
        self.assertLess(max(t.rms(a['feature'],b['feature']) for a,b in zip(still['frames'],moving['frames'])),1e-13)
        self.assertFalse(still['actionEvidence'])

    def test_inverse_general_affine_and_singular_refusal(self):
        matrix=[2,0,0,0,.3,3,0,0,.1,.2,-1,0,4,5,6,1]
        inverse,position=t.inverse(matrix);point=[.1,-2,3];world=t.transform(matrix,point)
        recovered=[sum(inverse[r][c]*(world[c]-position[c]) for c in range(3)) for r in range(3)]
        for a,b in zip(point,recovered):self.assertAlmostEqual(a,b)
        matrix[0]=0
        with self.assertRaises(ValueError):t.inverse(matrix)
        matrix[0]=1e-11
        with self.assertRaises(ValueError):t.inverse(matrix)

    def test_complete_excursion_can_be_segmented_but_never_claims_action(self):
        track=t.extract(fixture());summary=t.summary(track);cut=t.segment(track)
        self.assertTrue(summary['largeExcursion']);self.assertTrue(summary['returnCompatible'])
        self.assertFalse(summary['actionPhaseIdentified']);self.assertLess(len(cut['frames']),len(track['frames']))
        self.assertFalse(cut['segmentation']['semanticActionConfirmed'])
        result=t.align(cut,cut);self.assertEqual(result['rmsError'],0)
        self.assertFalse(result['acceptedAction']);self.assertFalse(result['phaseCommandsProduced'])

    def test_time_warp_and_different_waiting_do_not_require_same_trigger_time(self):
        reference=t.extract(fixture(29,5));query=t.extract(fixture(37,8),reference['definition'])
        result=t.align(t.segment(reference),t.segment(query))
        self.assertLess(result['relativeError'],.06)
        path=result['path'];self.assertEqual((path[0]['reference'],path[0]['query']),(0,0))
        self.assertTrue(all(a['reference']<=b['reference'] and a['query']<=b['query'] for a,b in zip(path,path[1:])))

    def test_static_truncated_or_separated_motion_refuses(self):
        static=t.extract(fixture(static=True))
        with self.assertRaises(ValueError):t.segment(static)
        with self.assertRaises(ValueError):t.align(static,static)
        track=t.extract(fixture());truncated=copy.deepcopy(track);truncated['frames']=truncated['frames'][:17]
        with self.assertRaises(ValueError):t.segment(truncated)
        repeated=copy.deepcopy(track)
        repeated['frames']=track['frames']+[{**f,'tick':f['tick']+6000} for f in track['frames']]
        with self.assertRaises(ValueError):t.segment(repeated)

    def test_new_actor_geometry_layout_and_ambiguous_submission_refuse(self):
        source=fixture();reference=t.extract(source)
        for change in (lambda c:c[0].update(nativePid=33),
                       lambda c:c[0]['draws'][0]['pose']['points'][0].__setitem__(0,.01),
                       lambda c:c[0]['draws'][0]['pose'].update(objectToWorldColumns=[0]*16)):
            rows=copy.deepcopy(source);change(rows)
            with self.assertRaises(ValueError):t.extract(rows,reference['definition'])
        rows=copy.deepcopy(source)
        duplicate=copy.deepcopy(rows[0]['draws'][0]);duplicate['draw']=rows[0]['lastDraw']+1;rows[0]['draws'].append(duplicate)
        rows[0]['lastDraw']=duplicate['draw'];rows[0]['count']=4
        with self.assertRaisesRegex(ValueError,'Ambiguous'):t.extract(rows,reference['definition'])
        rows=copy.deepcopy(source)
        for c in rows:c['draws'][2]['pose']['positionStride']=24
        with self.assertRaises(ValueError):t.extract(rows,reference['definition'])

    def test_missing_pose_and_large_gaps_are_not_fabricated(self):
        source=fixture();reference=t.extract(source)
        source[8]['draws'][1]['pose']=dict(valid=False,attempted=False,reason=0)
        track=t.extract(source,reference['definition']);self.assertEqual(track['omittedCohorts'],1)
        self.assertEqual(len(track['frames']),28)
        for c in source[9:13]:c['draws'][1]['pose']=dict(valid=False,attempted=False,reason=0)
        with self.assertRaisesRegex(ValueError,'Incomplete'):t.extract(source,reference['definition'])

    def test_background_or_missing_evidence_cannot_pass_foreground_validation(self):
        cohorts=fixture()
        self.assertFalse(t.coverage(None,cohorts)['acceptableForForegroundValidation'])
        with tempfile.TemporaryDirectory(prefix='cries-coverage-') as temporary:
            path=Path(temporary)/'capture.json'
            record=dict(request=9,nativePid=22,foregroundFraction=1,status='completed-foreground',profilesPreserved=True,result=dict(request=9))
            path.write_text(json.dumps(record));self.assertTrue(t.coverage(path,cohorts)['acceptableForForegroundValidation'])
            record['foregroundFraction']=.7;record['status']='incomplete-or-background'
            path.write_text(json.dumps(record));self.assertFalse(t.coverage(path,cohorts)['acceptableForForegroundValidation'])
            record['request']=10;path.write_text(json.dumps(record))
            with self.assertRaises(ValueError):t.coverage(path,cohorts)

    def test_other_motion_is_not_accepted_from_similarity_score(self):
        reference=t.extract(fixture());query=copy.deepcopy(reference)
        for f in query['frames']:
            for i in range(1,48,3):f['feature'][i]=.6-f['feature'][i]
        result=t.align(t.segment(reference),t.segment(query))
        self.assertGreater(result['relativeError'],.3);self.assertFalse(result['acceptedAction'])

    def test_cli_persists_coverage_limit_and_never_overwrites_output(self):
        with tempfile.TemporaryDirectory(prefix='cries-owned-trajectory-') as temporary:
            root=Path(temporary)
            for name,cohorts in [('reference',fixture()),('query',fixture(37,8))]:
                folder=root/name;folder.mkdir()
                for row in cohorts:(folder/('cohort-'+str(row['ordinal']).zfill(3)+'.json')).write_text(json.dumps(row))
            coverage=root/'capture.json';coverage.write_text(json.dumps(dict(request=9,nativePid=22,foregroundFraction=.7,status='incomplete-or-background',profilesPreserved=True,result=dict(request=9))))
            out=root/'comparison.json';args=[sys.executable,str(Path(__file__).with_name('Match-CriesPoseTrajectory.py')),
                '--reference',str(root/'reference'),'--query',str(root/'query'),'--reference-coverage',str(coverage),
                '--query-coverage',str(coverage),'--output',str(out)]
            result=subprocess.run(args,capture_output=True,text=True);self.assertEqual(result.returncode,0,result.stderr)
            report=json.loads(out.read_text());self.assertFalse(report['foregroundHeldoutValidation'])
            self.assertFalse(report['comparison']['acceptedAction']);self.assertFalse(report['runtimeChanged'])
            original=out.read_bytes();result=subprocess.run(args,capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0);self.assertEqual(out.read_bytes(),original)


if __name__=='__main__':unittest.main()
