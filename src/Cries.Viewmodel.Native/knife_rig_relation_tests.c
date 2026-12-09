#include "knife_rig_relation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static void unhex(const char *s,unsigned char *out){for(unsigned i=0;i<32;i++){unsigned v=0;sscanf(s+2*i,"%2x",&v);out[i]=(unsigned char)v;}}
int main(void){
 CvExecutableIdentity knife={0},arm={0};knife.identity=(CvProgramIdentity){.share_group=4,.context_generation=1,.program_generation=2,.link_generation=3,.program=5};arm.identity=(CvProgramIdentity){.share_group=4,.context_generation=1,.program_generation=6,.link_generation=7,.program=8};unhex("e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf",knife.vertex);unhex("0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5",knife.fragment);unhex("cf5d0ef13298b75573fac7c28ffe6631a2f98c6230de5978d4239ae6d6ac54a1",arm.vertex);unhex("494ee46daee15de17844db1aee425bb371bd6e6e438005477b47b19014097596",arm.fragment);
 unsigned char digest[32];unhex("a94b50025f43c680c9fab5d899c8d4b412f35027958030a441144f4ef8dc77fa",digest);CHECK(CvKnifeRigKnifePayload(digest));CHECK(!CvKnifeRigKnifePayload(NULL));for(unsigned i=0;i<32;i++){digest[i]^=1;CHECK(!CvKnifeRigKnifePayload(digest));digest[i]^=1;}
 CvFacts k={0},a={0};k.context_generation=a.context_generation=1;k.program_generation=2;k.link_generation=3;a.program_generation=6;a.link_generation=7;k.scene_sequence=a.scene_sequence=10;k.reset_sequence=a.reset_sequence=20;k.draw_sequence=25;a.draw_sequence=30;k.role=CV_WEAPON;a.role=CV_ARMS;k.verified_flags=a.verified_flags=CV_CONTEXT|CV_FULL_DEPTH_RESET;
 CvKnifeRigCapture state={0};CHECK(!CvKnifeRigCaptureMatches(&state,&arm,&a,1,2000,1000));CHECK(CvKnifeRigCaptureObserve(&state,&knife,&k,1,2000,1000));CHECK(CvKnifeRigCaptureMatches(&state,&arm,&a,1,2000,1000));CHECK(!CvKnifeRigKnifeSource(&arm));CHECK(!CvKnifeRigArmSource(&knife));
 for(unsigned i=0;i<32;i++){CvExecutableIdentity bad=arm;bad.vertex[i]^=1;CHECK(!CvKnifeRigCaptureMatches(&state,&bad,&a,1,2000,1000));bad=arm;bad.fragment[i]^=1;CHECK(!CvKnifeRigCaptureMatches(&state,&bad,&a,1,2000,1000));bad=knife;bad.vertex[i]^=1;CvKnifeRigCapture trial=state;CHECK(!CvKnifeRigCaptureObserve(&trial,&bad,&k,1,2000,1000)&&!trial.valid);}
 for(unsigned variant=0;variant<14;variant++){CvFacts bad=a;switch(variant){case 0:bad.role=CV_WORLD;break;case 1:bad.role=CV_WEAPON;break;case 2:bad.context_generation++;break;case 3:bad.program_generation++;break;case 4:bad.link_generation++;break;case 5:bad.scene_sequence++;break;case 6:bad.reset_sequence++;break;case 7:bad.draw_sequence=25;break;case 8:bad.draw_sequence=154;break;case 9:bad.scene_framebuffer=1;break;case 10:bad.current_framebuffer=1;break;case 11:bad.verified_flags^=CV_CONTEXT;break;case 12:bad.verified_flags^=CV_FULL_DEPTH_RESET;break;default:bad.reset_sequence=0;break;}CHECK(!CvKnifeRigCaptureMatches(&state,&arm,&bad,1,2000,1000));}
 for(unsigned variant=0;variant<6;variant++){CvExecutableIdentity bad=arm;switch(variant){case 0:bad.identity.context_generation++;break;case 1:bad.identity.share_group++;break;case 2:bad.identity.program_generation=0;break;case 3:bad.identity.link_generation=0;break;case 4:bad.identity.program=0;break;default:bad.identity.pending_delete=1;break;}CHECK(!CvKnifeRigCaptureMatches(&state,&bad,&a,1,2000,1000));}
 CHECK(!CvKnifeRigCaptureMatches(&state,&arm,&a,2,2000,1000));CHECK(!CvKnifeRigCaptureMatches(&state,&arm,&a,1,2001,1000));CHECK(!CvKnifeRigCaptureMatches(&state,&arm,&a,1,2000,2000));CHECK(!CvKnifeRigCaptureMatches(&state,&arm,&a,1,2000,2001));CHECK(!CvKnifeRigCaptureObserve(NULL,&knife,&k,1,2000,1000));
 k.scene_sequence=100;k.reset_sequence=110;k.draw_sequence=115;CHECK(CvKnifeRigCaptureObserve(&state,&knife,&k,1,2000,1001));CHECK(!CvKnifeRigCaptureMatches(&state,&arm,&a,1,2000,1001));a.scene_sequence=100;a.reset_sequence=110;a.draw_sequence=120;CHECK(CvKnifeRigCaptureMatches(&state,&arm,&a,1,2000,1001));CHECK(!CvKnifeRigCaptureObserve(&state,&knife,&k,1,17001,1000)&&!state.valid);CHECK(CvKnifeRigCaptureObserve(&state,&knife,&k,2,3000,2000));CHECK(CvKnifeRigCaptureMatches(&state,&arm,&a,2,3000,2000));
 /* The identity table is data, so prove both directions: the reviewed shape is
    accepted, and any deviation in payload or shape is refused. */
 CHECK(CvKnifeRigKnifeCounts(digest,898,3939,17960,15756));
 CHECK(!CvKnifeRigKnifeCounts(digest,897,3939,17960,15756));
 CHECK(!CvKnifeRigKnifeCounts(digest,898,3938,17960,15756));
 CHECK(!CvKnifeRigKnifeCounts(digest,898,3939,17959,15756));
 CHECK(!CvKnifeRigKnifeCounts(digest,898,3939,17960,15755));
 CHECK(!CvKnifeRigKnifeCounts(digest,0,0,0,0));
 CHECK(!CvKnifeRigKnifeCounts(NULL,898,3939,17960,15756));
 {unsigned char other[32];memcpy(other,digest,32);other[0]^=0x80;CHECK(!CvKnifeRigKnifeCounts(other,898,3939,17960,15756));}
 /* Unknown-but-plausible shapes stay refused: no implicit widening. */
 CHECK(!CvKnifeRigKnifeCounts(digest,1024,4096,20480,16384)); printf("{\"knifeRigReadRelationChecks\":%u,\"suppressionPermission\":false,\"gameAccess\":false}\n",checks);return 0;
}
