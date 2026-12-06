import unittest
import tempfile
from pathlib import Path
from viewmodel_research.identity import Identity
from viewmodel_research.trace_model import Event, Frame, feed, records

class Fixture(unittest.TestCase):
    def setUp(self):
        self.m=Identity();self.m.create_context(10);self.m.make_current(1,10)

    def program(self,p=50,vs=51,fs=52,text='weapon',thread=1):
        m=self.m
        m.create_shader(thread,vs,'GL_VERTEX_SHADER');m.source(thread,vs,text,100)
        m.create_shader(thread,fs,'GL_FRAGMENT_SHADER');m.source(thread,fs,'fragment',101)
        m.compile(thread,vs);m.compile_status(thread,vs,True)
        m.compile(thread,fs);m.compile_status(thread,fs,True)
        m.create_program(thread,p);m.attach(thread,p,vs);m.attach(thread,p,fs)
        m.link(thread,p,102);m.link_status(thread,p,True);m.use(thread,p)
        return m.resolve(thread)[1]

class IdentityTests(Fixture):
    def test_unconfirmed_and_failed_link_cannot_resolve(self):
        self.program();self.m.link(1,50,200)
        self.assertIsNone(self.m.resolve(1));self.m.link_status(1,50,False)
        self.assertIsNone(self.m.resolve(1))

    def test_source_edit_does_not_rewrite_old_executable(self):
        old=self.program();self.m.source(1,51,'changed',201)
        self.assertEqual(self.m.resolve(1)[1],old)
        self.m.compile(1,51);self.m.compile_status(1,51,True)
        self.m.link(1,50,202);self.m.link_status(1,50,True)
        new=self.m.resolve(1)[1];self.assertNotEqual(new.fingerprint,old.fingerprint)
        self.assertGreater(new.link_version,old.link_version)

    def test_source_replaced_without_compile_does_not_change_link_fingerprint(self):
        old=self.program();self.m.source(1,51,'new source but not compiled',210)
        self.m.link(1,50,211);self.m.link_status(1,50,True)
        self.assertEqual(self.m.resolve(1)[1].fingerprint,old.fingerprint)

    def test_failed_shader_compile_prevents_candidate_link(self):
        self.program();self.m.source(1,51,'broken',220);self.m.compile(1,51);self.m.compile_status(1,51,False)
        self.m.link(1,50,221);self.m.link_status(1,50,True)
        self.assertIsNone(self.m.resolve(1))

    def test_shader_recompile_does_not_replace_existing_program_executable(self):
        old=self.program();self.m.source(1,51,'broken',230)
        self.m.compile(1,51);self.m.compile_status(1,51,False)
        self.assertEqual(self.m.resolve(1)[1],old)

    def test_shader_handle_reuse_does_not_change_existing_link(self):
        old=self.program();self.m.delete_shader(1,51);self.m.detach(1,50,51)
        self.m.create_shader(1,51,'GL_VERTEX_SHADER');self.m.source(1,51,'different',300)
        self.assertEqual(self.m.resolve(1)[1],old)

    def test_delete_pending_shader_lives_until_detached(self):
        self.program();self.m.delete_shader(1,51)
        self.assertIn(51,self.m.context(1).group.shaders)
        self.m.detach(1,50,51)
        self.assertNotIn(51,self.m.context(1).group.shaders)

    def test_same_program_number_in_unshared_context_is_distinct(self):
        old=self.program();self.m.create_context(20);self.m.make_current(2,20)
        new=self.program(text='other',thread=2)
        self.assertNotEqual(new.program_serial,old.program_serial)
        self.assertNotEqual(new.fingerprint,old.fingerprint)

    def test_shared_context_retains_objects_after_creator_deleted(self):
        old=self.program();self.m.create_context(20);self.m.share(10,20)
        self.m.make_current(2,20);self.m.use(2,50);self.m.delete_context(10)
        self.assertEqual(self.m.resolve(2)[1],old)

    def test_destroy_last_context_and_reuse_handle_drops_identity(self):
        old=self.program();self.m.delete_context(10);self.m.create_context(10);self.m.make_current(1,10)
        self.assertIsNone(self.m.resolve(1,50))
        new=self.program();self.assertNotEqual(new.program_serial,old.program_serial)

    def test_failed_binding_suspends_recognition(self):
        self.program();self.m.make_current(1,10,False)
        self.assertIsNone(self.m.resolve(1))

    def test_delete_program_does_not_alias_reused_name(self):
        self.program();self.m.delete_program(1,50);self.m.create_program(1,50)
        self.assertIsNone(self.m.resolve(1));self.m.use(1,50)
        self.assertIsNone(self.m.resolve(1))

    def test_populated_group_merge_is_conservatively_rejected(self):
        self.program();self.m.create_context(20);self.m.make_current(2,20);self.program(thread=2)
        self.m.share(10,20);self.assertIsNone(self.m.resolve(1));self.assertIsNone(self.m.resolve(2))

    def test_opaque_binary_replacement_invalidates_identity(self):
        self.program();feed(self.m,Event(500,1,'glProgramBinary','glProgramBinary(program = 50, binaryFormat = 1)'))
        self.assertIsNone(self.m.resolve(1))

    def test_extra_shader_stage_not_silently_accepted(self):
        self.program();self.m.create_shader(1,80,'GL_GEOMETRY_SHADER');self.m.source(1,80,'geometry',600)
        self.m.compile(1,80);self.m.compile_status(1,80,True)
        self.m.attach(1,50,80);self.m.link(1,50,601);self.m.link_status(1,50,True)
        self.assertIsNone(self.m.resolve(1))

