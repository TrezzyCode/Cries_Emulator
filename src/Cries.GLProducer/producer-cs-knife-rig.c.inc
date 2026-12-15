static int cs_skin_structural;static uint64_t cs_hash_revision; /* weapon admitted structurally (non-catalog skin): the reviewed-knife arms group handshake does not apply */
/* Bounded default-Knife diagnostic: one CS arms/karambit action timeline.
   Native held geometry is still submitted with color disabled, retaining its
   original depth behavior. No game files/input/logic are changed. GPU readback
   here is deliberately diagnostic; this is not a production performance path. */
#include "knife_preview_channel.h"
#include "knife_signature.h"
#include "knife_rig_relation.h"
#include "rig_group_policy.h"
#include "rig_camera.h"
#include "rig_intent.h"
#include "skinned_direct_gl.h"
extern const unsigned char CvCsKnifeActionData[];
extern const uint32_t CvCsKnifeActionBytes;
typedef struct {CvExecutableIdentity identity;ResetContext *context;uint64_t deadline,revision,recursive;uint32_t client;unsigned kind,arm_kind;unsigned char digest[32];} CsPrepared;
static CsPrepared cs_prepared;
static CvRigPlayer *cs_player;static CvSkinComposite *cs_composite;
static CvRigGroup cs_committed;static CvRigHeld cs_held;
/* Diagnostic: the site that last cleared the held knife (numbered in source order), published with each refused arm draw. */
static unsigned cs_held_site;static int cs_held_clear(unsigned site){cs_held_site=site;return 0;}
static uint64_t cs_block_scene,cs_block_reset,cs_block_context,cs_block_revision;
static uint64_t cs_knife_seen,cs_knife_since;static unsigned cs_restart_count,cs_restart_cause,cs_intent_path,cs_redraw_pending;static volatile LONG cs_redraw;static unsigned cs_latch_why,cs_latch_ms=250,cs_wipe_site;
static uint64_t cs_context_handle,cs_context_generation,cs_revision,cs_started,cs_failed_revision;static uint64_t cs_failed_since;
static unsigned cs_attempted,cs_attempted_scene,cs_width,cs_height;
static CvRigIntent cs_intent;
static int cs_owner(void *value){
 CsPrepared *p=value;if(!p||!p->context||!CvKnifePreviewLease(p->deadline,p->revision)||(uint64_t)(uintptr_t)actual_current()!=p->context->handle||CvProgramAuditTextureDeadline()||CvProgramAuditTrimDeadline()||CvProgramAuditCensusDeadline()||InterlockedCompareExchange(&knife_async_unsafe,0,0)||InterlockedCompareExchange(&application_faulted,0,0))return 0;
 /* Foreground is deliberately NOT part of ownership: with another window in front the CS model keeps drawing. Reading mouse buttons still requires the game/client to be in front (cs_intent_action), and otherwise the last action keeps advancing. */
 AcquireSRWLockExclusive(&gate);CvExecutableIdentity current;int okay=observer&&CvObserverHealthy(observer)&&submission_depth==1&&InterlockedCompareExchange(&active_calls,0,0)==1&&!context_factory.active&&!report.unwrapped_symbols&&!report.pointer_conflicts&&!report.context_mismatches&&p->recursive==(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0)&&CvObserverExecutableIdentity(observer,thread_id(),0,&current,sizeof(current))&&!memcmp(&current,&p->identity,sizeof(current));if(okay&&(p->kind==3||(p->kind==2&&cs_committed.continuation))){CvExecutableIdentity previous;okay=cs_held.original.valid&&CvObserverExecutableIdentity(observer,thread_id(),cs_held.original.knife.identity.program,&previous,sizeof(previous))&&!memcmp(&previous,&cs_held.original.knife,sizeof(previous));}
 ReleaseSRWLockExclusive(&gate);return okay;
}
static void cs_fault(void){cs_committed.valid=0;cs_held.original.valid=cs_held_clear(1u);InterlockedExchange(&application_faulted,1);AcquireSRWLockExclusive(&gate);lose_history();ReleaseSRWLockExclusive(&gate);}
static int cs_mesh(CsPrepared *owner,ResetDraw *d,GLenum mode,GLsizei count,GLenum type,const void *indices,GLint first,CvMeshSnapshot *mesh){
 ResetContext *c=owner->context;if(!cs_owner(owner)||c->caps.major<4||(c->caps.major==4&&c->caps.minor<5))return 0;
 void(APIENTRY *pointer)(GLenum,void**)=(void(APIENTRY*)(GLenum,void**))reset_proc("glGetPointerv");void *debug=(void*)1;if(!pointer)return 0;pointer(GL_DEBUG_CALLBACK_FUNCTION,&debug);if(debug)return 0;
 PFNGLGETATTRIBLOCATIONPROC attribute=(PFNGLGETATTRIBLOCATIONPROC)reset_proc("glGetAttribLocation");if(!attribute)return 0;
 AcquireSRWLockExclusive(&gate);unsigned legacy=observer&&CvObserverHealthy(observer)&&CvObserverLegacyContext(observer,thread_id(),c->generation);ReleaseSRWLockExclusive(&gate);
 CvMeshRequest request={c->handle,d->executable.identity.program,mode,(uint32_t)count,type,(uint64_t)(uintptr_t)indices,first,attribute(d->executable.identity.program,"in_POSITION0"),attribute(d->executable.identity.program,"in_TEXCOORD0"),cs_owner,owner,legacy};
 CvMeshGl gl={actual_current,c->gl.integer,c->gl.enabled,(PFNGLGETVERTEXATTRIBIVPROC)reset_proc("glGetVertexAttribiv"),(PFNGLGETINTEGERI_VPROC)reset_proc("glGetIntegeri_v"),(PFNGLGETINTEGER64I_VPROC)reset_proc("glGetInteger64i_v"),(PFNGLGETNAMEDBUFFERPARAMETERIVPROC)reset_proc("glGetNamedBufferParameteriv"),(PFNGLGETNAMEDBUFFERPARAMETERI64VPROC)reset_proc("glGetNamedBufferParameteri64v"),(PFNGLGETNAMEDBUFFERSUBDATAPROC)reset_proc("glGetNamedBufferSubData")};
 return CvMeshRead(&gl,&request,mesh)&&mesh->reason==CV_MESH_OK&&cs_owner(owner);
}
static unsigned cs_streak;static unsigned cs_streak_count;static unsigned char cs_streak_vertex[32],cs_streak_fragment[32];
static void knife_preview_prepare_inner(ResetDraw *d,GLenum mode,GLsizei count,GLenum type,const void *indices,GLint first){
 memset(&cs_prepared,0,sizeof(cs_prepared));uint64_t deadline=0,revision=0;uint32_t client=0;
 if(!CvKnifePreviewRequest(&deadline,&revision,&client)){cs_committed.valid=cs_held.original.valid=cs_held_clear(2u);memset(&cs_intent,0,sizeof(cs_intent));cs_wipe_site=1;return;}
 if(cs_revision!=revision){cs_revision=revision;cs_started=0;cs_failed_revision=0;cs_failed_since=0;cs_committed.valid=cs_held.original.valid=cs_held_clear(3u);memset(&cs_intent,0,sizeof(cs_intent));cs_wipe_site=2;}
 /* Observing any other submitted weapon invalidates the old Knife evidence,
    even if that other draw is not eligible for viewmodel application. */
/* Resolve the role from the CS identity table on every candidate draw. The
 dispatch hook runs BEFORE the application observer, so the role/candidate
 fields still carry the previous draw's values; trusting them made a freshly
 skinned weapon stay unresolved forever. */
 if(d&&!d->request.facts.current_framebuffer){
  if(CvKnifeRigKnifeSource(&d->executable))d->request.facts.role=CV_WEAPON;
  else if(CvKnifeRigArmSource(&d->executable))d->request.facts.role=CV_ARMS;
 }
if(d&&!d->request.facts.role&&!d->request.facts.current_framebuffer&&count>0){
  /* The CS rig carries its own reviewed identity table; a draw the FOV catalog
     left unclassified is resolved here instead of being dropped, so weapon
     skins whose material shader changed still reach the rig. */
  CvKnifeSignatureRecord(25,(unsigned)count,(unsigned)mode,(unsigned)type,0,NULL,d->executable.vertex,d->executable.fragment);
 }
 if(d&&mode==GL_TRIANGLES&&count>=500&&!d->request.facts.current_framebuffer){
  /* Diagnostic: every viewmodel-scale triangle batch, with the qualification
     bits packed so one live run shows exactly which gate stops a weapon skin. */
  unsigned packed=(d->request.facts.role&255u)|((d->application_candidate?1u:0u)<<8)|((d->training_qualified?1u:0u)<<9)|((d->application_ready?1u:0u)<<10)|((d->source?1u:0u)<<11)|(((unsigned)(d->camera_reason?d->camera_reason:0)&15u)<<12);
  CvKnifeSignatureRecord(26,(unsigned)count,(unsigned)mode,(unsigned)type,packed,NULL,d->executable.vertex,d->executable.fragment);
 }
 /* Live 96: after a swing the CS knife vanished for ~0.57 s (original knife and hands shown) with no record of the knife draw. While the CS knife is missing, every viewmodel-scale draw names the first gate it fails: 0xB9000000 | gate<<20 | role<<16 | count (1 framebuffer, 2 source, 3 first, 4 not candidate, 5 not ready, 6 role, 7 weapon not knife source, 8 index type, 9 latched, 15 passes these). */
 /* Live 98: ~0.2 s into every attack the CS knife vanishes for ~0.58 s and no identified draw (knife source, candidate, weapon or arm role) is submitted at all, so the game draws the knife through some other identity then. Each distinct unidentified default-framebuffer triangle count seen while the CS knife is missing is published once per absence: 0xB9B00000 (gate 11) | (role&7)<<16 | count. */
 if(d&&mode==GL_TRIANGLES&&count>=300&&cs_knife_seen&&!d->request.facts.current_framebuffer){static uint64_t gap_epoch,base_epoch;static unsigned gap_counts[96],gap_n,base_counts[96],base_n;uint64_t gt=GetTickCount64();unsigned rl=d->request.facts.role;if(!CvKnifeRigKnifeSource(&d->executable)&&!d->application_candidate&&rl!=CV_WEAPON&&rl!=CV_ARMS){unsigned sm=CvKnifeRigShaderMatch(&d->executable)&15u;/* Live 99: the same unidentified counts showed up in every gap, so the gap alone cannot tell the knife from scene geometry. Gap records (gate 11) and a baseline while the CS knife is drawn (gate 12, each distinct count once per 2 s) now carry which reviewed shader halves the draw shares in place of the role: 0xB9B00000/0xB9C00000 | match<<16 | count (match bit0 knife vertex, bit1 knife fragment, bit2 arm vertex, bit3 arm fragment). */if(gt-cs_knife_seen>30&&gt-cs_knife_seen<3000){if(gap_epoch!=cs_knife_seen){gap_epoch=cs_knife_seen;gap_n=0;}unsigned i=0;while(i<gap_n&&gap_counts[i]!=(unsigned)count)i++;if(i==gap_n&&gap_n<96){gap_counts[gap_n++]=(unsigned)count;CvKnifePreviewRecord(deadline,revision,0xB9B00000u|(sm<<16)|((unsigned)count&0xFFFFu),0);}}else if(gt-cs_knife_seen<=30){if(gt-base_epoch>=2000){base_epoch=gt;base_n=0;}unsigned i=0;while(i<base_n&&base_counts[i]!=(unsigned)count)i++;if(i==base_n&&base_n<96){base_counts[base_n++]=(unsigned)count;CvKnifePreviewRecord(deadline,revision,0xB9C00000u|(sm<<16)|((unsigned)count&0xFFFFu),0);}}}}
 if(d&&mode==GL_TRIANGLES&&count>=500&&cs_knife_seen){uint64_t gt=GetTickCount64();int ks=CvKnifeRigKnifeSource(&d->executable);unsigned rl=d->request.facts.role;if(gt-cs_knife_seen>30&&gt-cs_knife_seen<3000&&(ks||d->application_candidate||rl==CV_WEAPON||rl==CV_ARMS)){
  int ready=(d->training_qualified&&d->application_ready)||(d->camera_reason>=4&&d->camera_reason<=15&&ks&&d->application_candidate);
  unsigned g=d->request.facts.current_framebuffer?1u:d->source?2u:first?3u:!d->application_candidate?4u:!ready?5u:(rl!=CV_WEAPON&&rl!=CV_ARMS)?6u:(rl==CV_WEAPON&&!ks)?7u:(rl==CV_WEAPON&&type!=GL_UNSIGNED_SHORT)?8u:cs_failed_revision==revision?9u:15u;
  /* Live 97: swing drop-outs all stop at gate 5 (not ready). A not-ready draw now carries the camera reason in place of the role (gate 5 knife source, gate 10 not a knife source; reason 0 = qualified but application not ready). */ if(g==5u){if(!ks)g=10u;rl=(unsigned)(d->camera_reason&15);}CvKnifePreviewRecord(deadline,revision,0xB9000000u|(g<<20)|((rl&15u)<<16)|((unsigned)count&0xFFFFu),0);}}
 if(d&&d->application_candidate&&d->request.facts.role==CV_WEAPON&&(!CvKnifeRigKnifeSource(&d->executable)||type!=GL_UNSIGNED_SHORT)){CvKnifeSignatureRecord(CvKnifeRigKnifeSource(&d->executable)?23:22,0,0,0,0,NULL,d->executable.vertex,d->executable.fragment);cs_committed.valid=0;return;}
 /* Live 102: every refused arm draw in a swing gap had its held knife cleared here (18199 of 18199): a non-knife weapon-role draw is submitted every frame next to the knife, so the held knife never survived the ~0.6 s the game frustum-culls the knife during a swing. It now only ends the current group; a real weapon switch clears the held knife when a weapon-slot key is pressed (cs_poll_slot), and the resume keeps its 750 ms, lease, context and arm-identity guards. */
 /* Live 94: other weapon meshes are submitted every frame in a real match, and wiping the intent here restarted the draw clip on every frame (~3000 restarts in 40 s). A weapon switch is timed from the CS knife's own 400 ms absence instead. */
 /* The foreground-relation gate exists to protect FOV application (it proves the
   candidate VP belongs to the same camera as the scene). The CS rig does not
   need that relation: it only needs a trustworthy camera VP, and it validates
   the matrix itself in CvRigCameraProjection. A relation-only refusal
   (reason 4..15) on an identity-matched weapon draw is therefore accepted here
   while FOV application stays refused. */
 int cs_relation_only=d->camera_reason>=4&&d->camera_reason<=15&&CvKnifeRigKnifeSource(&d->executable);
 int cs_ready=d->training_qualified&&d->application_ready;if(!cs_ready&&cs_relation_only&&d->application_candidate)cs_ready=1;
 /* Arm-mesh draws (index counts of the two reviewed arm meshes) that stop at the first gate publish why:
    0xBE000000 | role<<16 | bit0 failed_revision 1 not candidate 2 not ready 4 source 8 framebuffer 16 first 32 faulted 64 mode. */
 /* A failure latch used to last the whole lease. With seamless renewal that would be forever, so it now only lasts 3 s and the identity checks run again from scratch (live report: swings stopped until the feature was toggled). */
 if(cs_failed_revision==revision){uint64_t latch_now=GetTickCount64();if(!cs_failed_since){static uint64_t previous_failure;cs_failed_since=latch_now;cs_latch_ms=CvRigLatchMilliseconds(latch_now,previous_failure);previous_failure=latch_now;}else if(latch_now-cs_failed_since>=cs_latch_ms){cs_failed_revision=0;cs_failed_since=0;cs_committed.valid=cs_held.original.valid=cs_held_clear(5u);cs_streak=0;}
  /* While the original is shown, keep naming the failure that caused it: 0xBA000000 | low 24 bits of the reason. */
  if(cs_failed_revision==revision)CvKnifePreviewRecord(deadline,revision,0xBA000000u|(cs_latch_why&0xFFFFFFu),0);}else cs_failed_since=0;
 if(d&&(count==23946||count==5250||count==3939||count==25176||count==4614)){unsigned w=(cs_failed_revision==revision?1u:0u)|(!d->application_candidate?2u:0u)|(!cs_ready?4u:0u)|(d->source?8u:0u)|(d->request.facts.current_framebuffer?16u:0u)|(first?32u:0u)|(InterlockedCompareExchange(&application_faulted,0,0)?64u:0u)|(mode!=GL_TRIANGLES?128u:0u);if(w){CvKnifePreviewRecord(deadline,revision,0xBE000000u|((d->request.facts.role&255u)<<16)|w,0);}}
 if(cs_failed_revision==revision||!d||!d->application_candidate||!cs_ready||d->source||d->request.facts.current_framebuffer||mode!=GL_TRIANGLES||count<=0||first||InterlockedCompareExchange(&application_faulted,0,0))return;
 unsigned role=d->request.facts.role;if(role!=CV_WEAPON&&role!=CV_ARMS){if(count==23946||count==5250)CvKnifePreviewRecord(deadline,revision,0xBF000000u|((role&255u)<<16)|(unsigned)(count&0xFFFFu),0);return;}
 if(cs_block_revision==revision&&cs_block_scene==d->request.facts.scene_sequence&&cs_block_reset==d->request.facts.reset_sequence&&cs_block_context==d->executable.identity.context_generation)return;
 if(role==CV_WEAPON){
  if(CvRigGroupSameCohort(&cs_committed,&d->request.facts,deadline,revision,GetTickCount64())){if(cs_skin_structural){uint64_t gap=d->request.facts.draw_sequence>=cs_committed.draw?d->request.facts.draw_sequence-cs_committed.draw:255u;CvKnifePreviewRecord(deadline,revision,0xCF000000u|(1u<<22)|((unsigned)(gap>255u?255u:gap)<<14)|((unsigned)count&16383u),0);return;}cs_committed.valid=cs_held.original.valid=cs_held_clear(6u);cs_failed_revision=revision;cs_latch_why=25u;CvKnifePreviewRecord(deadline,revision,25,0);return;}
  cs_committed.valid=0;
 }
 int cohort=role==CV_ARMS&&CvRigGroupSameCohort(&cs_committed,&d->request.facts,deadline,revision,GetTickCount64());
 /* Live 0xCC tally: the skin knife's own hands follow its draw at distance 14..42, while with a small gun in hand its body and hands (counts 10617, 8310, 1092 at 80, 71, 61; the shared 23946/5250 at 45/48) arrive at 45 or later. A skin cohort therefore only takes arm-role draws within 43 draws of the knife; the rest are the held gun and are left alone. */
 if(cohort&&cs_skin_structural&&role==CV_ARMS&&d->request.facts.draw_sequence-cs_committed.draw>43){uint64_t gap=d->request.facts.draw_sequence-cs_committed.draw;CvKnifePreviewRecord(deadline,revision,0xCF000000u|(2u<<22)|((unsigned)(gap>255u?255u:gap)<<14)|((unsigned)count&16383u),0);return;}
 int resume=role==CV_ARMS&&!cohort&&CvKnifePreviewIntent(deadline,revision)&&CvRigHeldCanResume(&cs_held,&d->executable,&d->request.facts,deadline,revision,GetTickCount64());
 /* Live 100: the game stops submitting the knife for ~0.57 s in every swing while its arms keep drawing; the held resume that should carry the CS knife across succeeded in only 5 of 41 gaps. Each refused arm draw names the first failing resume condition: 0xBC000000 | intent<<23 | why<<16 | count (why numbered in CvRigHeldResumeWhy, 0 = allowed). */if(role==CV_ARMS&&!cohort&&!resume&&CvKnifePreviewIntent(deadline,revision)){/* Live 101: a 0xBC record written next to 0xBD was overwritten before the reader saw it, so with intent the refused arm draw publishes only 0xBC000000 | why<<16 (bits 22..16) | site<<10 (bits 15..10, last held-clear site) | draw distance (bits 9..0, capped). */unsigned hw=CvRigHeldResumeWhy(&cs_held,&d->executable,&d->request.facts,deadline,revision,GetTickCount64());uint64_t dd=d->request.facts.draw_sequence>=cs_committed.draw?d->request.facts.draw_sequence-cs_committed.draw:1023u;CvKnifePreviewRecord(deadline,revision,0xBC000000u|((hw&127u)<<16)|((cs_held_site&63u)<<10)|(unsigned)(dd>1023u?1023u:dd),0);return;}
 if(role==CV_ARMS&&!cohort&&!resume){
  /* 0xBD000000 | flags<<16 (1 group valid, 2 draw after knife, 4 within 128, 8 scene, 16 reset, 32 context generation, 64 no framebuffer, 128 same lease) | draw distance low 16 bits. */
  CvFacts *f=&d->request.facts;unsigned w=(cs_committed.valid?1u:0u)|(f->draw_sequence>cs_committed.draw?2u:0u)|((f->draw_sequence>cs_committed.draw&&f->draw_sequence-cs_committed.draw<=128)?4u:0u)|(f->scene_sequence==cs_committed.scene?8u:0u)|(f->reset_sequence==cs_committed.reset?16u:0u)|(f->context_generation==cs_committed.knife.identity.context_generation?32u:0u)|((!f->scene_framebuffer&&!f->current_framebuffer)?64u:0u)|((deadline==cs_committed.deadline&&revision==cs_committed.revision)?128u:0u);
  unsigned delta=f->draw_sequence>=cs_committed.draw?(unsigned)(f->draw_sequence-cs_committed.draw):0xFFFFu;CvKnifePreviewRecord(deadline,revision,0xBD000000u|(w<<16)|(delta&0xFFFFu),0);return;}
 /* Live (real match, default knife): switching produced an arm draw whose flags made the by-hash group fail and latch for 3 s, showing the original knife; the failing flags were hidden behind reason 24, so every failure now publishes 0xCD detail. LESS is accepted for any arm cohort. Live 0xCD02017F: arm draws of a skin knife's cohort carry the LESS depth-test flag. The hide step re-issues the same draw under its own state with colour writes off, so the depth result is identical whatever the depth function; only colour-only and depth-only passes are refused for a skin group. */ unsigned blocked=CV_LESS_DEPTH_TEST|CV_COLOR_ONLY_PASS|CV_DEPTH_ONLY_PASS;if(cohort&&role==CV_ARMS)blocked&=~(unsigned)CV_LESS_DEPTH_TEST; if(d->request.facts.verified_flags&blocked){if(cohort||resume){/* 0xCD000000 | cohort<<17 | resume<<16 | low 16 bits of the verified flags. A skin group only skips this draw; it does not end the lease. */unsigned detail=0xCD000000u|((cohort?1u:0u)<<17)|((resume?1u:0u)<<16)|(unsigned)(d->request.facts.verified_flags&0xFFFFu);if(!cs_skin_structural){cs_failed_revision=revision;cs_latch_why=detail;cs_committed.valid=cs_held.original.valid=cs_held_clear(7u);}CvKnifePreviewRecord(deadline,revision,detail,0);}return;}
 DWORD error=GetLastError();ResetContext *c=reset_context(&d->executable);CvMeshSnapshot mesh={0};unsigned reason=20;if(!c)goto done;
 CsPrepared prepared={d->executable,c,deadline,revision,(uint64_t)InterlockedCompareExchange64(&submission_recursive,0,0),client,resume?3u:0u,0,{0}};
 if(!cs_mesh(&prepared,d,mode,count,type,indices,first,&mesh))goto done;
 if(role==CV_WEAPON){
  /* Stage 29 proves the weapon branch is entered even when nothing else writes. */
  CvKnifeSignatureRecord(29,(unsigned)count,(unsigned)mode,(unsigned)type,0,NULL,NULL,NULL);
  reason=21;
   /* Identity by hash stays the strong path (reviewed default weapon). A draw
      the table does not know is accepted structurally after eight consecutive
      frames with the same shader pair and index count, which is what makes a
      skinned weapon reachable without a hand-authored hash. */
   int identified=(size_t)mesh.vertex_bytes+mesh.index_bytes>=33716&&CvObserverHash(mesh.payload,33716,prepared.digest)&&CvKnifeRigKnifeCounts(prepared.digest,mesh.vertex_count,mesh.index_count,mesh.vertex_bytes,mesh.index_bytes);
   int by_hash=identified;if(by_hash)cs_hash_revision=revision;
   if(!identified){
    if(cs_streak&&cs_streak_count==(unsigned)mesh.index_count&&!memcmp(cs_streak_vertex,d->executable.vertex,32)&&!memcmp(cs_streak_fragment,d->executable.fragment,32))cs_streak++;
    else{cs_streak=1;cs_streak_count=(unsigned)mesh.index_count;memcpy(cs_streak_vertex,d->executable.vertex,32);memcpy(cs_streak_fragment,d->executable.fragment,32);}
    /* Live (default knife equipped): a second weapon-role mesh of 3000 indices was admitted structurally and its cohort made the real, reviewed knife draw be skipped, leaving the original black knife visible next to the CS model. Once a reviewed knife has been identified by hash in this lease, nothing is admitted structurally. */
    identified=cs_streak>=8&&cs_hash_revision!=revision;
   }
   if(!identified){CvKnifePreviewPublishDigest(mesh.payload);cs_held.original.valid=cs_held_clear(8u);goto done;}
   cs_skin_structural=by_hash?0:1;
  prepared.kind=1;cs_committed.valid=0;
 }else if(resume){
  reason=22;prepared.arm_kind=CvRigNativeArmKind(mesh.payload,(size_t)mesh.vertex_bytes+mesh.index_bytes,mesh.vertex_count,mesh.index_count);if(!prepared.arm_kind)goto done;prepared.kind=3;
 }else{
  /* Live 0xCE0E5240: the arm-role draws of this skin are neither the reviewed arm shader nor the reviewed arm meshes (the skin carries its own hands). For a skin cohort an arm-role draw that is catalog-verified (127 facts, camera reason 0) and shares the knife's share group is accepted structurally; the hide step is the same depth-only re-issue. */  int skin_arm=cohort&&cs_skin_structural&&(d->request.facts.verified_flags&127u)==127u&&d->camera_reason==0&&d->executable.identity.share_group==cs_committed.knife.identity.share_group;  reason=22;if(!skin_arm&&!CvRigGroupAcceptArm(&cs_committed,&d->executable,&d->request.facts,mesh.payload,(size_t)mesh.vertex_bytes+mesh.index_bytes,mesh.vertex_count,mesh.index_count,deadline,revision,GetTickCount64())){   /* 0xCE000000 | bits<<16 (1 arm source, 2 verified 127, 4 camera_reason zero, 8 same share group, 16 mesh kind recognised, 32 kind already seen this group) | vertex_count low 8 bits <<8 | index_count low 8 bits. */   CvFacts *f=&d->request.facts;unsigned kindv=CvRigNativeArmKind(mesh.payload,(size_t)mesh.vertex_bytes+mesh.index_bytes,mesh.vertex_count,mesh.index_count);   unsigned w=(CvKnifeRigArmSource(&d->executable)?1u:0u)|((f->verified_flags&127u)==127u?2u:0u)|(d->camera_reason==0?4u:0u)|(d->executable.identity.share_group==cs_committed.knife.identity.share_group?8u:0u)|(kindv?16u:0u)|((kindv&&(cs_committed.seen&(1u<<(kindv-1))))?32u:0u);   {static ULONGLONG arm_signature_published;ULONGLONG arm_now=GetTickCount64();if(!kindv&&arm_now-arm_signature_published>=100u){unsigned char arm_digest[32];unsigned arm_why=0;int arm_valid=CvRigNativeArmSignatureWhy(mesh.payload,(size_t)mesh.vertex_bytes+mesh.index_bytes,mesh.vertex_count,mesh.index_count,arm_digest,&arm_why);arm_signature_published=arm_now;
    /* Stage 40+why always carries the shape, so a mesh that fails validation is still reviewable; the full signature follows only when valid. */
    CvKnifeSignatureRecord(40u+arm_why,(unsigned)mesh.vertex_count,(unsigned)mesh.index_count,(unsigned)mesh.vertex_bytes,(unsigned)mesh.index_bytes,mesh.payload,d->executable.vertex,d->executable.fragment);
    if(arm_valid)CvKnifeSignatureShape((unsigned)mesh.vertex_count,(unsigned)mesh.index_count,(unsigned)mesh.vertex_bytes,(unsigned)mesh.index_bytes,arm_digest);
    /* The signature mapping stayed empty in a real match (seq 0 after 22 s of 0xCE), while the preview digest channel is proven live. Alternate every 1.5 s between a counts buffer ('CNT1', vertex/index counts, byte counts, why, valid) and the 32-byte signature (or, when invalid, a hash of the first 33716 payload bytes) so the arm can be read from the preview reason chunks. */
    {static unsigned arm_toggle;unsigned char out[32];if((arm_toggle++)&1u){if(arm_valid)memcpy(out,arm_digest,32);else{memset(out,0,32);size_t n=(size_t)mesh.vertex_bytes+mesh.index_bytes;if(n>33716)n=33716;if(!CvObserverHash(mesh.payload,n,out))memset(out,0xEE,32);}}
     else{memset(out,0,32);memcpy(out,"CNT1",4);unsigned v[4]={(unsigned)mesh.vertex_count,(unsigned)mesh.index_count,(unsigned)mesh.vertex_bytes,(unsigned)mesh.index_bytes};memcpy(out+4,v,16);out[20]=(unsigned char)arm_why;out[21]=(unsigned char)(arm_valid?1:0);}
     CvKnifePreviewPublishDigest(out);}}}
   CvKnifePreviewRecord(deadline,revision,0xCE000000u|(w<<16)|((mesh.vertex_count&255u)<<8)|(mesh.index_count&255u),0);cs_committed.valid=cs_held.original.valid=cs_held_clear(9u);if(!cs_skin_structural){cs_failed_revision=revision;cs_latch_why=0xCE0000u|w;}CvMeshFree(&mesh);SetLastError(error);return;}prepared.kind=2;
 }
 if(!cs_owner(&prepared))goto done;cs_prepared=prepared;reason=0;
done:CvMeshFree(&mesh);
 /* Live 93: reason 20 (no reset context or no mesh snapshot for one arm draw) latched the original for 3 s mid-swing. A missing snapshot is a skipped frame, not a wrong identity: record it and keep the group. */
 if(reason==20){CvKnifePreviewRecord(deadline,revision,reason,0);SetLastError(error);return;}
 if(reason){if(role==CV_ARMS&&(cohort||resume)){cs_committed.valid=cs_held.original.valid=cs_held_clear(10u);cs_failed_revision=revision;cs_latch_why=reason;}CvKnifePreviewRecord(deadline,revision,reason,0);}SetLastError(error);
}

