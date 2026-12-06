#include "training_policy.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL training line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static void projection(float *m,double degrees){memset(m,0,64);double f=1/tan(degrees*3.141592653589793/360);m[0]=(float)(f*.75);m[5]=(float)f;m[10]=-1.002002f;m[11]=-1;m[14]=-.2002002f;}
int main(void){
 CvObservedCatalog catalog[2];CHECK(CvTrainingCatalog(catalog,2)==2&&!catalog[0].transform_accepted&&!catalog[1].transform_accepted);
 CvFacts f={0};CvExecutableIdentity e={0};e.identity.context_generation=f.context_generation=2;e.identity.program_generation=f.program_generation=3;e.identity.link_generation=f.link_generation=4;
 f.role=CV_WEAPON;memcpy(e.vertex,catalog[0].vertex,32);memcpy(e.fragment,catalog[0].fragment,32);f.verified_flags=CV_CONTEXT|CV_FULL_DEPTH_RESET|CV_DRAW_STATE|CV_VEC4_ARRAY;
 f.scene_viewport[2]=f.current_viewport[2]=320;f.scene_viewport[3]=f.current_viewport[3]=240;f.scene_sequence=10;f.reset_sequence=11;f.draw_sequence=12;projection(f.scene_vp,60);projection(f.candidate_vp,40);
 CHECK(CvTrainingCameraCandidate(&f,&e));CHECK(!(f.verified_flags&(CV_IDENTITY|CV_GAMEPLAY|CV_EXCLUSIVE_UNIFORM)));
 CvTrainingCameraMetrics metrics;CHECK(!CvTrainingCameraReason(&f,&e,&metrics));CHECK(fabs(metrics.ratio_x-1.5862566)<.003&&metrics.center_distance_squared==0&&metrics.basis_difference==0);
 projection(f.candidate_vp,2*atan(tan(60*3.141592653589793/360)/1.7769014)*180/3.141592653589793);CHECK(CvTrainingCameraCandidate(&f,&e));CHECK(!CvTrainingCameraReason(&f,&e,&metrics)&&fabs(metrics.ratio_x-1.7769014)<.003);f.candidate_vp[0]*=1.5862566f/1.7769014f;CHECK(CvTrainingCameraReason(&f,&e,&metrics)==7);projection(f.candidate_vp,40);
 f.verified_flags&=~CV_FULL_DEPTH_RESET;CHECK(!CvTrainingCameraCandidate(&f,&e));f.verified_flags|=CV_FULL_DEPTH_RESET;
 e.vertex[0]^=1;CHECK(!CvTrainingCameraCandidate(&f,&e));e.vertex[0]^=1;
 projection(f.candidate_vp,60);CHECK(!CvTrainingCameraCandidate(&f,&e));projection(f.candidate_vp,40);
 f.candidate_vp[12]=.5;CHECK(!CvTrainingCameraCandidate(&f,&e));projection(f.candidate_vp,40);
 f.candidate_vp[12]=.5;CHECK(CvTrainingCameraReason(&f,&e,&metrics)==6&&metrics.center_distance_squared>1e-6);projection(f.candidate_vp,40);
 projection(f.candidate_vp,60);CHECK(CvTrainingCameraReason(&f,&e,&metrics)==7);projection(f.candidate_vp,40);
 for(unsigned pose=0;pose<4;pose++){float m[16];memcpy(m,f.candidate_vp,sizeof(m));double angle=pose==0?.05:pose==1?.10:pose==2?.20:.23,c=cos(angle),s=sin(angle);for(unsigned row=0;row<4;row++){f.candidate_vp[row]=(float)(c*m[row]-s*m[8+row]);f.candidate_vp[8+row]=(float)(s*m[row]+c*m[8+row]);}CHECK(CvTrainingCameraReason(&f,&e,&metrics)==(pose<3?0:8)&&metrics.basis_difference>.025);projection(f.candidate_vp,40);}
 f.current_framebuffer=1;CHECK(!CvTrainingCameraCandidate(&f,&e));f.current_framebuffer=0;
 f.reset_sequence=f.draw_sequence;CHECK(!CvTrainingCameraCandidate(&f,&e));f.reset_sequence=11;
 f.current_viewport[2]++;CHECK(!CvTrainingCameraCandidate(&f,&e));f.current_viewport[2]--;
 e.identity.link_generation++;CHECK(!CvTrainingCameraCandidate(&f,&e));e.identity.link_generation--;
 f.role=CV_ARMS;memcpy(e.vertex,catalog[1].vertex,32);memcpy(e.fragment,catalog[1].fragment,32);CHECK(CvTrainingCameraCandidate(&f,&e));
 /* Location and direction must derive from the current camera, never a map
    coordinate, weapon name or a cached training-scene matrix. */
 for(unsigned pose=0;pose<24;pose++)for(unsigned role=0;role<2;role++){
  projection(f.scene_vp,60);projection(f.candidate_vp,40);
  double angle=pose*.25,c=cos(angle),s=sin(angle);float view[16]={0},a[16],b[16];view[0]=(float)c;view[2]=(float)-s;view[5]=1;view[8]=(float)s;view[10]=(float)c;view[12]=(float)(pose*.125);view[13]=(float)(pose*-.0625);view[14]=(float)(pose*.03125);view[15]=1;
  for(unsigned col=0;col<4;col++)for(unsigned row=0;row<4;row++){double x=0,y=0;for(unsigned k=0;k<4;k++){x+=f.scene_vp[k*4+row]*view[col*4+k];y+=f.candidate_vp[k*4+row]*view[col*4+k];}a[col*4+row]=(float)x;b[col*4+row]=(float)y;}
  memcpy(f.scene_vp,a,sizeof(a));memcpy(f.candidate_vp,b,sizeof(b));f.role=role?CV_ARMS:CV_WEAPON;memcpy(e.vertex,catalog[role].vertex,32);memcpy(e.fragment,catalog[role].fragment,32);CHECK(CvTrainingCameraCandidate(&f,&e));
 }
 puts("{\"passed\":66,\"scope\":\"source/camera predicate including48 moving world-camera/role cases; synthetic, not all-weapon/map game acceptance\"}");return 0;
}
