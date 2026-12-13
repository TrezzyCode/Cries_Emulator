#include "rig_group_policy.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static void unhex(const char *h,unsigned char *out){for(unsigned i=0;i<32;i++){unsigned n;sscanf(h+i*2,"%2x",&n);out[i]=(unsigned char)n;}}
static void projection(float m[16],double degrees){memset(m,0,64);double f=1/tan(degrees*3.141592653589793/360);m[0]=(float)(f*.75);m[5]=(float)f;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
static void setup(CvExecutableIdentity *e,CvFacts *f,int arm){memset(e,0,sizeof(*e));memset(f,0,sizeof(*f));e->identity=(CvProgramIdentity){.share_group=4,.context_generation=1,.program_generation=arm?6:2,.link_generation=arm?7:3,.program=arm?8:5};unhex(arm?"cf5d0ef13298b75573fac7c28ffe6631a2f98c6230de5978d4239ae6d6ac54a1":"e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf",e->vertex);unhex(arm?"494ee46daee15de17844db1aee425bb371bd6e6e438005477b47b19014097596":"0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5",e->fragment);f->context_generation=1;f->program_generation=e->identity.program_generation;f->link_generation=e->identity.link_generation;f->role=arm?CV_ARMS:CV_WEAPON;f->verified_flags=127;f->scene_sequence=10;f->reset_sequence=20;f->draw_sequence=arm?30:25;f->scene_viewport[2]=f->current_viewport[2]=720;f->scene_viewport[3]=f->current_viewport[3]=480;projection(f->scene_vp,60);projection(f->candidate_vp,40);}
int main(int argc,char **argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);CvExecutableIdentity k,a;CvFacts fk,fa;setup(&k,&fk,0);setup(&a,&fa,1);unsigned char digest[32];unhex("a94b50025f43c680c9fab5d899c8d4b412f35027958030a441144f4ef8dc77fa",digest);
 CvRigPlaybackReport render={0};render.action=1;render.visibility=15;render.render.drawn_parts=15;render.render.complete=render.render.restored=1;CvSkinCompositeReport composite={1,1};CvRigGroup g;
 CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));CHECK(CvRigGroupSameCohort(&g,&fa,2000,1,1000));
 for(unsigned i=0;i<32;i++){digest[i]^=1;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000)&&!g.valid);digest[i]^=1;}
 for(unsigned i=0;i<7;i++){fk.verified_flags^=1u<<i;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));fk.verified_flags^=1u<<i;}
 for(unsigned mask=0;mask<15;mask++){render.render.drawn_parts=mask;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));}render.render.drawn_parts=15;
 render.render.complete=0;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));render.render.complete=1;render.render.restored=0;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));render.render.restored=1;composite.restored=0;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));composite.restored=1;composite.drawn=0;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));composite.drawn=1;
 CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,1000,1,1000));CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,62000,1,1000));CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,0,1000));CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));
 fa.scene_sequence++;CHECK(!CvRigGroupSameCohort(&g,&fa,2000,1,1000));fa.scene_sequence--;fa.reset_sequence++;CHECK(!CvRigGroupSameCohort(&g,&fa,2000,1,1000));fa.reset_sequence--;fa.draw_sequence=154;CHECK(!CvRigGroupSameCohort(&g,&fa,2000,1,1000));fa.draw_sequence=30;CHECK(!CvRigGroupSameCohort(&g,&fa,2000,2,1000));CHECK(!CvRigGroupSameCohort(&g,&fa,2000,1,2000));
 CHECK(!CvRigNativeArmKind(NULL,0,4572,23946));unsigned char dummy[20]={0};CHECK(!CvRigNativeArmKind(dummy,sizeof(dummy),1,3));
 {/* T-side arm: counts are known but a mesh with the wrong signature never becomes an arm kind. */
  static float tvertices[4798*5];static uint32_t tindices[25176];
  tindices[1]=1;tindices[2]=2;
  static unsigned char tbuf[4798*20+25176*4];memcpy(tbuf,tvertices,sizeof(tvertices));memcpy(tbuf+sizeof(tvertices),tindices,sizeof(tindices));
  CHECK(CvRigNativeArmKind(tbuf,sizeof(tbuf),4798,25176)==0);CHECK(CvRigNativeArmKind(tbuf,sizeof(tbuf),4797,25176)==0);
 }
 /* Latch length: short for an isolated failure, long when failures repeat within 2 s. */
 CHECK(CvRigLatchMilliseconds(10000,0)==250u);CHECK(CvRigLatchMilliseconds(10000,8001)==3000u);CHECK(CvRigLatchMilliseconds(10000,8000)==250u);CHECK(CvRigLatchMilliseconds(10000,10001)==250u);
 {/* T-side second arm: same rule, wrong signature never becomes an arm kind. */
  static unsigned char sbuf[888*20+4614*4];uint32_t one=1,two=2;memcpy(sbuf+888*20+4,&one,4);memcpy(sbuf+888*20+8,&two,4);
  CHECK(CvRigNativeArmKind(sbuf,sizeof(sbuf),888,4614)==0);CHECK(CvRigNativeArmKind(sbuf,sizeof(sbuf),887,4614)==0);
 }
 {/* Context change after a game relaunch: resources made for an earlier context are stale only when fully created and a different known context is current. */
  CHECK(!CvRigContextStale(0,5,2,6,3));CHECK(!CvRigContextStale(1,0,2,6,3));CHECK(!CvRigContextStale(1,5,0,6,3));CHECK(!CvRigContextStale(1,5,2,0,3));CHECK(!CvRigContextStale(1,5,2,6,0));
  CHECK(!CvRigContextStale(1,5,2,5,2));CHECK(CvRigContextStale(1,5,2,6,2));CHECK(CvRigContextStale(1,5,2,5,3));CHECK(CvRigContextStale(1,5,2,6,3));
 }
 {/* Published signature of an unrecognised arm mesh: deterministic, shape-sensitive, never a kind. */
  unsigned char d1[32],d2[32],d3[32];_Alignas(4) unsigned char mesh[3*20+3*4]={0};float uv[2]={.25f,.5f};
  for(unsigned v=0;v<3;v++)memcpy(mesh+v*20+12,uv,8);uint32_t idx[3]={0,1,2};memcpy(mesh+60,idx,12);
  CHECK(CvRigNativeArmSignature(mesh,sizeof(mesh),3,3,d1));CHECK(CvRigNativeArmSignature(mesh,sizeof(mesh),3,3,d2));CHECK(!memcmp(d1,d2,32));
  idx[2]=1;memcpy(mesh+60,idx,12);CHECK(CvRigNativeArmSignature(mesh,sizeof(mesh),3,3,d3));CHECK(memcmp(d1,d3,32));
  idx[2]=3;memcpy(mesh+60,idx,12);CHECK(!CvRigNativeArmSignature(mesh,sizeof(mesh),3,3,d3));
  CHECK(!CvRigNativeArmSignature(NULL,sizeof(mesh),3,3,d1));CHECK(!CvRigNativeArmSignature(mesh,sizeof(mesh)-1,3,3,d1));CHECK(!CvRigNativeArmSignature(mesh+1,sizeof(mesh),3,3,d1));CHECK(!CvRigNativeArmSignature(mesh,sizeof(mesh),0,3,d1));CHECK(!CvRigNativeArmSignature(mesh,sizeof(mesh),3,3,NULL));
  CHECK(!CvRigNativeArmKind(mesh,sizeof(mesh),3,3));
  idx[2]=2;memcpy(mesh+60,idx,12);
  {unsigned why=99;CHECK(CvRigNativeArmSignatureWhy(mesh,sizeof(mesh),3,3,d1,&why)&&why==0);
   CHECK(!CvRigNativeArmSignatureWhy(NULL,sizeof(mesh),3,3,d1,&why)&&why==1);CHECK(!CvRigNativeArmSignatureWhy(mesh+1,sizeof(mesh),3,3,d1,&why)&&why==2);CHECK(!CvRigNativeArmSignatureWhy(mesh,sizeof(mesh),0,3,d1,&why)&&why==3);CHECK(!CvRigNativeArmSignatureWhy(mesh,sizeof(mesh)-4,3,3,d1,&why)&&why==4);
   {unsigned char bad[sizeof(mesh)];_Alignas(4) unsigned char copy[sizeof(mesh)];memcpy(copy,mesh,sizeof(mesh));float huge=100.0f;memcpy(copy+12,&huge,4);CHECK(!CvRigNativeArmSignatureWhy(copy,sizeof(copy),3,3,d1,&why)&&why==5);(void)bad;}
   {_Alignas(4) unsigned char copy[sizeof(mesh)];memcpy(copy,mesh,sizeof(mesh));uint32_t out=9;memcpy(copy+60,&out,4);CHECK(!CvRigNativeArmSignatureWhy(copy,sizeof(copy),3,3,d1,&why)&&why==6);}}
 }
 CvExecutableIdentity badk=k;CvFacts badf=fk;CvRigPlaybackReport badr=render;
 badk.vertex[0]^=1;CHECK(!CvRigGroupCommit(&g,&badk,&fk,digest,&render,&composite,2000,1,1000));badk=k;badk.fragment[31]^=1;CHECK(!CvRigGroupCommit(&g,&badk,&fk,digest,&render,&composite,2000,1,1000));badk=k;
 badk.identity.pending_delete=1;CHECK(!CvRigGroupCommit(&g,&badk,&fk,digest,&render,&composite,2000,1,1000));badk=k;badk.identity.share_group=0;CHECK(!CvRigGroupCommit(&g,&badk,&fk,digest,&render,&composite,2000,1,1000));
 badf.role=CV_WORLD;CHECK(!CvRigGroupCommit(&g,&k,&badf,digest,&render,&composite,2000,1,1000));badf=fk;badf.current_framebuffer=1;CHECK(!CvRigGroupCommit(&g,&k,&badf,digest,&render,&composite,2000,1,1000));badf=fk;badf.scene_framebuffer=1;CHECK(!CvRigGroupCommit(&g,&k,&badf,digest,&render,&composite,2000,1,1000));badf=fk;badf.current_viewport[2]--;CHECK(!CvRigGroupCommit(&g,&k,&badf,digest,&render,&composite,2000,1,1000));badf=fk;badf.program_generation++;CHECK(!CvRigGroupCommit(&g,&k,&badf,digest,&render,&composite,2000,1,1000));badf=fk;projection(badf.candidate_vp,60);CHECK(!CvRigGroupCommit(&g,&k,&badf,digest,&render,&composite,2000,1,1000));
 badr.visibility=7;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&badr,&composite,2000,1,1000));badr=render;badr.frame=600;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&badr,&composite,2000,1,1000));badr=render;badr.action=0;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&badr,&composite,2000,1,1000));badr.action=7;CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&badr,&composite,2000,1,1000));
 /* Own complete original group is a fixture, not game admission. */
 CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));CvRigHeld held={0};CHECK(!CvRigHeldConfirm(&held,&g,&a,&fa,1000));g.seen=3;CHECK(CvRigHeldConfirm(&held,&g,&a,&fa,1000));
 CvFacts next=fa;next.scene_sequence+=100;next.reset_sequence+=100;next.draw_sequence+=100;CHECK(CvRigHeldCanResume(&held,&a,&next,2000,1,1750));CHECK(!CvRigHeldCanResume(&held,&a,&next,2000,1,1751));CHECK(!CvRigHeldCanResume(&held,&a,&next,2000,1,999));CHECK(!CvRigHeldCanResume(&held,&a,&next,2000,2,1500));CHECK(!CvRigHeldCanResume(&held,&a,&next,2001,1,1500));
 CvRigGroup resumed;CHECK(CvRigHeldResume(&resumed,&held,&a,&next,1,&render,&composite,2000,1,1500)&&resumed.continuation&&resumed.seen==1);CHECK(held.verified==1000);resumed.seen=3;CvFacts follow=next;follow.draw_sequence++;CHECK(!CvRigHeldConfirm(&held,&resumed,&a,&follow,1501)&&held.verified==1000);CHECK(!CvRigHeldCanResume(&held,&a,&next,2000,1,1751));
 CHECK(!CvRigHeldResume(&resumed,&held,&a,&next,0,&render,&composite,2000,1,1500));CHECK(!CvRigHeldResume(&resumed,&held,&a,&next,3,&render,&composite,2000,1,1500));
 for(unsigned i=0;i<7;i++){CvFacts broken=next;broken.verified_flags^=1u<<i;CHECK(!CvRigHeldCanResume(&held,&a,&broken,2000,1,1500));}
 for(unsigned i=0;i<3;i++){CvFacts broken=next;broken.verified_flags|=(128u<<i);CHECK(!CvRigHeldCanResume(&held,&a,&broken,2000,1,1500));}
 CvFacts broken=next;broken.current_viewport[2]--;broken.scene_viewport[2]--;CHECK(!CvRigHeldCanResume(&held,&a,&broken,2000,1,1500));broken=next;broken.context_generation++;CHECK(!CvRigHeldCanResume(&held,&a,&broken,2000,1,1500));broken=next;broken.scene_sequence=held.original.scene;CHECK(!CvRigHeldCanResume(&held,&a,&broken,2000,1,1500));broken=next;broken.current_framebuffer=1;CHECK(!CvRigHeldCanResume(&held,&a,&broken,2000,1,1500));
 CvExecutableIdentity other=a;other.identity.share_group++;CHECK(!CvRigHeldCanResume(&held,&other,&next,2000,1,1500));other=a;other.vertex[0]^=1;CHECK(!CvRigHeldCanResume(&held,&other,&next,2000,1,1500));other=a;other.identity.pending_delete=1;CHECK(!CvRigHeldCanResume(&held,&other,&next,2000,1,1500));
 CvRigPlaybackReport partial=render;partial.render.complete=0;CHECK(!CvRigHeldResume(&resumed,&held,&a,&next,1,&partial,&composite,2000,1,1500));CvSkinCompositeReport unready=composite;unready.restored=0;CHECK(!CvRigHeldResume(&resumed,&held,&a,&next,1,&render,&unready,2000,1,1500));
 CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,61000,1,1000));CHECK(!CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,61001,1,1000));
 /* Skin knife commit: no reviewed identity or verified flags, but the proof and lease are mandatory. */
 {CvExecutableIdentity sk=k;CvFacts fs=fk;sk.vertex[0]^=1;fs.verified_flags=0;CHECK(CvRigGroupCommitSkin(&g,&sk,&fs,&render,&composite,2000,1,1000)&&g.valid&&!g.seen&&g.draw==fs.draw_sequence);
  CvFacts next=fs;next.draw_sequence++;CHECK(CvRigGroupSameCohort(&g,&next,2000,1,1000));
  /* A skin group's facts are back-filled, so scene/reset sequences are not comparable; ordering, context and framebuffer rules still apply. */
  CHECK(CvRigGroupCommitSkin(&g,&sk,&fs,&render,&composite,2000,1,1000));next=fs;next.draw_sequence+=5;next.scene_sequence+=7;next.reset_sequence+=3;CHECK(CvRigGroupSameCohort(&g,&next,2000,1,1000));
  next.draw_sequence=fs.draw_sequence;CHECK(!CvRigGroupSameCohort(&g,&next,2000,1,1000));next.draw_sequence=fs.draw_sequence+129;CHECK(!CvRigGroupSameCohort(&g,&next,2000,1,1000));next.draw_sequence=fs.draw_sequence+5;next.context_generation++;CHECK(!CvRigGroupSameCohort(&g,&next,2000,1,1000));next.context_generation--;next.current_framebuffer=2;CHECK(!CvRigGroupSameCohort(&g,&next,2000,1,1000));
  CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));next=fk;next.draw_sequence+=5;next.scene_sequence+=7;CHECK(!CvRigGroupSameCohort(&g,&next,2000,1,1000));CHECK(CvRigGroupCommitSkin(&g,&sk,&fs,&render,&composite,2000,1,1000));
  CvRigPlaybackReport r2=render;r2.render.complete=0;CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&r2,&composite,2000,1,1000)&&!g.valid);
  r2=render;r2.visibility=7;CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&r2,&composite,2000,1,1000));r2=render;r2.render.drawn_parts=7;CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&r2,&composite,2000,1,1000));
  CvSkinCompositeReport c2=composite;c2.drawn=0;CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&render,&c2,2000,1,1000));c2=composite;c2.restored=0;CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&render,&c2,2000,1,1000));
  CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&render,&composite,1000,1,1000));CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&render,&composite,2000,0,1000));CHECK(!CvRigGroupCommitSkin(&g,&sk,&fs,&render,&composite,70000,1,1000));
  CvExecutableIdentity bad=sk;bad.identity.pending_delete=1;CHECK(!CvRigGroupCommitSkin(&g,&bad,&fs,&render,&composite,2000,1,1000));bad=sk;bad.identity.share_group=0;CHECK(!CvRigGroupCommitSkin(&g,&bad,&fs,&render,&composite,2000,1,1000));
  CvFacts badf=fs;badf.role=CV_ARMS;CHECK(!CvRigGroupCommitSkin(&g,&sk,&badf,&render,&composite,2000,1,1000));badf=fs;badf.current_framebuffer=3;CHECK(!CvRigGroupCommitSkin(&g,&sk,&badf,&render,&composite,2000,1,1000));CHECK(!CvRigGroupCommitSkin(NULL,&sk,&fs,&render,&composite,2000,1,1000));}
 for(int i=1;i<argc;i++){
  FILE *f=fopen(argv[i],"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long n=ftell(f);CHECK(n==187224||n==40880);rewind(f);unsigned char *data=malloc((size_t)n);CHECK(data);CHECK(fread(data,1,(size_t)n,f)==(size_t)n);CHECK(!fclose(f));uint32_t v=n==187224?4572:994,ix=n==187224?23946:5250;unsigned kind=n==187224?1:2;CHECK(CvRigNativeArmKind(data,(size_t)n,v,ix)==kind);CHECK(!CvRigNativeArmKind(data,(size_t)n-1,v,ix));CHECK(!CvRigNativeArmKind(data+1,(size_t)n,v,ix));
  float x;memcpy(&x,data,4);float changed=x+.125f;memcpy(data,&changed,4);CHECK(CvRigNativeArmKind(data,(size_t)n,v,ix)==kind);memcpy(data,&x,4);data[12]^=1;CHECK(!CvRigNativeArmKind(data,(size_t)n,v,ix));data[12]^=1;float nan=NAN;memcpy(data,&nan,4);CHECK(!CvRigNativeArmKind(data,(size_t)n,v,ix));memcpy(data,&x,4);
  CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));CHECK(CvRigGroupAcceptArm(&g,&a,&fa,data,(size_t)n,v,ix,2000,1,1000)&&g.valid&&g.seen==(1u<<(kind-1)));fa.draw_sequence++;CHECK(!CvRigGroupAcceptArm(&g,&a,&fa,data,(size_t)n,v,ix,2000,1,1000)&&!g.valid);fa.draw_sequence--;
  CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));a.identity.pending_delete=1;CHECK(!CvRigGroupAcceptArm(&g,&a,&fa,data,(size_t)n,v,ix,2000,1,1000)&&!g.valid); a.identity.pending_delete=0;
 CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));a.vertex[0]^=1;CHECK(!CvRigGroupAcceptArm(&g,&a,&fa,data,(size_t)n,v,ix,2000,1,1000)&&!g.valid);a.vertex[0]^=1;
 CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));a.identity.share_group++;CHECK(!CvRigGroupAcceptArm(&g,&a,&fa,data,(size_t)n,v,ix,2000,1,1000)&&!g.valid);a.identity.share_group--;
 CHECK(CvRigGroupCommit(&g,&k,&fk,digest,&render,&composite,2000,1,1000));fa.role=CV_WORLD;CHECK(!CvRigGroupAcceptArm(&g,&a,&fa,data,(size_t)n,v,ix,2000,1,1000)&&!g.valid);fa.role=CV_ARMS;
 uint32_t index;memcpy(&index,data+(size_t)v*20,4);uint32_t changed_index=(index+1)%v;memcpy(data+(size_t)v*20,&changed_index,4);CHECK(!CvRigNativeArmKind(data,(size_t)n,v,ix));memcpy(data+(size_t)v*20,&index,4);free(data);
 }
 printf("{\"rigGroupPolicyChecks\":%u,\"privateArmSamples\":%d,\"runtimeInstalled\":false,\"liveSuppressionVerified\":false}\n",checks,argc-1);return 0;
}