typedef struct {GLboolean cull,multisample,blend;void(APIENTRY *enable)(GLenum);void(APIENTRY *disable)(GLenum);PFNGLENABLEIPROC enable_i;PFNGLDISABLEIPROC disable_i;PFNGLISENABLEDIPROC enabled_i;} CsRaster;
static int cs_raster_restore(ResetContext *c,CsRaster *s){
 if(s->cull)s->enable(GL_CULL_FACE);else s->disable(GL_CULL_FACE);if(s->multisample)s->enable(GL_MULTISAMPLE);else s->disable(GL_MULTISAMPLE);if(s->blend)s->enable_i(GL_BLEND,0);else s->disable_i(GL_BLEND,0);
 return c->gl.enabled(GL_CULL_FACE)==s->cull&&c->gl.enabled(GL_MULTISAMPLE)==s->multisample&&s->enabled_i(GL_BLEND,0)==s->blend;
}
static int cs_raster_begin(ResetContext *c,CsRaster *s){
 memset(s,0,sizeof(*s));s->enable=(void(APIENTRY*)(GLenum))reset_proc("glEnable");s->disable=(void(APIENTRY*)(GLenum))reset_proc("glDisable");s->enable_i=(PFNGLENABLEIPROC)reset_proc("glEnablei");s->disable_i=(PFNGLDISABLEIPROC)reset_proc("glDisablei");s->enabled_i=(PFNGLISENABLEDIPROC)reset_proc("glIsEnabledi");if(!s->enable||!s->disable||!s->enable_i||!s->disable_i||!s->enabled_i)return 0;
 s->cull=c->gl.enabled(GL_CULL_FACE);s->multisample=c->gl.enabled(GL_MULTISAMPLE);s->blend=s->enabled_i(GL_BLEND,0);s->disable(GL_CULL_FACE);s->disable(GL_MULTISAMPLE);s->disable_i(GL_BLEND,0);
 if(c->gl.enabled(GL_CULL_FACE)||c->gl.enabled(GL_MULTISAMPLE)||s->enabled_i(GL_BLEND,0)){if(!cs_raster_restore(c,s))cs_fault();return 0;}return 1;
}
/* Returns -1 after a restore fault, 0 before submission, 1 after one original
   depth-preserving submission. Changes only color mask 0 and verifies it. */
