import unittest
import tempfile
from pathlib import Path
from viewmodel_research.streams import events
from viewmodel_research.camera import Uniforms,RenderState,perspective_features,compare,prefix_evidence,MATRIX_NAME
from viewmodel_research.trace_model import Event,feed
from test_identity import Fixture

def columns(fx=2,fy=3):return [(fx,0,0,0),(0,fy,0,0),(0,0,-1,-1),(0,0,-.2,0)]

class UniformTests(Fixture):
    def setUp(self):
        super().setUp();self.program();self.u=Uniforms(self.m);self.query(4)

    def query(self,loc,index=0):
        e=Event(200,1,'glGetUniformLocation',f'glGetUniformLocation(program = 50, name = "{MATRIX_NAME}[{index}]") = {loc}')
        self.u.observe(e)

    def write(self,loc=4,count=4,values=None):
        values=values if values is not None else [v for col in columns() for v in col]
        e=Event(300,1,'glUniform4fv',f'glUniform4fv(location = {loc}, count = {count}, value = {{{", ".join(map(str,values))}}})')
        self.u.observe(e)

    def test_full_upload_and_persistent_value(self):
        self.write();a=self.u.snapshot(1);self.assertEqual(a['columns'],tuple(columns()))
        self.assertEqual(a,self.u.snapshot(1))

    def test_unknown_location_suspends_until_complete_upload(self):
        self.write();self.write(loc=99,count=1,values=[1,2,3,4]);self.assertIsNone(self.u.snapshot(1))
        self.write();self.assertIsNotNone(self.u.snapshot(1))

    def test_explicit_partial_array_writes_need_all_columns(self):
        for i in range(4):
            loc=4 if i==0 else 20+i
            self.query(loc,index=i);self.write(loc=loc,count=1,values=list(columns()[i]))
            if i<3:self.assertIsNone(self.u.snapshot(1))
        self.assertEqual(self.u.snapshot(1)['columns'],tuple(columns()))

    def test_link_version_does_not_reuse_locations_or_values(self):
        self.write();self.m.link(1,50,400);self.m.link_status(1,50,True)
        self.assertIsNone(self.u.snapshot(1));self.write();self.assertIsNone(self.u.snapshot(1))
        self.query(4);self.write();self.assertIsNotNone(self.u.snapshot(1))

    def test_nan_and_wrong_value_count_rejected(self):
        self.write();self.write(values=[float('nan')]*16);self.assertIsNone(self.u.snapshot(1))
        self.write();self.write(values=[1]*15);self.assertIsNone(self.u.snapshot(1))

    def test_location_minus_one_does_not_change_existing_value(self):
        self.write();before=self.u.snapshot(1);self.write(loc=-1,count=1,values=[0]*4)
        self.assertEqual(before,self.u.snapshot(1))

    def test_wrong_setter_for_reviewed_vec4_array_rejected(self):
        self.write();self.u.observe(Event(350,1,'glUniformMatrix4fv','glUniformMatrix4fv(location = 4, count = 1, transpose = GL_FALSE, value = {1})'))
        self.assertIsNone(self.u.snapshot(1))

    def test_other_known_uniform_does_not_erase_matrix(self):
        self.u.observe(Event(201,1,'glGetUniformLocation','glGetUniformLocation(program = 50, name = "color") = 90'))
        self.write();old=self.u.snapshot(1);self.write(loc=90,count=1,values=[1,2,3,4])
        self.assertEqual(old,self.u.snapshot(1))

    def test_unshared_context_does_not_see_another_program_matrix(self):
        self.write();self.m.create_context(20);self.m.make_current(2,20)
        self.program(text='other',thread=2)
        self.assertIsNone(self.u.snapshot(2))

    def test_shared_program_updates_visible_in_other_context(self):
        self.write();old=self.u.snapshot(1);self.m.create_context(20);self.m.share(10,20);self.m.make_current(2,20);self.m.use(2,50)
        self.assertEqual(old,self.u.snapshot(2))

    def test_conflicting_location_for_same_name_is_unknown_until_relink(self):
        self.write();self.query(99);self.assertIsNone(self.u.snapshot(1))
        self.write();self.assertIsNone(self.u.snapshot(1))

    def test_array_name_and_index_zero_alias_are_consistent(self):
        self.write();before=self.u.snapshot(1)
        self.u.observe(Event(202,1,'glGetUniformLocation',f'glGetUniformLocation(program = 50, name = "{MATRIX_NAME}") = 4'))
        self.assertEqual(before,self.u.snapshot(1))

