#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/wglext.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "observer.h"
#include "draw_apply.h"
#include "runtime_profile.h"
#include "program_router.h"
#include "reset_reader.h"
#include "owned_reset_shaders.h"

#define W 320
#define H 240
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s (win32=%lu)\n",__LINE__,#x,(unsigned long)GetLastError());exit(1);}}while(0)
#define PASS(x) do{passed++;fprintf(stderr,"PASS %s\n",x);}while(0)
typedef GLuint (APIENTRY *CreateShaderFn)(GLenum);
typedef void (APIENTRY *ShaderSourceFn)(GLuint,GLsizei,const char *const*,const GLint*);
typedef void (APIENTRY *CompileShaderFn)(GLuint);
typedef void (APIENTRY *GetShaderivFn)(GLuint,GLenum,GLint*);
typedef GLuint (APIENTRY *CreateProgramFn)(void);
typedef void (APIENTRY *AttachShaderFn)(GLuint,GLuint);
typedef void (APIENTRY *LinkProgramFn)(GLuint);
typedef void (APIENTRY *GetProgramivFn)(GLuint,GLenum,GLint*);
typedef void (APIENTRY *UseProgramFn)(GLuint);
typedef GLint (APIENTRY *GetUniformLocationFn)(GLuint,const char*);
typedef void (APIENTRY *Uniform4fvFn)(GLint,GLsizei,const GLfloat*);
typedef void (APIENTRY *Uniform4fFn)(GLint,GLfloat,GLfloat,GLfloat,GLfloat);
typedef void (APIENTRY *GetUniformfvFn)(GLuint,GLint,GLfloat*);
static Uniform4fvFn set_matrix;
static Uniform4fFn set_color;
static GetUniformfvFn get_uniform;
static GLuint program;
static CvObserver *observers[2];
static unsigned selected_observer;
static uint64_t observed_thread;
static GLint vp_locations[4],color_location;
static unsigned passed,restoration_checks,world_rejections;
static unsigned dispatches,applied_transactions;
static int use_reset_draw;
static int use_cached_reset;
static unsigned cached_calibrations,cached_hits;
static CvProgramRouter *application_router;
static uint64_t observed_program_generation,observed_link_generation;
static uint8_t baseline[W*H*3],pixels[W*H*3];
static void *proc(const char *name){PROC p=wglGetProcAddress(name);CHECK(p&&p!=(PROC)1&&p!=(PROC)2&&p!=(PROC)3&&p!=(PROC)-1);return (void*)p;}
#define LOAD(type,name) type name=(type)proc("gl" #name)
static void projection(float m[16],double fov){memset(m,0,16*sizeof(float));double y=1/tan(fov*3.141592653589793/360);m[0]=(float)(y*H/W);m[5]=(float)y;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
static CvFacts facts(unsigned role) {
 CvFacts f={0};f.context_generation=1;f.program_generation=1;f.link_generation=1;
 f.scene_sequence=10;f.reset_sequence=20;f.draw_sequence=30;f.role=role;f.verified_flags=CV_REQUIRED_FLAGS;
 f.scene_viewport[2]=f.current_viewport[2]=W;f.scene_viewport[3]=f.current_viewport[3]=H;
 projection(f.scene_vp,60);projection(f.candidate_vp,40);return f;
}
static void triangle(const float xyz[9]){glBegin(GL_TRIANGLES);for(unsigned i=0;i<3;i++)glVertex3fv(xyz+i*3);glEnd();}
/* This fixture now calls the real native application module. Positive images
   are no longer produced by manually applying the planner output in the probe. */
static void dispatch_triangle(void *argument){dispatches++;triangle((const float*)argument);}
static int draw_scope(CvFacts *f,CvSettings s,const float vertices[9]) {
 CvProfileSnapshot live;CHECK(CvProfileRead(&live,sizeof(live)));s=live.settings;
 float after[16];CvFacts selected={0};int allowed=0;
 set_matrix(vp_locations[0],4,f->candidate_vp);
 for(unsigned i=0;i<2;i++){
  CvUniform4(observers[i],observed_thread,vp_locations[0],4,f->candidate_vp);
  float proposed[16];CvFacts observed;CvResult decision;
  int accepted=CvObserveDraw(observers[i],observed_thread,&s,proposed,&decision,&observed);
  if(i==selected_observer){selected=observed;allowed=accepted;}
 }
 CvProgramIdentity identity;CHECK(CvObserverProgramIdentity(observers[selected_observer],observed_thread,program,&identity,sizeof(identity)));
 if(!application_router){observed_program_generation=identity.program_generation;observed_link_generation=identity.link_generation;application_router=CvProgramRouterCreate();CHECK(application_router);}
 CHECK(CvProgramRouterRegister(application_router,&identity));
 CvDrawRequest request={0};request.share_group=identity.share_group;request.context=(uint64_t)(uintptr_t)wglGetCurrentContext();request.program=program;memcpy(request.locations,vp_locations,sizeof(vp_locations));request.facts=selected;request.settings=s;
 CvDrawGl gl={wglGetCurrentContext,glGetIntegerv,get_uniform,set_matrix,glFrontFace};CvApplyReport report;unsigned prior=dispatches;
 int applied=CvApplyRoutedDraw(application_router,&identity,&request,&gl,dispatch_triangle,(void*)vertices,&report);
 CHECK(applied==allowed&&report.drawn&&dispatches==prior+1);
 if(applied){CHECK(report.planned&&report.applied&&report.restored&&!report.poisoned);applied_transactions++;}
 for(unsigned i=0;i<4;i++)get_uniform(program,vp_locations[i],after+i*4);
 CHECK(!memcmp(after,f->candidate_vp,sizeof(after)));
 GLint active=0;glGetIntegerv(0x8b8d,&active);CHECK(active==(GLint)program);restoration_checks++;
 return applied;
}
static void color(unsigned r,unsigned g,unsigned b){set_color(color_location,r/255.f,g/255.f,b/255.f,1);float values[4]={r/255.f,g/255.f,b/255.f,1};for(unsigned i=0;i<2;i++)CvUniform4(observers[i],observed_thread,color_location,1,values);}
static void observe_state(void){
 GLint framebuffer,viewport[4],depth,scissor[4];GLboolean mask,color_mask[4];GLdouble clear;
 glGetIntegerv(0x8ca6,&framebuffer);glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_SCISSOR_BOX,scissor);glGetIntegerv(GL_DEPTH_FUNC,&depth);glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);glGetBooleanv(GL_COLOR_WRITEMASK,color_mask);glGetDoublev(GL_DEPTH_CLEAR_VALUE,&clear);
 for(unsigned i=0;i<2;i++){CvObserver *o=observers[i];
  CvObserveState(o,observed_thread,CV_STATE_FRAMEBUFFER,framebuffer,0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_VIEWPORT,viewport[0],viewport[1],viewport[2],viewport[3],0);
  CvObserveState(o,observed_thread,CV_STATE_DEPTH_TEST,glIsEnabled(GL_DEPTH_TEST),0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_DEPTH_FUNCTION,depth,0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_DEPTH_WRITE,mask,0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_COLOR_WRITE,color_mask[0],color_mask[1],color_mask[2],color_mask[3],0);
  CvObserveState(o,observed_thread,CV_STATE_SCISSOR_BOX,scissor[0],scissor[1],scissor[2],scissor[3],0);
  CvObserveState(o,observed_thread,CV_STATE_SCISSOR_TEST,glIsEnabled(GL_SCISSOR_TEST),0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_CLEAR_DEPTH,0,0,0,0,clear);
 }
}
/* Owned reset pipeline. It performs the original draw setup/dispatch; the
   reader itself still has no bind, upload, draw or ReadPixels entry point. */
