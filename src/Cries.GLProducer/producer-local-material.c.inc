/* One exact, short-lived local-material preview. Shares the conservative
   texture mutation/alias epoch tracker, NEVER its draw-suppression policy. */
static CvLocalTexture local_private_texture;
static CvLocalTextureGl local_texture_gl;
static uint64_t local_counts[6],local_reported,local_private_serial;
static GLint local_sampler_location=-1,local_max_units;
static unsigned local_create_attempted,local_cleanup_attempted;
#ifdef CV_LOCAL_SKIN_PACKS
static uint64_t local_pack_revision;
#endif
static void local_emit(unsigned active){if(!local_counts[5])return;uint32_t state[4]={render_trim.texture,local_private_texture.texture,active,0};CvProgramAuditLocalMaterial(local_counts,state);}
static void local_material_learn(const CvExecutableIdentity *e,const CvTexturePreview *texture,int location){
 uint64_t now=GetTickCount64(),deadline=CvProgramAuditTrimDeadline();
 if(!deadline||now>=deadline||deadline-now>15000||CvProgramAuditTextureDeadline()!=deadline||location<0)return;
 if(deadline!=local_counts[5]){
  if(local_private_texture.live)return;
  memset(local_counts,0,sizeof(local_counts));local_counts[5]=deadline;local_reported=0;local_sampler_location=-1;local_create_attempted=local_cleanup_attempted=0;
  render_trim.valid=0;if(++render_trim.epoch==0)render_trim.unsafe=1;CvTrimWriteCacheReset(&trim_write_cache);
 }
 if(CvLocalMaterialSeed(&render_trim,e,texture,now))local_sampler_location=location;
}
typedef struct {ResetDraw *draw;ResetContext *context;uint64_t epoch,captured,recursive;} LocalMaterialOwner;
static int local_validate(void *owner,unsigned stage){
 LocalMaterialOwner *o=owner;CvExecutableIdentity current;int okay;
 AcquireSRWLockExclusive(&gate);
 okay=render_trim.valid&&!render_trim.unsafe&&render_trim.epoch==o->epoch&&render_trim.learned_epoch==o->epoch&&render_trim.captured==o->captured&&observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&o->recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&o->draw->executable,sizeof(current))&&!memcmp(&current,&render_trim.executable,sizeof(current));
 ReleaseSRWLockExclusive(&gate);
 if(!okay||o->context->handle!=(uint64_t)(uintptr_t)actual_current())return 0;
 if(stage<=1){uint64_t now=GetTickCount64(),deadline=CvProgramAuditTrimDeadline();if(deadline!=local_counts[5]||now>=deadline||deadline-now>15000||!o->draw->application_ready||InterlockedCompareExchange(&application_faulted,0,0))return 0;
#ifdef CV_LOCAL_SKIN_PACKS
 if(!CvLocalSkinReady(local_pack_revision,deadline,now))return 0;
#endif
 }
 return 1;
}
typedef struct {ResetDraw *draw;CvDrawDispatch dispatch;void *argument;GLsizei *count;} LocalMaterialCall;
static void local_original(void *value){LocalMaterialCall *p=value;application_dispatch_core(p->draw,p->dispatch,p->argument,p->count);}
static int local_gl_prepare(ResetContext *c){
 memset(&local_texture_gl,0,sizeof(local_texture_gl));CvLocalTextureGl *g=&local_texture_gl;
 g->binding=(CvLocalMaterialGl){actual_current,c->gl.integer,c->gl.integer_i,(PFNGLBINDTEXTUREUNITPROC)reset_proc("glBindTextureUnit"),(GLboolean(APIENTRY*)(GLuint))reset_proc("glIsTexture")};
 g->create=(PFNGLCREATETEXTURESPROC)reset_proc("glCreateTextures");g->storage=(PFNGLTEXTURESTORAGE2DPROC)reset_proc("glTextureStorage2D");g->upload=(PFNGLTEXTURESUBIMAGE2DPROC)reset_proc("glTextureSubImage2D");g->parameter=(PFNGLTEXTUREPARAMETERIPROC)reset_proc("glTextureParameteri");g->level=(PFNGLGETTEXTURELEVELPARAMETERIVPROC)reset_proc("glGetTextureLevelParameteriv");g->delete_textures=(void(APIENTRY*)(GLsizei,const GLuint*))reset_proc("glDeleteTextures");
 g->image=(PFNGLGETTEXTUREIMAGEPROC)reset_proc("glGetTextureImage");
 local_max_units=0;c->gl.integer(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&local_max_units);
 if(!g->binding.bind_unit||!g->binding.is_texture||local_max_units<1||local_max_units>4096||local_private_serial==UINT64_MAX)return 0;
#ifdef CV_LOCAL_SKIN_PACKS
 CvLocalSkinPixels pixels={0};int copied=CvLocalSkinCopy(local_counts[5],GetTickCount64(),&pixels),created=0;
 if(copied){created=CvLocalTextureCreatePixels(g,c->handle,c->group,++local_private_serial,pixels.width,pixels.height,pixels.pixels,pixels.bytes,&local_private_texture);if(created)local_pack_revision=pixels.revision;}
 AcquireSRWLockExclusive(&gate);CvProgramAuditLocalSkin(copied?&pixels:NULL,created?local_private_texture.texture:0,copied?(created?0:2):1);ReleaseSRWLockExclusive(&gate);CvLocalSkinFree(&pixels);return created;
#else
 return CvLocalTextureCreate(g,c->handle,c->group,++local_private_serial,&local_private_texture);
#endif
}
static void local_cleanup(void){
 if(!local_private_texture.live||local_cleanup_attempted)return;
 if((uint64_t)(uintptr_t)actual_current()!=local_private_texture.context)return;
 CvContextIdentity current={0};AcquireSRWLockExclusive(&gate);int known=observer&&CvObserverHealthy(observer)&&submission_depth==1&&CvObserverCurrentContext(observer,thread_id(),&current,sizeof(current));ReleaseSRWLockExclusive(&gate);
 if(!known||current.handle!=local_private_texture.context||current.share_group!=local_private_texture.group)return;
 local_cleanup_attempted=1;
 if(!CvLocalTextureDestroy(&local_texture_gl,current.handle,current.share_group,local_private_texture.generation,&local_private_texture))local_private_texture.live=2;
}
static int local_material_dispatch(ResetDraw *d,CvDrawDispatch dispatch,void *argument,GLsizei *count){
 uint64_t deadline=CvProgramAuditTrimDeadline();
 /* A completed preview must not retain clock/GL work on ordinary draws. A
    quarantined ownership record cannot be retried/deleted by guessing. */
 if(!deadline&&((!local_counts[5]&&!local_private_texture.live)||(local_reported==UINT64_MAX&&(!local_private_texture.live||local_cleanup_attempted))))return 0;
 DWORD saved=GetLastError();uint64_t now=GetTickCount64();
 if(!deadline||now>=deadline||deadline-now>15000){GLuint before=local_private_texture.texture;local_cleanup();if(local_counts[5]&&(local_reported!=UINT64_MAX||before!=local_private_texture.texture)){AcquireSRWLockExclusive(&gate);local_emit(0);ReleaseSRWLockExclusive(&gate);local_reported=UINT64_MAX;}SetLastError(saved);return 0;}
 if(now-local_reported>=500&&local_reported!=UINT64_MAX){AcquireSRWLockExclusive(&gate);local_emit(1);ReleaseSRWLockExclusive(&gate);local_reported=now;}
 if(deadline!=local_counts[5]||!d->application_ready||!d->training_qualified||d->request.facts.role!=CV_WEAPON||local_sampler_location<0||!count||*count<=0||InterlockedCompareExchange(&application_faulted,0,0))goto untouched;
 local_counts[0]++;
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity current;int eligible=render_trim.valid&&!render_trim.unsafe&&observer&&CvObserverHealthy(observer)&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&d->executable,sizeof(current))&&!memcmp(&current,&render_trim.executable,sizeof(current));ReleaseSRWLockExclusive(&gate);if(!eligible)goto refused;
 ResetContext *c=reset_context(&current);if(!c||c->handle!=(uint64_t)(uintptr_t)actual_current()||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))goto refused;
 if(!local_private_texture.live&&!local_create_attempted){local_create_attempted=1;if(!local_gl_prepare(c))goto refused;}
 if(local_private_texture.live!=1||local_private_texture.context!=c->handle||local_private_texture.group!=c->group)goto refused;
 GLint unit=-1,original=0;PFNGLGETUNIFORMIVPROC uniform=(PFNGLGETUNIFORMIVPROC)reset_proc("glGetUniformiv");if(!uniform)goto refused;uniform(current.identity.program,local_sampler_location,&unit);if(unit!=0)goto refused;c->gl.integer_i(GL_TEXTURE_BINDING_2D,0,&original);
 if(original<1||!CvTrimMatch(&render_trim,&current,(uint32_t)original,now,deadline))goto refused;
 LocalMaterialOwner owner={d,c,render_trim.epoch,render_trim.captured,(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)};
 CvLocalMaterialRequest request={c->handle,c->group,current.identity.context_generation,current.identity.program_generation,current.identity.link_generation,render_trim.learned_epoch,current.identity.program,0,(uint32_t)original,local_private_texture.texture,(uint32_t)local_max_units,1,local_validate,&owner};
 LocalMaterialCall call={d,dispatch,argument,count};CvLocalMaterialReport result;
 SetLastError(saved);CvLocalMaterialDraw(&request,&local_texture_gl.binding,local_original,&call,&result);DWORD after=GetLastError();
 local_counts[1]+=result.applied!=0;local_counts[2]+=result.applied&&result.restored;local_counts[3]+=!result.applied;local_counts[4]+=result.faulted!=0;
 if(result.faulted||!result.drawn){InterlockedExchange(&application_faulted,1);AcquireSRWLockExclusive(&gate);lose_history();local_emit(1);ReleaseSRWLockExclusive(&gate);}
 SetLastError(after);return 1;
refused:local_counts[3]++;
untouched:SetLastError(saved);return 0;
}
