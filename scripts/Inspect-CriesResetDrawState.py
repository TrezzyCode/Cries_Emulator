"""Analyze the already-produced, targeted apitrace reset states and upload blobs.

No capture, replay, game access or deployment. This proves ONE existing replay's
post-draw depth condition, not a general runtime classifier or a release filter.
"""
from pathlib import Path
import base64,hashlib,json,math,re,struct,sys

folder=Path(sys.argv[1]).resolve()
before_path=folder/'before-state.json';after_path=folder/'state.json'
# apitrace 14's state writer embeds literal newlines in shader strings. Permit
# those controls only when parsing this known local tool output; preserve raw.
before=json.loads(before_path.read_text(encoding='utf-8'),strict=False)
after=json.loads(after_path.read_text(encoding='utf-8'),strict=False)
parameters=after['parameters']
assert parameters['GL_DRAW_FRAMEBUFFER_BINDING']==parameters['GL_READ_FRAMEBUFFER_BINDING']==0
viewport=parameters['GL_VIEWPORT'];x,y,w,h=viewport
assert w>0 and h>0 and before['parameters']['GL_VIEWPORT']==viewport
assert parameters['GL_DEPTH_TEST']=='GL_TRUE' and parameters['GL_DEPTH_WRITEMASK']=='GL_TRUE'
assert parameters['GL_DEPTH_FUNC']=='GL_ALWAYS' and parameters['GL_COLOR_WRITEMASK']==['GL_FALSE']*4
assert parameters['GL_SCISSOR_TEST']=='GL_TRUE'
sx,sy,sw,sh=parameters['GL_SCISSOR_BOX']
assert sx<=x and sy<=y and sx+sw>=x+w and sy+sh>=y+h
assert parameters['GL_CULL_FACE']=='GL_FALSE' and parameters['GL_POLYGON_MODE']==['GL_FILL']*2
assert parameters['GL_RASTERIZER_DISCARD']=='GL_FALSE' and parameters['GL_SAMPLE_BUFFERS']==0
assert parameters['GL_STENCIL_FUNC']==parameters['GL_STENCIL_BACK_FUNC']=='GL_ALWAYS'
assert all(parameters['GL_CLIP_DISTANCE'+str(i)]=='GL_FALSE' for i in range(8))
assert before['uniforms']==after['uniforms'] and before['shaders']==after['shaders']

def depth(state):
    image=state['framebuffer']['GL_DEPTH_COMPONENT']
    assert [image['__width__'],image['__height__'],image['__depth__']]==[w,h,1]
    encoded=base64.b64decode(re.sub(r'[ \t\r\n]','',image['__data__']),validate=True)
    kind,dims,scale,data=encoded.split(b'\n',3)
    # This Windows apitrace build emits raw native float32 bytes with scale +1.
    # Pillow interprets that header as big-endian and reports a wrong tiny value.
    # Verify the actual byte payload explicitly; do not silently normalize it.
    assert kind==b'Pf' and dims==f'{w} {h}'.encode() and scale==b'1'
    assert len(data)==w*h*4
    values=struct.unpack('<'+str(w*h)+'f',data)
    assert all(math.isfinite(n) and 0<=n<=1 for n in values)
    return {'min':min(values),'max':max(values),'nonFarPixels':sum(n!=1 for n in values),
            'rawSha256':hashlib.sha256(data).hexdigest()},data

