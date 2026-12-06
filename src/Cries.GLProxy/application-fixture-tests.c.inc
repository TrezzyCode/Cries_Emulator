/* Owned probe only. Every eligible identity is the synthetic shader below,
   configured before lazy initialization in the SHA256-pinned probe image. */
#include "runtime_profile.h"
#include <math.h>
typedef struct {uint32_t abi,linked,owned_admitted,faulted;uint64_t observed,planned,applied,restored,drawn,state_refused;} FixtureApplicationReport;
static int(*fixture_mode)(unsigned);static int(*fixture_profile_read)(CvProfileSnapshot*,size_t);static int(*fixture_profile_publish)(const CvSettings*,size_t,uint64_t);static int(*fixture_application_report)(void*,size_t);
static PFNGLGETUNIFORMFVPROC fixture_uniform;
static void(APIENTRY *fixture_read_pixels)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*);
static void(APIENTRY *fixture_clear_color)(GLfloat,GLfloat,GLfloat,GLfloat);
static unsigned fixture_restorations;
static GLuint fixture_affine_ui;
#ifdef CV_CAMERA_RECOVERY_FIXTURE
static GLuint fixture_unobserved_ui;
static GLuint fixture_clip_program,fixture_sticker_program,fixture_sticker_mask;
static const char fixture_mask_fragment[]="#version 330\nuniform vec4 tint;out vec4 color;void main(){if(tint.r<0.0)discard;color=vec4(0);}";
static const char fixture_sticker_fragment[]="#version 330\nuniform vec4 tint;out vec4 color;void main(){color=vec4(tint.rgb*.5,.5);}";
static GLuint fixture_reset_vaos[32],fixture_reset_buffers[64];
static const char fixture_clip_fragment[]="#version 330\nuniform vec4 tint;out vec4 color;void main(){color=tint;gl_FragDepth=gl_FragCoord.x<80.0?gl_FragCoord.z:1.0;}";
#endif
static unsigned char fixture_baseline[W*H*4],fixture_pixels[W*H*4];
static void application_fixture_configure(void){
 typedef int(*Hash)(const void*,size_t,unsigned char*);Hash hash=(Hash)base("CvObserverHash");int(*configure)(const CvObservedCatalog*,size_t)=(int(*)(const CvObservedCatalog*,size_t))base("CvProxyOwnedFixtureConfigure");
 CvObservedCatalog entry={0};CHECK(hash(scene_vertex,strlen(scene_vertex),entry.vertex)&&hash(scene_fragment,strlen(scene_fragment),entry.fragment));entry.matrix_name="hlslcc_mtx4x4unity_MatrixVP";entry.role=CV_WEAPON;entry.transform_accepted=1;
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 entry.role|=CV_ROLE_ALLOW_DEPTH_MASKED|CV_ROLE_ALLOW_DEPTH_LESS;
 CvObservedCatalog entries[4]={entry,entry,entry,entry};CHECK(hash(fixture_clip_fragment,strlen(fixture_clip_fragment),entries[1].fragment));CHECK(hash(fixture_sticker_fragment,strlen(fixture_sticker_fragment),entries[2].fragment));CHECK(hash(fixture_mask_fragment,strlen(fixture_mask_fragment),entries[3].fragment));entries[3].role=CV_WEAPON|CV_ROLE_ALLOW_DEPTH_ONLY;CHECK(configure(entries,4)&&!configure(entries,4));
#else
 CHECK(configure(&entry,1)&&!configure(&entry,1));
#endif
 PASS("baked owned-image policy admits only the synthetic source catalog before first GL invocation");
}
static FixtureApplicationReport application_status(void){FixtureApplicationReport r;CHECK(fixture_application_report(&r,sizeof(r)));return r;}
static void request(CvSettings settings){CvProfileSnapshot snapshot;CHECK(fixture_profile_read(&snapshot,sizeof(snapshot))&&fixture_profile_publish(&settings,sizeof(settings),snapshot.revision));}
static void projection(float m[16],float focal){memset(m,0,16*sizeof(float));m[0]=focal*H/W;m[5]=focal;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
static void check_matrix(GLuint p,const float expected[16]){
 for(unsigned i=0;i<4;i++){char name[96];snprintf(name,sizeof(name),"hlslcc_mtx4x4unity_MatrixVP[%u]",i);GLint location=GetUniformLocation(p,name);float actual[4]={0};CHECK(location>=0);fixture_uniform(p,location,actual);CHECK(!memcmp(actual,expected+i*4,sizeof(actual)));}fixture_restorations++;
}
static void draw_triangle(GLuint p,const float vertices[9],const float vp[16],float r,float g,float b){
 UseProgram(p);BindVertexArray(vaos[0]);BindBuffer(GL_ARRAY_BUFFER,buffers[2]);BufferSubData(GL_ARRAY_BUFFER,0,9*sizeof(float),vertices);matrix(p,"hlslcc_mtx4x4unity_MatrixVP",vp);
 GLfloat color[4]={r,g,b,1};GLint tint=GetUniformLocation(p,"tint");CHECK(tint>=0);Uniform4fv(tint,1,color);SetLastError(629);DrawArrays(GL_TRIANGLES,0,3);CHECK(GetLastError()==629);check_matrix(p,vp);
}
static void application_frame(GLuint weapon,unsigned variation){
 BindFramebuffer(GL_FRAMEBUFFER,0);Viewport(0,0,W,H);Disable(GL_SCISSOR_TEST);Enable(GL_DEPTH_TEST);DepthMask(GL_TRUE);DepthFunc(GL_LEQUAL);ColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);fixture_clear_color(.02f,.02f,.02f,1);ClearDepth(1);Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 float vp[16];projection(vp,1.7320508f);const float world[]={-1.1f,.5f,-2,-.7f,.5f,-2,-.9f,.9f,-2};if(variation==9)ColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);draw_triangle(scene,world,vp,.1f,.8f,.1f);
 /* Actual prefix also has non-depth-writing batches with unchanged world VP.
    Their distinct program must not erase the opaque scene's camera record. */
 DepthMask(GL_FALSE);if(variation==9){vp[10]=-1.000002f;vp[14]=-.000002f;}const float transparent[]={-.9f,-.1f,-2,-.7f,-.1f,-2,-.8f,.1f,-2};draw_triangle(fixture_affine_ui,transparent,vp,.4f,.4f,.4f);
 /* Reproduce actual world's intervening, separately linked affine UI batches.
    This source is not in the synthetic weapon catalog. */
 memset(vp,0,sizeof(vp));vp[0]=vp[5]=vp[10]=vp[15]=1;const float ui[]={-.95f,.1f,0,-.75f,.1f,0,-.85f,.3f,0};draw_triangle(fixture_affine_ui,ui,vp,.4f,.4f,.4f);
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 if(variation==5){
  const float raw_ui[]={-.5f,-.4f,0,-.3f,-.4f,0,-.4f,-.2f,0};UseProgram(fixture_unobserved_ui);BindVertexArray(vaos[0]);BindBuffer(GL_ARRAY_BUFFER,buffers[2]);BufferSubData(GL_ARRAY_BUFFER,0,sizeof(raw_ui),raw_ui);GLfloat color[]={.4f,.4f,.4f,1};Uniform4fv(GetUniformLocation(fixture_unobserved_ui,"tint"),1,color);DrawArrays(GL_TRIANGLES,0,3);
 }
