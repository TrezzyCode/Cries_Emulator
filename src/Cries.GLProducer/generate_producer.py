from pathlib import Path
import sys

root=Path(__file__).parent
# Each entry has a complete ABI signature and original-call observation. Default
# wrappers preserve inputs; the explicit gated application build joins draws to
# snapshot/apply/original-dispatch/restore, independently of resolver forwarding.
functions=[
('wglCreateContext','HGLRC','WINAPI','HDC dc','dc','if(result){CvContextCreate(observer,(uint64_t)(uintptr_t)result,0);CvContextLegacyCreation(observer,(uint64_t)(uintptr_t)result);report.created_contexts++;}',False),
('wglCreateContextAttribsARB','HGLRC','WINAPI','HDC dc,HGLRC share,const int *attributes','dc,share,attributes','if(result){CvContextCreate(observer,(uint64_t)(uintptr_t)result,(uint64_t)(uintptr_t)share);report.created_contexts++;}',False),
('wglMakeCurrent','BOOL','WINAPI','HDC dc,HGLRC context','dc,context','CvMakeCurrent(observer,thread_id(),(uint64_t)(uintptr_t)context,result!=0);binding_update();',False),
('wglMakeContextCurrentARB','BOOL','WINAPI','HDC dc,HDC read,HGLRC context','dc,read,context','CvMakeCurrent(observer,thread_id(),(uint64_t)(uintptr_t)context,result!=0);binding_update();',False),
('wglDeleteContext','BOOL','WINAPI','HGLRC context','context','CvContextDelete(observer,(uint64_t)(uintptr_t)context,result!=0);',False),
('wglShareLists','BOOL','WINAPI','HGLRC first,HGLRC second','first,second','CvContextShare(observer,(uint64_t)(uintptr_t)first,(uint64_t)(uintptr_t)second,result!=0);',False),
('glCreateShader','GLuint','APIENTRY','GLenum type','type','CvShaderCreate(observer,thread_id(),result,type);',True),
('glShaderSource','void','APIENTRY','GLuint shader,GLsizei count,const char *const *strings,const GLint *lengths','shader,count,strings,lengths','source_event(shader,count,strings,lengths);',True),
('glCompileShader','void','APIENTRY','GLuint shader','shader','CvShaderCompile(observer,thread_id(),shader);',True),
('glGetShaderiv','void','APIENTRY','GLuint shader,GLenum pname,GLint *params','shader,pname,params','if(pname==0x8b81&&params)CvShaderCompileResult(observer,thread_id(),shader,*params!=0);',True),
('glDeleteShader','void','APIENTRY','GLuint shader','shader','CvShaderDelete(observer,thread_id(),shader);',True),
('glCreateProgram','GLuint','APIENTRY','void','','CvProgramCreate(observer,thread_id(),result);',True),
('glAttachShader','void','APIENTRY','GLuint program,GLuint shader','program,shader','CvProgramAttach(observer,thread_id(),program,shader,1);',True),
('glDetachShader','void','APIENTRY','GLuint program,GLuint shader','program,shader','CvProgramAttach(observer,thread_id(),program,shader,0);',True),
('glLinkProgram','void','APIENTRY','GLuint program','program','CvProgramLink(observer,thread_id(),program);',True),
('glGetProgramiv','void','APIENTRY','GLuint program,GLenum pname,GLint *params','program,pname,params','if(pname==0x8b82&&params){CvProgramLinkResult(observer,thread_id(),program,*params!=0);\n#ifdef CV_RELEASE_VIEWMODEL\n CvExecutableIdentity identity;int known=CvObserverExecutableIdentity(observer,thread_id(),program,&identity,sizeof(identity));CvProgramAuditLink(program,known?&identity:NULL,*params!=0);\n#endif\n }',True),
('glUseProgram','void','APIENTRY','GLuint program','program','if(observed_program>=0)CvProgramUse(observer,thread_id(),(GLuint)observed_program);else lose_history();',True),
('glDeleteProgram','void','APIENTRY','GLuint program','program','CvProgramDelete(observer,thread_id(),program);',True),
('glGetActiveUniform','void','APIENTRY','GLuint program,GLuint index,GLsizei size,GLsizei *length,GLint *count,GLenum *type,char *name','program,index,size,length,count,type,name','if(size>0&&name&&count&&type&&memchr(name,0,(size_t)size))CvMatrixInterface(observer,thread_id(),program,name,*type,*count);',True),
('glGetUniformLocation','GLint','APIENTRY','GLuint program,const char *name','program,name','if(name)CvUniformLocation(observer,thread_id(),program,name,result);',True),
('glUniform4fv','void','APIENTRY','GLint location,GLsizei count,const GLfloat *values','location,count,values','CvUniform4(observer,thread_id(),location,count,values);',True),
('glUniform4f','void','APIENTRY','GLint location,GLfloat x,GLfloat y,GLfloat z,GLfloat w','location,x,y,z,w','float values[4]={x,y,z,w};CvUniform4(observer,thread_id(),location,1,values);',True),
('glUniformMatrix4fv','void','APIENTRY','GLint location,GLsizei count,GLboolean transpose,const GLfloat *values','location,count,transpose,values','CvUniform4(observer,thread_id(),location,0,NULL);',True),
('glProgramUniform4fv','void','APIENTRY','GLuint program,GLint location,GLsizei count,const GLfloat *values','program,location,count,values','CvProgramInvalidate(observer,thread_id(),program);report.coverage_incomplete=1;',True),
('glProgramBinary','void','APIENTRY','GLuint program,GLenum format,const void *binary,GLsizei length','program,format,binary,length','CvProgramInvalidate(observer,thread_id(),program);\n#ifdef CV_RELEASE_VIEWMODEL\n CvProgramAuditBinary(program);\n#endif\n ',True),
('glBindFramebuffer','void','APIENTRY','GLenum target,GLuint framebuffer','target,framebuffer','if(target==0x8d40||target==0x8ca9)CvObserveState(observer,thread_id(),CV_STATE_FRAMEBUFFER,(int)framebuffer,0,0,0,0);',True),
('glBindFramebufferEXT','void','APIENTRY','GLenum target,GLuint framebuffer','target,framebuffer','if(target==0x8d40||target==0x8ca9)CvObserveState(observer,thread_id(),CV_STATE_FRAMEBUFFER,(int)framebuffer,0,0,0,0);',True),
('glViewport','void','APIENTRY','GLint x,GLint y,GLsizei width,GLsizei height','x,y,width,height','CvObserveState(observer,thread_id(),CV_STATE_VIEWPORT,x,y,width,height,0);',True),
('glEnable','void','APIENTRY','GLenum cap','cap','cap_event(cap,1);',True),
('glDisable','void','APIENTRY','GLenum cap','cap','cap_event(cap,0);',True),
('glDepthFunc','void','APIENTRY','GLenum function','function','CvObserveState(observer,thread_id(),CV_STATE_DEPTH_FUNCTION,(int)function,0,0,0,0);',True),
('glDepthMask','void','APIENTRY','GLboolean flag','flag','CvObserveState(observer,thread_id(),CV_STATE_DEPTH_WRITE,flag!=0,0,0,0,0);',True),
('glColorMask','void','APIENTRY','GLboolean r,GLboolean g,GLboolean b,GLboolean a','r,g,b,a','CvObserveState(observer,thread_id(),CV_STATE_COLOR_WRITE,r!=0,g!=0,b!=0,a!=0,0);',True),
('glClearDepth','void','APIENTRY','GLdouble value','value','CvObserveState(observer,thread_id(),CV_STATE_CLEAR_DEPTH,0,0,0,0,value);',True),
('glClear','void','APIENTRY','GLbitfield mask','mask','CvClear(observer,thread_id(),mask);',True),
('glDrawArrays','void','APIENTRY','GLenum mode,GLint first,GLsizei count','mode,first,count','draw_event();',True),
('glDrawElements','void','APIENTRY','GLenum mode,GLsizei count,GLenum type,const void *indices','mode,count,type,indices','draw_event();',True),
('glBegin','void','APIENTRY','GLenum mode','mode','draw_event();',True),
('glEnd','void','APIENTRY','void','','',True),
('SwapBuffers','BOOL','WINAPI','HDC dc','dc','if(result){CvFrameBoundary(observer,thread_id());report.swap_calls++;}',True),
('wglSwapLayerBuffers','BOOL','WINAPI','HDC dc,UINT planes','dc,planes','if(result){CvFrameBoundary(observer,thread_id());report.swap_calls++;}',True),
('glScissor','void','APIENTRY','GLint x,GLint y,GLsizei width,GLsizei height','x,y,width,height','CvObserveState(observer,thread_id(),CV_STATE_SCISSOR_BOX,x,y,width,height,0);',True),
('wglSwapBuffers','BOOL','WINAPI','HDC dc','dc','if(result){CvFrameBoundary(observer,thread_id());report.swap_calls++;}',True),
('wglCreateLayerContext','HGLRC','WINAPI','HDC dc,int plane','dc,plane','if(result){CvContextCreate(observer,(uint64_t)(uintptr_t)result,0);if(plane==0)CvContextLegacyCreation(observer,(uint64_t)(uintptr_t)result);report.created_contexts++;}',False),
('wglCreatePbufferARB','HPBUFFERARB','WINAPI','HDC dc,int pixel,int width,int height,const int *attributes','dc,pixel,width,height,attributes','pbuffer_create(result);',False),
('wglGetPbufferDCARB','HDC','WINAPI','HPBUFFERARB pbuffer','pbuffer','pbuffer_dc(pbuffer,result);',False),
('wglReleasePbufferDCARB','int','WINAPI','HPBUFFERARB pbuffer,HDC dc','pbuffer,dc','pbuffer_release(pbuffer,dc,result);',False),
('wglDestroyPbufferARB','BOOL','WINAPI','HPBUFFERARB pbuffer','pbuffer','pbuffer_destroy(pbuffer,result);',False),
]