/* Why the last cs_native_depth call returned 0, for the published reason:
   bit0 owner gate failed, bit1 GL entry points missing, bit2 an RGB colour write was
   disabled before the call (bits 4..7 = the mask read; alpha may be off: the real
   skin-knife pass is RGB-only and the whole mask, alpha included, is restored and
   read back), bit3 the disable did not
   take (bits 8..11 = the mask read back). Diagnostic only. */
static unsigned cs_native_why;
static int cs_native_depth(CsPrepared *p,CvDrawDispatch original,void *argument){
 cs_native_why=0;
 if(!cs_owner(p)){cs_native_why=1;return 0;}
 PFNGLGETBOOLEANI_VPROC get=(PFNGLGETBOOLEANI_VPROC)reset_proc("glGetBooleani_v");PFNGLCOLORMASKIPROC set=(PFNGLCOLORMASKIPROC)reset_proc("glColorMaski");if(!get||!set){cs_native_why=2;return 0;}
 GLboolean before[4]={0},after[4]={0};get(GL_COLOR_WRITEMASK,0,before);for(unsigned i=0;i<3;i++)if(before[i]!=GL_TRUE){cs_native_why=4|((before[0]?1u:0u)|(before[1]?2u:0u)|(before[2]?4u:0u)|(before[3]?8u:0u))<<4;return 0;}
 set(0,GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);get(GL_COLOR_WRITEMASK,0,after);int disabled=!after[0]&&!after[1]&&!after[2]&&!after[3];
 if(!disabled)cs_native_why=8|((after[0]?1u:0u)|(after[1]?2u:0u)|(after[2]?4u:0u)|(after[3]?8u:0u))<<8;
 if(disabled)original(argument);set(0,before[0],before[1],before[2],before[3]);get(GL_COLOR_WRITEMASK,0,after);
 if(memcmp(before,after,4)){cs_fault();return -1;}return disabled?1:0;
}
static int cs_action(uint64_t elapsed,uint32_t *id,uint64_t *time){
 const uint32_t sequence[6]={CV_RIG_DRAW,CV_RIG_IDLE,CV_RIG_ATTACK,CV_RIG_ATTACK2,CV_RIG_HEAVY,CV_RIG_INSPECT};
 for(unsigned i=0;i<6;i++){uint32_t duration=CvRigPlayerActionDuration(cs_player,sequence[i]);if(!duration)return 0;if(elapsed<duration){*id=sequence[i];*time=elapsed;return 1;}elapsed-=duration;}*id=CV_RIG_IDLE;*time=elapsed;return 1;
}
/* Passive high-bit reads only, gated to the qualified Knife draw, owned game
 foreground and hidden, confined cursor. No hooks, message handling, low-bit
 consumption, synthetic input, F1 changes or assumed inspect key. This is
 cosmetic left-button intent, not proof of accepted SO2 attacks/cooldowns.
 SO2 has no right-button heavy knife attack. Right-button input is not read.
 Build 78/80: a visible cursor inside the game client area also counts (swings without F1), but only left clicks on the fire button zone; a visible cursor outside the client, or another foreground window, still reads nothing.
 The input gate is deliberately separate from the render gate: while the game
 cursor is released (Alt) or the pointer clip is unknown we stop reading input
 and hold the last qualified pose, so the CS arm/knife stays on screen instead
 of the original skin snapping back for the duration. Holding never synthesises
 a new edge and never extends a swing. */