#endif
 DepthMask(GL_TRUE);
 if(variation!=1){
  UseProgram(reset);BindVertexArray(vaos[1]);BindBuffer(GL_ARRAY_BUFFER,buffers[0]);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);float identity[16]={0};for(unsigned i=0;i<16;i++)identity[i]=i%5==0?1:0;matrix(reset,"hlslcc_mtx4x4unity_ObjectToWorld",identity);
#ifdef CV_CAMERA_RECOVERY_FIXTURE
  if(variation>=200&&variation<232){unsigned k=variation-200;BindVertexArray(fixture_reset_vaos[k]);BindBuffer(GL_ARRAY_BUFFER,fixture_reset_buffers[k*2]);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,fixture_reset_buffers[k*2+1]);Scissor((GLint)k,-(GLint)k,1,1);}
#endif
  memset(vp,0,sizeof(vp));vp[0]=vp[5]=2;vp[10]=-.01980198f;vp[12]=vp[13]=-1;vp[14]=-.980198f;vp[15]=1;matrix(reset,"hlslcc_mtx4x4unity_MatrixVP",vp);DepthFunc(GL_ALWAYS);ColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
  if(variation>=200&&variation<232)Disable(GL_SCISSOR_TEST);else Enable(GL_SCISSOR_TEST);if(variation==11||variation==12)Scissor(0,0,W,H);if(variation==2)Scissor(0,0,W-1,H);if(variation>=100&&variation<200)Scissor(0,0,W+(GLsizei)(variation-99),H);DrawElements(GL_TRIANGLES,6,GL_UNSIGNED_SHORT,NULL);Disable(GL_SCISSOR_TEST);if(variation==2)Scissor(0,0,W,H);
 }
 DepthFunc(GL_LEQUAL);ColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 DepthMask(variation==3||variation==4?GL_TRUE:GL_FALSE);projection(vp,variation==4?2.7474774f:1.7320508f);const float effect[]={.7f,-.2f,-2,.9f,-.2f,-2,.8f,0,-2};draw_triangle(fixture_affine_ui,effect,vp,.4f,.4f,.4f);DepthMask(GL_TRUE);
 projection(vp,variation==10?1.7320508f*1.7769014f:2.7474774f);const float gun[]={-.16f,-.35f,-1,.16f,-.35f,-1,0,-.05f,-1};if(variation==6||variation==7)DepthMask(GL_FALSE);
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 if(variation==7||variation==8){DepthFunc(GL_LESS);weapon=fixture_clip_program;}
#endif
 const float wide_gun[]={-.25f,-.35f,-1,.25f,-.35f,-1,0,.05f,-1};
 draw_triangle(weapon,variation==12?wide_gun:gun,vp,.9f,.2f,.2f);
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 if(variation==12){
  const float centers[4][2]={{-.09f,-.27f},{0,-.27f},{.09f,-.27f},{0,-.12f}},tints[4][3]={{1,1,0},{0,1,1},{1,0,1},{.2f,.8f,.2f}};
  void(APIENTRY *blend)(GLenum,GLenum)=(void(APIENTRY*)(GLenum,GLenum))base("glBlendFunc");
  for(unsigned k=0;k<4;k++){
   float x=centers[k][0],y=centers[k][1],patch[]={x-.035f,y-.02f,-.999f,x+.035f,y-.02f,-.999f,x,y+.04f,-.999f};
   ColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);DepthMask(GL_TRUE);draw_triangle(fixture_sticker_mask,patch,vp,1,1,1);
   GLboolean mask[4]={1,1,1,1};((void(APIENTRY*)(GLenum,GLboolean*))base("glGetBooleanv"))(GL_COLOR_WRITEMASK,mask);CHECK(!mask[0]&&!mask[1]&&!mask[2]&&!mask[3]);
   ColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);DepthMask(GL_FALSE);Enable(GL_BLEND);blend(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
   draw_triangle(fixture_sticker_program,patch,vp,tints[k][0],tints[k][1],tints[k][2]);Disable(GL_BLEND);blend(GL_ONE,GL_ZERO);DepthMask(GL_TRUE);
  }
 }
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 if(variation==11){
  const float sticker[]={-.07f,-.28f,-.999f,.07f,-.28f,-.999f,0,-.13f,-.999f};
  void(APIENTRY *blend)(GLenum,GLenum)=(void(APIENTRY*)(GLenum,GLenum))base("glBlendFunc");
  Enable(GL_BLEND);blend(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);DepthMask(GL_FALSE);
  draw_triangle(fixture_sticker_program,sticker,vp,1,1,0);
  GLboolean write=GL_TRUE;((void(APIENTRY*)(GLenum,GLboolean*))base("glGetBooleanv"))(GL_DEPTH_WRITEMASK,&write);CHECK(write==GL_FALSE);
  GLint src=0,dst=0;((void(APIENTRY*)(GLenum,GLint*))base("glGetIntegerv"))(GL_BLEND_SRC,&src);((void(APIENTRY*)(GLenum,GLint*))base("glGetIntegerv"))(GL_BLEND_DST,&dst);CHECK(src==GL_ONE&&dst==GL_ONE_MINUS_SRC_ALPHA);
  Disable(GL_BLEND);blend(GL_ONE,GL_ZERO);DepthMask(GL_TRUE);
 }
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 if(variation==6||variation==7){GLboolean write=GL_TRUE;((void(APIENTRY*)(GLenum,GLboolean*))base("glGetBooleanv"))(GL_DEPTH_WRITEMASK,&write);CHECK(write==GL_FALSE);}
 if(variation==8){GLboolean write=GL_FALSE;GLint func=0;((void(APIENTRY*)(GLenum,GLboolean*))base("glGetBooleanv"))(GL_DEPTH_WRITEMASK,&write);((void(APIENTRY*)(GLenum,GLint*))base("glGetIntegerv"))(GL_DEPTH_FUNC,&func);CHECK(write==GL_TRUE&&func==GL_LESS);}
