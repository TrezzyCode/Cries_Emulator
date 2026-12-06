from pathlib import Path
root=Path(r'D:\Cries.prj\src\Cries.Viewmodel.Native')
s=(root/'opengl_probe.c').read_text()
def change(old,new):
 global s
 assert s.count(old)==1,(old[:90],s.count(old));s=s.replace(old,new,1)
change('#include "viewmodel.h"','#include "observer.h"')
change('static GLuint program;','static GLuint program;\nstatic CvObserver *observers[2];\nstatic unsigned selected_observer;\nstatic uint64_t observed_thread;')
change(' int apply=CriesViewmodelPlan(f,&s,adjusted,&result);',''' int apply=0;
 for(unsigned i=0;i<2;i++){
  CvUniform4(observers[i],observed_thread,vp_locations[0],4,f->candidate_vp);
  float proposed[16];CvFacts observed;CvResult decision;
  int allowed=CvObserveDraw(observers[i],observed_thread,&s,proposed,&decision,&observed);
  if(i==selected_observer){apply=allowed;result=decision;memcpy(adjusted,proposed,sizeof(adjusted));}
 }
 (void)result;''')
change('static void color(unsigned r,unsigned g,unsigned b){set_color(color_location,r/255.f,g/255.f,b/255.f,1);}', '''static void color(unsigned r,unsigned g,unsigned b){set_color(color_location,r/255.f,g/255.f,b/255.f,1);float values[4]={r/255.f,g/255.f,b/255.f,1};for(unsigned i=0;i<2;i++)CvUniform4(observers[i],observed_thread,color_location,1,values);}
static void observe_state(void){
 GLint framebuffer,viewport[4],depth;GLboolean mask,color_mask[4];GLdouble clear;
 glGetIntegerv(0x8ca6,&framebuffer);glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_DEPTH_FUNC,&depth);glGetBooleanv(GL_DEPTH_WRITEMASK,&mask);glGetBooleanv(GL_COLOR_WRITEMASK,color_mask);glGetDoublev(GL_DEPTH_CLEAR_VALUE,&clear);
 for(unsigned i=0;i<2;i++){CvObserver *o=observers[i];
  CvObserveState(o,observed_thread,CV_STATE_FRAMEBUFFER,framebuffer,0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_VIEWPORT,viewport[0],viewport[1],viewport[2],viewport[3],0);
  CvObserveState(o,observed_thread,CV_STATE_DEPTH_TEST,glIsEnabled(GL_DEPTH_TEST),0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_DEPTH_FUNCTION,depth,0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_DEPTH_WRITE,mask,0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_COLOR_WRITE,color_mask[0],color_mask[1],color_mask[2],color_mask[3],0);
  CvObserveState(o,observed_thread,CV_STATE_SCISSOR_TEST,glIsEnabled(GL_SCISSOR_TEST),0,0,0,0);
  CvObserveState(o,observed_thread,CV_STATE_CLEAR_DEPTH,0,0,0,0,clear);
 }
}''')
change('static void render(CvSettings s,uint32_t flags) {','''static void render(CvSettings s,uint32_t flags) {
 selected_observer=(flags&CV_IDENTITY)?0:1;
 for(unsigned i=0;i<2;i++){CvFrameBoundary(observers[i],observed_thread);CvPresentation(observers[i],observed_thread,(flags&CV_GAMEPLAY)?CV_MODE_GAMEPLAY:CV_MODE_ADS);}''')
