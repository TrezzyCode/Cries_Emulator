"""Offline semantic vec4-array MatrixVP history; no renderer integration."""
import math,re

MATRIX_NAME='hlslcc_mtx4x4unity_MatrixVP'

class Uniforms:
    def __init__(self,identity):
        self.identity=identity
        self.names={}
        self.locations={}
        self.rows={}
        self.calls={}
        self.invalid=set()

    def key(self,thread,program=None):
        resolved=self.identity.resolve(thread,program)
        if not resolved:return None
        context,exe=resolved
        return context.group.serial,exe.program_serial,exe.link_version

    def observe(self,e):
        if e.name=='glGetUniformLocation':
            key=self.key(e.thread,e.number('program'))
            if key is None:return
            location=int(e.result(),0)
            if location<0:return
            name=e.arg('name').strip('"')
            mapping=self.names.setdefault(key,{})
            old=mapping.get(location)
            normalize=lambda s:s[:-3] if s.endswith('[0]') else s
            if old and normalize(old)!=normalize(name):self.invalid.add(key)
            reverse=self.locations.setdefault(key,{})
            if normalize(name) in reverse and reverse[normalize(name)]!=location:self.invalid.add(key)
            reverse[normalize(name)]=location
            mapping[location]=name
            return
        if e.name not in ('glUniform4fv','glUniform4f','glUniformMatrix4fv','glProgramUniform4fv','glProgramUniformMatrix4fv'):
            return
        direct=e.name.startswith('glProgramUniform')
        key=self.key(e.thread,e.number('program') if direct else None)
        if key is None:return
        location=e.number('location')
        if location<0:return
        name=self.names.get(key,{}).get(location)
        if name is None:
            # Do not assume unqueried numeric locations cannot affect MatrixVP.
            self.rows.pop(key,None);self.calls.pop(key,None)
            return
        m=re.fullmatch(re.escape(MATRIX_NAME)+r'(?:\[([0-3])\])?',name)
        if not m:return
        if key in self.invalid:return
        index=int(m[1] or 0)
        if 'Matrix4fv' in e.name:
            # Reviewed shader declares vec4[4], not mat4. Reject incompatible evidence.
            self.rows.pop(key,None);self.calls.pop(key,None);return
        try:
            if e.name=='glUniform4f':
                count=1;values=[float(e.arg('v'+str(i))) for i in range(4)]
            else:
                count=e.number('count')
                values=[float(v.strip()) for v in re.search(r'value = \{(.*?)\}',e.text,re.S)[1].split(',')]
            if count<1 or index+count>4 or len(values)!=count*4 or not all(map(math.isfinite,values)):
                raise ValueError('Unsupported MatrixVP write')
        except (ValueError,TypeError,IndexError):
            self.rows.pop(key,None);self.calls.pop(key,None);return
        rows=self.rows.setdefault(key,[None]*4)
        calls=self.calls.setdefault(key,[None]*4)
        for n in range(count):
            rows[index+n]=tuple(values[n*4:n*4+4]);calls[index+n]=e.call

    def snapshot(self,thread):
        key=self.key(thread)
        rows=self.rows.get(key)
        if key is None or key in self.invalid or not rows or any(v is None for v in rows):return None
        return {'identityKey':key,'columns':tuple(rows),'updateCalls':tuple(self.calls[key])}

def dot(a,b):return sum(x*y for x,y in zip(a,b))
def det(a):
    return a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])-a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])+a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0])

def perspective_features(columns):
    if len(columns)!=4 or any(len(v)!=4 for v in columns):return None
    if not all(math.isfinite(v) for col in columns for v in col):return None
    # The reviewed GLSL explicitly forms clip coordinates from these four columns.
    matrix=[[columns[j][i] for j in range(4)] for i in range(4)]
    basis=[matrix[i][:3] for i in (0,1,3)]
    lengths=[math.sqrt(dot(v,v)) for v in basis]
    if min(lengths)<1e-9:return None
    unit=[[x/n for x in v] for v,n in zip(basis,lengths)]
    ortho=max(abs(dot(unit[i],unit[j])) for i,j in ((0,1),(0,2),(1,2)))
    if ortho>1e-3 or abs(abs(det(unit))-1)>1e-3:return None
    rhs=[-matrix[i][3]/n for i,n in zip((0,1,3),lengths)]
    denominator=det(unit)
    center=[]
    for col in range(3):
        replaced=[list(row) for row in unit]
        for row in range(3):replaced[row][col]=rhs[row]
        center.append(det(replaced)/denominator)
    return {'focalX':lengths[0]/lengths[2],'focalY':lengths[1]/lengths[2],
            'basis':unit,'cameraCenter':center,'orthogonalityError':ortho}