#endif
 Disable(GL_DEPTH_TEST);DepthMask(GL_FALSE);memset(vp,0,sizeof(vp));for(unsigned i=0;i<16;i++)vp[i]=i%5==0?1:0;const float hud[]={.65f,.65f,0,.95f,.65f,0,.95f,.95f,0};draw_triangle(scene,hud,vp,.1f,.2f,.9f);
 fixture_read_pixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,fixture_pixels);CHECK(GetError()==GL_NO_ERROR&&SwapBuffers(dc));
}
static unsigned difference(void){unsigned n=0;for(unsigned i=0;i<W*H;i++)if(memcmp(fixture_pixels+i*4,fixture_baseline+i*4,4))n++;return n;}
static void protected_pixels(void){
 unsigned green=0,blue=0;for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
  const unsigned char *p=fixture_pixels+(y*W+x)*4;if(p[1]>150&&p[0]<100&&p[2]<100)green++;if(p[2]>150&&p[0]<100&&p[1]<120)blue++;
  if(x<30||x>=130||y>=70)CHECK(!memcmp(p,fixture_baseline+(y*W+x)*4,4));
 }CHECK(green>10&&blue>20);
}
static void red_shape(double *x,double *y,unsigned *count){
 double sx=0,sy=0;unsigned n=0;for(unsigned j=0;j<H;j++)for(unsigned i=0;i<W;i++){const unsigned char *p=fixture_pixels+(j*W+i)*4;if(p[0]>150&&p[1]<100&&p[2]<100){sx+=i;sy+=j;n++;}}CHECK(n>20);*x=sx/n;*y=sy/n;*count=n;
}
#ifdef CV_CAMERA_RECOVERY_FIXTURE
static void sticker_centroid(double *x,double *y,unsigned *count){double sx=0,sy=0;unsigned n=0;for(unsigned j=0;j<H;j++)for(unsigned i=0;i<W;i++){const unsigned char *p=fixture_pixels+(j*W+i)*4;if(p[0]>200&&p[1]>100&&p[1]<190&&p[2]<80){sx+=i;sy+=j;n++;}}CHECK(n>=2);*x=sx/n;*y=sy/n;*count=n;}
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
static void four_sticker_centroids(double x[4],double y[4]){
 const int rgb[4][3]={{242,153,26},{115,153,153},{242,26,153},{140,128,51}};unsigned n[4]={0};for(unsigned k=0;k<4;k++)x[k]=y[k]=0;
 for(unsigned j=0;j<H;j++)for(unsigned i=0;i<W;i++){const unsigned char *p=fixture_pixels+(j*W+i)*4;for(unsigned k=0;k<4;k++)if(abs(p[0]-rgb[k][0])<=3&&abs(p[1]-rgb[k][1])<=3&&abs(p[2]-rgb[k][2])<=3){n[k]++;x[k]+=i;y[k]+=j;}}
 for(unsigned k=0;k<4;k++){CHECK(n[k]>=1);x[k]/=n[k];y[k]/=n[k];}
}
static void protected_four_stickers(void){
 for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){const unsigned char *p=fixture_baseline+(y*W+x)*4;
  int scene=(p[1]>150&&p[0]<100&&p[2]<100)||(p[2]>150&&p[0]<100&&p[1]<120);
  if(scene||x<30||x>=150||y>=80)CHECK(!memcmp(p,fixture_pixels+(y*W+x)*4,4));
 }
}
#endif
static void application_fixture_cases(void){
 fixture_mode=(int(*)(unsigned))base("CvProducerOwnedPresentation");fixture_profile_read=(int(*)(CvProfileSnapshot*,size_t))base("CvProfileRead");fixture_profile_publish=(int(*)(const CvSettings*,size_t,uint64_t))base("CvProfilePublish");fixture_application_report=(int(*)(void*,size_t))base("CvProducerApplicationReportGet");fixture_uniform=(PFNGLGETUNIFORMFVPROC)glproc("glGetUniformfv");fixture_read_pixels=(void(APIENTRY*)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*))base("glReadPixels");fixture_clear_color=(void(APIENTRY*)(GLfloat,GLfloat,GLfloat,GLfloat))base("glClearColor");
 FixtureApplicationReport invalid;CHECK(!fixture_application_report(NULL,sizeof(invalid))&&!fixture_application_report(&invalid,sizeof(invalid)-1));CHECK(application_status().linked&&application_status().owned_admitted&&!application_status().faulted);CHECK(fixture_mode(CV_MODE_GAMEPLAY)&&!fixture_mode(4));
 {char ui_fragment[256];snprintf(ui_fragment,sizeof(ui_fragment),"%s\n// distinct pre-reset affine UI\n",scene_fragment);fixture_affine_ui=program(scene_vertex,ui_fragment);}
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 fixture_unobserved_ui=program("#version 330\nin vec3 position;void main(){gl_Position=vec4(position,1);}",scene_fragment);
 fixture_clip_program=program(scene_vertex,fixture_clip_fragment);
 fixture_sticker_program=program(scene_vertex,fixture_sticker_fragment);
 fixture_sticker_mask=program(scene_vertex,fixture_mask_fragment);
 GenVertexArrays(32,fixture_reset_vaos);GenBuffers(64,fixture_reset_buffers);for(unsigned k=0;k<32;k++){
  BindVertexArray(fixture_reset_vaos[k]);BindBuffer(GL_ARRAY_BUFFER,fixture_reset_buffers[k*2]);unsigned char bytes[6336]={0};const float positions[]={0,0,-100,0,1,-100,1,1,-100,1,0,-100};for(unsigned i=0;i<4;i++)memcpy(bytes+i*88,positions+i*3,12);BufferData(GL_ARRAY_BUFFER,sizeof(bytes),bytes,GL_STATIC_DRAW);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,fixture_reset_buffers[k*2+1]);const GLushort indices[]={0,1,2,0,2,3};BufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(indices),indices,GL_STATIC_DRAW);GLint location=GetAttribLocation(reset,"in_POSITION0");CHECK(location>=0);VertexAttribPointer(location,3,GL_FLOAT,GL_FALSE,88,NULL);EnableVertexAttribArray(location);
 }