static uint32_t cs_hold_action,cs_hold_revision;static uint64_t cs_hold_time,cs_hold_tick;
static int cs_hold_valid;
/* SO2 inspects the drawn knife when the slot key is pressed twice; the same
   passive high-bit read feeds the cosmetic inspect clip. 0x33 is VK_3, spelled
   numerically so the fixture host can include this file without the full
   virtual-key header. */
#define CS_SLOT_KEY 0x33
static uint64_t cs_anim_now(void){static LARGE_INTEGER frequency;LARGE_INTEGER counter;if(!frequency.QuadPart&&!QueryPerformanceFrequency(&frequency))return GetTickCount64();if(!QueryPerformanceCounter(&counter))return GetTickCount64();return (uint64_t)(counter.QuadPart/frequency.QuadPart)*1000u+(uint64_t)(counter.QuadPart%frequency.QuadPart)*1000u/(uint64_t)frequency.QuadPart;}
/* Slot key 3: one press switches to the knife, the NEXT press inspects. The press is polled on every prepared draw (not only while the CS model draws) so the switching press is seen as a switch: it counts as an inspect only when the CS knife was drawn within the last 300 ms. Polling requires the game/client in front. */
static int cs_slot_down,cs_inspect_pending,cs_other_down,cs_left_knife;static uint64_t cs_slot_poll,cs_last_cs_draw,cs_client_pid;
static void cs_poll_slot(void){
 uint64_t now=GetTickCount64(),client=cs_client_pid;if(!cs_last_cs_draw||now-cs_last_cs_draw>300||now-cs_slot_poll<4)return;cs_slot_poll=now;
 DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
 int down=(pid==GetCurrentProcessId()||(client&&pid==(DWORD)client))&&(GetAsyncKeyState(CS_SLOT_KEY)&0x8000)!=0;
 /* Inspect only while the knife is the weapon in hand: the press that switches back from a gun must play the draw. */
 /* Live 95: switching knife -> gun -> knife quickly kept the CS knife on screen during the put-away, so the returning slot press read as an inspect. Another weapon-slot key (1/2/4 in the mature keymap) pressed while the knife is out marks the knife as left: the next slot-3 press plays the draw instead. */
 int front=pid==GetCurrentProcessId()||(client&&pid==(DWORD)client);int other=front&&((GetAsyncKeyState(0x31)|GetAsyncKeyState(0x32)|GetAsyncKeyState(0x34))&0x8000)!=0;
 if(other&&!cs_other_down){cs_left_knife=1;cs_held.original.valid=cs_held_clear(16u);}cs_other_down=other;
 if(down&&!cs_slot_down&&cs_left_knife){cs_left_knife=0;InterlockedExchange(&cs_redraw,1);}
 else if(down&&!cs_slot_down&&cs_knife_seen&&now-cs_knife_seen<=100&&now-cs_knife_since>=300)cs_inspect_pending=1;
 cs_slot_down=down;}