static GLuint cached_program,cached_vao,cached_vbo,cached_ebo;
static CvResetGl cached_gl;
static CvResetCaps cached_caps;
static CvResetInterface cached_interface;
static CvExecutableIdentity cached_executable;
static CvProgramGate *cached_program_gate,*cached_geometry_gate;
static CvResetCache *reset_cache;
static void cached_reset_setup(void){
 LOAD(CreateShaderFn,CreateShader);LOAD(ShaderSourceFn,ShaderSource);LOAD(CompileShaderFn,CompileShader);LOAD(GetShaderivFn,GetShaderiv);LOAD(CreateProgramFn,CreateProgram);LOAD(AttachShaderFn,AttachShader);LOAD(LinkProgramFn,LinkProgram);LOAD(GetProgramivFn,GetProgramiv);LOAD(UseProgramFn,UseProgram);
 GLuint vs=CreateShader(CV_GL_VERTEX),fs=CreateShader(CV_GL_FRAGMENT);const char *v=owned_reset_vertex,*f=owned_reset_fragment;ShaderSource(vs,1,&v,NULL);ShaderSource(fs,1,&f,NULL);CompileShader(vs);CompileShader(fs);GLint valid=0;GetShaderiv(vs,0x8b81,&valid);CHECK(valid);GetShaderiv(fs,0x8b81,&valid);CHECK(valid);
 cached_program=CreateProgram();AttachShader(cached_program,vs);AttachShader(cached_program,fs);LinkProgram(cached_program);GetProgramiv(cached_program,0x8b82,&valid);CHECK(valid);UseProgram(cached_program);
 for(unsigned i=0;i<2;i++){CvObserver *o=observers[i];CvShaderCreate(o,observed_thread,vs,CV_GL_VERTEX);CvShaderSource(o,observed_thread,vs,v,strlen(v));CvShaderCompile(o,observed_thread,vs);CvShaderCompileResult(o,observed_thread,vs,1);CvShaderCreate(o,observed_thread,fs,CV_GL_FRAGMENT);CvShaderSource(o,observed_thread,fs,f,strlen(f));CvShaderCompile(o,observed_thread,fs);CvShaderCompileResult(o,observed_thread,fs,1);CvProgramCreate(o,observed_thread,cached_program);CvProgramAttach(o,observed_thread,cached_program,vs,1);CvProgramAttach(o,observed_thread,cached_program,fs,1);CvProgramLink(o,observed_thread,cached_program);CvProgramLinkResult(o,observed_thread,cached_program,1);CvProgramUse(o,observed_thread,cached_program);}
 CHECK(CvObserverExecutableIdentity(observers[0],observed_thread,cached_program,&cached_executable,sizeof(cached_executable)));
 CvResetGl *g=&cached_gl;g->current=wglGetCurrentContext;g->draw_dc=wglGetCurrentDC;g->read_dc=(HDC(WINAPI*)(void))proc("wglGetCurrentReadDCARB");g->integer=glGetIntegerv;g->doubles=glGetDoublev;g->enabled=glIsEnabled;g->string=glGetString;
 g->string_i=(PFNGLGETSTRINGIPROC)proc("glGetStringi");g->program_i=(PFNGLGETPROGRAMIVPROC)proc("glGetProgramiv");g->active_uniform=(PFNGLGETACTIVEUNIFORMPROC)proc("glGetActiveUniform");g->uniform_location=(PFNGLGETUNIFORMLOCATIONPROC)proc("glGetUniformLocation");g->uniform_f=(PFNGLGETUNIFORMFVPROC)proc("glGetUniformfv");g->attrib_location=(PFNGLGETATTRIBLOCATIONPROC)proc("glGetAttribLocation");g->attrib_i=(PFNGLGETVERTEXATTRIBIVPROC)proc("glGetVertexAttribiv");g->attrib_pointer=(PFNGLGETVERTEXATTRIBPOINTERVPROC)proc("glGetVertexAttribPointerv");g->integer_i=(PFNGLGETINTEGERI_VPROC)proc("glGetIntegeri_v");g->integer64_i=(PFNGLGETINTEGER64I_VPROC)proc("glGetInteger64i_v");g->buffer_i64=(PFNGLGETBUFFERPARAMETERI64VPROC)proc("glGetBufferParameteri64v");g->buffer_i=(PFNGLGETBUFFERPARAMETERIVPROC)proc("glGetBufferParameteriv");g->buffer_bytes=(PFNGLGETBUFFERSUBDATAPROC)proc("glGetBufferSubData");
 CHECK(CvResetReadCaps(g,cached_executable.identity.context_generation,&cached_caps));cached_program_gate=CvProgramGateCreate(cached_executable.identity.share_group,cached_executable.identity.program_generation,cached_executable.identity.link_generation);cached_geometry_gate=CvProgramGateCreate(cached_executable.identity.share_group,0xf001,1);CHECK(cached_program_gate&&cached_geometry_gate);
 CvProgramPermit pr={0},gr={0};CHECK(CvProgramGateEnter(cached_program_gate,CV_GATE_READ,0,&pr)&&CvProgramGateEnter(cached_geometry_gate,CV_GATE_READ,0,&gr));CvResetScope scope={&cached_executable,&pr,&gr,(uint64_t)(uintptr_t)wglGetCurrentContext(),1,0xf001,1,1};CHECK(CvResetPrepare(g,&cached_caps,&scope,&cached_interface));CHECK(CvProgramGateLeave(&pr)&&CvProgramGateLeave(&gr));
 float model[16]={0},vp[16]={0};for(unsigned i=0;i<16;i++)model[i]=i%5==0?1:0;vp[0]=vp[5]=2;vp[10]=-.01980198f;vp[12]=vp[13]=-1;vp[14]=-.980198f;vp[15]=1;for(unsigned i=0;i<4;i++){set_matrix(cached_interface.world[i],1,model+i*4);set_matrix(cached_interface.vp[i],1,vp+i*4);}
 PFNGLGENVERTEXARRAYSPROC gen_vao=(PFNGLGENVERTEXARRAYSPROC)proc("glGenVertexArrays");PFNGLBINDVERTEXARRAYPROC bind_vao=(PFNGLBINDVERTEXARRAYPROC)proc("glBindVertexArray");PFNGLGENBUFFERSPROC gen=(PFNGLGENBUFFERSPROC)proc("glGenBuffers");PFNGLBINDBUFFERPROC bind=(PFNGLBINDBUFFERPROC)proc("glBindBuffer");PFNGLBUFFERDATAPROC data=(PFNGLBUFFERDATAPROC)proc("glBufferData");PFNGLVERTEXATTRIBPOINTERPROC attrib=(PFNGLVERTEXATTRIBPOINTERPROC)proc("glVertexAttribPointer");PFNGLENABLEVERTEXATTRIBARRAYPROC enable=(PFNGLENABLEVERTEXATTRIBARRAYPROC)proc("glEnableVertexAttribArray");
 GLint prior_vao=0,prior_array=0;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&prior_vao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&prior_array);gen_vao(1,&cached_vao);bind_vao(cached_vao);gen(1,&cached_vbo);gen(1,&cached_ebo);unsigned char vertices[6336]={0};const float positions[12]={0,0,-100,0,1,-100,1,1,-100,1,0,-100};for(unsigned i=0;i<4;i++)memcpy(vertices+i*88,positions+i*3,12);const GLushort indices[6]={0,1,2,0,2,3};bind(GL_ARRAY_BUFFER,cached_vbo);data(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_DYNAMIC_DRAW);bind(GL_ELEMENT_ARRAY_BUFFER,cached_ebo);data(GL_ELEMENT_ARRAY_BUFFER,sizeof(indices),indices,GL_DYNAMIC_DRAW);attrib(cached_interface.position,3,GL_FLOAT,GL_FALSE,88,NULL);enable(cached_interface.position);bind_vao((GLuint)prior_vao);bind(GL_ARRAY_BUFFER,(GLuint)prior_array);
 UseProgram(program);for(unsigned i=0;i<2;i++)CvProgramUse(observers[i],observed_thread,program);reset_cache=CvResetCacheCreate();CHECK(reset_cache);
}
static void cached_reset_dispatch(void){
 UseProgramFn use=(UseProgramFn)proc("glUseProgram");PFNGLBINDVERTEXARRAYPROC bind_vao=(PFNGLBINDVERTEXARRAYPROC)proc("glBindVertexArray");PFNGLBINDBUFFERPROC bind=(PFNGLBINDBUFFERPROC)proc("glBindBuffer");GLint prior_vao=0,prior_array=0;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&prior_vao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&prior_array);
 use(cached_program);for(unsigned i=0;i<2;i++)CvProgramUse(observers[i],observed_thread,cached_program);bind_vao(cached_vao);bind(GL_ARRAY_BUFFER,cached_vbo);
 CHECK(CvObserverExecutableIdentity(observers[0],observed_thread,cached_program,&cached_executable,sizeof(cached_executable)));CvProgramPermit pr={0},gr={0};CHECK(CvProgramGateEnter(cached_program_gate,CV_GATE_READ,0,&pr)&&CvProgramGateEnter(cached_geometry_gate,CV_GATE_READ,0,&gr));CvResetScope scope={&cached_executable,&pr,&gr,(uint64_t)(uintptr_t)wglGetCurrentContext(),1,0xf001,1,1};CvResetPacket packet;int valid=CvResetReadPacket(&cached_gl,&cached_caps,&cached_interface,&scope,GL_TRIANGLES,6,GL_UNSIGNED_SHORT,NULL,&packet);
 glDrawElements(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,NULL);
 if(valid&&CvResetCacheCanLearn(reset_cache,&packet)){
  /* One-time OWNED calibration; steady frames below have no depth readback. */
  float samples[W*H];for(unsigned j=0;j<W*H;j++)samples[j]=NAN;GLint pack=-1,row=-1,skip_row=-1,skip_pixel=-1,swap=-1,alignment=-1;GLfloat scale=NAN,bias=NAN;glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack);glGetIntegerv(GL_PACK_ROW_LENGTH,&row);glGetIntegerv(GL_PACK_SKIP_ROWS,&skip_row);glGetIntegerv(GL_PACK_SKIP_PIXELS,&skip_pixel);glGetIntegerv(GL_PACK_SWAP_BYTES,&swap);glGetIntegerv(GL_PACK_ALIGNMENT,&alignment);glGetFloatv(GL_DEPTH_SCALE,&scale);glGetFloatv(GL_DEPTH_BIAS,&bias);CHECK(!pack&&!row&&!skip_row&&!skip_pixel&&!swap&&alignment>0&&(W*4)%alignment==0&&scale==1&&bias==0);glReadPixels(0,0,W,H,GL_DEPTH_COMPONENT,GL_FLOAT,samples);CHECK(CvResetCacheLearn(reset_cache,&packet,samples,W*H));cached_calibrations++;
 }
 if(valid&&CvResetCacheHit(reset_cache,&packet))cached_hits++;
 for(unsigned i=0;i<2;i++)CvDepthResetCachedDraw(observers[i],observed_thread,reset_cache,&packet,&scope);
 CHECK(CvProgramGateLeave(&pr)&&CvProgramGateLeave(&gr));bind_vao((GLuint)prior_vao);bind(GL_ARRAY_BUFFER,(GLuint)prior_array);use(program);for(unsigned i=0;i<2;i++)CvProgramUse(observers[i],observed_thread,program);
}
static void render(CvSettings s,uint32_t flags) {
 CvProfileSnapshot prior;CHECK(CvProfileRead(&prior,sizeof(prior))&&CvProfilePublish(&s,sizeof(s),prior.revision));
 selected_observer=(flags&CV_IDENTITY)?0:1;
 for(unsigned i=0;i<2;i++){CvFrameBoundary(observers[i],observed_thread);CvPresentation(observers[i],observed_thread,(flags&CV_GAMEPLAY)?CV_MODE_GAMEPLAY:CV_MODE_ADS);}
 glViewport(0,0,W,H);glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glDisable(GL_DITHER);
 glDisable(0x8db9);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 glClearColor(10/255.f,12/255.f,15/255.f,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 observe_state();for(unsigned i=0;i<2;i++)CvClear(observers[i],observed_thread,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 CvFacts f=facts(CV_WEAPON);
 const float background[18]={-2,-1.5f,-4,2,-1.5f,-4,2,1.5f,-4,-2,-1.5f,-4,2,1.5f,-4,-2,1.5f,-4};
 color(25,85,45);CvFacts scene=f;memcpy(scene.candidate_vp,scene.scene_vp,sizeof(scene.candidate_vp));CHECK(!draw_scope(&scene,s,background));CHECK(!draw_scope(&scene,s,background+9));
 /* Same shader and a nominal weapon role, but world projection: must reject. */
 const float world[9]={-.9f,.65f,-2,-.2f,.65f,-2,-.55f,.95f,-2};
 CvFacts outside=f;memcpy(outside.candidate_vp,outside.scene_vp,sizeof(outside.scene_vp));color(195,70,160);
 CHECK(!draw_scope(&outside,s,world));world_rejections++;
 if(!(flags&CV_FULL_DEPTH_RESET)){glEnable(GL_SCISSOR_TEST);glScissor(0,0,W/2,H);observe_state();}
 if(use_cached_reset){glEnable(GL_SCISSOR_TEST);glScissor(0,0,(flags&CV_FULL_DEPTH_RESET)?W:W/2,H);glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);glDepthFunc(GL_ALWAYS);observe_state();cached_reset_dispatch();}
 else if(use_reset_draw){
  glEnable(GL_SCISSOR_TEST);glScissor(0,0,(flags&CV_FULL_DEPTH_RESET)?W:W/2,H);glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);glDepthFunc(GL_ALWAYS);observe_state();
  float clip[16]={0};clip[0]=clip[5]=clip[10]=clip[15]=1;set_matrix(vp_locations[0],4,clip);for(unsigned i=0;i<2;i++)CvUniform4(observers[i],observed_thread,vp_locations[0],4,clip);
  const float quad[18]={-1,-1,1,-1,1,1,1,1,1,-1,-1,1,1,1,1,1,-1,1};triangle(quad);triangle(quad+9);
 }else{glClear(GL_DEPTH_BUFFER_BIT);for(unsigned i=0;i<2;i++)CvClear(observers[i],observed_thread,GL_DEPTH_BUFFER_BIT);}
 /* Owned diagnostic only: prove post-clear depth over the whole viewport.
    NaN sentinels prevent a failed read from appearing to contain valid data. */
 if(!use_cached_reset){float depth_samples[W*H];for(unsigned sample=0;sample<W*H;sample++)depth_samples[sample]=NAN;
 glPixelTransferf(GL_DEPTH_SCALE,1);glPixelTransferf(GL_DEPTH_BIAS,0);
 glReadPixels(0,0,W,H,GL_DEPTH_COMPONENT,GL_FLOAT,depth_samples);
 for(unsigned i=0;i<2;i++){if(use_reset_draw)CvDepthResetDrawReadback(observers[i],observed_thread,0,0,W,H,depth_samples,W*H);else CvDepthReadback(observers[i],observed_thread,0,0,W,H,depth_samples,W*H);}}
 if(use_reset_draw||use_cached_reset){glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDisable(GL_SCISSOR_TEST);}
 else if(!(flags&CV_FULL_DEPTH_RESET))glDisable(GL_SCISSOR_TEST);
 glDepthFunc(GL_LEQUAL);observe_state();
 CHECK(glIsEnabled(GL_DEPTH_TEST)&&!glIsEnabled(GL_SCISSOR_TEST));
 GLint fb=0,viewport[4];glGetIntegerv(0x8ca6,&fb);glGetIntegerv(GL_VIEWPORT,viewport);
 CHECK(fb==0&&viewport[2]==W&&viewport[3]==H&&wglGetCurrentContext()!=NULL);
 /* Keep the owned triangles inside the viewport for all tested offsets/FOVs.
    Otherwise an exact-translation mask test measures clipping, not motion. */
 const float gun[9]={.30f,-.36f,-1.5f,.65f,-.36f,-1.5f,.60f,-.20f,-1.5f};
 const float hand[9]={.38f,-.45f,-1.6f,.65f,-.42f,-1.6f,.50f,-.15f,-1.6f};
 color(25,175,240);draw_scope(&f,s,gun);f.role=CV_ARMS;color(235,170,60);draw_scope(&f,s,hand);
 /* HUD must remain outside the planner's accepted roles. */
 glDisable(GL_DEPTH_TEST);observe_state();CvFacts hud=f;hud.role=CV_HUD;
 memset(hud.candidate_vp,0,sizeof(hud.candidate_vp));hud.candidate_vp[0]=hud.candidate_vp[5]=hud.candidate_vp[10]=hud.candidate_vp[15]=1;
 const float ui[18]={-.9f,.78f,0,-.7f,.78f,0,-.7f,.9f,0,-.9f,.78f,0,-.7f,.9f,0,-.9f,.9f,0};
 color(230,235,240);CHECK(!draw_scope(&hud,s,ui));CHECK(!draw_scope(&hud,s,ui+9));
 glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);glFinish();glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,pixels);
}
static int foreground(const uint8_t *p){return (abs(p[0]-25)<=1&&abs(p[1]-175)<=1&&abs(p[2]-240)<=1)||(abs(p[0]-235)<=1&&abs(p[1]-170)<=1&&abs(p[2]-60)<=1);}
typedef struct {int count,minx,maxx,miny,maxy;double x,y;} Bounds;
static Bounds bounds(const uint8_t *image){Bounds b={0,W,-1,H,-1,0,0};for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(foreground(image+(y*W+x)*3)){b.count++;b.x+=x;b.y+=y;if(x<b.minx)b.minx=x;if(x>b.maxx)b.maxx=x;if(y<b.miny)b.miny=y;if(y>b.maxy)b.maxy=y;}CHECK(b.count>100);b.x/=b.count;b.y/=b.count;return b;}
static void protected_pixels(void){for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++)if(y>=110||x<140)CHECK(!memcmp(baseline+(y*W+x)*3,pixels+(y*W+x)*3,3));}
static void save(const char *dir,const char *name){char path[2048];CHECK(snprintf(path,sizeof(path),"%s/%s.ppm",dir,name)>0);FILE *f=fopen(path,"wb");CHECK(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=H-1;y>=0;y--)CHECK(fwrite(pixels+y*W*3,1,W*3,f)==W*3);CHECK(!fclose(f));}