#endif
 request((CvSettings){0,0,0,0,0});application_frame(scene,0);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));protected_pixels();double bx,by,x,y;unsigned baseline_area,area;red_shape(&bx,&by,&baseline_area);CHECK(!application_status().applied);PASS("disabled request renders nonempty world weapon HUD baseline through full proxy with no edits");
 request((CvSettings){1,.073f,.073f,0,0});application_frame(scene,0);protected_pixels();red_shape(&x,&y,&area);
 {FixtureApplicationReport a=application_status();ResetReport r=status();unsigned(*failure)(void)=(unsigned(*)(void))base("CvResetLastFailureLine");int(*profile)(void)=(int(*)(void))base("CvResetLastProfile");fprintf(stderr,"APP actualProfile=%d observed=%llu planned=%llu applied=%llu restored=%llu refused=%llu reset=%llu packet=%llu reject=%llu cal=%llu coverage=%llu readerLine=%u\n",profile(),(unsigned long long)a.observed,(unsigned long long)a.planned,(unsigned long long)a.applied,(unsigned long long)a.restored,(unsigned long long)a.state_refused,(unsigned long long)r.source_draws,(unsigned long long)r.packet_reads,(unsigned long long)r.rejected,(unsigned long long)r.calibrations,(unsigned long long)r.coverage_events,failure());}
 CHECK(difference()>10&&x>bx+2&&y>by+2);PASS("actual proxy shifts weapon right and up while all pixels outside weapon region stay exact");
 request((CvSettings){1,-.073f,-.073f,0,0});application_frame(scene,0);protected_pixels();red_shape(&x,&y,&area);CHECK(difference()>10&&x<bx-2&&y<by-2);PASS("actual proxy shifts weapon left and down with exact scene HUD preservation");
 request((CvSettings){1,0,0,35,0});application_frame(scene,0);protected_pixels();red_shape(&x,&y,&area);CHECK(area>baseline_area+10);PASS("narrower actual weapon FOV increases foreground area without changing world camera");
 request((CvSettings){1,0,0,45,0});application_frame(scene,0);protected_pixels();red_shape(&x,&y,&area);CHECK(area+10<baseline_area);PASS("wider actual weapon FOV decreases foreground area with original projection restored");
 request((CvSettings){1,.073f,-.073f,44,0});application_frame(scene,0);protected_pixels();CHECK(difference()>10);FixtureApplicationReport active=application_status();CHECK(active.applied==5&&active.restored==5&&!active.faulted);PASS("combined axes and FOV complete exactly five applied and verified restored native transactions");
 {static unsigned char original_baseline[sizeof(fixture_baseline)];memcpy(original_baseline,fixture_baseline,sizeof(fixture_baseline));request((CvSettings){0,0,0,0,0});application_frame(scene,4);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));request((CvSettings){1,.073f,-.073f,44,0});application_frame(scene,4);protected_pixels();CHECK(difference()>10);active=application_status();CHECK(active.applied==6&&active.restored==6&&!active.faulted);memcpy(fixture_baseline,original_baseline,sizeof(fixture_baseline));PASS("unadmitted depth-writing normal foreground material preserves later gun transform with exact auxiliary scene and HUD pixels");}
