"""Owned motion samples; no real game geometry or action classifications."""
import copy
import importlib.util
from pathlib import Path
import unittest

s=importlib.util.spec_from_file_location('review',Path(__file__).with_name('Analyze-CriesPoseSamples.py'));a=importlib.util.module_from_spec(s);s.loader.exec_module(a)


def fixture():
    cohorts=[]
    for i in range(3):
        world=[1 if j%5==0 else 0 for j in range(16)];points=[[float(j),0,0] for j in range(8)]
        pose=dict(valid=True,attempted=True,reason=0,samples=8,indices=list(range(8)),points=points,
                  positionStride=20,positionRelativeOffset=0,objectToWorldColumns=world)
        draw=dict(draw=i*10+3,tick=100+i*100,role=1,mode=4,count=300,indexed=True,
                  vertexSourceSha256='a'*64,fragmentSourceSha256='b'*64,candidateMatrix=world[:],pose=pose)
        cohorts.append(dict(schema=2,nativePid=22,contextGeneration=2,shareGroup=1,request=9,ordinal=i+1,deadline=1000,
            scene=i*10+1,reset=i*10+2,firstDraw=draw['draw'],lastDraw=draw['draw'],started=draw['tick'],ended=draw['tick']+1,
            count=1,draws=[draw],actionEvidence=False,completeFrameCoverage=False))
    return cohorts


class PoseAnalysisTests(unittest.TestCase):
    def test_static_samples_do_not_infer_actions_or_complete_geometry(self):
        report=a.analyze(fixture());stream=report['streams'][0]
        self.assertEqual(report['validPoseRecords'],3);self.assertEqual(stream['uniquePointSets'],1)
        self.assertEqual(stream['maxAdjacentPositionRms'],0)
        self.assertFalse(report['actionLabelsInferred']);self.assertFalse(report['immutableMeshIdentity']);self.assertFalse(report['completeGeometry'])

    def test_object_movement_keeps_local_samples_and_shape(self):
        rows=fixture()
        for i,c in enumerate(rows):c['draws'][0]['pose']['objectToWorldColumns'][12]=i*.5
        report=a.analyze(rows);stream=report['streams'][0]
        self.assertEqual(stream['uniquePointSets'],1);self.assertEqual(stream['uniqueObjectMatrices'],3)
        self.assertEqual(stream['maxAdjacentPairDistanceChange'],0)
        self.assertAlmostEqual(stream['maxAdjacentWorldPositionRms'],.5/(3**.5))

    def test_sample_deformation_changes_pair_distances(self):
        rows=fixture()
        for i,c in enumerate(rows):c['draws'][0]['pose']['points'][7][0]+=i*.25
        stream=a.analyze(rows)['streams'][0]
        self.assertEqual(stream['uniquePointSets'],3);self.assertEqual(stream['uniqueObjectMatrices'],1)
        self.assertAlmostEqual(stream['maxAdjacentPairDistanceChange'],.25)
        self.assertAlmostEqual(stream['peakPositionRmsFromFirst'],.5/(24**.5))

    def test_sample_index_or_layout_change_is_separate_correspondence(self):
        for mutation in (lambda p:p['indices'].__setitem__(0,30),lambda p:p.update(positionStride=24)):
            rows=fixture();mutation(rows[-1]['draws'][0]['pose'])
            report=a.analyze(rows);self.assertEqual(len(report['streams']),2)

    def test_duplicate_draw_signature_keeps_occurrence_separate(self):
        rows=fixture()
        for c in rows:
            d=copy.deepcopy(c['draws'][0]);d['draw']+=1;d['pose']['points'][0][0]=100;c['draws'].append(d);c['lastDraw']=d['draw'];c['count']=2
        report=a.analyze(rows);self.assertEqual(len(report['streams']),2)
        self.assertEqual({s['occurrence'] for s in report['streams']},{0,1})
        self.assertEqual([s['uniquePointSets'] for s in report['streams']],[1,1])

    def test_refusals_are_not_rest_poses(self):
        rows=fixture();rows[1]['draws'][0]['pose']=dict(valid=False,reason=4,attempted=True)
        report=a.analyze(rows);self.assertEqual(report['validPoseRecords'],2);self.assertEqual(report['refusals'],{'4':1})
        rows[1]['draws'][0]['pose']=dict(valid=False,reason=0,attempted=False)
        report=a.analyze(rows);self.assertEqual(report['unsampledRecords'],1);self.assertEqual(report['refusals'],{})
        rows[1]['draws'][0]['pose']['attempted']=True
        with self.assertRaises(ValueError):a.analyze(rows)

    def test_malformed_and_mixed_actor_cohorts_refuse(self):
        changes=[lambda r:r[1].update(request=10),lambda r:r[1].update(nativePid=33),lambda r:r[1].update(contextGeneration=3),
                 lambda r:r[1].update(ordinal=1),lambda r:r[0].update(schema=1),lambda r:r[0].update(completeFrameCoverage=True),
                 lambda r:r[0].update(actionEvidence=True),lambda r:r[0].update(count=2),lambda r:r[0].update(reset=0),
                 lambda r:r[0]['draws'][0].update(role=3),lambda r:r[0]['draws'][0].update(tick=99),
                 lambda r:r[0]['draws'][0].update(vertexSourceSha256='f'*63),
                 lambda r:r[0]['draws'][0]['pose'].update(valid=1),lambda r:r[0]['draws'][0]['pose'].update(samples=7),
                 lambda r:r[0]['draws'][0]['pose']['points'][0].__setitem__(0,float('nan')),
                 lambda r:r[0]['draws'][0]['pose']['indices'].__setitem__(0,-1),
                 lambda r:r[0]['draws'][0]['pose']['objectToWorldColumns'].__setitem__(15,0)]
        for change in changes:
            rows=fixture();change(rows)
            with self.assertRaises(ValueError):a.analyze(rows)
        for rows in ([],fixture()*100):
            with self.assertRaises(ValueError):a.analyze(rows)


if __name__=='__main__':unittest.main()