static int cs_intent_action(CsPrepared *owner,uint64_t now,uint32_t *action,uint64_t *time){
 CURSORINFO cursor={0};cursor.cbSize=sizeof(cursor);RECT clip={0},client={0};POINT origin={0};HWND window=GetForegroundWindow();DWORD pid=0;
 unsigned allowed=cs_owner(owner)&&GetWindowThreadProcessId(window,&pid)&&(pid==owner->client||pid==GetCurrentProcessId())&&GetCursorInfo(&cursor)&&GetClipCursor(&clip)&&GetClientRect(window,&client)&&ClientToScreen(window,&origin);
 int fire_zone=1;
 /* Returning from a gun restarts the intent, so the draw clip plays however fast the switch was. */
 if(InterlockedExchange(&cs_redraw,0)){cs_redraw_pending=1;cs_left_knife=0;memset(&cs_intent,0,sizeof(cs_intent));cs_wipe_site=5;cs_hold_valid=0;cs_inspect_pending=0;cs_slot_down=(GetAsyncKeyState(CS_SLOT_KEY)&0x8000)!=0;}
 if(allowed){client.left+=origin.x;client.right+=origin.x;client.top+=origin.y;client.bottom+=origin.y;if(cursor.flags&CURSOR_SHOWING){allowed=cursor.ptScreenPos.x>=client.left&&cursor.ptScreenPos.x<client.right&&cursor.ptScreenPos.y>=client.top&&cursor.ptScreenPos.y<client.bottom;
  /* Without F1 a left click only swings when it lands on the on-screen fire button, which the mature keymap places at (82.1%, 88.71%) of the window. Anything else a click does in the game (menus, other buttons) must not play a swing. */
  if(allowed){double px=(cursor.ptScreenPos.x-client.left)*100.0/(client.right-client.left),py=(cursor.ptScreenPos.y-client.top)*100.0/(client.bottom-client.top),dx=px-82.1,dy=py-88.71;if(dx<0)dx=-dx;if(dy<0)dy=-dy;fire_zone=dx<=6.0&&dy<=9.0;}}else allowed=clip.right>clip.left&&clip.bottom>clip.top&&clip.left>=client.left&&clip.right<=client.right&&clip.top>=client.top&&clip.bottom<=client.bottom;}
 if(!allowed){
  cs_intent_path=2;cs_inspect_pending=0;
  /* No held action yet (input released before any action ran): keep looping idle so the CS model does not flip back to the original skin. */  if(!cs_hold_valid||cs_hold_revision!=owner->revision){uint32_t idle_len=CvRigPlayerActionDuration(cs_player,CV_RIG_IDLE);*action=CV_RIG_IDLE;*time=idle_len&&now>=cs_started?(now-cs_started)%idle_len:0;return 1;}
  /* Advance the held action instead of freezing it, so a long clip (inspect)
     keeps playing while the cursor is released; a finished swing falls back to
     the looping idle rather than snapping to the original skin. */
  uint64_t advanced=cs_hold_time+(now>=cs_hold_tick?now-cs_hold_tick:0);
  uint32_t held=CvRigPlayerActionDuration(cs_player,cs_hold_action),idle=CvRigPlayerActionDuration(cs_player,CV_RIG_IDLE);
  if(cs_hold_action!=CV_RIG_IDLE&&held&&advanced>=held){*action=CV_RIG_IDLE;*time=idle?(advanced-held)%idle:0;}
  else{*action=cs_hold_action;*time=advanced;}
  return 1;
 }
 uint32_t buttons=0;
 if(fire_zone&&(GetAsyncKeyState(VK_LBUTTON)&0x8000))buttons|=CV_RIG_INTENT_LEFT;
 cs_client_pid=owner->client;{uint64_t tick=GetTickCount64();if(!cs_last_cs_draw||tick-cs_last_cs_draw>300){cs_slot_down=(GetAsyncKeyState(CS_SLOT_KEY)&0x8000)!=0;cs_inspect_pending=0;}cs_last_cs_draw=tick;}if(cs_inspect_pending){cs_inspect_pending=0;buttons|=CV_RIG_INTENT_INSPECT;}
 uint32_t durations[7]={0};for(unsigned i=1;i<=6;i++)durations[i]=CvRigPlayerActionDuration(cs_player,i);
 /* Temporary default-Knife visual pacing from the observed native long-hold
    pose series. This does not control or confirm a game attack/cooldown. */
 durations[CV_RIG_ATTACK]=durations[CV_RIG_ATTACK2]=800;
 /* Diagnostic for "draw clip keeps replaying": classify every restart of the draw clip (1 switch detected, 2 absence gap, 3 clock went back, 4 cleared state/revision). */
 uint32_t before_action=cs_intent.action;uint64_t before_last=cs_intent.last,before_revision=cs_intent.revision;cs_intent_path=1;
 if(!CvRigIntentSample(&cs_intent,owner->revision,now,allowed,buttons,durations,action,time)){cs_hold_valid=0;return 0;}
 if(*action==CV_RIG_DRAW&&cs_intent.started==now&&cs_intent.last==now){cs_restart_count++;cs_restart_cause=cs_redraw_pending?1u:(before_action&&before_revision==owner->revision&&now<before_last)?3u:(before_action&&before_revision==owner->revision)?2u:4u|((cs_wipe_site&15u)<<4);}
 cs_redraw_pending=0;
 if(*action==CV_RIG_ATTACK||*action==CV_RIG_ATTACK2)*time=*time*CvRigPlayerActionDuration(cs_player,*action)/800;
 cs_hold_action=*action;cs_hold_time=*time;cs_hold_tick=now;cs_hold_revision=(uint32_t)owner->revision;cs_hold_valid=1;
 return 1;
}
typedef struct {ResetDraw *draw;CvDrawDispatch original;void *argument;CsPrepared owner;CvRigPlaybackReport render;CvSkinCompositeReport composite;int complete;} CsCall;
static void cs_preview_original(void *value){
 CsCall *call=value;CsPrepared *p=&call->owner;ResetContext *c=p->context;DWORD error=GetLastError();unsigned reason=30;int camera_diag=0;
 reason=40;if(!cs_owner(p))goto original;
 if(p->kind==2){int masked=cs_native_depth(p,call->original,call->argument);if(masked==1){call->complete=1;SetLastError(error);return;}if(masked<0){CvKnifePreviewRecord(p->deadline,p->revision,39,0);SetLastError(error);return;}goto original;}
 if(CvRigContextStale(cs_player&&cs_composite?1:0,cs_context_handle,cs_context_generation,c->handle,p->identity.identity.context_generation)){
  /* Live: after the game crashed and relaunched inside the same HD-Player the GL context was new, so the CS resources of the old context failed the 0xAE context check forever and no CS knife ever appeared again. The old objects belong to the dead context: they are abandoned (never deleted by name here) and created again below. */
  cs_player=NULL;cs_composite=NULL;cs_context_handle=cs_context_generation=0;cs_width=cs_height=0;cs_committed.valid=0;cs_held.original.valid=cs_held_clear(11u);memset(&cs_intent,0,sizeof(cs_intent));cs_wipe_site=4;
 }
 if(!cs_player){
  /* The one-attempt latch used to survive the whole session, so every frame
   after the first was refused with 31 and the real downstream reason stayed
   invisible. Reset it per scene so each frame attempts once and reports why. */
/* Attempt on every submitted draw. The old one-shot latch never reset because
    facts.scene_sequence stays constant in this game, so every frame after the
    first was refused with 31 and the real downstream reason stayed hidden. */
 cs_attempted=1;
  unsigned width=(unsigned)call->draw->request.facts.current_viewport[2],height=(unsigned)call->draw->request.facts.current_viewport[3];
  reason=41;if(!CvSkinDirectGlInit(reset_proc))goto original;
  /* Creation inputs ride the published reason: 0x90000000 | bytes<<12 | width. */
  {unsigned ab=(unsigned)CvCsKnifeActionBytes;reason=0x90000000u|((ab&0x7FFFu)<<12)|(width&0xFFFu);}
  cs_player=CvRigPlayerCreate(reset_proc,CvCsKnifeActionData,CvCsKnifeActionBytes,width,height);if(!cs_player)goto original;
  reason=43;if(CvRigPlayerPartCount(cs_player)!=4||CvRigPlayerActionCount(cs_player)!=6)goto original;
  cs_composite=CvSkinCompositeCreate(reset_proc);if(!cs_composite)goto original;
  cs_context_handle=c->handle;cs_context_generation=p->identity.identity.context_generation;cs_width=width;cs_height=height;
 }
 reason=32;{unsigned cw=(unsigned)call->draw->request.facts.current_viewport[2],ch=(unsigned)call->draw->request.facts.current_viewport[3];
  /* Publish which condition failed: 0xAE000000 | flags<<18 (1 no composite, 2 context handle, 4 generation, 8 width, 16 height, 32 owner) | cs_width&511<<9 | viewport width&511. */
  unsigned why=(cs_composite?0u:1u)|(cs_context_handle!=c->handle?2u:0u)|(cs_context_generation!=p->identity.identity.context_generation?4u:0u)|(cs_width!=cw?8u:0u)|(cs_height!=ch?16u:0u);
  if(!why&&!cs_owner(p))why=32u;
  if(why){reason=0xAE000000u|((why&63u)<<18)|((cs_width&511u)<<9)|(cw&511u);goto original;}}
 reason=44;for(unsigned i=0;i<4;i++){if(call->draw->request.locations[i]<0)goto original;for(unsigned j=0;j<i;j++)if(call->draw->request.locations[j]==call->draw->request.locations[i])goto original;}
 float active[16],projection[16];for(unsigned i=0;i<4;i++){float column[16];for(unsigned j=0;j<16;j++)column[j]=NAN;c->gl.uniform_f(p->identity.identity.program,call->draw->request.locations[i],column);for(unsigned j=0;j<4;j++)active[i*4+j]=column[j];for(unsigned j=4;j<16;j++)if(!isnan(column[j]))goto original;}
 reason=33;if(!CvRigCameraProjection(call->draw->request.facts.candidate_vp,active,.025f,20,projection)){
  /* Publish WHY the camera was refused (stage + a few facts) on the final
     reason field itself; see CvRigCameraProjectionDiagnose for the layout. */
  /* Diagnostic rotation: 48 matrix elements (observed, active, scene) then the
     analysis word. Camera refusals are not latched below so the cycle can run. */
  {static unsigned camera_page;unsigned page=camera_page++%49u;
   if(page<48)reason=CvRigCameraDumpWord(call->draw->request.facts.candidate_vp,active,call->draw->request.facts.scene_vp,page);
   else reason=0xAC000000u|(CvRigCameraProjectionDiagnose(call->draw->request.facts.candidate_vp,active,.025f,20)&0xFFFFFFu);
   camera_diag=1;goto original;}}
 /* Animation clock only: GetTickCount64 advances in ~15.6 ms steps, which made the clip visibly stutter. */
 uint64_t now=cs_anim_now();if(!cs_started)cs_started=now;if(now<cs_started)goto original;uint32_t action;uint64_t time;if(CvKnifePreviewIntent(p->deadline,p->revision)){reason=40;if(!cs_intent_action(p,now,&action,&time))goto original;}else if(!cs_action(now-cs_started,&action,&time))goto original;
 /* Complete cold-start producer coverage + serialized owner + sticky refusal
    of every query/conditional/list/image-alias entry establishes these flags.
    The private target additionally checks actual active query/raster state. */
 reason=34;CsRaster raster;if(!cs_raster_begin(c,&raster))goto original;
 int rendered=CvRigPlayerRender(cs_player,action,time,projection,CV_SKIN_TARGET_SCOPE,&call->render);
 int composited=0;if(rendered&&call->render.render.restored&&call->render.render.complete&&cs_owner(p))composited=CvRigPlayerCompositeChecked(cs_player,cs_composite,CV_SKIN_TARGET_SCOPE,&call->composite);
 int restored=cs_raster_restore(c,&raster);
 if(!restored||!call->render.render.restored||!call->composite.restored){cs_fault();CvKnifePreviewRecord(p->deadline,p->revision,39,0);SetLastError(error);return;}
 reason=35;if(!rendered||!composited||!call->composite.drawn||!call->composite.restored){reason=0x23000000u|((p->kind&3u)<<20)|((rendered?1u:0u)<<19)|((composited?1u:0u)<<18)|((cs_owner(p)?1u:0u)<<17)|(CvRigPlayerLastRefusal(cs_player)&0xffffu);goto original;}
 int native=cs_native_depth(p,call->original,call->argument);if(native<0){CvKnifePreviewRecord(p->deadline,p->revision,39,0);SetLastError(error);return;}
 if(!native){cs_failed_revision=p->revision;cs_latch_why=0xAD0000u|(cs_native_why&0xFFFFu);reason=0xAD000000u|(cs_native_why&0xFFFFu);goto original;}
 /* Weapon switch = no CS knife drawn for 400 ms (live 91-93: other weapon meshes are on screen every frame and the knife is identified only when a group starts, so neither can time a switch). */
 if(p->kind==1){uint64_t seen=GetTickCount64();if(!cs_knife_seen||seen-cs_knife_seen>400){cs_knife_since=seen;
  /* Live 96: a swing hides the knife for ~0.57 s, which replayed the draw clip after every swing. A short absence is a switch only when another weapon-slot key was pressed while the knife was out; a long one (respawn, pickup) always is. */
  if(!cs_knife_seen||seen-cs_knife_seen>3000||cs_left_knife)InterlockedExchange(&cs_redraw,1);}cs_knife_seen=seen;}
 call->complete=1;CvKnifePreviewDrawInfo(cs_restart_cause,cs_restart_count,cs_intent_path);CvKnifePreviewDrawAction(action);CvKnifePreviewRecord(p->deadline,p->revision,0,1);SetLastError(error);return;
original:cs_committed.valid=0;
 if(!camera_diag&&(p->kind==1||p->kind==3)&&!call->composite.drawn){cs_block_revision=p->revision;cs_block_scene=call->draw->request.facts.scene_sequence;cs_block_reset=call->draw->request.facts.reset_sequence;cs_block_context=p->identity.identity.context_generation;}
 if(!camera_diag&&(p->kind==2||call->composite.drawn)){cs_failed_revision=p->revision;cs_latch_why=reason;cs_held.original.valid=cs_held_clear(12u);}CvKnifePreviewRecord(p->deadline,p->revision,reason,0);SetLastError(error);call->original(call->argument);
}
static int knife_preview_dispatch_inner(ResetDraw *d,CvDrawDispatch dispatch,void *argument,GLsizei *count){
 if(!cs_prepared.kind)return 0;uint64_t cs_delta=d->request.facts.draw_sequence>=cs_committed.draw?d->request.facts.draw_sequence-cs_committed.draw:0xFFFu;CsCall call={0};call.composite.restored=1;call.render.render.restored=1;call.draw=d;call.original=dispatch;call.argument=argument;call.owner=cs_prepared;cs_prepared.kind=0;
 application_dispatch_core(d,cs_preview_original,&call,count);
 /* 0xCB000000 | complete<<23 | restored-ok<<22 | kind<<20 | structural<<19 | index count low 12 bits <<4... (see below): every prepared draw reports how it ended, to find draws that are prepared but never complete (the original would then not be drawn by us). */
 /* 0xCC000000 | kind(2 bits)<<22 | drawn<<21 | delta from the knife draw (low 10 bits)<<11 | draw count low 11 bits. */CvKnifePreviewRecord(call.owner.deadline,call.owner.revision,0xCC000000u|((call.owner.kind&3u)<<22)|((call.composite.drawn?1u:0u)<<21)|((unsigned)(cs_delta&1023u)<<11)|((unsigned)(count?*count:0)&2047u),0);
 if(call.complete){
  if(!InterlockedCompareExchange(&application_faulted,0,0)&&(!d->application_ready||(d->draw_restored&&d->training_applied))&&cs_owner(&call.owner)){
   int committed=1;uint64_t now=GetTickCount64();
   if(call.owner.kind==1&&cs_skin_structural)committed=CvRigGroupCommitSkin(&cs_committed,&d->executable,&d->request.facts,&call.render,&call.composite,call.owner.deadline,call.owner.revision,now);
   else if(call.owner.kind==1)committed=CvRigGroupCommit(&cs_committed,&d->executable,&d->request.facts,call.owner.digest,&call.render,&call.composite,call.owner.deadline,call.owner.revision,now);
   else if(call.owner.kind==3)committed=CvRigHeldResume(&cs_committed,&cs_held,&d->executable,&d->request.facts,call.owner.arm_kind,&call.render,&call.composite,call.owner.deadline,call.owner.revision,now);
   else if(call.owner.kind==2&&cs_skin_structural)committed=1;
   else if(call.owner.kind==2&&cs_committed.seen==3&&!cs_committed.continuation)committed=CvRigHeldConfirm(&cs_held,&cs_committed,&d->executable,&d->request.facts,now);
   if(!committed){cs_failed_revision=call.owner.revision;cs_latch_why=38u;cs_committed.valid=cs_held.original.valid=cs_held_clear(13u);CvKnifePreviewRecord(call.owner.deadline,call.owner.revision,38,0);}
  }else{unsigned why=(InterlockedCompareExchange(&application_faulted,0,0)?1u:0u)|((!d->application_ready||d->draw_restored)?0u:2u)|((!d->application_ready||d->training_applied)?0u:4u)|(cs_owner(&call.owner)?0u:8u);
   /* Silent latch used to hide this: 0xAF000000 | 1 faulted, 2 draw not restored, 4 not applied, 8 owner lost. */
   cs_failed_revision=call.owner.revision;cs_latch_why=0xAF0000u|why;cs_committed.valid=cs_held.original.valid=cs_held_clear(14u);CvKnifePreviewRecord(call.owner.deadline,call.owner.revision,0xAF000000u|why,0);}
 }

 return 1;
}

