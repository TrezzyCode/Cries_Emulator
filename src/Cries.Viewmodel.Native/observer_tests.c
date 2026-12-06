#include "observer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef CV_RELEASE_VIEWMODEL
#include <windows.h>
#undef interface
#endif
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
#define PASS(s) do{passed++;printf("PASS %s\n",s);}while(0)
#ifdef CV_TRAINING_PREVIEW
#define TEST_CONTEXT_LIMIT 16
#define TEST_SHADER_LIMIT 1024
#else
#define TEST_CONTEXT_LIMIT 8
#define TEST_SHADER_LIMIT 64
#endif
static unsigned passed;
static unsigned fixture_role_flags;
static const char vertex[]="owned fixture vertex",fragment[]="owned fixture fragment";
static const int locations[4]={4,19,31,57};
static const uint64_t thread=71,context=0x12345;
static const uint32_t prog=51,vs=19,fs=23;
static CvSettings settings={1,.073f,-.073f,44.2f,0};
static float depth[320*240];
static float out[16];static CvFacts facts;static CvResult result;
static void projection(float m[16],double fov){memset(m,0,16*sizeof(float));double y=1/tan(fov*3.141592653589793/360);m[0]=(float)(y*.75);m[5]=(float)y;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
static CvObservedCatalog catalog(int accepted){CvObservedCatalog c={0};CHECK(CvObserverHash(vertex,strlen(vertex),c.vertex));CHECK(CvObserverHash(fragment,strlen(fragment),c.fragment));c.matrix_name="vp";c.role=CV_WEAPON|fixture_role_flags;c.transform_accepted=accepted;return c;}
static void matrix(CvObserver *o,double fov){float m[16];projection(m,fov);CvUniform4(o,thread,locations[0],4,m);}
static int draw(CvObserver *o){return CvObserveDraw(o,thread,&settings,out,&result,&facts);}
static void interface(CvObserver *o){CvMatrixInterface(o,thread,prog,"vp",CV_GL_FLOAT_VEC4,4);for(unsigned i=0;i<4;i++){char name[24];snprintf(name,sizeof(name),"vp[%u]",i);CvUniformLocation(o,thread,prog,name,locations[i]);}}
static void link(CvObserver *o){CvProgramLink(o,thread,prog);CvProgramLinkResult(o,thread,prog,1);interface(o);CvProgramUse(o,thread,prog);}
static void shaders(CvObserver *o){CvShaderCreate(o,thread,vs,CV_GL_VERTEX);CvShaderSource(o,thread,vs,vertex,strlen(vertex));CvShaderCompile(o,thread,vs);CvShaderCompileResult(o,thread,vs,1);CvShaderCreate(o,thread,fs,CV_GL_FRAGMENT);CvShaderSource(o,thread,fs,fragment,strlen(fragment));CvShaderCompile(o,thread,fs);CvShaderCompileResult(o,thread,fs,1);}
static void state(CvObserver *o,unsigned skip){
 for(unsigned key=CV_STATE_FRAMEBUFFER;key<=CV_STATE_CLEAR_DEPTH;key++)if(key!=skip){int a=1,b=0,c=0,d=0;double scalar=0;
  switch(key){case CV_STATE_FRAMEBUFFER:a=0;break;case CV_STATE_VIEWPORT:a=b=0;c=320;d=240;break;case CV_STATE_DEPTH_FUNCTION:a=CV_GL_LEQUAL;break;case CV_STATE_COLOR_WRITE:a=b=c=d=1;break;case CV_STATE_SCISSOR_TEST:a=0;break;case CV_STATE_CLEAR_DEPTH:scalar=1;break;default:break;}
  CvObserveState(o,thread,key,a,b,c,d,scalar);
 }
}
static CvObserver *fixture(int accepted,unsigned skip){CvObservedCatalog entry=catalog(accepted);CvObserver *o=CvObserverCreate(&entry,1);CHECK(o);CvContextCreate(o,context,0);CvMakeCurrent(o,thread,context,1);CvPresentation(o,thread,CV_MODE_GAMEPLAY);shaders(o);CvProgramCreate(o,thread,prog);CvProgramAttach(o,thread,prog,vs,1);CvProgramAttach(o,thread,prog,fs,1);link(o);state(o,skip);return o;}
static void ready(CvObserver *o){CvFrameBoundary(o,thread);matrix(o,60);CHECK(!draw(o));CvClear(o,thread,CV_GL_DEPTH_BUFFER_BIT);CvDepthReadback(o,thread,0,0,320,240,depth,320*240);matrix(o,40);}
static void retained(CvObserver *o,unsigned reason){CHECK(!draw(o));if(!(result.reason&reason))fprintf(stderr,"expected reason %u, actual %u, flags %u\n",reason,result.reason,facts.verified_flags);CHECK(result.reason&reason);}
static void depth_draw_prefix(CvObserver *o,int box_width){
 CvFrameBoundary(o,thread);matrix(o,60);CHECK(!draw(o));
 CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,0,0,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x207,0,0,0,0);
 if(box_width>=0)CvObserveState(o,thread,CV_STATE_SCISSOR_BOX,0,0,box_width,240,0);
 CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,1,0,0,0,0);
}
static void after_depth_draw(CvObserver *o){CvObserveState(o,thread,CV_STATE_COLOR_WRITE,1,1,1,1,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,CV_GL_LEQUAL,0,0,0,0);CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,0,0,0,0,0);matrix(o,40);}
static void affine_ui(CvObserver *o,int kind){
 const uint32_t ui=80,ui_fs=81;const char source[]="distinct owned affine UI";
 CvExecutableIdentity existing;if(!CvObserverExecutableIdentity(o,thread,ui,&existing,sizeof(existing))){
 CvShaderCreate(o,thread,ui_fs,CV_GL_FRAGMENT);CvShaderSource(o,thread,ui_fs,source,sizeof(source)-1);CvShaderCompile(o,thread,ui_fs);CvShaderCompileResult(o,thread,ui_fs,1);
 CvProgramCreate(o,thread,ui);CvProgramAttach(o,thread,ui,vs,1);CvProgramAttach(o,thread,ui,ui_fs,1);CvProgramLink(o,thread,ui);CvProgramLinkResult(o,thread,ui,1);CvProgramUse(o,thread,ui);
 if(kind!=1){CvMatrixInterface(o,thread,ui,"hlslcc_mtx4x4unity_MatrixVP",CV_GL_FLOAT_VEC4,4);for(unsigned i=0;i<4;i++){char name[96];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_MatrixVP[%u]",i);CvUniformLocation(o,thread,ui,name,locations[i]);}}
 }CvProgramUse(o,thread,ui);
 float m[16]={0};m[0]=m[5]=m[10]=m[15]=1;if(kind==2)m[5]=NAN;if(kind==3)m[5]=0;CvUniform4(o,thread,locations[0],4,m);
 CHECK(!CvObserveSceneReference(o,thread));CvProgramUse(o,thread,prog);
}
int main(void){
 for(unsigned i=0;i<320*240;i++)depth[i]=1.f;
 for(unsigned variant=0;variant<8;variant++){
  fixture_role_flags=variant==1?0:CV_ROLE_ALLOW_DEPTH_ONLY;CvObserver *o=fixture(1,0);fixture_role_flags=0;
  if(variant!=2)ready(o);else{matrix(o,60);CHECK(!draw(o));}
  CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,variant==3?1:0,0,0);matrix(o,variant==4?60:40);
  if(variant==5)CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);
  if(variant==6)CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x201,0,0,0,0);
  if(variant==7){CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,1,0,0,0,0);CvObserveState(o,thread,CV_STATE_SCISSOR_BOX,0,0,319,240,0);}
  if(variant==0){CHECK(draw(o)&&facts.verified_flags==(CV_REQUIRED_FLAGS|CV_DEPTH_ONLY_PASS));CvObserveState(o,thread,CV_STATE_COLOR_WRITE,1,1,1,1,0);CHECK(draw(o)&&facts.verified_flags==CV_REQUIRED_FLAGS);}
  else CHECK(!draw(o));CvObserverDestroy(o);PASS("reviewed depth-only prepass and following color pass retain real reset; unreviewed partial-color masked-depth world-lens LESS and partial-scissor cases refuse");
 }
 for(unsigned variant=0;variant<6;variant++){
  CvObserver *o=fixture(1,0);ready(o);float fs[16];projection(fs,2*atan(tan(60*3.141592653589793/360)/1.7769014)*180/3.141592653589793);
  if(variant==1)fs[0]*=1.5862566f/1.7769014f;if(variant==2)fs[12]=.01f;if(variant==3){projection(fs,60);}if(variant==4){CvFrameBoundary(o,thread);}
  CvUniform4(o,thread,locations[0],4,fs);
  if(variant==0||variant==5){CHECK(draw(o));if(variant==5){CvFrameBoundary(o,thread);matrix(o,60);CHECK(!draw(o));CvClear(o,thread,CV_GL_DEPTH_BUFFER_BIT);CvDepthReadback(o,thread,0,0,320,240,depth,320*240);matrix(o,40);CHECK(draw(o));}}
  else if(variant==1){float world[16];projection(world,60);CHECK(CriesViewmodelForegroundRelation(world,fs,NULL)==7);}else CHECK(!draw(o));CvObserverDestroy(o);PASS("observed FS lens applies with real reset and recovers standard rifle; mismatched axes camera centers world lens or missing reset still refuse");
 }
 for(unsigned variant=0;variant<5;variant++){
  fixture_role_flags=variant==1?0:CV_ROLE_ALLOW_DEPTH_LESS;CvObserver *o=fixture(1,0);fixture_role_flags=0;
  if(variant!=2)ready(o);else{matrix(o,60);CHECK(!draw(o));}
  CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x201,0,0,0,0);matrix(o,variant==3?60:40);
  if(variant==4)CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);
  if(variant==0)CHECK(draw(o)&&facts.verified_flags==(CV_REQUIRED_FLAGS|CV_LESS_DEPTH_TEST));else CHECK(!draw(o));
  CvObserverDestroy(o);PASS("LESS depth-writing foreground requires explicit source capability, real reset and foreground camera; capability never authorizes masked draw");
 }
 for(unsigned variant=0;variant<4;variant++){
  fixture_role_flags=variant==3?0:CV_ROLE_ALLOW_DEPTH_MASKED;CvObserver *o=fixture(1,0);fixture_role_flags=0;
  if(variant!=1)ready(o);else{matrix(o,60);CHECK(!draw(o));}CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);matrix(o,variant==2?60:40);
  if(variant==0){CHECK(draw(o)&&facts.verified_flags==(CV_REQUIRED_FLAGS|CV_COLOR_ONLY_PASS));}else CHECK(!draw(o));
  CvObserverDestroy(o);PASS("only explicitly reviewed color pass can use depth writes OFF; real reset and distinct foreground camera remain required");
 }
