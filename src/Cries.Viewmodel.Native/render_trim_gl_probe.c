/* Owned images/shaders and modeled identities only. Never a game admission
   policy: validates original-count0 dispatch and independent raw GL checks. */
#include <stdio.h>
#include <string.h>
#include "render_trim.h"
#include "render_trim_raw.h"
static unsigned checks,zeroed;static PFNGLUSEPROGRAMPROC use_program;static PFNGLUNIFORM1IPROC uniform1;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s GL=%x\n",__LINE__,#x,glGetError());return 1;}checks++;}while(0)
static void *get(const char *n){PROC p=wglGetProcAddress(n);return !p||p==(PROC)1||p==(PROC)2||p==(PROC)3||p==(PROC)-1?NULL:(void*)p;}
static GLuint program(void){
 PFNGLCREATESHADERPROC create=(PFNGLCREATESHADERPROC)get("glCreateShader");PFNGLSHADERSOURCEPROC source=(PFNGLSHADERSOURCEPROC)get("glShaderSource");PFNGLCOMPILESHADERPROC compile=(PFNGLCOMPILESHADERPROC)get("glCompileShader");PFNGLGETSHADERIVPROC shader_i=(PFNGLGETSHADERIVPROC)get("glGetShaderiv");PFNGLCREATEPROGRAMPROC make=(PFNGLCREATEPROGRAMPROC)get("glCreateProgram");PFNGLATTACHSHADERPROC attach=(PFNGLATTACHSHADERPROC)get("glAttachShader");PFNGLLINKPROGRAMPROC link=(PFNGLLINKPROGRAMPROC)get("glLinkProgram");PFNGLGETPROGRAMIVPROC program_i=(PFNGLGETPROGRAMIVPROC)get("glGetProgramiv");PFNGLDELETESHADERPROC drop=(PFNGLDELETESHADERPROC)get("glDeleteShader");if(!create||!source||!compile||!shader_i||!make||!attach||!link||!program_i||!drop)return 0;
 const char *vs="#version 330\nvoid main(){vec2 p[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));gl_Position=vec4(p[gl_VertexID],0,1);}";
 const char *fs="#version 330\nuniform sampler2D _MainTex;out vec4 color;void main(){color=texture(_MainTex,vec2(.5));}";
 GLuint shaders[2]={create(GL_VERTEX_SHADER),create(GL_FRAGMENT_SHADER)};const char *strings[2]={vs,fs};for(unsigned i=0;i<2;i++){GLint okay=0;source(shaders[i],1,&strings[i],NULL);compile(shaders[i]);shader_i(shaders[i],GL_COMPILE_STATUS,&okay);if(!okay)return 0;}
 GLuint p=make();attach(p,shaders[0]);attach(p,shaders[1]);link(p);GLint okay=0;program_i(p,GL_LINK_STATUS,&okay);drop(shaders[0]);drop(shaders[1]);return okay?p:0;
}
static void draw(const CvTrimRawGl *raw,CvRenderTrim *state,const CvExecutableIdentity *identity,GLuint texture,GLint location,int filtered){
 glBindTexture(GL_TEXTURE_2D,texture);GLsizei count=3;if(filtered&&CvTrimMatch(state,identity,texture,1001,2000)&&CvTrimRawAccept(raw,identity->identity.program,location,0,texture)){count=0;zeroed++;}glDrawArrays(GL_TRIANGLES,0,count);
}
static void frame(const CvTrimRawGl *raw,CvRenderTrim *state,const CvExecutableIdentity *identity,GLuint glow,GLuint hud,GLint location,int filtered,unsigned char *pixels){
 glDisable(GL_SCISSOR_TEST);glDepthMask(GL_TRUE);glClearColor(0,0,.25f,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDepthMask(GL_FALSE);
 glEnable(GL_SCISSOR_TEST);glScissor(20,20,24,24);draw(raw,state,identity,glow,location,filtered);glScissor(0,0,8,8);draw(raw,state,identity,hud,location,filtered);glDisable(GL_SCISSOR_TEST);glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
}
int main(void){
 WNDCLASSW wc={0};wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"CriesOwnedTrimProbe";wc.hInstance=GetModuleHandleW(NULL);CHECK(RegisterClassW(&wc));HWND window=CreateWindowW(wc.lpszClassName,L"Owned draw trim",WS_POPUP,0,0,64,64,NULL,NULL,wc.hInstance,NULL);CHECK(window);HDC dc=GetDC(window);
 PIXELFORMATDESCRIPTOR p={0};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;p.cDepthBits=24;p.cStencilBits=8;int pf=ChoosePixelFormat(dc,&p);CHECK(pf&&SetPixelFormat(dc,pf,&p));HGLRC context=wglCreateContext(dc);CHECK(context&&wglMakeCurrent(dc,context));
 unsigned major=0,minor=0;CHECK(sscanf((const char*)glGetString(GL_VERSION),"%u.%u",&major,&minor)==2&&(major>4||(major==4&&minor>=5)));
 use_program=(PFNGLUSEPROGRAMPROC)get("glUseProgram");uniform1=(PFNGLUNIFORM1IPROC)get("glUniform1i");PFNGLGETUNIFORMLOCATIONPROC location_fn=(PFNGLGETUNIFORMLOCATIONPROC)get("glGetUniformLocation");CHECK(use_program&&uniform1&&location_fn);GLuint prog=program();CHECK(prog);use_program(prog);GLint location=location_fn(prog,"_MainTex");CHECK(location>=0);uniform1(location,0);
 CvResetGl gl={0};gl.integer=glGetIntegerv;gl.enabled=glIsEnabled;gl.integer_i=(PFNGLGETINTEGERI_VPROC)get("glGetIntegeri_v");CvTrimRawGl raw={&gl,(PFNGLGETUNIFORMIVPROC)get("glGetUniformiv"),(PFNGLGETQUERYIVPROC)get("glGetQueryiv"),(void(APIENTRY*)(GLenum,void**))get("glGetPointerv")};CHECK(gl.integer_i&&raw.uniform_i&&raw.query_i);
 GLuint textures[2];glGenTextures(2,textures);unsigned char bytes[32*32*4];for(unsigned t=0;t<2;t++){for(unsigned i=0;i<32*32;i++){bytes[i*4]=(unsigned char)(t?0:255);bytes[i*4+1]=(unsigned char)(t?255:0);bytes[i*4+2]=0;bytes[i*4+3]=255;}glBindTexture(GL_TEXTURE_2D,textures[t]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,32,32,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);}
 glViewport(0,0,64,64);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDisable(GL_STENCIL_TEST);
 CvRenderTrim state;CvTrimReset(&state);CvExecutableIdentity identity={0};identity.identity=(CvProgramIdentity){1,2,3,4,prog,0};memset(identity.vertex,0x11,32);memset(identity.fragment,0x22,32);
 /* Fixture models a previously captured token; real source/hash learning is
    separately checked by render_trim_tests and never bypassed in product. */
 state.valid=1;state.learned_epoch=state.epoch;state.captured=1000;state.texture=textures[0];state.executable=identity;
 glBindTexture(GL_TEXTURE_2D,textures[0]);SetLastError(0x1234);CHECK(CvTrimRawAccept(&raw,prog,location,0,textures[0])&&GetLastError()==0x1234&&glGetError()==GL_NO_ERROR);
 unsigned char baseline[64*64*4],filtered[64*64*4];frame(&raw,&state,&identity,textures[0],textures[1],location,0,baseline);frame(&raw,&state,&identity,textures[0],textures[1],location,1,filtered);CHECK(zeroed==1&&glGetError()==GL_NO_ERROR);
 CHECK(memcmp(baseline+(32*64+32)*4,filtered+(32*64+32)*4,4)!=0);for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++)if(x<20||x>=44||y<20||y>=44)CHECK(!memcmp(baseline+(y*64+x)*4,filtered+(y*64+x)*4,4));
 glBindTexture(GL_TEXTURE_2D,textures[0]);glEnable(GL_STENCIL_TEST);CHECK(CvTrimRawAccept(&raw,prog,location,0,textures[0]));glStencilOp(GL_REPLACE,GL_KEEP,GL_KEEP);CHECK(!CvTrimRawAccept(&raw,prog,location,0,textures[0]));glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glDisable(GL_STENCIL_TEST);glDepthMask(GL_TRUE);CHECK(!CvTrimRawAccept(&raw,prog,location,0,textures[0]));glDepthMask(GL_FALSE);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);CHECK(!CvTrimRawAccept(&raw,prog,location,0,textures[0]));glBlendFunc(GL_SRC_ALPHA,GL_ONE);
 PFNGLGENQUERIESPROC gen=(PFNGLGENQUERIESPROC)get("glGenQueries");PFNGLBEGINQUERYPROC begin=(PFNGLBEGINQUERYPROC)get("glBeginQuery");PFNGLENDQUERYPROC end=(PFNGLENDQUERYPROC)get("glEndQuery");PFNGLDELETEQUERIESPROC drop=(PFNGLDELETEQUERIESPROC)get("glDeleteQueries");CHECK(gen&&begin&&end&&drop);GLuint query;gen(1,&query);begin(GL_SAMPLES_PASSED,query);CHECK(!CvTrimRawAccept(&raw,prog,location,0,textures[0]));end(GL_SAMPLES_PASSED);drop(1,&query);CHECK(glGetError()==GL_NO_ERROR);
 /* Copy on ACTIVE unit3 must not be mistaken for sampled unit0. Verify the
    original copy executes, changes only its destination, and preserves state. */
 PFNGLACTIVETEXTUREPROC active_texture=(PFNGLACTIVETEXTUREPROC)get("glActiveTexture");PFNGLGETTEXTUREIMAGEPROC image=(PFNGLGETTEXTUREIMAGEPROC)get("glGetTextureImage");CHECK(active_texture&&image);
 unsigned char before_copy[4096],after_copy[4096],copied[4096],source_pixel[4];image(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,before_copy);glReadPixels(48,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,source_pixel);
 CvRenderTrim copy_state=state;uint32_t destination=0;active_texture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,textures[0]);active_texture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,textures[1]);
 SetLastError(0x4567);CHECK(CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination)&&destination==textures[1]&&GetLastError()==0x4567);CvTrimCopy2D(&copy_state,1,identity.identity.share_group,destination);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,48,48,1,1);
 image(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,after_copy);image(textures[1],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,copied);CHECK(!memcmp(before_copy,after_copy,4096)&&!memcmp(copied,source_pixel,4));CHECK(copy_state.valid&&copy_state.copy.unrelated==1&&copy_state.copy.revoked==0);
 GLint active=-1,binding=-1;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);gl.integer_i(GL_TEXTURE_BINDING_2D,0,&binding);CHECK(active==GL_TEXTURE3&&binding==(GLint)textures[0]);
 active_texture(GL_TEXTURE0);CHECK(CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination)&&destination==textures[0]);CvTrimCopy2D(&copy_state,1,identity.identity.share_group,destination);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,48,48,1,1);image(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,after_copy);CHECK(!copy_state.valid&&copy_state.copy.revoked==1&&memcmp(before_copy,after_copy,4096));
 destination=123;CHECK(!CvTrimRawCopy2D(&raw,GL_TEXTURE_CUBE_MAP_POSITIVE_X,&destination)&&destination==123);glBindTexture(GL_TEXTURE_2D,0);CHECK(!CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination));glBindTexture(GL_TEXTURE_2D,textures[0]);
 glEnable(0xffff);CHECK(CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination)&&glGetError()==GL_INVALID_ENUM);CHECK(glGetError()==GL_NO_ERROR);glEnable(GL_DEBUG_OUTPUT);CHECK(!CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination));glDisable(GL_DEBUG_OUTPUT);
 /* Sustained owned sequence: four parameter setters on active unit3 between
    every selected unit0 draw. The selected pixels, active unit and scene stay
    intact while 1000 original zero-count draw dispatches remain eligible. */
 CvRenderTrim parameter_state=state;unsigned continued=0;const GLfloat border[4]={.25f,.5f,.75f,1.f};const GLint channels[4]={GL_RED,GL_GREEN,GL_BLUE,GL_ALPHA};image(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,before_copy);active_texture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,textures[1]);
 for(unsigned frame_index=0;frame_index<1000;frame_index++){
  for(unsigned variant=0;variant<4;variant++){
   destination=0;int known=CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination);CvTrimParameter2D(&parameter_state,known,identity.identity.share_group,destination);
   if(variant==0)glTexParameterf(GL_TEXTURE_2D,GL_TEXTURE_MIN_LOD,-.5f);else if(variant==1)glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,border);else if(variant==2)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);else glTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,channels);
  }
  GLsizei count=3;if(CvTrimMatch(&parameter_state,&identity,textures[0],1001,2000)&&CvTrimRawAccept(&raw,prog,location,0,textures[0])){count=0;continued++;}glDrawArrays(GL_TRIANGLES,0,count);
 }
 CHECK(continued==1000&&parameter_state.valid&&parameter_state.parameters.checked==4000&&parameter_state.parameters.unrelated==4000&&parameter_state.parameters.revoked==0);
 GLfloat lod=0,read_border[4]={0};GLint wrap=0,read_channels[4]={0};glGetTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_MIN_LOD,&lod);glGetTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,read_border);glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,&wrap);glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,read_channels);CHECK(lod==-.5f&&!memcmp(border,read_border,sizeof(border))&&wrap==GL_CLAMP_TO_EDGE&&!memcmp(channels,read_channels,sizeof(channels)));
 image(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,after_copy);glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,baseline);glGetIntegerv(GL_ACTIVE_TEXTURE,&active);gl.integer_i(GL_TEXTURE_BINDING_2D,0,&binding);CHECK(!memcmp(before_copy,after_copy,4096)&&!memcmp(baseline,filtered,sizeof(baseline))&&active==GL_TEXTURE3&&binding==(GLint)textures[0]&&glGetError()==GL_NO_ERROR);
 active_texture(GL_TEXTURE0);CHECK(CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination)&&destination==textures[0]);CvTrimParameter2D(&parameter_state,1,identity.identity.share_group,destination);const GLint swapped[4]={GL_GREEN,GL_RED,GL_BLUE,GL_ALPHA};glTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,swapped);glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,read_channels);image(textures[0],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,after_copy);CHECK(!parameter_state.valid&&parameter_state.parameters.revoked==1&&!memcmp(swapped,read_channels,sizeof(swapped))&&!memcmp(before_copy,after_copy,4096));glTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,channels);
 /* Two distinct names CAN share storage. The view call disables the preview
    before copying through the alias actually modifies its parent image. */
 PFNGLTEXSTORAGE2DPROC storage=(PFNGLTEXSTORAGE2DPROC)get("glTexStorage2D");PFNGLTEXTUREVIEWPROC texture_view=(PFNGLTEXTUREVIEWPROC)get("glTextureView");CHECK(storage&&texture_view);GLuint aliases[2];glGenTextures(2,aliases);CHECK(aliases[0]&&aliases[1]&&aliases[0]!=aliases[1]);glBindTexture(GL_TEXTURE_2D,aliases[0]);storage(GL_TEXTURE_2D,1,GL_RGBA8,32,32);memset(before_copy,17,4096);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,32,32,GL_RGBA,GL_UNSIGNED_BYTE,before_copy);
 CvRenderTrim alias_state=state;alias_state.texture=aliases[0];CvTrimOperation(&alias_state,CvTrimClassify("glTextureView"),0,0);texture_view(aliases[1],GL_TEXTURE_2D,aliases[0],GL_RGBA8,0,1,0,1);glBindTexture(GL_TEXTURE_2D,aliases[1]);CHECK(CvTrimRawCopy2D(&raw,GL_TEXTURE_2D,&destination)&&destination==aliases[1]);CvTrimCopy2D(&alias_state,1,identity.identity.share_group,destination);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,48,48,1,1);image(aliases[0],0,GL_RGBA,GL_UNSIGNED_BYTE,4096,after_copy);CHECK(alias_state.unsafe&&!alias_state.valid&&memcmp(before_copy,after_copy,4096)&&!memcmp(after_copy,source_pixel,4));glDeleteTextures(2,aliases);glBindTexture(GL_TEXTURE_2D,textures[0]);CHECK(glGetError()==GL_NO_ERROR);
 /* Exercise the actual driver with split READ/DRAW bindings. Default discard
    cannot invalidate a sampled texture; READ discard of its attached FBO can. */
 PFNGLGENFRAMEBUFFERSPROC gen_fbo=(PFNGLGENFRAMEBUFFERSPROC)get("glGenFramebuffers");PFNGLBINDFRAMEBUFFERPROC bind_fbo=(PFNGLBINDFRAMEBUFFERPROC)get("glBindFramebuffer");PFNGLFRAMEBUFFERTEXTURE2DPROC attach=(PFNGLFRAMEBUFFERTEXTURE2DPROC)get("glFramebufferTexture2D");PFNGLINVALIDATEFRAMEBUFFERPROC discard=(PFNGLINVALIDATEFRAMEBUFFERPROC)get("glInvalidateFramebuffer");PFNGLINVALIDATESUBFRAMEBUFFERPROC discard_sub=(PFNGLINVALIDATESUBFRAMEBUFFERPROC)get("glInvalidateSubFramebuffer");PFNGLDELETEFRAMEBUFFERSPROC delete_fbo=(PFNGLDELETEFRAMEBUFFERSPROC)get("glDeleteFramebuffers");CHECK(gen_fbo&&bind_fbo&&attach&&discard&&discard_sub&&delete_fbo);
 uint32_t actual=123;CvRenderTrim learned=state;GLenum depth_attachment=GL_DEPTH;
 SetLastError(0x4321);CHECK(CvTrimRawFramebuffer(&raw,GL_FRAMEBUFFER,&actual)&&actual==0&&GetLastError()==0x4321);
 CvTrimOperation(&state,CvTrimClassify("glInvalidateFramebuffer"),1,actual);discard(GL_FRAMEBUFFER,1,&depth_attachment);CHECK(CvTrimMatch(&state,&identity,textures[0],1001,2000));
 CHECK(CvTrimRawFramebuffer(&raw,GL_DRAW_FRAMEBUFFER,&actual)&&actual==0);CvTrimOperation(&state,CvTrimClassify("glInvalidateSubFramebuffer"),1,actual);discard_sub(GL_DRAW_FRAMEBUFFER,1,&depth_attachment,0,0,16,16);CHECK(CvTrimMatch(&state,&identity,textures[0],1001,2000));
 GLuint fbo;gen_fbo(1,&fbo);CHECK(fbo!=0);bind_fbo(GL_READ_FRAMEBUFFER,fbo);attach(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,textures[0],0);
 CHECK(CvTrimRawFramebuffer(&raw,GL_FRAMEBUFFER,&actual)&&actual==0);CHECK(CvTrimRawFramebuffer(&raw,GL_DRAW_FRAMEBUFFER,&actual)&&actual==0);
 CHECK(CvTrimRawFramebuffer(&raw,GL_READ_FRAMEBUFFER,&actual)&&actual==fbo);CvTrimOperation(&state,CvTrimClassify("glInvalidateFramebuffer"),1,actual);GLenum color_attachment=GL_COLOR_ATTACHMENT0;discard(GL_READ_FRAMEBUFFER,1,&color_attachment);CHECK(!CvTrimMatch(&state,&identity,textures[0],1001,2000));
 state=learned;bind_fbo(GL_DRAW_FRAMEBUFFER,fbo);CHECK(CvTrimRawFramebuffer(&raw,GL_FRAMEBUFFER,&actual)&&actual==fbo);CvTrimOperation(&state,CvTrimClassify("glInvalidateSubFramebuffer"),1,actual);discard_sub(GL_FRAMEBUFFER,1,&color_attachment,0,0,16,16);CHECK(!CvTrimMatch(&state,&identity,textures[0],1001,2000));
 GLint read_binding=-1,draw_binding=-1;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read_binding);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw_binding);CHECK(read_binding==(GLint)fbo&&draw_binding==(GLint)fbo&&glGetError()==GL_NO_ERROR);
 actual=123;CHECK(!CvTrimRawFramebuffer(&raw,0xffff,&actual)&&actual==123&&glGetError()==GL_NO_ERROR);
 glEnable(0xffff);CHECK(CvTrimRawFramebuffer(&raw,GL_READ_FRAMEBUFFER,&actual)&&actual==fbo&&glGetError()==GL_INVALID_ENUM);CHECK(glGetError()==GL_NO_ERROR);
 glEnable(GL_DEBUG_OUTPUT);CHECK(!CvTrimRawFramebuffer(&raw,GL_FRAMEBUFFER,&actual));glDisable(GL_DEBUG_OUTPUT);CHECK(glGetError()==GL_NO_ERROR);
 bind_fbo(GL_FRAMEBUFFER,0);delete_fbo(1,&fbo);
 glDeleteTextures(2,textures);use_program(0);((PFNGLDELETEPROGRAMPROC)get("glDeleteProgram"))(prog);CHECK(wglMakeCurrent(NULL,NULL)&&wglDeleteContext(context));ReleaseDC(window,dc);DestroyWindow(window);
 printf("{\"passed\":%u,\"zeroedDraws\":%u,\"continuedDraws\":%u,\"unrelatedParameterUpdates\":4000,\"scope\":\"Owned GPU selected zero-count dispatch continues across unrelated parameter changes; scene/selected pixels exact; selected state/view aliases revoke; not sustained game or FPS acceptance\"}\n",checks,zeroed,continued);return 0;
}