static const float *expected_during;
static unsigned counted_queries,counted_uploads,fault_uploads;
static int upload_fault;
static void APIENTRY counted_get(GLuint p,GLint loc,GLfloat *value){counted_queries++;get_uniform(p,loc,value);}
static void APIENTRY counted_set(GLint loc,GLsizei count,const GLfloat *value){counted_uploads++;set_matrix(loc,count,value);}
static void APIENTRY fault_set(GLint loc,GLsizei count,const GLfloat *value){unsigned call=fault_uploads++;if((upload_fault==1&&call==2)||(upload_fault==2&&call>=4))return;set_matrix(loc,count,value);}
static void inspect_dispatch(void *argument){
 (void)argument;CHECK(GetLastError()==555);dispatches++;
 if(expected_during){float actual[16];for(unsigned i=0;i<4;i++)get_uniform(program,vp_locations[i],actual+i*4);CHECK(!memcmp(actual,expected_during,sizeof(actual)));}
 SetLastError(777);
}
static CvDrawRequest request(void){
 CvDrawRequest r={0};r.share_group=1;r.context=(uint64_t)(uintptr_t)wglGetCurrentContext();r.program=program;
 r.gate=CvProgramGateCreate(1,observed_program_generation,observed_link_generation);CHECK(r.gate);
 r.facts=facts(CV_WEAPON);r.facts.program_generation=observed_program_generation;r.facts.link_generation=observed_link_generation;
 r.settings=(CvSettings){1,.073f,-.073f,44.2f,0};memcpy(r.locations,vp_locations,sizeof(vp_locations));
 set_matrix(vp_locations[0],4,r.facts.candidate_vp);return r;
}
static int execute(CvDrawRequest *r,CvDrawGl *gl,CvApplyReport *report){unsigned before=dispatches;SetLastError(555);int okay=CvApplyDraw(r,gl,inspect_dispatch,NULL,report);CHECK(dispatches==before+1&&report->drawn&&GetLastError()==777);return okay;}
static void verify_matrix(const float expected[16]){float actual[16];for(unsigned i=0;i<4;i++)get_uniform(program,vp_locations[i],actual+i*4);CHECK(!memcmp(expected,actual,sizeof(actual)));}
static void routed_failures(void){
 CvDrawRequest r=request();CHECK(CvProgramGateDestroy(r.gate));r.gate=NULL;
 CvProgramIdentity id={1,r.facts.context_generation,r.facts.program_generation,r.facts.link_generation,program,0};
 CvProgramRouter *router=CvProgramRouterCreate();CHECK(router);CvDrawGl gl={wglGetCurrentContext,glGetIntegerv,counted_get,counted_set,glFrontFace};CvApplyReport report;
 unsigned before=dispatches;counted_uploads=0;SetLastError(555);
 CHECK(!CvApplyRoutedDraw(router,&id,&r,&gl,inspect_dispatch,NULL,&report)&&!report.drawn&&dispatches==before&&!counted_uploads&&GetLastError()==555);PASS("unregistered program routing returns an explicit fault without unsafe unguarded dispatch");
 CHECK(CvProgramRouterRegister(router,&id));CvProgramIdentity unknown_context=id;unknown_context.context_generation=0;CHECK(!CvApplyRoutedDraw(router,&unknown_context,&r,&gl,inspect_dispatch,NULL,&report)&&!report.drawn&&dispatches==before);PASS("registered program alone cannot route a draw with unknown current context generation");
 r.facts.context_generation++;expected_during=r.facts.candidate_vp;counted_queries=counted_uploads=0;before=dispatches;SetLastError(555);
 CHECK(!CvApplyRoutedDraw(router,&id,&r,&gl,inspect_dispatch,NULL,&report)&&report.drawn&&!report.applied&&(report.reason&CV_APPLY_STALE_TARGET)&&dispatches==before+1&&!counted_queries&&!counted_uploads&&GetLastError()==777);PASS("stale context generation retains the original draw under its current registered gate");
 r.facts.context_generation=id.context_generation;r.facts.link_generation++;counted_queries=counted_uploads=0;before=dispatches;SetLastError(555);
 CHECK(!CvApplyRoutedDraw(router,&id,&r,&gl,inspect_dispatch,NULL,&report)&&report.drawn&&!report.applied&&(report.reason&CV_APPLY_STALE_TARGET)&&dispatches==before+1&&!counted_queries&&!counted_uploads);verify_matrix(r.facts.candidate_vp);PASS("stale linked executable cannot upload through a current program route");
 CHECK(CvProgramRouterDestroy(router));expected_during=NULL;
}
static void transaction_failures(void){
 CvDrawGl gl={wglGetCurrentContext,glGetIntegerv,counted_get,counted_set,glFrontFace};CvApplyReport report;
 {CvDrawRequest r=request();r.settings.enabled=0;expected_during=r.facts.candidate_vp;counted_queries=counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&!report.planned&&!report.applied&&!counted_queries&&!counted_uploads);CHECK(CvProgramGateDestroy(r.gate));PASS("disabled transaction dispatches once with zero uniform queries or uploads");}
 {CvDrawRequest r=request();r.settings=(CvSettings){1,0,0,0,0};expected_during=r.facts.candidate_vp;counted_queries=counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&!report.planned&&!counted_queries&&!counted_uploads);CHECK(CvProgramGateDestroy(r.gate));PASS("neutral transaction retains the no-query no-upload path");}
 {CvDrawRequest r=request();r.facts.verified_flags&=~CV_GAMEPLAY;expected_during=r.facts.candidate_vp;counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&report.reason==CV_APPLY_PLAN_REJECTED&&!counted_uploads);CHECK(CvProgramGateDestroy(r.gate));PASS("unknown or ADS eligibility cannot reach actual uniform writes");}
 {CvDrawRequest r=request();CvProgramPermit write={0};CHECK(CvProgramGateEnter(r.gate,CV_GATE_WRITE,0,&write)&&CvProgramGateSetLink(&write,observed_link_generation+1)&&CvProgramGateLeave(&write));expected_during=r.facts.candidate_vp;counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&report.reason==CV_APPLY_STALE_TARGET&&!counted_uploads);CHECK(CvProgramGateDestroy(r.gate));PASS("relinked program refuses a stale draw request before upload");}
 {CvDrawRequest r=request();r.context++;expected_during=r.facts.candidate_vp;counted_queries=counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&report.reason==CV_APPLY_STALE_TARGET&&!counted_queries&&!counted_uploads);CHECK(CvProgramGateDestroy(r.gate));PASS("different actual WGL context is rejected without touching a uniform");}
 {CvDrawRequest r=request();r.program++;expected_during=r.facts.candidate_vp;counted_queries=counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&report.reason==CV_APPLY_STALE_TARGET&&!counted_queries&&!counted_uploads);CHECK(CvProgramGateDestroy(r.gate));PASS("different active driver program is rejected before an invalid program query");}
 {CvDrawRequest r=request();r.locations[1]=r.locations[0];expected_during=r.facts.candidate_vp;counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&report.reason==CV_APPLY_ARGUMENT&&!counted_uploads);CHECK(CvProgramGateDestroy(r.gate));PASS("aliased uniform locations cannot authorize a matrix upload");}
 {CvDrawRequest r=request();float newer[16];projection(newer,36);set_matrix(vp_locations[0],4,newer);expected_during=newer;counted_uploads=0;CHECK(!execute(&r,&gl,&report)&&report.reason==CV_APPLY_SNAPSHOT&&report.poisoned&&!counted_uploads);verify_matrix(newer);CHECK(CvProgramGatePoisoned(r.gate)&&CvProgramGateDestroy(r.gate));PASS("stale observed matrix preserves newer actual driver values and poisons edits");}
 {CvDrawRequest r=request();expected_during=r.facts.candidate_vp;fault_uploads=0;upload_fault=1;CvDrawGl failed=gl;failed.uniform4=fault_set;CHECK(!execute(&r,&failed,&report)&&report.reason==CV_APPLY_UPLOAD&&report.restored&&report.poisoned&&!report.applied);verify_matrix(r.facts.candidate_vp);CHECK(CvProgramGateDestroy(r.gate));PASS("partial upload restores exact VP before the original draw executes");}
 {CvDrawRequest r=request();float changed[16];CvResult plan;CHECK(CriesViewmodelPlan(&r.facts,&r.settings,changed,&plan));expected_during=changed;CHECK(execute(&r,&gl,&report)&&report.applied&&report.restored&&!report.poisoned);verify_matrix(r.facts.candidate_vp);CHECK(CvProgramGateDestroy(r.gate));PASS("adjusted driver values visible only inside draw and original Win32 last-error preserved");}
 {CvDrawRequest r=request();float changed[16];CvResult plan;CHECK(CriesViewmodelPlan(&r.facts,&r.settings,changed,&plan));expected_during=changed;fault_uploads=0;upload_fault=2;CvDrawGl failed=gl;failed.uniform4=fault_set;CHECK(!execute(&r,&failed,&report)&&report.applied&&!report.restored&&report.poisoned&&(report.reason&CV_APPLY_RESTORE));CHECK(CvProgramGatePoisoned(r.gate));set_matrix(vp_locations[0],4,r.facts.candidate_vp);CHECK(CvProgramGateDestroy(r.gate));PASS("injected restore failure is reported and blocks further edits instead of claiming success");}
 expected_during=NULL;CHECK(glGetError()==GL_NO_ERROR);
}

