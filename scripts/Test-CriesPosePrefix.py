"""Owned prefix replay regressions, including false completion and lookahead."""
import copy
import importlib.util
from pathlib import Path
import unittest

def module(name,file):
    s=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file))
    result=importlib.util.module_from_spec(s);s.loader.exec_module(result);return result

p=module('prefix','Replay-CriesPosePrefix.py')
fixtures=module('trajectory_fixtures','Test-CriesPoseTrajectory.py')


class PrefixTests(unittest.TestCase):
    def setUp(self):self.reference=p.t.extract(fixtures.fixture())

    def test_exact_path_can_complete_without_semantic_acceptance(self):
        result=p.replay(self.reference,self.reference)
        self.assertEqual(result['compatibleEndCount'],1)
        self.assertFalse(result['acceptedAction']);self.assertFalse(result['phaseCommandsProduced'])
        self.assertFalse(result['runtimeChanged'])
        self.assertTrue(all(not r['semanticActionAccepted'] and not r['runtimeCommandProduced'] for r in result['rows']))

    def test_future_query_changes_never_rewrite_prefix(self):
        cut=14;original=p.replay(self.reference,self.reference)['rows'][:cut]
        changed=copy.deepcopy(self.reference)
        for frame in changed['frames'][cut:]:frame['feature']=[3.0]*48
        self.assertEqual(original,p.replay(self.reference,changed)['rows'][:cut])
        changed['frames']=changed['frames'][:cut]
        self.assertEqual(original,p.replay(self.reference,changed)['rows'])

    def test_query_is_not_segmented_using_future_return(self):
        query=copy.deepcopy(self.reference);query['frames']=query['frames'][:14]
        result=p.replay(self.reference,query)
        self.assertEqual(result['compatibleEndCount'],0)
        self.assertEqual(result['queryLookaheadFrames'],0)
        self.assertFalse(result['posthocQuerySegmentation'])
        self.assertTrue(any(r['phaseInterval'] is not None for r in result['rows']))

    def test_static_never_starts_a_path(self):
        query=p.t.extract(fixtures.fixture(static=True),self.reference['definition'])
        rows=p.replay(self.reference,query)['rows']
        self.assertTrue(all(r['phaseInterval'] is None and not r['compatibleEnd'] for r in rows))

    def test_unrelated_pose_does_not_arm(self):
        query=copy.deepcopy(self.reference)
        for frame in query['frames']:frame['feature']=[v+2 for v in frame['feature']]
        result=p.replay(self.reference,query)
        self.assertEqual(result['stateCounts'],{'unarmed':len(query['frames'])})

    def test_mid_motion_start_requires_new_neutral_evidence(self):
        query=copy.deepcopy(self.reference);query['frames']=query['frames'][13:]
        result=p.replay(self.reference,query)
        self.assertEqual(result['rows'][0]['state'],'unarmed')
        self.assertEqual(result['compatibleEndCount'],0)

    def test_aborted_excursion_does_not_complete(self):
        query=copy.deepcopy(self.reference)
        for frame in query['frames'][11:]:frame['feature']=self.reference['frames'][0]['feature'][:]
        self.assertEqual(p.replay(self.reference,query)['compatibleEndCount'],0)

    def test_gap_revokes_active_prefix(self):
        query=copy.deepcopy(self.reference)
        for frame in query['frames'][14:]:frame['tick']+=1000
        result=p.replay(self.reference,query)
        self.assertEqual(result['rows'][14]['state'],'gap-reset')
        self.assertIsNone(result['rows'][14]['phaseInterval'])
        self.assertEqual(result['compatibleEndCount'],0)

    def test_camera_change_cancels_in_checked_local_frame(self):
        camera=p.t.extract(fixtures.fixture(camera=True),self.reference['definition'])
        result=p.replay(self.reference,camera)
        self.assertEqual(result['compatibleEndCount'],1)
        self.assertFalse(result['acceptedAction'])

    def test_invalid_time_vector_actor_and_reference_refuse(self):
        for bad in (dict(tick=1000,feature=[float('nan')]*48),dict(tick=True,feature=[0]*48),dict(tick=1000,feature=[0]*47)):
            with self.assertRaises(ValueError):p.PrefixStudy(self.reference).feed(bad)
        study=p.PrefixStudy(self.reference);study.feed(self.reference['frames'][0])
        with self.assertRaises(ValueError):study.feed(self.reference['frames'][0])
        changed=copy.deepcopy(self.reference);changed['definition']['actor'][0]=99
        with self.assertRaises(ValueError):p.replay(self.reference,changed)
        with self.assertRaises(ValueError):p.PrefixStudy(p.t.extract(fixtures.fixture(static=True)))


if __name__=='__main__':unittest.main()