#ifdef CV_RELEASE_VIEWMODEL
 for(unsigned variant=0;variant<7;variant++){
  CvObserver *o=fixture(1,0);affine_ui(o,1);CvFrameBoundary(o,thread);
  CvObserveState(o,thread,CV_STATE_COLOR_WRITE,variant==1?0:1,1,1,0,0);
  if(variant==2)CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);
  matrix(o,60);int world=CvObserveSceneReference(o,thread);CHECK(world==(variant==1||variant==2?0:1));
  CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);
  float effect[16];projection(effect,variant==5?59:60);effect[10]=-1.000002f;effect[14]=-.000002f;
  if(variant==3)effect[14]=NAN;if(variant==4)effect[12]=.1f;
  CvUniform4(o,thread,locations[0],4,effect);CHECK(!CvObserveSceneReference(o,thread));affine_ui(o,1);
  CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);
  if(variant!=6){CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,0,0,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x207,0,0,0,0);CvDepthResetDrawReadback(o,thread,0,0,320,240,depth,320*240);}
  after_depth_draw(o);fprintf(stderr,"RGB test variant=%u\n",variant);if(variant==0)CHECK(draw(o)&&CvObserverCameraRecoveries(o)>0);else CHECK(!draw(o));
  CvObserverDestroy(o);PASS("RGB opaque world plus depth-only transparent projection preserves camera only; missing RGB/depth/reset or changed X/Y/W and nonfinite depth still refuse");
 }
 for(unsigned variant=0;variant<9;variant++){
  CvObserver *o=fixture(1,0);affine_ui(o,1);CvProgramUse(o,thread,prog);CvFrameBoundary(o,thread);
  if(variant==4)CvObserveState(o,thread,CV_STATE_FRAMEBUFFER,3,0,0,0,0);
  matrix(o,variant==8?75:60);CHECK(CvObserveSceneReference(o,thread)==(variant==4?0:1));
  if(variant==4)CvObserveState(o,thread,CV_STATE_FRAMEBUFFER,0,0,0,0,0);
  CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);CvProgramUse(o,thread,80);CHECK(!CvObserveSceneReference(o,thread));CvProgramUse(o,thread,prog);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);
  if(variant==1)Sleep(120);if(variant==2)CvFrameBoundary(o,thread);if(variant==3)CvObserveState(o,thread,CV_STATE_VIEWPORT,0,0,319,240,0);if(variant==7)CvClear(o,thread,0x4000);
  if(variant!=5){CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,0,0,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x207,0,0,0,0);CvDepthResetDrawReadback(o,thread,0,0,variant==3?319:320,240,depth,(variant==3?319:320)*240);}
  after_depth_draw(o);
  if(variant==8)matrix(o,2*atan(tan(75*3.141592653589793/360)/1.5862566)*180/3.141592653589793);
  if(variant==0||variant==6||variant==8){CHECK(draw(o)&&CvObserverCameraRecoveries(o)>0);if(variant==6){CvProgramUse(o,thread,80);CHECK(!CvObserveSceneReference(o,thread));CvProgramUse(o,thread,prog);CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,0,0,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x207,0,0,0,0);CvDepthResetDrawReadback(o,thread,0,0,320,240,depth,320*240);after_depth_draw(o);CHECK(!draw(o));}}
  else CHECK(!draw(o));
  CvObserverDestroy(o);PASS("fresh opaque camera survives unsupported UI only with same target/viewport, lifetime, frame and independently measured one-use reset");
 }