/* Access-violation guard. Three host renderer crashes (c0000005 inside the PGA render thread,
   last call a weapon draw) happened while this preview was active, with no address recorded.
   A vectored handler publishes where the fault is and, when it is inside this module, unwinds
   back to the guarded entry point, permanently disables the preview and lets the game's own
   draw proceed instead of letting the exception kill the guest application thread.
   Faults in other modules are published and then passed on unchanged.
   Published: 0xBB000000 (in this module) / 0xBC000000 (elsewhere) | access<<21 (0 read, 1 write, 3 execute) | offset in the faulting module (21 bits). */
static volatile LONG cs_disabled;static volatile LONG cs_guard_active;static volatile DWORD cs_guard_thread;static void *cs_guard_buffer[5];static PVOID cs_guard_handler;static HMODULE cs_guard_module;
/* One-shot fault report (first guarded access violation only): TEMP\cries-fault-<pid>.txt with the faulting
   module, offset, access, thread and a stack walk as module+offset. Plain Win32 calls only. */
static volatile LONG cs_fault_logged;
static unsigned cs_fault_where(char *out,unsigned room,uintptr_t address){(void)room;
 HMODULE m=NULL;char name[260];name[0]=0;if(GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCSTR)address,&m)&&m)GetModuleFileNameA(m,name,sizeof(name));
 return (unsigned)wsprintfA(out,"%s+0x%lx",name[0]?name:"?",(unsigned long)(address-(uintptr_t)m));
}
static void cs_fault_log(PEXCEPTION_POINTERS info){
 if(InterlockedExchange(&cs_fault_logged,1))return;
 char path[MAX_PATH+40];DWORD n=GetTempPathA(MAX_PATH,path);if(!n||n>MAX_PATH)return;wsprintfA(path+n,"cries-fault-%lu.txt",(unsigned long)GetCurrentProcessId());
 HANDLE f=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE)return;
 char text[3072];unsigned used=0;EXCEPTION_RECORD *r=info->ExceptionRecord;
 used+=(unsigned)wsprintfA(text+used,"code=%lx thread=%lu access=%lu dataAddress=%p\r\nat ",(unsigned long)r->ExceptionCode,(unsigned long)GetCurrentThreadId(),(unsigned long)(r->NumberParameters?r->ExceptionInformation[0]:0),r->NumberParameters>1?(void*)r->ExceptionInformation[1]:NULL);
 used+=cs_fault_where(text+used,(unsigned)sizeof(text)-used,(uintptr_t)r->ExceptionAddress);