#ifdef CV_LEGACY_PROFILE_FIXTURE_PROBE
 for(unsigned degrees=60;degrees<=120;degrees+=30){request((CvSettings){1,0,0,(float)degrees,0});application_frame(scene,0);protected_pixels();unsigned red=0;for(unsigned i=0;i<W*H;i++)if(fixture_pixels[i*4]>150&&fixture_pixels[i*4+1]<100&&fixture_pixels[i*4+2]<100)red++;CHECK(red>0&&red<baseline_area&&difference()>0);PASS("wide 60 90 120 degree native draw applies with exact restoration and protected world HUD");}
 for(int direction=-1;direction<=1;direction+=2){request((CvSettings){1,0,0,0,direction*.1f});application_frame(scene,0);protected_pixels();red_shape(&x,&y,&area);CHECK(difference()>0&&(direction>0?area>baseline_area:area<baseline_area));PASS("independent camera-space Z approaches or recedes gun with verified depth and W restoration");}
 active=application_status();CHECK(active.applied==11&&active.restored==11&&!active.faulted);
 for(unsigned axis=0;axis<2;axis++)for(int direction=-1;direction<=1;direction+=2){
  CvSettings expanded={1,0,0,120,-.3f};if(axis==0)expanded.offset_x=(float)direction;else expanded.offset_y=(float)direction;
  request(expanded);application_frame(scene,0);CHECK(difference()>0);
  /* A wide offset can legitimately cover previously empty background. Check
     the synthetic world's green and HUD's blue pixels, not its old gun box. */
  for(unsigned i=0;i<W*H;i++){const unsigned char *p=fixture_baseline+i*4;if((p[1]>150&&p[0]<100&&p[2]<100)||(p[2]>150&&p[0]<100&&p[1]<120))CHECK(!memcmp(p,fixture_pixels+i*4,4));}
  PASS("expanded signed X/Y actual GPU draw preserves original uniform and world HUD at wide FOV with independent Z");
 }
 active=application_status();CHECK(active.applied==15&&active.restored==15&&!active.faulted);
 {unsigned(*count)(void)=(unsigned(*)(void))base("CvProducerSymbolCount");int(*get)(unsigned,CvResolvedSymbol*,size_t)=(int(*)(unsigned,CvResolvedSymbol*,size_t))base("CvProducerSymbolGet");uint64_t(*calls)(unsigned)=(uint64_t(*)(unsigned))base("CvProducerSymbolCalls");uint64_t core=0,ext=0;for(unsigned i=0;i<count();i++){CvResolvedSymbol symbol;CHECK(get(i,&symbol,sizeof(symbol)));if(!strcmp(symbol.name,"glBindFramebuffer"))core=calls(i);if(!strcmp(symbol.name,"glBindFramebufferEXT"))ext=calls(i);}CHECK(!core&&ext>0);PASS("actual EXT-only framebuffer binds provide observed scene/reset/application state without a core-bind shortcut");}
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));request((CvSettings){0,0,0,0,0});application_frame(scene,5);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));request((CvSettings){1,.073f,-.073f,44,0});application_frame(scene,5);protected_pixels();CHECK(difference()>10);FixtureApplicationReport recovered=application_status();CHECK(recovered.applied==active.applied+1&&recovered.restored==recovered.applied&&!recovered.faulted);active=recovered;memcpy(fixture_baseline,saved,sizeof(saved));PASS("actual unsupported color-only UI retains only opaque camera metadata until independently calibrated full reset; gun applies/restores and world HUD pixels remain exact");}
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));request((CvSettings){0,0,0,0,0});application_frame(scene,6);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));request((CvSettings){1,.073f,-.073f,90,0});application_frame(scene,6);protected_pixels();CHECK(difference()>10);FixtureApplicationReport color=application_status();CHECK(color.applied==active.applied+1&&color.restored==color.applied&&!color.faulted);active=color;memcpy(fixture_baseline,saved,sizeof(saved));PASS("reviewed foreground color pass applies/restores with depth writes remaining OFF and unchanged world HUD pixels");}
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));request((CvSettings){0,0,0,0,0});application_frame(scene,7);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));request((CvSettings){1,-.073f,.073f,90,0});application_frame(scene,7);protected_pixels();CHECK(difference()>10);FixtureApplicationReport color=application_status();CHECK(color.applied==active.applied+1&&color.restored==color.applied&&!color.faulted);active=color;memcpy(fixture_baseline,saved,sizeof(saved));PASS("reviewed clipped color shader retains original fragment-depth output and LESS test with depth writes OFF while gun projection applies/restores");}
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));request((CvSettings){0,0,0,0,0});application_frame(scene,8);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));request((CvSettings){1,-.073f,.073f,90,0});application_frame(scene,8);protected_pixels();CHECK(difference()>10);FixtureApplicationReport opaque=application_status();CHECK(opaque.applied==active.applied+1&&opaque.restored==opaque.applied&&!opaque.faulted);active=opaque;memcpy(fixture_baseline,saved,sizeof(saved));PASS("reviewed clipped foreground applies with original LESS and depth writes ON; original fragment depth and world HUD preserved");}
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));request((CvSettings){0,0,0,0,0});application_frame(scene,9);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));request((CvSettings){1,-.073f,.073f,90,0});application_frame(scene,9);protected_pixels();CHECK(difference()>10);FixtureApplicationReport rgb=application_status();CHECK(rgb.applied==active.applied+1&&rgb.restored==rgb.applied&&!rgb.faulted);active=rgb;memcpy(fixture_baseline,saved,sizeof(saved));PASS("RGB-only opaque world and transparent depth encoding variant retain genuine camera until independent full reset; foreground applies and original world HUD preserved");}
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 {char raw[256];snprintf(raw,sizeof(raw),"%s\n// unsupported material between compatible weapons\n",scene_fragment);GLuint churn_unknown=program(scene_vertex,raw);
  for(unsigned i=0;i<24;i++){application_frame(churn_unknown,100+i);CHECK(application_status().applied==active.applied);application_frame(scene,100+i);protected_pixels();CHECK(difference()>10);FixtureApplicationReport next=application_status();CHECK(next.applied==active.applied+1&&next.restored==next.applied&&!next.faulted);active=next;}
  CHECK(status().calibrations>16);PASS("actual GPU unknown-to-known material transitions retain working viewmodel beyond sixteen distinct exact reset packets with world HUD unchanged");
 }
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));request((CvSettings){0,0,0,0,0});application_frame(scene,10);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));request((CvSettings){1,.073f,-.073f,90,0});application_frame(scene,10);protected_pixels();CHECK(difference()>10);FixtureApplicationReport fs=application_status();CHECK(fs.applied==active.applied+1&&fs.restored==fs.applied&&!fs.faulted);active=fs;memcpy(fixture_baseline,saved,sizeof(saved));application_frame(scene,0);protected_pixels();CHECK(difference()>10);fs=application_status();CHECK(fs.applied==active.applied+1&&fs.restored==fs.applied&&!fs.faulted);active=fs;PASS("FS measured lens changes on actual GPU then standard rifle recovers with restored original matrices and exact world HUD");}
 {uint64_t calibrations=status().calibrations;for(unsigned k=0;k<32;k++){application_frame(scene,200+k);protected_pixels();CHECK(difference()>10);FixtureApplicationReport next=application_status();CHECK(next.applied==active.applied+1&&next.restored==next.applied&&!next.faulted);active=next;}fprintf(stderr,"RENAMED_CAL before=%llu after=%llu\n",(unsigned long long)calibrations,(unsigned long long)status().calibrations);CHECK(status().calibrations<=calibrations+1);PASS("thirty-two actual VAO/VBO/EBO renames and disabled scissor changes preserve one calibrated coverage proof with fresh actual geometry reads and exact world HUD");}
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));double sx,sy,gx,gy,osx,osy,ogx,ogy;unsigned count;
  request((CvSettings){0,0,0,0,0});application_frame(scene,11);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));sticker_centroid(&osx,&osy,&count);red_shape(&ogx,&ogy,&count);
  request((CvSettings){1,.073f,.073f,0,0});application_frame(scene,11);protected_pixels();sticker_centroid(&sx,&sy,&count);red_shape(&gx,&gy,&count);
  CHECK(sx>osx+3&&sy>osy+3&&gx>ogx+3&&gy>ogy+3);CHECK(fabs((sx-osx)-(gx-ogx))<1.5&&fabs((sy-osy)-(gy-ogy))<1.5);
  FixtureApplicationReport a=application_status();CHECK(a.applied==active.applied+2&&a.restored==a.applied&&!a.faulted);active=a;
  request((CvSettings){1,0,0,90,0});application_frame(scene,11);protected_pixels();sticker_centroid(&sx,&sy,&count);CHECK(difference()>10);a=application_status();CHECK(a.applied==active.applied+2&&a.restored==a.applied&&!a.faulted);active=a;
  memcpy(fixture_baseline,saved,sizeof(saved));request((CvSettings){1,.073f,-.073f,90,0});PASS("separate premultiplied sticker and opaque gun follow the same camera transform; both original uniforms, blend, depth-write and exact world HUD retained");
 }