#endif
 {CvObserver *o=fixture(1,0);affine_ui(o,0);ready(o);CvProgramUse(o,thread,80);float m[16];projection(m,40);CvUniform4(o,thread,locations[0],4,m);CHECK(!CvObserverCurrentRole(o,thread));CvFacts diagnostic;double metrics[4];CHECK(CvObserverEffectDiagnostic(o,thread,&diagnostic,metrics)&&!diagnostic.verified_flags);CHECK(!CvObserveSceneReference(o,thread));CHECK(!CvObserverCurrentRole(o,thread));CvProgramUse(o,thread,prog);matrix(o,40);CHECK(draw(o)&&facts.verified_flags==CV_REQUIRED_FLAGS);CvObserverDestroy(o);PASS("unadmitted depth-writing normal foreground material retains prior reset but gains no catalog role or transform");}
 for(unsigned bad=0;bad<3;bad++){CvObserver *o=fixture(1,0);affine_ui(o,0);ready(o);CvProgramUse(o,thread,80);float m[16];projection(m,bad==0?39:40);if(bad==1)m[12]=.1f;if(bad==2){float copy[16];memcpy(copy,m,sizeof(m));for(unsigned row=0;row<4;row++){m[row]=(float)(cos(.3)*copy[row]-sin(.3)*copy[8+row]);m[8+row]=(float)(sin(.3)*copy[row]+cos(.3)*copy[8+row]);}}CvUniform4(o,thread,locations[0],4,m);CHECK(!CvObserveSceneReference(o,thread));CvProgramUse(o,thread,prog);matrix(o,40);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("depth-writing material with wrong focal ratio center or excessive rotation still terminates interval");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);matrix(o,60);CvFacts diagnostic;double metrics[4];CHECK(CvObserverEffectDiagnostic(o,thread,&diagnostic,metrics)&&!diagnostic.verified_flags&&metrics[2]==0);uint64_t sequence=diagnostic.draw_sequence;CHECK(CvObserverEffectDiagnostic(o,thread,&diagnostic,metrics)&&sequence==diagnostic.draw_sequence);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);CHECK(CvObserverEffectDiagnostic(o,thread,&diagnostic,metrics)&&diagnostic.verified_flags==64);matrix(o,40);CHECK(draw(o));CvObserverDestroy(o);PASS("effect snapshot distinguishes depth-write blocker without ticking or changing reset permission");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);float m[16];projection(m,60);m[12]=.1f;CvUniform4(o,thread,locations[0],4,m);CvFacts diagnostic;double metrics[4];CHECK(CvObserverEffectDiagnostic(o,thread,&diagnostic,metrics)&&diagnostic.verified_flags==8192&&metrics[2]>1e-6);CHECK(!CvObserveSceneReference(o,thread));CHECK(!CvObserverEffectDiagnostic(o,thread,&diagnostic,metrics));CvObserverDestroy(o);PASS("effect snapshot reports actual center mismatch and never recreates an ended interval");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);matrix(o,60);CHECK(!CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);matrix(o,40);CHECK(draw(o)&&facts.verified_flags==CV_REQUIRED_FLAGS);CvObserverDestroy(o);PASS("same-center perspective effect without depth writes preserves prior real reset for later gun and hands");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);float m[16];projection(m,60);m[12]=.1f;CvUniform4(o,thread,locations[0],4,m);CHECK(!CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);matrix(o,40);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("different-center perspective effect cannot retain a reset interval");}
 {CvObserver *o=fixture(1,0);affine_ui(o,0);ready(o);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);affine_ui(o,0);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);matrix(o,40);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("orthographic HUD still terminates reset even when it does not write depth");}
 {CvObserver *o=fixture(1,0);matrix(o,60);CHECK(CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);CHECK(!CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,0,0,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x207,0,0,0,0);CvDepthResetDrawReadback(o,thread,0,0,320,240,depth,320*240);after_depth_draw(o);CHECK(draw(o)&&facts.verified_flags==CV_REQUIRED_FLAGS);CvObserverDestroy(o);PASS("exact same perspective VP with depth writes masked retains earlier camera before measured full reset");}
 {CvObserver *o=fixture(1,0);matrix(o,60);CHECK(CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);matrix(o,59);CHECK(!CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);CvClear(o,thread,CV_GL_DEPTH_BUFFER_BIT);CvDepthReadback(o,thread,0,0,320,240,depth,320*240);matrix(o,40);CHECK(!draw(o));CvObserverDestroy(o);PASS("changed depth-masked VP cannot borrow the preceding opaque camera");}
 {CvObserver *o=fixture(1,0);matrix(o,60);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);CHECK(!CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);CvClear(o,thread,CV_GL_DEPTH_BUFFER_BIT);CvDepthReadback(o,thread,0,0,320,240,depth,320*240);matrix(o,40);CHECK(!draw(o));CvObserverDestroy(o);PASS("depth-masked draw without earlier world evidence does not manufacture a camera");}
 {CvObserver *o=fixture(1,0);ready(o);matrix(o,60);CHECK(!CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,1,0,0,0,0);matrix(o,40);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("depth-writing world draw after reset still invalidates the weapon interval");}
 {CvObserver *o=fixture(1,0);affine_ui(o,0);matrix(o,60);CHECK(CvObserveSceneReference(o,thread));affine_ui(o,0);CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,1,0,0,0,0);CvObserveState(o,thread,CV_STATE_SCISSOR_BOX,0,0,320,240,0);CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,0,0,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x207,0,0,0,0);CvDepthResetDrawReadback(o,thread,0,0,320,240,depth,320*240);after_depth_draw(o);CHECK(draw(o)&&facts.verified_flags==CV_REQUIRED_FLAGS);CvObserverDestroy(o);PASS("distinct reflected affine UI before reset preserves world reference without supplying one; scissor setup keeps camera but not coverage");}
 {CvObserver *o=fixture(1,0);affine_ui(o,0);ready(o);affine_ui(o,0);matrix(o,40);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("affine HUD after reset still ends weapon modification interval");}
 for(int kind=0;kind<4;kind++){CvObserver *o=fixture(1,0);affine_ui(o,kind);if(kind){matrix(o,60);CHECK(CvObserveSceneReference(o,thread));}affine_ui(o,kind);CvClear(o,thread,CV_GL_DEPTH_BUFFER_BIT);CvDepthReadback(o,thread,0,0,320,240,depth,320*240);matrix(o,40);CHECK(!draw(o));CvObserverDestroy(o);PASS("absent perspective reference or unreflected nonfinite singular UI cannot authorize weapon changes");}
 unsigned char hash[32],expected[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
 CHECK(CvObserverHash("abc",3,hash)&&!memcmp(hash,expected,32));PASS("SHA256 uses the system provider and matches known vector");
 {CvObserver *o=fixture(1,0);ready(o);CHECK(draw(o)&&facts.verified_flags==CV_REQUIRED_FLAGS);CHECK(facts.scene_sequence<facts.reset_sequence&&facts.reset_sequence<facts.draw_sequence);float original[16];projection(original,40);CHECK(!memcmp(original,facts.candidate_vp,sizeof(original)));CHECK(memcmp(out,original,sizeof(out)));CvObserverDestroy(o);PASS("complete owned event prefix derives all planner evidence");}
 {CvObserver *o=fixture(1,0);ready(o);CHECK(draw(o));CvSettings neutral={1,0,0,0,0};CHECK(!CvObserveDraw(o,thread,&neutral,out,&result,&facts)&&result.reason==CV_NEUTRAL);CHECK(!memcmp(out,facts.candidate_vp,sizeof(out)));CvObserverDestroy(o);PASS("planning does not mutate observed original uniform history");}
 {CvObserver *o=CvObserverCreate(NULL,0);CHECK(o);CvContextCreate(o,context,0);CvMakeCurrent(o,thread,context,1);shaders(o);CvProgramCreate(o,thread,prog);CvProgramAttach(o,thread,prog,vs,1);CvProgramAttach(o,thread,prog,fs,1);link(o);state(o,0);ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("empty default catalog cannot recognize a weapon");}
 {CvObserver *o=fixture(0,0);ready(o);CHECK(CvObserverCurrentRole(o,thread)==CV_WEAPON);retained(o,CV_BAD_IDENTITY);CHECK(!(facts.verified_flags&CV_IDENTITY));CvObserverLoss(o);CHECK(!CvObserverCurrentRole(o,thread));CvObserverDestroy(o);PASS("diagnostic role annotations do not grant admission and lost history removes current role");}
 for(unsigned mode=CV_MODE_UNKNOWN;mode<=CV_MODE_MENU;mode++)if(mode!=CV_MODE_GAMEPLAY){CvObserver *o=fixture(1,0);CvPresentation(o,thread,mode);ready(o);retained(o,CV_NOT_GAMEPLAY);CvObserverDestroy(o);PASS(mode==CV_MODE_ADS?"ADS retains original even with matching weapon program":mode==CV_MODE_MENU?"menu retains original":"unknown presentation state retains original");}
 for(unsigned skip=CV_STATE_FRAMEBUFFER;skip<=CV_STATE_CLEAR_DEPTH;skip++){CvObserver *o=fixture(1,skip);ready(o);CHECK(!draw(o));CHECK(!(facts.verified_flags&CV_DRAW_STATE)||!(facts.verified_flags&CV_FULL_DEPTH_RESET));CvObserverDestroy(o);PASS("missing explicitly observed state blocks transform");}
 {CvObserver *o=fixture(1,0);CvObserveState(o,thread,CV_STATE_CLEAR_DEPTH,0,0,0,0,.5);ready(o);retained(o,CV_NO_COVERAGE);CvObserverDestroy(o);PASS("non-far depth clear is not a full reset proof");}
 {CvObserver *o=fixture(1,0);CvObserveState(o,thread,CV_STATE_DEPTH_WRITE,0,0,0,0,0);ready(o);retained(o,CV_NO_COVERAGE);CvObserverDestroy(o);PASS("masked depth clear cannot prove reset coverage");}
 {CvObserver *o=fixture(1,0);CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,1,0,0,0,0);ready(o);retained(o,CV_NO_COVERAGE);CvObserverDestroy(o);PASS("scissored clear cannot prove full coverage");}
 {CvObserver *o=fixture(1,0);matrix(o,60);CHECK(!draw(o));CvClear(o,thread,CV_GL_DEPTH_BUFFER_BIT);matrix(o,40);retained(o,CV_NO_COVERAGE);CvObserverDestroy(o);PASS("clear parameters alone do not prove depth presence or ownership coverage");}
 {CvObserver *o=fixture(1,0);depth[319]=NAN;ready(o);retained(o,CV_NO_COVERAGE);depth[319]=1.f;CvObserverDestroy(o);PASS("unwritten readback sentinel invalidates reset proof");}
 {CvObserver *o=fixture(1,0);depth[319]=.5f;ready(o);retained(o,CV_NO_COVERAGE);depth[319]=1.f;CvObserverDestroy(o);PASS("partially uncleared depth invalidates reset proof");}
 {CvObserver *o=fixture(1,0);matrix(o,60);CHECK(!draw(o));CvClear(o,thread,CV_GL_DEPTH_BUFFER_BIT);CvDepthReadback(o,thread,0,0,320,240,depth,320*240-1);matrix(o,40);retained(o,CV_NO_COVERAGE);CvObserverDestroy(o);PASS("incomplete readback dimensions cannot prove viewport coverage");}
 {CvObserver *o=fixture(1,0);matrix(o,60);CHECK(!draw(o));CvClear(o,thread,0x4000);matrix(o,40);retained(o,CV_NO_COVERAGE);CvObserverDestroy(o);PASS("color-only clear is not depth reset evidence");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_VIEWPORT,0,0,640,480,0);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("viewport change invalidates old scene/reset phase");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_FRAMEBUFFER,7,0,0,0,0);CvObserveState(o,thread,CV_STATE_FRAMEBUFFER,0,0,0,0,0);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("framebuffer roundtrip cannot reuse previous reset evidence");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_DEPTH_TEST,0,0,0,0,0);retained(o,CV_BAD_STATE);CvObserveState(o,thread,CV_STATE_DEPTH_TEST,1,0,0,0,0);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("unexpected draw state ends phase even if state is restored later");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,1,0,0,0,0);CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,0,0,0,0,0);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("post-clear scissor change invalidates phase");}
 {CvObserver *o=fixture(1,0);ready(o);matrix(o,60);retained(o,CV_BAD_CAMERA);matrix(o,40);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("same-source world projection rejected and cannot authorize later draws");}
 {CvObserver *o=fixture(1,0);ready(o);float hud[16]={0};hud[0]=hud[5]=hud[10]=hud[15]=1;CvUniform4(o,thread,locations[0],4,hud);retained(o,CV_BAD_CAMERA);CvObserverDestroy(o);PASS("same-source orthographic HUD rejected");}
 {CvObserver *o=fixture(1,0);ready(o);float m[16];projection(m,40);CvUniform4(o,thread,999,1,m);CHECK(draw(o));CvUniform4(o,thread,locations[0],0,NULL);retained(o,CV_BAD_CAMERA);for(unsigned i=0;i<4;i++)CvUniform4(o,thread,locations[i],1,m+i*4);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("a different uniform cannot cross into VP; bad VP-targeted setter still invalidates");}
 {CvObserver *o=fixture(1,0);ready(o);CvUniformLocation(o,thread,prog,"unrelated",locations[1]);retained(o,CV_BAD_INTERFACE);CvObserverDestroy(o);PASS("later unrelated location alias poisons interface");}
 {CvObserver *o=fixture(1,0);CvProgramLink(o,thread,prog);CvProgramLinkResult(o,thread,prog,1);CvUniformLocation(o,thread,prog,"unrelated",locations[1]);interface(o);ready(o);retained(o,CV_BAD_INTERFACE);CvObserverDestroy(o);PASS("earlier unrelated location alias cannot be hidden by matrix query");}
 {CvObserver *o=fixture(1,0);ready(o);CvMatrixInterface(o,thread,prog,"vp",0x8b5c,1);retained(o,CV_BAD_INTERFACE);CvObserverDestroy(o);PASS("mat4 setter/interface is not accepted for vec4-array contract");}
 {CvObserver *o=fixture(1,0);ready(o);CHECK(draw(o));uint64_t prior=facts.link_generation;link(o);matrix(o,40);retained(o,CV_BAD_ORDER);ready(o);CHECK(draw(o)&&facts.link_generation!=prior);CvObserverDestroy(o);PASS("relink requires new interface, matrices and phase and gets new generation");}
 {CvObserver *o=fixture(1,0);ready(o);CvProgramLink(o,thread,prog);matrix(o,40);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("unconfirmed link cannot inherit prior executable");}
 {CvObserver *o=fixture(1,0);CvProgramLink(o,thread,prog);CvProgramLinkResult(o,thread,prog,0);CvProgramLinkResult(o,thread,prog,1);interface(o);ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("failed link cannot be healed by contradictory later status");}
 {CvObserver *o=fixture(1,0);CvShaderSource(o,thread,vs,"different",9);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("stored source changes do not rewrite already linked executable");}
 {CvObserver *o=fixture(1,0);CvShaderSource(o,thread,vs,"different",9);CvShaderCompile(o,thread,vs);CvShaderCompileResult(o,thread,vs,1);ready(o);CHECK(draw(o));link(o);ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("compiled source only affects later link snapshot");}
 {CvObserver *o=fixture(1,0);CvShaderCompile(o,thread,vs);CvShaderCompileResult(o,thread,vs,1);CvShaderCompileResult(o,thread,vs,1);link(o);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("repeated successful compile query preserves known compiled snapshot");}
 {CvObserver *o=fixture(1,0);CvShaderCompile(o,thread,vs);link(o);ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("unknown compile result cannot authorize new link");}
 {CvObserver *o=fixture(1,0);CvShaderDelete(o,thread,vs);CvProgramAttach(o,thread,prog,vs,0);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("linked executable survives deletion and detachment of its shader");}
 {CvObserver *o=fixture(1,0);ready(o);CHECK(draw(o));uint64_t prior=facts.program_generation;CvProgramDelete(o,thread,prog);CvProgramUse(o,thread,0);CvProgramCreate(o,thread,prog);CvProgramUse(o,thread,prog);retained(o,CV_BAD_IDENTITY);CvProgramAttach(o,thread,prog,vs,1);CvProgramAttach(o,thread,prog,fs,1);link(o);ready(o);CHECK(draw(o)&&facts.program_generation!=prior);CvObserverDestroy(o);PASS("actually retired program handle has fresh identity and no inherited permission");}
 {CvObserver *o=fixture(1,0);ready(o);CvProgramInvalidate(o,thread,prog);CvProgramLinkResult(o,thread,prog,1);ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("program binary or unsupported mutation invalidates old link evidence permanently");}
 {CvObserver *o=fixture(1,0);CvContextCreate(o,0x777,context);ready(o);retained(o,CV_NO_EXCLUSIVE_ACCESS);CvContextDelete(o,0x777,1);matrix(o,40);retained(o,CV_BAD_ORDER);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("shared-context presence denies uniform access; deletion still requires new phase");}
 {CvObserver *o=fixture(1,0);ready(o);CvMakeCurrent(o,thread,context,0);retained(o,CV_BAD_IDENTITY);CvMakeCurrent(o,thread,context,1);matrix(o,40);retained(o,CV_BAD_ORDER);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("failed make-current suspends state and successful rebind requires new phase");}
 {CvObserver *o=fixture(1,0);ready(o);CvMakeCurrent(o,72,context,1);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("simultaneous context owners poison incomplete event history");}
 {CvObserver *o=fixture(1,0);ready(o);CvContextDelete(o,context,1);CvContextCreate(o,context,0);CvMakeCurrent(o,thread,context,1);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("context handle reuse cannot inherit active program or state");}
 {CvObserver *o=fixture(1,0);ready(o);CvFrameBoundary(o,thread);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("frame boundary prevents stale previous-frame phase");}
 {CvObserver *o=fixture(1,0);ready(o);CvObserverLoss(o);retained(o,CV_BAD_IDENTITY);state(o,0);ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("event loss is sticky and cannot be healed by later matching values");}
 {CvObserver *o=fixture(1,0);for(unsigned i=0;i<TEST_CONTEXT_LIMIT;i++)CvContextCreate(o,1000+i,0);retained(o,CV_BAD_IDENTITY);CHECK(CvObserverLossReason(o)==5);CvObserverLoss(o);CHECK(CvObserverLossReason(o)==5);CvObserverDestroy(o);PASS("bounded context capacity denies without eviction and preserves first failure reason");}

 {CvObserver *o=fixture(1,0);CvContextCreate(o,0x999,0);CvContextShare(o,context,0x999,1);CHECK(CvObserverHealthy(o));CvMakeCurrent(o,thread,0x999,1);CvPresentation(o,thread,CV_MODE_GAMEPLAY);CvProgramUse(o,thread,prog);state(o,0);ready(o);retained(o,CV_NO_EXCLUSIVE_ACCESS);CHECK(facts.verified_flags&CV_IDENTITY);CvContextDelete(o,context,1);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("populated and empty share merge preserves program, denies shared access, retains objects after peer deletion");}
 {CvObservedCatalog entry=catalog(1);CvObserver *o=CvObserverCreate(&entry,1);CvContextCreate(o,context,0);CvContextCreate(o,0x999,0);CvContextShare(o,context,0x999,1);CvMakeCurrent(o,thread,context,1);shaders(o);CvProgramCreate(o,thread,prog);CvProgramAttach(o,thread,prog,vs,1);CvProgramAttach(o,thread,prog,fs,1);link(o);CvMakeCurrent(o,thread,0x999,1);CvPresentation(o,thread,CV_MODE_GAMEPLAY);CvProgramUse(o,thread,prog);state(o,0);ready(o);retained(o,CV_NO_EXCLUSIVE_ACCESS);CHECK(facts.verified_flags&CV_IDENTITY);CvObserverDestroy(o);PASS("empty share groups merge before object creation without granting shared uniform writes");}
 {CvObserver *o=fixture(1,0);CvContextShare(o,context,0xdead,1);CHECK(!CvObserverHealthy(o));ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("unknown successful share endpoint loses history");}
 {CvObserver *o=fixture(1,0);CvContextCreate(o,0x999,0);CvContextShare(o,context,0x999,0);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("failed share call leaves independent groups unchanged");}
 {CvObserver *o=fixture(1,0);CvContextCreate(o,0x999,context);CvContextShare(o,context,0x999,1);CHECK(CvObserverHealthy(o));ready(o);retained(o,CV_NO_EXCLUSIVE_ACCESS);CvObserverDestroy(o);PASS("repeated existing share relation is idempotent and remains nonexclusive");}
 {CvObserver *o=fixture(1,0);CvContextCreate(o,0x999,0);CvMakeCurrent(o,thread,0x999,1);CvShaderCreate(o,thread,777,CV_GL_VERTEX);CvContextShare(o,context,0x999,1);CHECK(!CvObserverHealthy(o));CvObserverDestroy(o);PASS("two populated groups cannot be merged by guessing object correspondence");}
 {CvObserver *o=CvObserverCreate(NULL,0);for(unsigned i=0;i<200;i++){CvContextCreate(o,context,0);CvMakeCurrent(o,thread,context,1);CvShaderCreate(o,thread,vs,CV_GL_VERTEX);CvProgramCreate(o,thread,prog);CvContextDelete(o,context,1);CHECK(CvObserverHealthy(o));}CvObserverDestroy(o);PASS("last-context deletion retires dead objects across 200 handle-reuse lifecycles without capacity loss");}
 {CvObserver *o=fixture(1,0);CvProgramIdentity a,b;CHECK(CvObserverProgramIdentity(o,thread,0,&a,sizeof(a))&&a.program==prog&&a.share_group&&a.program_generation&&a.link_generation&&!a.pending_delete);CvProgramDelete(o,thread,prog);CHECK(CvObserverProgramIdentity(o,thread,0,&b,sizeof(b))&&b.pending_delete&&a.program_generation==b.program_generation&&a.link_generation==b.link_generation);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("delete flag preserves the bound executable identity and actual eligibility");}
 {CvObserver *o=fixture(1,0);CvProgramIdentity id;CvProgramDelete(o,thread,prog);CvMakeCurrent(o,thread,0,1);CvMakeCurrent(o,thread,context,1);CHECK(CvObserverProgramIdentity(o,thread,0,&id,sizeof(id))&&id.pending_delete);CvProgramUse(o,thread,0);CHECK(!CvObserverProgramIdentity(o,thread,prog,&id,sizeof(id))&&CvObserverHealthy(o));CvObserverDestroy(o);PASS("thread unbind does not delete the program still bound in context state");}
 {CvObserver *o=fixture(1,0);CvProgramIdentity a,b;CHECK(CvObserverProgramIdentity(o,thread,0,&a,sizeof(a)));CvContextCreate(o,0x999,context);CvMakeCurrent(o,thread,0x999,1);CvProgramUse(o,thread,prog);CHECK(CvObserverProgramIdentity(o,thread,0,&b,sizeof(b))&&a.share_group==b.share_group&&a.program_generation==b.program_generation&&a.context_generation!=b.context_generation);CvProgramDelete(o,thread,prog);CvProgramUse(o,thread,0);CHECK(CvObserverProgramIdentity(o,thread,prog,&b,sizeof(b))&&b.pending_delete);CvMakeCurrent(o,thread,context,1);CvProgramUse(o,thread,0);CHECK(!CvObserverProgramIdentity(o,thread,prog,&b,sizeof(b))&&CvObserverHealthy(o));CvObserverDestroy(o);PASS("shared program retires only after every context binding is gone");}
 {CvObserver *o=fixture(1,0);CvProgramIdentity id;CvContextCreate(o,0x999,context);CvMakeCurrent(o,thread,0x999,1);CvProgramUse(o,thread,prog);CvProgramDelete(o,thread,prog);CvContextDelete(o,context,1);CHECK(CvObserverProgramIdentity(o,thread,prog,&id,sizeof(id))&&id.pending_delete);CvProgramUse(o,thread,0);CHECK(!CvObserverProgramIdentity(o,thread,prog,&id,sizeof(id))&&CvObserverHealthy(o));CvObserverDestroy(o);PASS("context deletion releases its binding without retiring another context's executable");}
 {CvObserver *o=fixture(1,0);CvShaderDelete(o,thread,vs);CvShaderDelete(o,thread,fs);CvProgramDelete(o,thread,prog);CvProgramUse(o,thread,0);CvShaderCreate(o,thread,vs,CV_GL_VERTEX);CvShaderCreate(o,thread,fs,CV_GL_FRAGMENT);CHECK(CvObserverHealthy(o));CvObserverDestroy(o);PASS("pending attached shaders retire with the actual final program binding");}
 {CvObserver *o=fixture(1,0);CvProgramDelete(o,thread,prog);CvProgramCreate(o,thread,prog);CHECK(!CvObserverHealthy(o));CvObserverDestroy(o);PASS("impossible early reuse of a still-bound deleted handle loses history");}
 {CvObserver *o=fixture(1,0);CvProgramIdentity id;CHECK(!CvObserverProgramIdentity(o,thread,0,&id,sizeof(id)-1)&&!CvObserverProgramIdentity(o,thread,0,NULL,sizeof(id)));CvObserverLoss(o);CHECK(!CvObserverProgramIdentity(o,thread,0,&id,sizeof(id))&&!id.program);CvObserverDestroy(o);PASS("identity getter rejects bad ABI and lost history without manufacturing admission");}
 {CvObserver *o=fixture(1,0);CvObserveState(o,thread,CV_STATE_SCISSOR_BOX,0,0,320,240,0);CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,1,0,0,0,0);ready(o);CHECK(draw(o));CvObserverDestroy(o);PASS("known full-viewport scissor preserves complete measured clear coverage");}
 {CvObserver *o=fixture(1,0);CvObserveState(o,thread,CV_STATE_SCISSOR_BOX,-10,-20,340,280,0);CvObserveState(o,thread,CV_STATE_SCISSOR_TEST,1,0,0,0,0);ready(o);CHECK(draw(o));CvObserveState(o,thread,CV_STATE_SCISSOR_BOX,0,0,319,240,0);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("larger containing scissor is complete but a one-pixel loss invalidates phase");}
 {CvObserver *o=fixture(1,0);depth_draw_prefix(o,320);CvDepthResetDrawReadback(o,thread,0,0,320,240,depth,320*240);after_depth_draw(o);CHECK(draw(o)&&facts.scene_sequence<facts.reset_sequence&&facts.reset_sequence<facts.draw_sequence);CvObserverDestroy(o);PASS("measured full depth-reset DRAW preserves scene order without fabricating glClear");}
 for(unsigned bad=0;bad<6;bad++){CvObserver *o=fixture(1,0);depth_draw_prefix(o,bad==0?-1:bad==1?319:320);if(bad==2)depth[17]=.999f;if(bad==3)depth[17]=NAN;if(bad==4)CvObserveState(o,thread,CV_STATE_COLOR_WRITE,1,0,0,0,0);CvDepthResetDrawReadback(o,thread,0,0,320,240,bad==5?NULL:depth,320*240);depth[17]=1.f;after_depth_draw(o);CHECK(!draw(o));CvObserverDestroy(o);PASS("unknown or partial scissor, residual depth, NaN, color writes or missing data cannot prove reset draw");}
 {CvObserver *o=fixture(1,0);depth_draw_prefix(o,320);CvDepthResetDrawReadback(o,thread,0,0,319,240,depth,319*240);after_depth_draw(o);CHECK(!draw(o));CvObserverDestroy(o);PASS("partial post-draw readback cannot stand in for full viewport coverage");}
 {CvObserver *o=fixture(0,0);CvExecutableIdentity e;CvObservedCatalog expected=catalog(0);CHECK(CvObserverExecutableIdentity(o,thread,prog,&e,sizeof(e))&&!memcmp(e.vertex,expected.vertex,32));ready(o);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("linked source observation does not turn a diagnostic catalog into admission");}
 {CvObserver *o=fixture(1,0);CvExecutableIdentity a,b;CHECK(CvObserverExecutableIdentity(o,thread,prog,&a,sizeof(a)));const char changed[]="changed owned vertex";CvShaderSource(o,thread,vs,changed,sizeof(changed)-1);CvShaderCompile(o,thread,vs);CvShaderCompileResult(o,thread,vs,1);CHECK(CvObserverExecutableIdentity(o,thread,prog,&b,sizeof(b))&&!memcmp(a.vertex,b.vertex,32));CvProgramLink(o,thread,prog);CvProgramLinkResult(o,thread,prog,1);CHECK(CvObserverExecutableIdentity(o,thread,prog,&b,sizeof(b))&&memcmp(a.vertex,b.vertex,32));CvObserverDestroy(o);PASS("stored compiled source changes only on relink, not shader editing or compilation alone");}
 {CvObserver *o=fixture(1,0);CvExecutableIdentity a,b;CHECK(CvObserverExecutableIdentity(o,thread,prog,&a,sizeof(a)));CvShaderDelete(o,thread,vs);CvProgramAttach(o,thread,prog,vs,0);CHECK(CvObserverExecutableIdentity(o,thread,prog,&b,sizeof(b))&&!memcmp(a.vertex,b.vertex,32));CvProgramLink(o,thread,prog);CvProgramLinkResult(o,thread,prog,0);CHECK(!CvObserverExecutableIdentity(o,thread,prog,&b,sizeof(b)));CvObserverDestroy(o);PASS("detach/delete preserves the executable snapshot but failed relink removes its certainty");}
 {CvObserver *o=fixture(1,0);CvExecutableIdentity e;CvProgramInvalidate(o,thread,prog);CHECK(!CvObserverExecutableIdentity(o,thread,prog,&e,sizeof(e)));CvObserverDestroy(o);PASS("binary or unsupported program mutation invalidates source snapshots");}
 {CvObserver *o=fixture(1,0);matrix(o,60);CHECK(CvObserveSceneReference(o,thread));CvObserveState(o,thread,CV_STATE_COLOR_WRITE,0,0,0,0,0);CvObserveState(o,thread,CV_STATE_DEPTH_FUNCTION,0x207,0,0,0,0);CvDepthResetDrawReadback(o,thread,0,0,320,240,depth,320*240);after_depth_draw(o);CHECK(draw(o));matrix(o,60);CHECK(!CvObserveSceneReference(o,thread));matrix(o,40);retained(o,CV_BAD_ORDER);CvObserverDestroy(o);PASS("explicit perspective reference supports reset ordering and a late world-camera draw clears the phase");}
 {CvObserver *o=fixture(0,0);ready(o);CHECK(CvObserveCandidateFacts(o,thread,&facts,&result));CHECK(!(facts.verified_flags&CV_IDENTITY));CHECK(facts.verified_flags&CV_FULL_DEPTH_RESET);CHECK(CvObserveCandidateFacts(o,thread,&facts,&result));CHECK(facts.verified_flags&CV_FULL_DEPTH_RESET);retained(o,CV_BAD_IDENTITY);CvObserverDestroy(o);PASS("candidate facts preserve qualified prefix but grant no source admission");}
 {CvObserver *o=fixture(0,0);CvExecutableIdentity e;CHECK(CvObserverExecutableIdentity(o,thread,0,&e,sizeof(e)));link(o);CHECK(CvObserverExecutableIdentity(o,thread,0,&e,sizeof(e)));float m[16];projection(m,40);CHECK(CvObserverMatrixState(o,thread)==0);CHECK(CvObserveMatrixReadback(o,thread,&e,locations,m));CHECK(CvObserverMatrixState(o,thread)==1);CvExecutableIdentity stale=e;stale.identity.link_generation++;CHECK(!CvObserveMatrixReadback(o,thread,&stale,locations,m));CHECK(!draw(o)&&!(facts.verified_flags&CV_IDENTITY));CvObserverDestroy(o);PASS("raw getter supplement requires exact executable and does not grant source admission");}
 {CvObserver *o=fixture(0,0);CvExecutableIdentity e;CHECK(CvObserverExecutableIdentity(o,thread,0,&e,sizeof(e)));float m[16];projection(m,40);int bad[4]={4,4,31,57};CHECK(!CvObserveMatrixReadback(o,thread,&e,bad,m));m[1]=NAN;CHECK(!CvObserveMatrixReadback(o,thread,&e,locations,m));CvObserverDestroy(o);PASS("raw getter supplement refuses aliased locations and nonfinite matrices");}
 {CvObserver *o=fixture(0,0);CvMakeCurrent(o,thread,0,1);for(unsigned i=0;i<200;i++){CvMakeCurrent(o,1000+i,context,1);CHECK(CvObserverHealthy(o));CvMakeCurrent(o,1000+i,0,1);}CvMakeCurrent(o,thread,context,1);CHECK(CvObserverHealthy(o));CvObserverDestroy(o);PASS("successful unbind retires idle thread identity without lifetime-slot exhaustion");}
 {CvObserver *o=CvObserverCreate(NULL,0);for(unsigned i=0;i<200;i++){CvContextCreate(o,1000+i,0);CvMakeCurrent(o,2000+i,1000+i,1);CvContextDelete(o,1000+i,1);CHECK(CvObserverHealthy(o));}CvObserverDestroy(o);PASS("successful context deletion releases only the retired thread associations");}
 {CvObserver *o=CvObserverCreate(NULL,0);CvContextCreate(o,context,0);CvMakeCurrent(o,thread,context,1);for(unsigned i=0;i<TEST_SHADER_LIMIT;i++){CvShaderCreate(o,thread,1000+i,CV_GL_VERTEX);CHECK(CvObserverHealthy(o));}CvShaderCreate(o,thread,9999,CV_GL_VERTEX);CHECK(!CvObserverHealthy(o)&&CvObserverLossReason(o)==12);CHECK(!strcmp(CvObserverLossName(o),"shader-capacity"));CvObserverDestroy(o);PASS("shader identity table reaches its declared bound and fails closed beyond it");}
 {CvObserver *o=fixture(0,0);CvProgramIdentity id;CHECK(CvObserverProgramIdentity(o,thread,0,&id,sizeof(id)));CHECK(!CvObserverLegacyContext(o,thread,id.context_generation));CvContextLegacyCreation(o,context);CHECK(CvObserverLegacyContext(o,thread,id.context_generation));CHECK(!CvObserverLegacyContext(o,thread,id.context_generation+1));ready(o);retained(o,CV_BAD_IDENTITY);CHECK(!(facts.verified_flags&CV_IDENTITY));CvObserverDestroy(o);PASS("legacy factory observation is generation-bound and does not grant shader acceptance");}
 {CvObserver *o=fixture(0,0);CvContextLegacyCreation(o,context);CvContextCreate(o,0x888,context);CvMakeCurrent(o,thread,0,1);CvMakeCurrent(o,thread,0x888,1);CvProgramIdentity id;CHECK(CvObserverHealthy(o));CHECK(!CvObserverLegacyContext(o,thread,1));CvProgramUse(o,thread,prog);CHECK(CvObserverProgramIdentity(o,thread,0,&id,sizeof(id)));CHECK(!CvObserverLegacyContext(o,thread,id.context_generation));CvObserverDestroy(o);PASS("sharing objects does not inherit a peer context's legacy creation contract");}
 printf("{\"passed\":%u,\"scope\":\"Owned native event consumer, not a hooked emulator\",\"runtimeIntegrated\":false}\n",passed);return 0;
}