#if defined(_M_X64)||defined(__x86_64__)
 if(info->ContextRecord)used+=(unsigned)wsprintfA(text+used,"\r\nrax=%p rcx=%p rdx=%p rbx=%p rsi=%p rdi=%p",(void*)info->ContextRecord->Rax,(void*)info->ContextRecord->Rcx,(void*)info->ContextRecord->Rdx,(void*)info->ContextRecord->Rbx,(void*)info->ContextRecord->Rsi,(void*)info->ContextRecord->Rdi);
#endif
 void *frames[24];USHORT count=RtlCaptureStackBackTrace(0,24,frames,NULL);
 for(USHORT i=0;i<count&&used<sizeof(text)-330;i++){used+=(unsigned)wsprintfA(text+used,"\r\n#%u ",(unsigned)i);used+=cs_fault_where(text+used,(unsigned)sizeof(text)-used,(uintptr_t)frames[i]);}
 used+=(unsigned)wsprintfA(text+used,"\r\n");DWORD written=0;WriteFile(f,text,used,&written,NULL);CloseHandle(f);
}
static LONG CALLBACK cs_guard_filter(PEXCEPTION_POINTERS info){
 if(!info||!info->ExceptionRecord||info->ExceptionRecord->ExceptionCode!=0xC0000005u||!InterlockedCompareExchange(&cs_guard_active,0,0)||GetCurrentThreadId()!=cs_guard_thread)return EXCEPTION_CONTINUE_SEARCH;
 cs_fault_log(info);
 uintptr_t address=(uintptr_t)info->ExceptionRecord->ExceptionAddress;HMODULE where=NULL;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)address,&where);
 int ours=where&&where==cs_guard_module;ULONG_PTR kind=info->ExceptionRecord->NumberParameters?info->ExceptionRecord->ExceptionInformation[0]:0;unsigned access=kind==8?3u:(kind==1?1u:0u);
 uint64_t deadline=0,revision=0;uint32_t client=0;CvKnifePreviewRequest(&deadline,&revision,&client);
 CvKnifePreviewRecord(deadline,revision?revision:1,(ours?0xBB000000u:0xBC000000u)|(access<<21)|(unsigned)((address-(uintptr_t)where)&0x1FFFFFu),0);
 if(!ours)return EXCEPTION_CONTINUE_SEARCH;
 InterlockedExchange(&cs_disabled,1);InterlockedExchange(&cs_guard_active,0);__builtin_longjmp(cs_guard_buffer,1);
 return EXCEPTION_CONTINUE_SEARCH;
}
static int cs_guard_enter(void){
 if(!cs_guard_handler){cs_guard_module=NULL;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)(uintptr_t)&cs_guard_enter,&cs_guard_module);cs_guard_handler=AddVectoredExceptionHandler(1,cs_guard_filter);}
 if(!cs_guard_handler||!cs_guard_module)return 0;
 cs_guard_thread=GetCurrentThreadId();InterlockedExchange(&cs_guard_active,1);return 1;
}
static void cs_guard_leave(void){InterlockedExchange(&cs_guard_active,0);}
static void knife_preview_prepare(ResetDraw *d,GLenum mode,GLsizei count,GLenum type,const void *indices,GLint first){
 if(!InterlockedCompareExchange(&cs_disabled,0,0))cs_poll_slot();
 if(InterlockedCompareExchange(&cs_disabled,0,0)){memset(&cs_prepared,0,sizeof(cs_prepared));return;}
 if(!cs_guard_enter()){knife_preview_prepare_inner(d,mode,count,type,indices,first);return;}
 if(!__builtin_setjmp(cs_guard_buffer)){knife_preview_prepare_inner(d,mode,count,type,indices,first);cs_guard_leave();return;}
 memset(&cs_prepared,0,sizeof(cs_prepared));
}
static int knife_preview_dispatch(ResetDraw *d,CvDrawDispatch dispatch,void *argument,GLsizei *count){
 if(InterlockedCompareExchange(&cs_disabled,0,0)){cs_prepared.kind=0;return 0;}
 if(!cs_guard_enter())return knife_preview_dispatch_inner(d,dispatch,argument,count);
 if(!__builtin_setjmp(cs_guard_buffer)){int handled=knife_preview_dispatch_inner(d,dispatch,argument,count);cs_guard_leave();return handled;}
 cs_prepared.kind=0;cs_committed.valid=cs_held.original.valid=cs_held_clear(15u);return 0;
}