def compare(scene,weapon):
    a,b=perspective_features(scene),perspective_features(weapon)
    if a is None or b is None:return {'comparablePerspective':False,'liveTransformAllowed':False}
    return {'comparablePerspective':True,
            'matrixMaxDifference':max(abs(x-y) for ca,cb in zip(scene,weapon) for x,y in zip(ca,cb)),
            'focalRatioX':b['focalX']/a['focalX'],'focalRatioY':b['focalY']/a['focalY'],
            'basisMaxDifference':max(abs(x-y) for aa,bb in zip(a['basis'],b['basis']) for x,y in zip(aa,bb)),
            'cameraCenterDistance':math.sqrt(sum((x-y)**2 for x,y in zip(a['cameraCenter'],b['cameraCenter']))),
            'sceneFeatures':a,'candidateFeatures':b,'liveTransformAllowed':False}

class RenderState:
    """Only explicitly observed per-context state; no guessed initial defaults."""
    def __init__(self,identity):self.identity=identity;self.states={}

    def observe(self,e):
        c=self.identity.context(e.thread)
        if not c:return
        s=self.states.setdefault(c.serial,{'framebuffer':None,'viewport':None,'depthTest':None,'depth':None,'write':None,'color':None,'evidenceCalls':{}})
        field,value=None,None
        if e.name in ('glBindFramebuffer','glBindFramebufferEXT') and e.arg('target') in ('GL_FRAMEBUFFER','GL_DRAW_FRAMEBUFFER'):
            field,value='framebuffer',e.number('framebuffer')
        elif e.name=='glViewport':field,value='viewport',tuple(e.number(p) for p in ('x','y','width','height'))
        elif e.name in ('glEnable','glDisable') and e.arg('cap')=='GL_DEPTH_TEST':field,value='depthTest',e.name=='glEnable'
        elif e.name=='glDepthFunc':field,value='depth',e.arg('func')
        elif e.name=='glDepthMask':field,value='write',e.arg('flag')=='GL_TRUE'
        elif e.name=='glColorMask':field,value='color',tuple(e.arg(p)=='GL_TRUE' for p in ('red','green','blue','alpha'))
        if field:
            s[field]=value;s['evidenceCalls'][field]={'call':e.call,'syntheticTraceState':'// fake' in e.text}

    def snapshot(self,thread):
        c=self.identity.context(thread)
        s=self.states.get(c.serial) if c else None
        return dict(s,evidenceCalls=dict(s['evidenceCalls'])) if s else None

def prefix_evidence(comparison,scene_state,current_state,scene_draw,reset_draw,current_draw):
    a,b=scene_state or {},current_state or {}
    viewport=a.get('viewport')
    checks={
        'perspectiveMatricesKnown':comparison.get('comparablePerspective',False),
        'sceneResetDrawOrdering':isinstance(scene_draw,int) and isinstance(reset_draw,int) and scene_draw<reset_draw<current_draw,
        'sameObservedDefaultTarget':a.get('framebuffer')==b.get('framebuffer')==0,
        'sameObservedViewport':viewport is not None and viewport==b.get('viewport') and viewport[2]>0 and viewport[3]>0,
        'depthTestEnabled':b.get('depthTest') is True,
        'expectedDrawState':b.get('depth')=='GL_LEQUAL' and b.get('write') is True and b.get('color')==(True,True,True,True),
        'distinctFocalScale':comparison.get('comparablePerspective',False) and abs(comparison['focalRatioX']-1)>1e-3 and abs(comparison['focalRatioY']-1)>1e-3,
        'nearSameOrigin':comparison.get('comparablePerspective',False) and comparison['cameraCenterDistance']<=1e-3,
    }
    return {'checks':checks,'cameraAndStatePrefixSupported':all(checks.values()),
            'diagnosticThresholds':{'focalDifference':1e-3,'centerDistanceWorldUnits':1e-3},
            'liveTransformAllowed':False,
            'notAccepted':['complete_depth_reset_coverage','enemies_world_and_menu_exclusion','runtime_interception_and_visual_fallback']}