class MatrixTests(unittest.TestCase):
    def test_perspective_norms_and_center(self):
        f=perspective_features(columns());self.assertEqual(f['cameraCenter'],[0,0,0])
        self.assertEqual(f['focalX'],2);self.assertEqual(f['focalY'],3)

    def test_same_camera_with_different_focal_scale_is_distinguished(self):
        r=compare(columns(),columns(4,6));self.assertEqual(r['focalRatioX'],2)
        self.assertEqual(r['basisMaxDifference'],0);self.assertFalse(r['liveTransformAllowed'])

    def test_identical_camera_is_not_reported_as_distinct(self):
        r=compare(columns(),columns());self.assertEqual(r['matrixMaxDifference'],0)
        self.assertEqual(r['focalRatioX'],1)

    def test_orthographic_degenerate_nonfinite_and_skew_are_unknown(self):
        self.assertIsNone(perspective_features([(1,0,0,0),(0,1,0,0),(0,0,1,0),(0,0,0,1)]))
        self.assertIsNone(perspective_features([(0,0,0,0)]*4))
        self.assertIsNone(perspective_features([(float('inf'),0,0,0)]*4))
        skew=columns();skew[1]=(1,3,0,0);self.assertIsNone(perspective_features(skew))

    def test_camera_center_recovers_translation(self):
        c=columns();c[-1]=(-8,6,6.8,7)
        f=perspective_features(c)
        for actual,expected in zip(f['cameraCenter'],[4,-2,7]):self.assertAlmostEqual(actual,expected)

    def test_global_matrix_scale_does_not_change_focal_ratio_or_center(self):
        a=perspective_features(columns());b=perspective_features([[x*3 for x in col] for col in columns()])
        self.assertAlmostEqual(a['focalX'],b['focalX']);self.assertEqual(a['cameraCenter'],b['cameraCenter'])

class PrefixTests(unittest.TestCase):
    def state(self):return {'framebuffer':0,'viewport':(0,0,1600,900),'depthTest':True,'depth':'GL_LEQUAL','write':True,'color':(True,)*4}
    def evidence(self,comparison=None,a=None,b=None,scene=1,reset=2,draw=3):
        return prefix_evidence(comparison or compare(columns(),columns(4,6)),a or self.state(),b or self.state(),scene,reset,draw)

    def test_supported_prefix_still_does_not_grant_live_permission(self):
        r=self.evidence();self.assertTrue(r['cameraAndStatePrefixSupported']);self.assertFalse(r['liveTransformAllowed'])

    def test_same_scene_projection_is_rejected(self):
        self.assertFalse(self.evidence(compare(columns(),columns()))['cameraAndStatePrefixSupported'])

    def test_nondefault_target_and_missing_viewport_are_unknown(self):
        s=self.state();s['framebuffer']=7
        self.assertFalse(self.evidence(a=s,b=s)['cameraAndStatePrefixSupported'])
        s=self.state();s['viewport']=None
        self.assertFalse(self.evidence(b=s)['cameraAndStatePrefixSupported'])

    def test_missing_or_late_reset_is_rejected(self):
        self.assertFalse(self.evidence(reset=None)['cameraAndStatePrefixSupported'])
        self.assertFalse(self.evidence(reset=5)['cameraAndStatePrefixSupported'])

    def test_disabled_depth_and_different_origin_are_rejected(self):
        s=self.state();s['depthTest']=False
        self.assertFalse(self.evidence(b=s)['cameraAndStatePrefixSupported'])
        c=columns(4,6);c[-1]=(0,0,.8,1)
        self.assertFalse(self.evidence(compare(columns(),c))['cameraAndStatePrefixSupported'])

class RenderStateTests(Fixture):
    def test_read_target_does_not_replace_draw_target(self):
        r=RenderState(self.m)
        for call,args in [(1,'target = GL_DRAW_FRAMEBUFFER, framebuffer = 0'),(2,'target = GL_READ_FRAMEBUFFER, framebuffer = 9')]:
            r.observe(Event(call,1,'glBindFramebuffer','glBindFramebuffer('+args+')'))
        self.assertEqual(r.snapshot(1)['framebuffer'],0)

    def test_new_context_has_unknown_state_until_observed(self):
        r=RenderState(self.m);r.observe(Event(1,1,'glViewport','glViewport(x = 0, y = 0, width = 800, height = 600)'))
        self.m.create_context(20);self.m.make_current(1,20)
        self.assertIsNone(r.snapshot(1))
        self.assertIsNone(r.states.get(self.m.context(1).serial))

class StreamTests(unittest.TestCase):
    def test_small_out_of_order_fragment_is_sorted_by_call_number(self):
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/'calls.txt';p.write_text('12 @2 glUseProgram(program = 2)\n10 @a glUseProgram(program = 1)\n',encoding='utf-8')
            self.assertEqual([e.call for e in events([p])],[10,12])

    def test_unsorted_large_input_and_conflicting_duplicates_stop_audit(self):
        with tempfile.TemporaryDirectory() as folder:
            a,b=Path(folder)/'a.txt',Path(folder)/'b.txt'
            a.write_text('12 @2 glUseProgram(program = 2)\n10 @a glUseProgram(program = 1)\n',encoding='utf-8')
            with self.assertRaises(ValueError):list(events([a],small_limit=0))
            a.write_text('10 @a glUseProgram(program = 1)\n',encoding='utf-8')
            b.write_text('10 @a glUseProgram(program = 99)\n',encoding='utf-8')
            with self.assertRaises(ValueError):list(events([a,b]))

if __name__=='__main__':unittest.main()

