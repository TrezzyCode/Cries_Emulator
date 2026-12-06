"""apitrace text adapter and offline-only late-pass candidate inspection."""
from dataclasses import dataclass
import re
from .identity import Identity

@dataclass(frozen=True)
class Event:
    call: int
    thread: int
    name: str
    text: str

    def arg(self, name, default=''):
        m=re.search(r'\b'+re.escape(name)+r' = ([^,\n)]*)',self.text)
        return m[1].strip() if m else default

    def number(self, name):
        value=self.arg(name,'0').lstrip('&')
        return 0 if value=='NULL' else int(value,0)

    def result(self):
        m=re.search(r'\) = ([^\n]+)\s*$',self.text)
        return m[1].strip() if m else ''

def records(path):
    text=path.read_text(encoding='utf-8-sig')
    headers=list(re.finditer(r'(?m)^(\d+) @([0-9a-fA-F]+) (\w+)\(',text))
    for n,h in enumerate(headers):
        yield Event(int(h[1]),int(h[2],16),h[3],text[h.start():headers[n+1].start() if n+1<len(headers) else len(text)].strip())

def feed(model,e):
    n,t=e.name,e.thread
    if n in ('wglCreateContext','wglCreateContextAttribsARB'):
        result=e.result();handle=0 if result=='NULL' else int(result,0)
        model.create_context(handle,e.number('hShareContext') if n.endswith('AttribsARB') else 0)
    elif n in ('wglMakeCurrent','wglMakeContextCurrentARB'):
        model.make_current(t,e.number('hglrc'),e.result()=='TRUE')
    elif n=='wglDeleteContext':model.delete_context(e.number('hglrc'),e.result()=='TRUE')
    elif n=='wglShareLists':model.share(e.number('hglrc1'),e.number('hglrc2'),e.result()=='TRUE')
    elif n=='glCreateShader':model.create_shader(t,int(e.result(),0),e.arg('type'))
    elif n=='glShaderSource':
        m=re.search(r'string = &"(.*)", length = ',e.text,re.S)
        if m and e.number('count')==1:model.source(t,e.number('shader'),m[1],e.call)
        else:
            c=model.context(t)
            if c:c.group.trusted=False;model.issues.append('unsupported_shader_source_encoding')
    elif n=='glDeleteShader':model.delete_shader(t,e.number('shader'))
    elif n=='glCompileShader':model.compile(t,e.number('shader'))
    elif n=='glGetShaderiv' and e.arg('pname')=='GL_COMPILE_STATUS':model.compile_status(t,e.number('shader'),e.number('params')==1)
    elif n in ('glShaderBinary','glSpecializeShader','glSpecializeShaderARB'):
        c=model.context(t)
        if c:c.group.trusted=False
        model.issues.append('opaque_shader_compilation_unrecognized')
    elif n=='glCreateProgram':model.create_program(t,int(e.result(),0))
    elif n=='glAttachShader':model.attach(t,e.number('program'),e.number('shader'))
    elif n=='glDetachShader':model.detach(t,e.number('program'),e.number('shader'))
    elif n=='glLinkProgram':model.link(t,e.number('program'),e.call)
    elif n=='glGetProgramiv' and e.arg('pname')=='GL_LINK_STATUS':model.link_status(t,e.number('program'),e.number('params')==1)
    elif n=='glUseProgram':model.use(t,e.number('program'))
    elif n=='glDeleteProgram':model.delete_program(t,e.number('program'))
    elif n=='glCreateShaderProgramv':
        result=e.result()
        if result and result!='NULL':model.create_program(t,int(result,0))
        model.issues.append('opaque_shader_program_unrecognized')
    elif n.startswith('glProgramBinary'):
        c=model.context(t);p=c.group.programs.get(e.number('program')) if c else None
        if p:p.confirmed=False;p.executable=None;p.link_version+=1
        model.issues.append('program_binary_unrecognized')

class Frame:
    """Recognize complete observed patterns; NEVER return permission to transform."""
    def __init__(self,model,roles):
        self.model,self.roles=model,roles
        self.state={}
        self.blocks={}
        self.candidates=[]
        self.rejections=[]

    def reject(self,key,reason):
        if key in self.blocks:
            del self.blocks[key]
            self.rejections.append(reason)

    def observe(self,e):
        if e.name.startswith('wgl') and e.name!='wglSwapBuffers':
            for key in list(self.blocks):self.reject(key,'context_lifecycle_transition')
            return
        c=self.model.context(e.thread)
        if not c:return
        key=c.serial
        s=self.state.setdefault(key,{'color':None,'depth':None,'write':None,'fbo':None})
        n=e.name
        if n=='glColorMask':s['color']=tuple(e.arg(p)=='GL_TRUE' for p in ('red','green','blue','alpha'))
        elif n=='glDepthFunc':s['depth']=e.arg('func')
        elif n=='glDepthMask':s['write']=e.arg('flag')=='GL_TRUE'
        elif n in ('glBindFramebuffer','glBindFramebufferEXT'):
            if e.arg('target') in ('GL_FRAMEBUFFER','GL_DRAW_FRAMEBUFFER'):
                fbo=e.number('framebuffer')
                if s['fbo']!=fbo:self.reject(key,'framebuffer_changed')
                s['fbo']=fbo
        elif n=='glClear':
            block=self.blocks.get(key)
            if not block:return
            if e.arg('mask')=='GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT' and block['roles']=={'weapon','arms'}:
                block['phase']='await_hud'
            else:self.reject(key,'incomplete_or_unknown_clear')
        elif n in ('glDrawElements','glDrawArrays'):
            resolved=self.model.resolve(e.thread)
            role=self.roles.get(resolved[1].fingerprint) if resolved else None
            block=self.blocks.get(key)
            if role=='reset' and s['color']==(False,False,False,False) and s['depth']=='GL_ALWAYS' and s['write'] is True:
                self.reject(key,'nested_depth_reset')
                self.blocks[key]={'phase':'collect','roles':set(),'resetCall':e.call,'draws':[],'contextSerial':key,'groupSerial':c.group.serial}
            elif block and block['phase']=='collect':
                if role in ('weapon','arms') and s['color']==(True,True,True,True) and s['depth']=='GL_LEQUAL' and s['write'] is True:
                    executable=resolved[1]
                    block['roles'].add(role)
                    block['draws'].append({'call':e.call,'role':role,'count':e.number('count'),'programSerial':executable.program_serial,'linkVersion':executable.link_version,'linkCall':executable.link_call})
                else:self.reject(key,'unknown_or_mismatched_draw_inside_pass')
            elif block and block['phase']=='await_hud':
                if role=='hud':
                    block['hudStartCall']=e.call
                    block['roles']=sorted(block['roles'])
                    block['liveTransformAllowed']=False
                    block['missingAcceptance']=['camera_projection_validation','depth_test_and_framebuffer_coverage','enemies_and_other_content','online_prefix_decision']
                    self.candidates.append(block)
                    del self.blocks[key]
                else:self.reject(key,'expected_known_hud_draw')

    def finish(self):
        for key in list(self.blocks):self.reject(key,'unterminated_pass')
        return {'candidateBlocks':self.candidates,'rejections':self.rejections,
                'decision':'offline_candidates_only' if self.candidates else 'retain_original',
                'liveTransformAllowed':False}
