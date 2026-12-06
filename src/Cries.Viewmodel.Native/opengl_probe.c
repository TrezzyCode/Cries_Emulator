#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "viewmodel.h"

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
static GLint vp_locations[4],color_location;
static unsigned passed,restoration_checks,world_rejections;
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
/* Probe-owned draw scope. It is NOT installed in HD-Player and has no hooks.
   VP history is supplied by this owned caller; the planner never queries GL. */
static int draw_scope(CvFacts *f,CvSettings s,const float vertices[9]) {
 float adjusted[16],after[16];CvResult result;
 set_matrix(vp_locations[0],4,f->candidate_vp);
 int apply=CriesViewmodelPlan(f,&s,adjusted,&result);
 if(apply)set_matrix(vp_locations[0],4,adjusted);
 triangle(vertices);
 if(apply)set_matrix(vp_locations[0],4,f->candidate_vp);
 for(unsigned i=0;i<4;i++)get_uniform(program,vp_locations[i],after+i*4);
 CHECK(!memcmp(after,f->candidate_vp,sizeof(after)));
 GLint active=0;glGetIntegerv(0x8b8d,&active);CHECK(active==(GLint)program);restoration_checks++;
 return apply;
}
static void color(unsigned r,unsigned g,unsigned b){set_color(color_location,r/255.f,g/255.f,b/255.f,1);}
static void render(CvSettings s,uint32_t flags) {
 glViewport(0,0,W,H);glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glDisable(GL_DITHER);
 glDisable(0x8db9);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 glClearColor(10/255.f,12/255.f,15/255.f,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 CvFacts f=facts(CV_WEAPON);f.verified_flags=flags;
 const float background[18]={-2,-1.5f,-4,2,-1.5f,-4,2,1.5f,-4,-2,-1.5f,-4,2,1.5f,-4,-2,1.5f,-4};
 color(25,85,45);set_matrix(vp_locations[0],4,f.scene_vp);triangle(background);triangle(background+9);
 /* Same shader and a nominal weapon role, but world projection: must reject. */
 const float world[9]={-.9f,.65f,-2,-.2f,.65f,-2,-.55f,.95f,-2};
 CvFacts outside=f;memcpy(outside.candidate_vp,outside.scene_vp,sizeof(outside.scene_vp));color(195,70,160);
 CHECK(!draw_scope(&outside,s,world));world_rejections++;
 glClear(GL_DEPTH_BUFFER_BIT);glDepthFunc(GL_LEQUAL);
 CHECK(glIsEnabled(GL_DEPTH_TEST)&&!glIsEnabled(GL_SCISSOR_TEST));
 GLint fb=0,viewport[4];glGetIntegerv(0x8ca6,&fb);glGetIntegerv(GL_VIEWPORT,viewport);
 CHECK(fb==0&&viewport[2]==W&&viewport[3]==H&&wglGetCurrentContext()!=NULL);
 /* Keep the owned triangles inside the viewport for all tested offsets/FOVs.
    Otherwise an exact-translation mask test measures clipping, not motion. */
 const float gun[9]={.30f,-.36f,-1.5f,.65f,-.36f,-1.5f,.60f,-.20f,-1.5f};
 const float hand[9]={.38f,-.45f,-1.6f,.65f,-.42f,-1.6f,.50f,-.15f,-1.6f};
 color(25,175,240);draw_scope(&f,s,gun);f.role=CV_ARMS;color(235,170,60);draw_scope(&f,s,hand);
 /* HUD must remain outside the planner's accepted roles. */
 glDisable(GL_DEPTH_TEST);CvFacts hud=f;hud.role=CV_HUD;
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
int main(int argc,char **argv) {
 CHECK(argc==2);
 HWND window=CreateWindowExA(0,"STATIC","Cries isolated viewmodel probe",WS_POPUP,-32000,-32000,W,H,NULL,NULL,GetModuleHandleA(NULL),NULL);CHECK(window);
 HDC dc=GetDC(window);CHECK(dc);PIXELFORMATDESCRIPTOR format={0};format.nSize=sizeof(format);format.nVersion=1;format.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;format.iPixelType=PFD_TYPE_RGBA;format.cColorBits=24;format.cDepthBits=24;
 int pixel=ChoosePixelFormat(dc,&format);CHECK(pixel&&SetPixelFormat(dc,pixel,&format));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 const char *version=(const char*)glGetString(GL_VERSION);CHECK(version);
 LOAD(CreateShaderFn,CreateShader);LOAD(ShaderSourceFn,ShaderSource);LOAD(CompileShaderFn,CompileShader);LOAD(GetShaderivFn,GetShaderiv);LOAD(CreateProgramFn,CreateProgram);LOAD(AttachShaderFn,AttachShader);LOAD(LinkProgramFn,LinkProgram);LOAD(GetProgramivFn,GetProgramiv);LOAD(UseProgramFn,UseProgram);LOAD(GetUniformLocationFn,GetUniformLocation);
 set_matrix=(Uniform4fvFn)proc("glUniform4fv");set_color=(Uniform4fFn)proc("glUniform4f");get_uniform=(GetUniformfvFn)proc("glGetUniformfv");
 const char *vs="#version 130\nuniform vec4 vp[4];void main(){gl_Position=vp[0]*gl_Vertex.x+vp[1]*gl_Vertex.y+vp[2]*gl_Vertex.z+vp[3]*gl_Vertex.w;}";
 const char *fs="#version 130\nuniform vec4 color;void main(){gl_FragColor=color;}";
 GLuint vertex=CreateShader(0x8b31),fragment=CreateShader(0x8b30);ShaderSource(vertex,1,&vs,NULL);ShaderSource(fragment,1,&fs,NULL);CompileShader(vertex);CompileShader(fragment);GLint valid=0;GetShaderiv(vertex,0x8b81,&valid);CHECK(valid);GetShaderiv(fragment,0x8b81,&valid);CHECK(valid);
 program=CreateProgram();AttachShader(program,vertex);AttachShader(program,fragment);LinkProgram(program);GetProgramiv(program,0x8b82,&valid);CHECK(valid);UseProgram(program);
 for(unsigned i=0;i<4;i++){char name[16];snprintf(name,sizeof(name),"vp[%u]",i);vp_locations[i]=GetUniformLocation(program,name);CHECK(vp_locations[i]>=0);}color_location=GetUniformLocation(program,"color");CHECK(color_location>=0);
 CvSettings s={0,0,0,0,0};render(s,CV_REQUIRED_FLAGS);memcpy(baseline,pixels,sizeof(pixels));Bounds base=bounds(baseline);save(argv[1],"original");PASS("baseline GPU image");
 s.enabled=1;render(s,CV_REQUIRED_FLAGS);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("neutral exact restoration");
 const char *names[4]={"left","right","up","down"};
 for(unsigned i=0;i<4;i++){s=(CvSettings){1,0,0,0,0};if(i<2)s.offset_x=i==0?-.1f:.1f;else s.offset_y=i==2?.1f:-.1f;render(s,CV_REQUIRED_FLAGS);protected_pixels();Bounds b=bounds(pixels);CHECK(b.count==base.count);CHECK(fabs((b.x-base.x)-s.offset_x*W/2)<.01);CHECK(fabs((b.y-base.y)-s.offset_y*H/2)<.01);save(argv[1],names[i]);PASS(names[i]);}
 s=(CvSettings){1,0,0,44,0};render(s,CV_REQUIRED_FLAGS);protected_pixels();Bounds wide=bounds(pixels);CHECK(wide.count<base.count);save(argv[1],"fov44");PASS("wider vertical projection");
 s=(CvSettings){1,-.1f,.1f,44,0};render(s,CV_REQUIRED_FLAGS);protected_pixels();Bounds combined=bounds(pixels);
 CHECK(combined.count==wide.count);CHECK(fabs(combined.x-wide.x+16)<.01&&fabs(combined.y-wide.y-12)<.01);
 save(argv[1],"combined");PASS("both position axes combine independently with FOV");
 s=(CvSettings){1,0,0,36,0};
 s.target_vertical_degrees=36;render(s,CV_REQUIRED_FLAGS);protected_pixels();CHECK(bounds(pixels).count>base.count);save(argv[1],"fov36");PASS("narrower vertical projection");
 s=(CvSettings){1,.1f,-.1f,44,0};render(s,CV_REQUIRED_FLAGS&~CV_IDENTITY);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("unknown identity retains image");
 render(s,CV_REQUIRED_FLAGS&~CV_FULL_DEPTH_RESET);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));
 render(s,CV_REQUIRED_FLAGS&~CV_EXCLUSIVE_UNIFORM);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));PASS("missing reset coverage or exclusive access retains image");
 render((CvSettings){0,0,0,0,0},CV_REQUIRED_FLAGS);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));save(argv[1],"restored");PASS("disabled restores original image");
 CHECK(restoration_checks>=50);PASS("VP and active program restored after every draw scope");CHECK(world_rejections>=10);PASS("same-source world projection excluded");
 CHECK(glGetError()==GL_NO_ERROR);glEnable(0xffffffffu);render((CvSettings){1,.1f,0,0,0},CV_REQUIRED_FLAGS);CHECK(glGetError()==GL_INVALID_ENUM);CHECK(glGetError()==GL_NO_ERROR);PASS("existing GL error preserved");
 printf("{\"passed\":%u,\"restorationChecks\":%u,\"sameSourceWorldRejections\":%u,\"glVersion\":\"%s\",\"runtimeIntegrated\":false,\"scope\":\"Owned synthetic OpenGL fixture; not game acceptance\"}\n",passed,restoration_checks,world_rejections,version);
 wglMakeCurrent(NULL,NULL);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);return 0;
}