prefix=(root/'producer-prefix.c.inc').read_text(encoding='utf-8')

decl=[];bodies=[];entries=[];dispatchers=[]
for i,(name,result,abi,params,args,event,check) in enumerate(functions):
    decl.append(f'typedef {result} ({abi} *Fn{i})({params});\nstatic PVOID volatile original{i};')
    invoke=f'((Fn{i})InterlockedCompareExchangePointer(&original{i},NULL,NULL))({args})'
    call=invoke+';' if result=='void' else f'{result} result={invoke};'
    ret='' if result=='void' else 'return result;'
    post='GLint observed_program=program_after_use();' if name=='glUseProgram' else ''
    observation=f'AcquireSRWLockExclusive(&gate);if(observer){{{event}sync_health();}}ReleaseSRWLockExclusive(&gate);'
    before=''
    alias=''
    if name in ('wglCreateContext','wglCreateContextAttribsARB'):
        before='uint64_t factory_token=factory_begin(dc);'
        post='factory_finish(factory_token,result);'+post
    if name=='wglCreateLayerContext':
        alias=f'uint64_t alias_token=factory_alias_begin(dc,plane);if(alias_token){{SetLastError(entry_error);{call}DWORD original_error=GetLastError();factory_alias_finish(alias_token,result,{i});SetLastError(original_error);return result;}}'
    if name=='wglDeleteContext':
        post+='\n#ifdef CV_HOST_RESET_DIAGNOSTIC\n if(result)reset_retire_context((uint64_t)(uintptr_t)context);\n#endif\n'
    if name in ('glDrawArrays','glDrawElements'):
        reset_args='mode,count,type,indices' if name=='glDrawElements' else 'mode,count,0,NULL'
        before=f'\n#ifdef CV_HOST_RESET_DIAGNOSTIC\n ResetDraw reset_draw;reset_draw_before(&reset_draw,{reset_args});\n#endif\n'
        observation=f'\n#ifdef CV_HOST_RESET_DIAGNOSTIC\n reset_draw_after(&reset_draw);\n#ifdef CV_TRAINING_PREVIEW\n training_status(&reset_draw);\n#endif\n#else\n {observation}\n#endif\n'
        observation+=f'\n#ifdef CV_SUBMITTED_TRANSFORM_TRACE\n AcquireSRWLockExclusive(&gate);submitted_record_draw(mode,count,{int(name=="glDrawElements")});ReleaseSRWLockExclusive(&gate);\n#endif\n'
        fields='GLenum mode;GLsizei count;GLenum type;const void *indices;' if name=='glDrawElements' else 'GLenum mode;GLint first;GLsizei count;'
        values='mode,count,type,indices' if name=='glDrawElements' else 'mode,first,count'
        forwarded='a->mode,a->count,a->type,a->indices' if name=='glDrawElements' else 'a->mode,a->first,a->count'
        dispatchers.append(f'\n#ifdef CV_HOST_VIEWMODEL_APPLICATION\ntypedef struct {{{fields}}} DrawArgs{i};\nstatic void dispatch{i}(void *argument){{DrawArgs{i} *a=argument;((Fn{i})InterlockedCompareExchangePointer(&original{i},NULL,NULL))({forwarded});}}\n#endif\n')
        mesh_args='mode,count,type,indices,0' if name=='glDrawElements' else 'mode,count,0,NULL,first'
        call=f'\n#ifdef CV_HOST_VIEWMODEL_APPLICATION\n#ifdef CV_WEAPON_MESH_CAPTURE\n weapon_mesh_inspect(&reset_draw,{mesh_args});\n#endif\n#ifdef CV_FOREGROUND_POSE_SAMPLES\n foreground_pose_inspect(&reset_draw,{mesh_args});\n#endif\n#if defined(CV_KNIFE_MODEL_PREVIEW) || defined(CV_CS_KNIFE_RIG_PREVIEW)\n knife_preview_prepare(&reset_draw,{mesh_args});\n#endif\n DrawArgs{i} arguments={{{values}}};application_dispatch(&reset_draw,dispatch{i},&arguments,&arguments.count);\n#else\n {call}\n#endif\n'
    bodies.append(f'static {result} {abi} forward{i}({params}){{\n DWORD entry_error=GetLastError();{alias}unsigned lease=call_begin({int(check)},"{name}",{i});{before}SetLastError(entry_error);{call}DWORD original_error=GetLastError();{post}\n {observation}call_end(lease);SetLastError(original_error);{ret}\n}}')
    entries.append(f' {{"{name}",&original{i},(void*)forward{i}}}')

suffix=(root/'producer-suffix.c.inc').read_text(encoding='utf-8').replace('SLOTS',',\n'.join(entries)).replace('GET_PROC_TAG',str(len(functions)))

reset_include='\n#ifdef CV_HOST_RESET_DIAGNOSTIC\n#include "producer-reset.c.inc"\n#endif\n#ifdef CV_HOST_VIEWMODEL_APPLICATION\n#include "producer-application.c.inc"\n#endif\n'
(Path(sys.argv[1]) if len(sys.argv)>1 else root/'producer.c').write_text(prefix+'\n'.join(decl)+reset_include+'\n'.join(dispatchers)+'\n'.join(bodies)+suffix,encoding='utf-8')
print(f'Generated {len(functions)} typed forwarders (default read-only; optional gated draw application)')