typedef struct {
 HDC dc;HGLRC context;GLuint target;int locations[4];
 CvProgramRouter *router;CvProgramIdentity identity;
 HANDLE start,attempted,complete;float values[16];int okay;
} SharedRead;
static DWORD WINAPI shared_reader(LPVOID argument){
 SharedRead *j=argument;CHECK(wglMakeCurrent(j->dc,j->context));
 UseProgramFn use=(UseProgramFn)proc("glUseProgram");GetUniformfvFn query=(GetUniformfvFn)proc("glGetUniformfv");use(j->target);
 CHECK(WaitForSingleObject(j->start,5000)==WAIT_OBJECT_0);SetEvent(j->attempted);
 CvRouteReference reference={0};CHECK(CvProgramRouterReference(j->router,&j->identity,&reference));
 CvProgramPermit read={0};CHECK(CvProgramGateEnter(reference.gate,CV_GATE_READ,0,&read));
 for(unsigned i=0;i<4;i++)query(j->target,j->locations[i],j->values+i*4);
 CHECK(CvProgramGateLeave(&read)&&CvProgramRouterRelease(&reference));j->okay=glGetError()==GL_NO_ERROR;CHECK(wglMakeCurrent(NULL,NULL));SetEvent(j->complete);return 0;
}
static SharedRead *inside_read;
static int reader_should_wait;
static void concurrent_dispatch(void *argument){
 (void)argument;CHECK(GetLastError()==555);dispatches++;SetEvent(inside_read->start);
 CHECK(WaitForSingleObject(inside_read->attempted,5000)==WAIT_OBJECT_0);
 if(reader_should_wait)CHECK(WaitForSingleObject(inside_read->complete,60)==WAIT_TIMEOUT);
 else CHECK(WaitForSingleObject(inside_read->complete,5000)==WAIT_OBJECT_0);
 SetLastError(777);
}
static void concurrent_shared_read(HDC dc,HGLRC parent){
 typedef HGLRC(WINAPI *CreateContextAttribsFn)(HDC,HGLRC,const int*);
 CreateContextAttribsFn create=(CreateContextAttribsFn)proc("wglCreateContextAttribsARB");
 for(unsigned independent=0;independent<2;independent++){
  CvDrawRequest r=request();CHECK(CvProgramGateDestroy(r.gate));r.gate=NULL;
  CvProgramIdentity identity={1,r.facts.context_generation,r.facts.program_generation,r.facts.link_generation,program,0};
  CvProgramRouter *router=CvProgramRouterCreate();CHECK(router&&CvProgramRouterRegister(router,&identity));
  SharedRead job={0};job.router=router;job.identity=identity;job.identity.context_generation++;job.target=program;job.dc=dc;job.context=create(dc,parent,NULL);CHECK(job.context);
  GLuint separate=0;
  if(independent){
   LOAD(CreateShaderFn,CreateShader);LOAD(ShaderSourceFn,ShaderSource);LOAD(CompileShaderFn,CompileShader);LOAD(GetShaderivFn,GetShaderiv);LOAD(CreateProgramFn,CreateProgram);LOAD(AttachShaderFn,AttachShader);LOAD(LinkProgramFn,LinkProgram);LOAD(GetProgramivFn,GetProgramiv);LOAD(UseProgramFn,UseProgram);LOAD(GetUniformLocationFn,GetUniformLocation);
   const char *vs="#version 130\nuniform vec4 vp[4];void main(){gl_Position=vp[0]*gl_Vertex.x+vp[1]*gl_Vertex.y+vp[2]*gl_Vertex.z+vp[3]*gl_Vertex.w;}";const char *fs="#version 130\nvoid main(){gl_FragColor=vec4(1.0);}";
   GLuint vertex=CreateShader(CV_GL_VERTEX),fragment=CreateShader(CV_GL_FRAGMENT);ShaderSource(vertex,1,&vs,NULL);CompileShader(vertex);ShaderSource(fragment,1,&fs,NULL);CompileShader(fragment);GLint valid=0;GetShaderiv(vertex,0x8b81,&valid);CHECK(valid);GetShaderiv(fragment,0x8b81,&valid);CHECK(valid);
   separate=CreateProgram();AttachShader(separate,vertex);AttachShader(separate,fragment);LinkProgram(separate);GetProgramiv(separate,0x8b82,&valid);CHECK(valid);UseProgram(separate);
   for(unsigned i=0;i<4;i++){char name[16];snprintf(name,sizeof(name),"vp[%u]",i);job.locations[i]=GetUniformLocation(separate,name);CHECK(job.locations[i]>=0);set_matrix(job.locations[i],1,r.facts.candidate_vp+i*4);}
   UseProgram(program);job.identity.program_generation=observed_program_generation+100;job.identity.program=separate;CHECK(CvProgramRouterRegister(router,&job.identity));job.target=separate;
  }else memcpy(job.locations,vp_locations,sizeof(vp_locations));
  job.start=CreateEventW(NULL,TRUE,FALSE,NULL);job.attempted=CreateEventW(NULL,TRUE,FALSE,NULL);job.complete=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(job.start&&job.attempted&&job.complete);
  HANDLE worker=CreateThread(NULL,0,shared_reader,&job,0,NULL);CHECK(worker);inside_read=&job;reader_should_wait=!independent;
  CvDrawGl gl={wglGetCurrentContext,glGetIntegerv,get_uniform,set_matrix,glFrontFace};CvApplyReport report;unsigned before=dispatches;SetLastError(555);
  CHECK(CvApplyRoutedDraw(router,&identity,&r,&gl,concurrent_dispatch,NULL,&report)&&report.applied&&report.restored&&dispatches==before+1&&GetLastError()==777);
  CHECK(WaitForSingleObject(job.complete,5000)==WAIT_OBJECT_0&&WaitForSingleObject(worker,5000)==WAIT_OBJECT_0&&job.okay);CHECK(!memcmp(job.values,r.facts.candidate_vp,sizeof(job.values)));verify_matrix(r.facts.candidate_vp);
  CloseHandle(worker);CloseHandle(job.start);CloseHandle(job.attempted);CloseHandle(job.complete);CHECK(wglDeleteContext(job.context));CHECK(CvProgramRouterDestroy(router));
  if(separate){typedef void(APIENTRY *DeleteProgramFn)(GLuint);DeleteProgramFn delete_program=(DeleteProgramFn)proc("glDeleteProgram");delete_program(separate);}
  PASS(independent?"routed independent program query completes while FOV draw lease remains held":"routed shared-context uniform query waits for restore and sees only original VP");
 }
}