#endif
#ifdef CV_CAMERA_RECOVERY_FIXTURE
 {unsigned char saved[sizeof(fixture_baseline)];memcpy(saved,fixture_baseline,sizeof(saved));double ox[4],oy[4],nx[4],ny[4];
  request((CvSettings){0,0,0,0,0});application_frame(scene,12);memcpy(fixture_baseline,fixture_pixels,sizeof(fixture_baseline));four_sticker_centroids(ox,oy);
  request((CvSettings){1,.073f,.073f,0,0});application_frame(scene,12);protected_four_stickers();four_sticker_centroids(nx,ny);
  for(unsigned k=0;k<4;k++)CHECK(nx[k]>ox[k]+3&&ny[k]>oy[k]+3);
  FixtureApplicationReport a=application_status();CHECK(a.applied==active.applied+9&&a.restored==a.applied&&!a.faulted);active=a;
  request((CvSettings){1,.48f,-.363f,120,.33f});application_frame(scene,12);protected_four_stickers();four_sticker_centroids(nx,ny);a=application_status();CHECK(a.applied==active.applied+9&&a.restored==a.applied&&!a.faulted);active=a;
  memcpy(fixture_baseline,saved,sizeof(saved));request((CvSettings){1,.073f,-.073f,90,0});PASS("four independent alpha-cutout depth prepasses and sticker color passes follow opaque gun including 120 FOV and nonzero XYZ; exact restore and world HUD preserved");
 }