initial,_=depth(before);final,data=depth(after)
assert initial['nonFarPixels']>0 and final['nonFarPixels']==0
assert data==struct.pack('<f',1)*(w*h)
assert before['framebuffer']['GL_FRONT']['__data__']==after['framebuffer']['GL_FRONT']['__data__']
draw=(folder/'draw-call.txt').read_text(encoding='utf-8')
assert re.search(r'11320979 @18 glDrawElements\(mode = GL_TRIANGLES, count = 6, type = GL_UNSIGNED_SHORT, indices = NULL\)',draw)
indices=struct.unpack('<6H',(folder/'blob_call11320966.bin').read_bytes())
assert indices==(0,1,2,0,2,3)
vertex_bytes=(folder/'blob_call11320963.bin').read_bytes();assert len(vertex_bytes)==6336
positions=[struct.unpack_from('<3f',vertex_bytes,i*88) for i in range(4)]
assert positions==[(0.,0.,-100.),(0.,1.,-100.),(1.,1.,-100.),(1.,0.,-100.)]
assert all(list(p)==after['buffers']['vertices'][i]['in_POSITION0'] for i,p in enumerate(positions))
f32=lambda n:struct.unpack('<f',struct.pack('<f',n))[0]
vp=after['uniforms']['hlslcc_mtx4x4unity_MatrixVP'];model=after['uniforms']['hlslcc_mtx4x4unity_ObjectToWorld']
clips=[]
for vertex in positions:
    world=[f32(f32(f32(f32(model[0][j])*vertex[0])+f32(f32(model[1][j])*vertex[1]))+f32(f32(model[2][j])*vertex[2]))+f32(model[3][j]) for j in range(4)]
    clips.append([f32(f32(f32(f32(f32(vp[0][j])*world[0])+f32(f32(vp[1][j])*world[1]))+f32(f32(vp[2][j])*world[2]))+f32(f32(vp[3][j])*world[3])) for j in range(4)])
assert clips==[[-1.,-1.,1.,1.],[-1.,1.,1.,1.],[1.,1.,1.,1.],[1.,-1.,1.,1.]]
assert 'discard' not in after['shaders']['GL_FRAGMENT_SHADER'] and 'gl_FragDepth' not in after['shaders']['GL_FRAGMENT_SHADER']
shader_hashes={k:hashlib.sha256(after['shaders'][k].encode()).hexdigest() for k in ('GL_VERTEX_SHADER','GL_FRAGMENT_SHADER')}
report={'scope':'One existing host-09 replay, exact before/after reset DRAW evidence; no game runtime acceptance.',
 'sourceStateBeforeCall':11320978,'sourceStateAfterCall':11320979,'viewport':viewport,'scissor':parameters['GL_SCISSOR_BOX'],
 'depthBefore':initial,'depthAfter':final,'colorImageUnchanged':True,'postDepthAllExactFloat32One':True,
 'depthBytesEncoding':'Windows apitrace native little-endian float32, PFM header scale +1; raw payload checked',
 'vertexPositions':positions,'triangleIndices':indices,'float32NonFusedClipPositions':clips,
 'floatContractionCaveat':'CPU non-fused arithmetic is descriptive only; GPU contraction/quantization can differ. Full measured GPU depth proves this replay, not other hardware.',
 'shaderSha256':shader_hashes,'stateConditions':{k:parameters[k] for k in ('GL_DEPTH_FUNC','GL_DEPTH_RANGE','GL_DEPTH_WRITEMASK','GL_COLOR_WRITEMASK','GL_SCISSOR_TEST','GL_CULL_FACE','GL_POLYGON_MODE','GL_STENCIL_FUNC','GL_STENCIL_BACK_FUNC','GL_SAMPLE_BUFFERS','GL_RASTERIZER_DISCARD','GL_CLIP_ORIGIN','GL_CLIP_DEPTH_MODE')},
 'stateFiles':{str(p.name):hashlib.sha256(p.read_bytes()).hexdigest() for p in (before_path,after_path)},
 'runtimeIntegrated':False,'releaseFastGeometryProviderReady':False,'liveTransformAllowed':False,
 'limits':['One targeted recorded reset, not all game maps/modes/frames.','Full depth readback is diagnostic-only and too expensive for release.','Shader hash alone cannot prove reset coverage or a weapon role.']}
(folder/'reset-draw-evidence.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'beforeNonFarPixels':initial['nonFarPixels'],'afterNonFarPixels':final['nonFarPixels'],'colorUnchanged':True,'indices':indices,'report':str(folder/'reset-draw-evidence.json'),'runtimeIntegrated':False}))