static void reject_actual_mat4(void){
 LOAD(CreateShaderFn,CreateShader);LOAD(ShaderSourceFn,ShaderSource);LOAD(CompileShaderFn,CompileShader);LOAD(GetShaderivFn,GetShaderiv);LOAD(CreateProgramFn,CreateProgram);LOAD(AttachShaderFn,AttachShader);LOAD(LinkProgramFn,LinkProgram);LOAD(GetProgramivFn,GetProgramiv);LOAD(UseProgramFn,UseProgram);LOAD(GetUniformLocationFn,GetUniformLocation);
 const char *vs="#version 130\nuniform mat4 matrix;void main(){gl_Position=matrix*gl_Vertex;}";const char *fs="#version 130\nvoid main(){gl_FragColor=vec4(1.0);}";
 GLuint vertex=CreateShader(CV_GL_VERTEX),fragment=CreateShader(CV_GL_FRAGMENT);ShaderSource(vertex,1,&vs,NULL);CompileShader(vertex);ShaderSource(fragment,1,&fs,NULL);CompileShader(fragment);GLint valid=0;GetShaderiv(vertex,0x8b81,&valid);CHECK(valid);GetShaderiv(fragment,0x8b81,&valid);CHECK(valid);
 GLuint matrix_program=CreateProgram();AttachShader(matrix_program,vertex);AttachShader(matrix_program,fragment);LinkProgram(matrix_program);GetProgramiv(matrix_program,0x8b82,&valid);CHECK(valid);
 CvDrawRequest r=request();r.program=matrix_program;UseProgram(matrix_program);GLint slot=GetUniformLocation(matrix_program,"matrix");CHECK(slot>=0);
 typedef void(APIENTRY *SetMat4)(GLint,GLsizei,GLboolean,const GLfloat*);SetMat4 set=(SetMat4)proc("glUniformMatrix4fv");set(slot,1,GL_FALSE,r.facts.candidate_vp);
 for(unsigned i=0;i<4;i++)r.locations[i]=slot+(int)i;
 CvDrawGl gl={wglGetCurrentContext,glGetIntegerv,counted_get,counted_set,glFrontFace};CvApplyReport report;expected_during=NULL;counted_uploads=0;
 CHECK(!execute(&r,&gl,&report)&&report.reason==CV_APPLY_SNAPSHOT&&report.poisoned&&!counted_uploads);
 float unchanged[16];get_uniform(matrix_program,slot,unchanged);CHECK(!memcmp(unchanged,r.facts.candidate_vp,sizeof(unchanged))&&glGetError()==GL_NO_ERROR);
 UseProgram(program);CHECK(CvProgramGateDestroy(r.gate));typedef void(APIENTRY *DeleteProgramFn)(GLuint);DeleteProgramFn remove=(DeleteProgramFn)proc("glDeleteProgram");remove(matrix_program);
 PASS("actual mat4 getter cannot overflow a column buffer or masquerade as a vec4 array");
}
int main(int argc,char **argv) {
#ifdef CV_PROFILE_BRIDGE_FIXTURE
 CvProfileSnapshot bridge_entry;CHECK(CvProfileRead(&bridge_entry,sizeof(bridge_entry))&&bridge_entry.settings.enabled==1&&bridge_entry.settings.target_vertical_degrees==0);
#endif
 CHECK(argc==2);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 HWND window=CreateWindowExA(0,"STATIC","Cries isolated viewmodel probe",WS_POPUP,-32000,-32000,W,H,NULL,NULL,GetModuleHandleA(NULL),NULL);CHECK(window);
 HDC dc=GetDC(window);CHECK(dc);PIXELFORMATDESCRIPTOR format={0};format.nSize=sizeof(format);format.nVersion=1;format.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;format.iPixelType=PFD_TYPE_RGBA;format.cColorBits=24;format.cDepthBits=24;
 int pixel=ChoosePixelFormat(dc,&format);CHECK(pixel&&SetPixelFormat(dc,pixel,&format));HGLRC bootstrap=wglCreateContext(dc);CHECK(bootstrap&&wglMakeCurrent(dc,bootstrap));PFNWGLCREATECONTEXTATTRIBSARBPROC create_compat=(PFNWGLCREATECONTEXTATTRIBSARBPROC)proc("wglCreateContextAttribsARB");const int compatibility[]={WGL_CONTEXT_MAJOR_VERSION_ARB,4,WGL_CONTEXT_MINOR_VERSION_ARB,5,WGL_CONTEXT_PROFILE_MASK_ARB,WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,0};HGLRC context=create_compat(dc,NULL,compatibility);CHECK(context&&wglMakeCurrent(dc,context)&&wglDeleteContext(bootstrap));
 const char *version=(const char*)glGetString(GL_VERSION);CHECK(version);
 LOAD(CreateShaderFn,CreateShader);LOAD(ShaderSourceFn,ShaderSource);LOAD(CompileShaderFn,CompileShader);LOAD(GetShaderivFn,GetShaderiv);LOAD(CreateProgramFn,CreateProgram);LOAD(AttachShaderFn,AttachShader);LOAD(LinkProgramFn,LinkProgram);LOAD(GetProgramivFn,GetProgramiv);LOAD(UseProgramFn,UseProgram);LOAD(GetUniformLocationFn,GetUniformLocation);
 set_matrix=(Uniform4fvFn)proc("glUniform4fv");set_color=(Uniform4fFn)proc("glUniform4f");get_uniform=(GetUniformfvFn)proc("glGetUniformfv");
 const char *vs="#version 130\nuniform vec4 vp[4];void main(){gl_Position=vp[0]*gl_Vertex.x+vp[1]*gl_Vertex.y+vp[2]*gl_Vertex.z+vp[3]*gl_Vertex.w;}";
 const char *fs="#version 130\nuniform vec4 color;void main(){gl_FragColor=color;}";
 GLuint vertex=CreateShader(0x8b31),fragment=CreateShader(0x8b30);ShaderSource(vertex,1,&vs,NULL);ShaderSource(fragment,1,&fs,NULL);CompileShader(vertex);CompileShader(fragment);GLint valid=0;GetShaderiv(vertex,0x8b81,&valid);CHECK(valid);GetShaderiv(fragment,0x8b81,&valid);CHECK(valid);
 program=CreateProgram();AttachShader(program,vertex);AttachShader(program,fragment);LinkProgram(program);GetProgramiv(program,0x8b82,&valid);CHECK(valid);UseProgram(program);
 for(unsigned i=0;i<4;i++){char name[16];snprintf(name,sizeof(name),"vp[%u]",i);vp_locations[i]=GetUniformLocation(program,name);CHECK(vp_locations[i]>=0);}color_location=GetUniformLocation(program,"color");CHECK(color_location>=0);
 observed_thread=GetCurrentThreadId();
 typedef void(APIENTRY *GetActiveUniformFn)(GLuint,GLuint,GLsizei,GLsizei*,GLint*,GLenum*,char*);
 /* GLchar is a char in this compatibility header. */
 GetActiveUniformFn GetActiveUniform=(GetActiveUniformFn)proc("glGetActiveUniform");
 GLint uniform_count=0;GetProgramiv(program,0x8b86,&uniform_count);
 for(unsigned i=0;i<2;i++){
  CvObservedCatalog entry={0};CHECK(CvObserverHash(vs,strlen(vs),entry.vertex));CHECK(CvObserverHash(fs,strlen(fs),entry.fragment));entry.matrix_name="vp";entry.role=CV_WEAPON;entry.transform_accepted=i==0;
  CvObserver *o=observers[i]=CvObserverCreate(&entry,1);CHECK(o);CvContextCreate(o,(uint64_t)(uintptr_t)context,0);CvMakeCurrent(o,observed_thread,(uint64_t)(uintptr_t)context,1);
  CvShaderCreate(o,observed_thread,vertex,CV_GL_VERTEX);CvShaderSource(o,observed_thread,vertex,vs,strlen(vs));CvShaderCompile(o,observed_thread,vertex);CvShaderCompileResult(o,observed_thread,vertex,1);
  CvShaderCreate(o,observed_thread,fragment,CV_GL_FRAGMENT);CvShaderSource(o,observed_thread,fragment,fs,strlen(fs));CvShaderCompile(o,observed_thread,fragment);CvShaderCompileResult(o,observed_thread,fragment,1);
  CvProgramCreate(o,observed_thread,program);CvProgramAttach(o,observed_thread,program,vertex,1);CvProgramAttach(o,observed_thread,program,fragment,1);CvProgramLink(o,observed_thread,program);CvProgramLinkResult(o,observed_thread,program,1);CvProgramUse(o,observed_thread,program);
  for(GLint index=0;index<uniform_count;index++){char name[96];GLsizei length=0;GLint size=0;GLenum type=0;GetActiveUniform(program,index,sizeof(name),&length,&size,&type,name);CvMatrixInterface(o,observed_thread,program,name,type,size);}
  for(unsigned column=0;column<4;column++){char name[16];snprintf(name,sizeof(name),"vp[%u]",column);CvUniformLocation(o,observed_thread,program,name,vp_locations[column]);}
  CvUniformLocation(o,observed_thread,program,"color",color_location);
 }

 cached_reset_setup();
 CvSettings s={0,0,0,0,0};render(s,CV_REQUIRED_FLAGS);memcpy(baseline,pixels,sizeof(pixels));Bounds base=bounds(baseline);save(argv[1],"original");PASS("baseline GPU image");
#ifdef CV_PROFILE_BRIDGE_FIXTURE
 s=bridge_entry.settings;render(s,CV_REQUIRED_FLAGS);protected_pixels();Bounds bridged=bounds(pixels);
 CHECK(fabs((bridged.x-base.x)-s.offset_x*W/2)<1.1&&fabs((bridged.y-base.y)-s.offset_y*H/2)<1.1);save(argv[1],"profile-bridge");PASS("managed JSON profile reaches native snapshot and actual GPU position with world and HUD unchanged");
#endif
 s=(CvSettings){1,0,0,0,0};render(s,CV_REQUIRED_FLAGS);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("neutral exact restoration");
 const char *names[4]={"left","right","up","down"};
 for(unsigned i=0;i<4;i++){s=(CvSettings){1,0,0,0,0};if(i<2)s.offset_x=i==0?-.1f:.1f;else s.offset_y=i==2?.1f:-.1f;render(s,CV_REQUIRED_FLAGS);protected_pixels();Bounds b=bounds(pixels);CHECK(b.count==base.count);CHECK(fabs((b.x-base.x)-s.offset_x*W/2)<.01);CHECK(fabs((b.y-base.y)-s.offset_y*H/2)<.01);save(argv[1],names[i]);PASS(names[i]);}
 s=(CvSettings){3,0,0,0,0};render(s,CV_REQUIRED_FLAGS);for(unsigned pi=0;pi<W*H;pi++)if(!foreground(baseline+pi*3)&&!foreground(pixels+pi*3))CHECK(!memcmp(baseline+pi*3,pixels+pi*3,3));Bounds mirrored=bounds(pixels);CHECK(mirrored.count==base.count&&fabs(mirrored.x-(W-1-base.x))<.01&&fabs(mirrored.y-base.y)<.01);GLint front_state=0;glGetIntegerv(GL_FRONT_FACE,&front_state);CHECK(front_state==GL_CCW);PASS("mirrored gun and arms preserve world HUD and restore front-face state");glEnable(GL_CULL_FACE);glCullFace(GL_BACK);render(s,CV_REQUIRED_FLAGS);Bounds culled_mirror=bounds(pixels);CHECK(culled_mirror.count>100);glGetIntegerv(GL_FRONT_FACE,&front_state);CHECK(front_state==GL_CCW);glDisable(GL_CULL_FACE);PASS("mirrored foreground survives backface culling without leaking winding");s=(CvSettings){1,0,0,44,0};render(s,CV_REQUIRED_FLAGS);protected_pixels();Bounds wide=bounds(pixels);CHECK(wide.count<base.count);save(argv[1],"fov44");PASS("wider vertical projection");
 s=(CvSettings){1,-.1f,.1f,44,0};render(s,CV_REQUIRED_FLAGS);protected_pixels();Bounds combined=bounds(pixels);
 CHECK(combined.count==wide.count);CHECK(fabs(combined.x-wide.x+16)<.01&&fabs(combined.y-wide.y-12)<.01);
 save(argv[1],"combined");PASS("both position axes combine independently with FOV");
 s=(CvSettings){1,0,0,36,0};
 s.target_vertical_degrees=36;render(s,CV_REQUIRED_FLAGS);protected_pixels();CHECK(bounds(pixels).count>base.count);save(argv[1],"fov36");PASS("narrower vertical projection");
 s=(CvSettings){1,.1f,-.1f,44,0};render(s,CV_REQUIRED_FLAGS&~CV_IDENTITY);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("diagnostic-only source catalog retains image");
 render(s,CV_REQUIRED_FLAGS&~CV_FULL_DEPTH_RESET);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));
 PASS("actual scissored clear retains original image");
 typedef HGLRC(WINAPI *CreateContextAttribsFn)(HDC,HGLRC,const int*);
 CreateContextAttribsFn CreateContextAttribs=(CreateContextAttribsFn)proc("wglCreateContextAttribsARB");
 HGLRC sibling=CreateContextAttribs(dc,context,NULL);CHECK(sibling);
 for(unsigned i=0;i<2;i++)CvContextCreate(observers[i],(uint64_t)(uintptr_t)sibling,(uint64_t)(uintptr_t)context);
 render(s,CV_REQUIRED_FLAGS);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("actual shared context denies temporary uniform edits");
 CHECK(wglDeleteContext(sibling));for(unsigned i=0;i<2;i++)CvContextDelete(observers[i],(uint64_t)(uintptr_t)sibling,1);
 render(s,CV_REQUIRED_FLAGS&~CV_GAMEPLAY);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("ADS presentation mode retains original image");
 render((CvSettings){0,0,0,0,0},CV_REQUIRED_FLAGS);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));save(argv[1],"restored");PASS("disabled restores original image");
 CHECK(restoration_checks>=50);PASS("VP and active program restored after every draw scope");CHECK(world_rejections>=10);PASS("same-source world projection excluded");
 CHECK(glGetError()==GL_NO_ERROR);glEnable(0xffffffffu);render((CvSettings){1,.1f,0,0,0},CV_REQUIRED_FLAGS);CHECK(glGetError()==GL_INVALID_ENUM);CHECK(glGetError()==GL_NO_ERROR);PASS("existing GL error preserved");
 CHECK(applied_transactions>10&&dispatches==restoration_checks);PASS("native application module performs adjusted draws and dispatches every fixture draw exactly once");
 use_reset_draw=1;render((CvSettings){1,.1f,-.1f,44,0},CV_REQUIRED_FLAGS);protected_pixels();CHECK(memcmp(baseline,pixels,sizeof(pixels))!=0);PASS("actual full-viewport scissored depth-reset DRAW supports routed position and FOV with protected world and HUD");
 render((CvSettings){1,.1f,-.1f,44,0},CV_REQUIRED_FLAGS&~CV_FULL_DEPTH_RESET);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("actual partially scissored reset DRAW retains original weapon image");use_reset_draw=0;
 use_cached_reset=1;render((CvSettings){1,.1f,-.1f,44,0},CV_REQUIRED_FLAGS);protected_pixels();CHECK(memcmp(baseline,pixels,sizeof(pixels))&&cached_calibrations==1&&cached_hits==1);PASS("actual calibrated reset packet drives routed FOV and both axes with protected scene and HUD");
 render((CvSettings){1,-.1f,.1f,36,0},CV_REQUIRED_FLAGS);protected_pixels();CHECK(memcmp(baseline,pixels,sizeof(pixels))&&cached_calibrations==1&&cached_hits==2);PASS("steady calibrated FOV frame performs no second full-depth readback");
 render((CvSettings){1,.1f,0,44,0},CV_REQUIRED_FLAGS&~CV_FULL_DEPTH_RESET);CHECK(!memcmp(baseline,pixels,sizeof(pixels))&&cached_calibrations==1&&cached_hits==2);PASS("partial current reset refuses old calibration without another diagnostic read");use_cached_reset=0;
 CHECK(CvProgramRouterDestroy(application_router));application_router=NULL;transaction_failures();routed_failures();reject_actual_mat4();concurrent_shared_read(dc,context);
 {typedef void(APIENTRY *DeleteProgramFn)(GLuint);typedef GLboolean(APIENTRY *IsProgramFn)(GLuint);DeleteProgramFn delete_program=(DeleteProgramFn)proc("glDeleteProgram");IsProgramFn is_program=(IsProgramFn)proc("glIsProgram");
  CvProgramIdentity identity;CHECK(CvObserverProgramIdentity(observers[0],observed_thread,program,&identity,sizeof(identity)));delete_program(program);for(unsigned i=0;i<2;i++)CvProgramDelete(observers[i],observed_thread,program);
  CHECK(is_program(program));CvProgramIdentity pending;CHECK(CvObserverProgramIdentity(observers[0],observed_thread,0,&pending,sizeof(pending))&&pending.pending_delete&&pending.program_generation==identity.program_generation);
  render((CvSettings){1,.1f,0,0,0},CV_REQUIRED_FLAGS);protected_pixels();CHECK(memcmp(baseline,pixels,sizeof(pixels))!=0);PASS("actual delete-pending bound executable still supports routed draw and exact restoration");
  UseProgram(0);for(unsigned i=0;i<2;i++)CvProgramUse(observers[i],observed_thread,0);CHECK(!is_program(program)&&!CvObserverProgramIdentity(observers[0],observed_thread,program,&pending,sizeof(pending)));
  CvRouteReference reference={0};CvProgramPermit write={0};CHECK(CvProgramRouterReference(application_router,&identity,&reference)&&CvProgramGateEnter(reference.gate,CV_GATE_WRITE,0,&write)&&CvProgramRouterRetire(&reference,&write)&&CvProgramGateLeave(&write)&&CvProgramRouterRelease(&reference));PASS("actual final unbind retires the same program and its routed gate");
 }
 printf("{\"passed\":%u,\"restorationChecks\":%u,\"sameSourceWorldRejections\":%u,\"glVersion\":\"%s\",\"runtimeIntegrated\":false,\"scope\":\"Owned native draw-transaction OpenGL fixture; no installed host application or game acceptance\"}\n",passed,restoration_checks,world_rejections,version);
 if(application_router)CHECK(CvProgramRouterDestroy(application_router));
 CHECK(CvProgramGateDestroy(cached_program_gate)&&CvProgramGateDestroy(cached_geometry_gate));CvResetCacheDestroy(reset_cache);
 for(unsigned i=0;i<2;i++)CvObserverDestroy(observers[i]);
 wglMakeCurrent(NULL,NULL);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);return 0;
}