class ParserTests(unittest.TestCase):
    def test_hexadecimal_thread_tags_and_multiline_source_are_preserved(self):
        text='7 @a glShaderSource(shader = 115, count = 1, string = &"line1\nline2", length = NULL)\n8 @b glUseProgram(program = 900)\n'
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'trace.txt';path.write_text(text,encoding='utf-8')
            events=list(records(path))
        self.assertEqual([e.thread for e in events],[10,11])
        self.assertIn('line1\nline2',events[0].text)
        self.assertEqual(events[1].number('program'),900)

    def test_failed_make_current_and_unknown_context_cannot_bind(self):
        model=Identity();model.create_context(10)
        feed(model,Event(1,15,'wglMakeCurrent','wglMakeCurrent(hdc = 1, hglrc = 10) = FALSE'))
        self.assertIsNone(model.context(15))
        feed(model,Event(2,15,'wglMakeCurrent','wglMakeCurrent(hdc = 1, hglrc = 99) = TRUE'))
        self.assertIsNone(model.context(15))

class PhaseTests(Fixture):
    def fixture(self):
        roles={}
        for n,role in enumerate(['reset','weapon','arms','hud','unknown']):
            e=self.program(100+n,200+n*2,201+n*2,role)
            if role!='unknown':roles[e.fingerprint]=role
        return Frame(self.m,roles)

    def event(self,f,name,args=''):
        e=Event(1000+len(f.candidates),1,name,name+'('+args+')')
        feed(self.m,e);f.observe(e)

    def setup_pass(self,f):
        self.event(f,'glColorMask','red = GL_FALSE, green = GL_FALSE, blue = GL_FALSE, alpha = GL_FALSE')
        self.event(f,'glDepthFunc','func = GL_ALWAYS');self.event(f,'glDepthMask','flag = GL_TRUE')
        self.event(f,'glUseProgram','program = 100');self.event(f,'glDrawElements','count = 6')
        self.event(f,'glColorMask','red = GL_TRUE, green = GL_TRUE, blue = GL_TRUE, alpha = GL_TRUE')
        self.event(f,'glDepthFunc','func = GL_LEQUAL')

    def draw(self,f,p,count):
        self.event(f,'glUseProgram','program = '+str(p));self.event(f,'glDrawElements','count = '+str(count))

    def test_positive_pattern_has_variable_draw_counts_and_no_live_permission(self):
        f=self.fixture();self.setup_pass(f)
        for count in [11,999,123]:self.draw(f,101,count)
        self.draw(f,102,456)
        self.event(f,'glClear','mask = GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT');self.draw(f,103,24)
        result=f.finish();self.assertEqual(len(result['candidateBlocks']),1)
        self.assertFalse(result['liveTransformAllowed']);self.assertFalse(result['candidateBlocks'][0]['liveTransformAllowed'])

    def test_same_weapon_shaders_without_reset_and_hud_are_rejected(self):
        f=self.fixture();self.draw(f,101,100);self.draw(f,102,200)
        self.assertFalse(f.finish()['candidateBlocks'])

    def test_missing_arms_rejects_complete_weapon_only_pass(self):
        f=self.fixture();self.setup_pass(f);self.draw(f,101,100)
        self.event(f,'glClear','mask = GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT');self.draw(f,103,24)
        self.assertFalse(f.finish()['candidateBlocks'])

    def test_unknown_draw_or_missing_hud_rejects_packet(self):
        f=self.fixture();self.setup_pass(f);self.draw(f,101,100);self.draw(f,104,10);self.draw(f,102,200)
        self.event(f,'glClear','mask = GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT');self.draw(f,103,24)
        self.assertFalse(f.finish()['candidateBlocks'])

    def test_missing_hud_rejects_packet(self):
        f=self.fixture();self.setup_pass(f);self.draw(f,101,100);self.draw(f,102,200)
        self.event(f,'glClear','mask = GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT')
        self.assertFalse(f.finish()['candidateBlocks'])

    def test_context_rebinding_invalidates_packet(self):
        f=self.fixture();self.setup_pass(f);self.draw(f,101,100)
        e=Event(2000,1,'wglMakeCurrent','wglMakeCurrent(hdc = 1, hglrc = 10) = TRUE')
        feed(self.m,e);f.observe(e)
        self.draw(f,102,200);self.event(f,'glClear','mask = GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT');self.draw(f,103,24)
        self.assertFalse(f.finish()['candidateBlocks'])

    def test_context_or_framebuffer_switch_invalidates_pending_pass(self):
        f=self.fixture();self.setup_pass(f);self.draw(f,101,100)
        self.event(f,'glBindFramebuffer','target = GL_FRAMEBUFFER, framebuffer = 2')
        self.draw(f,102,200);self.event(f,'glClear','mask = GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT');self.draw(f,103,24)
        self.assertFalse(f.finish()['candidateBlocks'])

if __name__=='__main__':unittest.main()