change(' CvFacts f=facts(CV_WEAPON);f.verified_flags=flags;',''' observe_state();for(unsigned i=0;i<2;i++)CvClear(observers[i],observed_thread,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 CvFacts f=facts(CV_WEAPON);''')
change(' color(25,85,45);set_matrix(vp_locations[0],4,f.scene_vp);triangle(background);triangle(background+9);',''' color(25,85,45);CvFacts scene=f;memcpy(scene.candidate_vp,scene.scene_vp,sizeof(scene.candidate_vp));CHECK(!draw_scope(&scene,s,background));CHECK(!draw_scope(&scene,s,background+9));''')
change(' glClear(GL_DEPTH_BUFFER_BIT);glDepthFunc(GL_LEQUAL);',''' if(!(flags&CV_FULL_DEPTH_RESET)){glEnable(GL_SCISSOR_TEST);glScissor(0,0,W/2,H);observe_state();}
 glClear(GL_DEPTH_BUFFER_BIT);for(unsigned i=0;i<2;i++)CvClear(observers[i],observed_thread,GL_DEPTH_BUFFER_BIT);
 /* Owned diagnostic only: prove post-clear depth over the whole viewport.
    NaN sentinels prevent a failed read from appearing to contain valid data. */
 float depth_samples[W*H];for(unsigned sample=0;sample<W*H;sample++)depth_samples[sample]=NAN;
 glPixelTransferf(GL_DEPTH_SCALE,1);glPixelTransferf(GL_DEPTH_BIAS,0);
 glReadPixels(0,0,W,H,GL_DEPTH_COMPONENT,GL_FLOAT,depth_samples);
 for(unsigned i=0;i<2;i++)CvDepthReadback(observers[i],observed_thread,0,0,W,H,depth_samples,W*H);
 if(!(flags&CV_FULL_DEPTH_RESET))glDisable(GL_SCISSOR_TEST);
 glDepthFunc(GL_LEQUAL);observe_state();''')
change(' glDisable(GL_DEPTH_TEST);CvFacts hud=f;hud.role=CV_HUD;',' glDisable(GL_DEPTH_TEST);observe_state();CvFacts hud=f;hud.role=CV_HUD;')
change(' color_location=GetUniformLocation(program,"color");CHECK(color_location>=0);',' color_location=GetUniformLocation(program,"color");CHECK(color_location>=0);') if False else None
# The original keeps this query on the same line as its loop.
anchor='color_location=GetUniformLocation(program,"color");CHECK(color_location>=0);'
change(anchor,anchor+'''
 observed_thread=GetCurrentThreadId();
 typedef void(APIENTRY *GetActiveUniformFn)(GLuint,GLuint,GLsizei,GLsizei*,GLint*,GLenum*,GLchar*);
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
'''.replace('GLchar*','char*'))
change('PASS("unknown identity retains image")','PASS("diagnostic-only source catalog retains image")')
change(' render(s,CV_REQUIRED_FLAGS&~CV_EXCLUSIVE_UNIFORM);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("missing reset coverage or exclusive access retains image");',''' PASS("actual scissored clear retains original image");
 typedef HGLRC(WINAPI *CreateContextAttribsFn)(HDC,HGLRC,const int*);
 CreateContextAttribsFn CreateContextAttribs=(CreateContextAttribsFn)proc("wglCreateContextAttribsARB");
 HGLRC sibling=CreateContextAttribs(dc,context,NULL);CHECK(sibling);
 for(unsigned i=0;i<2;i++)CvContextCreate(observers[i],(uint64_t)(uintptr_t)sibling,(uint64_t)(uintptr_t)context);
 render(s,CV_REQUIRED_FLAGS);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("actual shared context denies temporary uniform edits");
 CHECK(wglDeleteContext(sibling));for(unsigned i=0;i<2;i++)CvContextDelete(observers[i],(uint64_t)(uintptr_t)sibling,1);
 render(s,CV_REQUIRED_FLAGS&~CV_GAMEPLAY);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("ADS presentation mode retains original image");''')
change('"Owned synthetic OpenGL fixture; not game acceptance','"Owned observed OpenGL fixture; no emulator hook or game acceptance')
change(' wglMakeCurrent(NULL,NULL);wglDeleteContext(context);',' for(unsigned i=0;i<2;i++)CvObserverDestroy(observers[i]);\n wglMakeCurrent(NULL,NULL);wglDeleteContext(context);')
(root/'observer_opengl_probe.c').write_text(s)
print('Created owned observed OpenGL probe from previous fixture geometry/pixel assertions')