#endif
 CHECK(fixture_mode(CV_MODE_UNKNOWN));application_frame(scene,0);CHECK(!difference()&&application_status().applied==active.applied);PASS("unknown presentation cannot apply even with matched source and enabled request");
 CHECK(fixture_mode(CV_MODE_ADS));application_frame(scene,0);CHECK(!difference()&&application_status().applied==active.applied);PASS("explicit owned ADS presentation preserves complete original image");
 CHECK(fixture_mode(CV_MODE_MENU));application_frame(scene,0);CHECK(!difference()&&application_status().applied==active.applied);PASS("explicit owned menu presentation preserves complete original image");
 CHECK(fixture_mode(CV_MODE_GAMEPLAY));char unknown_fragment[256];snprintf(unknown_fragment,sizeof(unknown_fragment),"%s\n// unknown source\n",scene_fragment);GLuint unknown=program(scene_vertex,unknown_fragment);application_frame(unknown,0);CHECK(!difference()&&application_status().applied==active.applied);PASS("unknown linked source keeps original pixels despite identical appearance and matrix");
 application_frame(scene,1);CHECK(!difference()&&application_status().applied==active.applied);PASS("missing real reset proof cannot be replaced by source or profile presence");
 application_frame(scene,2);CHECK(!difference()&&application_status().applied==active.applied);PASS("partial actual reset does not authorize a later matched weapon draw");
 application_frame(scene,3);CHECK(!difference()&&application_status().applied==active.applied);PASS("depth-writing perspective draw still ends interval and later gun remains original");
 Enable(GL_DEBUG_OUTPUT);application_frame(scene,0);CHECK(!difference()&&application_status().applied==active.applied&&application_status().state_refused>active.state_refused);Disable(GL_DEBUG_OUTPUT);PASS("enabled driver debug callback route refuses before any temporary VP upload");
 void(*stop)(void)=(void(*)(void))base("CvProducerStop");stop();CHECK(!fixture_mode(CV_MODE_GAMEPLAY));application_frame(scene,0);FixtureApplicationReport final=application_status();CHECK(!difference()&&final.applied==active.applied&&final.restored==final.applied&&!final.faulted);PASS("stopping observer disables application while cached proxy calls preserve baseline rendering");
 printf("{\"passed\":%u,\"ownedApplied\":%llu,\"ownedRestored\":%llu,\"uniformRestorationChecks\":%u,\"protectedPixelsExact\":true,\"faulted\":false,\"runtimeInstalled\":false,\"gameAccepted\":false,\"scope\":\"Pinned owned executable source policy and explicit owned modes; actual requested-settings to proxy draw apply restore GPU pipeline, not game classification\"}\n",passed,(unsigned long long)final.applied,(unsigned long long)final.restored,fixture_restorations);
}
