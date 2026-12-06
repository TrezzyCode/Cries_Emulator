#include "viewmodel.h"
#include <math.h>
#include <float.h>
#include <string.h>

typedef struct { double focal[2],center[3]; } Features;
static double determinant(double a[3][3]) {
 return a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])
       -a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])
       +a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0]);
}
static int features(const float m[16],Features *f) {
 double a[3][3],length[3],rhs[3];const unsigned rows[3]={0,1,3};
 for(unsigned i=0;i<16;i++)if(!isfinite(m[i]))return 0;
 for(unsigned row=0;row<3;row++) {
  double sum=0;for(unsigned col=0;col<3;col++){a[row][col]=m[col*4+rows[row]];sum+=a[row][col]*a[row][col];}
  length[row]=sqrt(sum);if(length[row]<1e-9)return 0;
  for(unsigned col=0;col<3;col++)a[row][col]/=length[row];
  rhs[row]=-m[12+rows[row]]/length[row];
 }
 for(unsigned i=0;i<3;i++)for(unsigned j=i+1;j<3;j++) {
  double dot=0;for(unsigned k=0;k<3;k++)dot+=a[i][k]*a[j][k];if(fabs(dot)>1e-3)return 0;
 }
 double d=determinant(a);if(fabs(fabs(d)-1)>1e-3)return 0;
 for(unsigned col=0;col<3;col++) {
  double copy[3][3];memcpy(copy,a,sizeof(copy));for(unsigned row=0;row<3;row++)copy[row][col]=rhs[row];
  f->center[col]=determinant(copy)/d;
 }
 f->focal[0]=length[0]/length[2];f->focal[1]=length[1]/length[2];return 1;
}
uint32_t CriesViewmodelAbiVersion(void){return 2;}
int CriesViewmodelInspectCamera(const float matrix[16],double focal[2],double center[3]) {
 Features f;if(!matrix||!focal||!center||!features(matrix,&f))return 0;
 memcpy(focal,f.focal,sizeof(f.focal));memcpy(center,f.center,sizeof(f.center));return 1;
}
unsigned CriesViewmodelForegroundRelation(const float scene[16],const float candidate[16],CvCameraRelation *metrics){
 CvCameraRelation m={NAN,NAN,NAN,NAN};if(metrics)*metrics=m;
 double af[2],ac[3],bf[2],bc[3];if(!scene||!CriesViewmodelInspectCamera(scene,af,ac))return 4;if(!candidate||!CriesViewmodelInspectCamera(candidate,bf,bc))return 5;
 m.ratio_x=bf[0]/af[0];m.ratio_y=bf[1]/af[1];m.center_distance_squared=0;m.basis_difference=0;
 for(unsigned i=0;i<3;i++){double delta=ac[i]-bc[i];m.center_distance_squared+=delta*delta;}
 double rotation_trace=0;const unsigned rows[3]={0,1,3};for(unsigned r=0;r<3;r++){
  double an=0,bn=0;for(unsigned c=0;c<3;c++){double a=scene[c*4+rows[r]],b=candidate[c*4+rows[r]];an+=a*a;bn+=b*b;}an=sqrt(an);bn=sqrt(bn);if(an<1e-9||bn<1e-9)return 5;
  for(unsigned c=0;c<3;c++){double a=scene[c*4+rows[r]]/an,b=candidate[c*4+rows[r]]/bn;rotation_trace+=a*b;double delta=fabs(a-b);if(delta>m.basis_difference)m.basis_difference=delta;}
 }
 if(metrics)*metrics=m;if(m.center_distance_squared>1e-6)return 6;
 /* Two actually observed normal first-person lenses. FS uses 1.7769014;
    do not accept arbitrary ratios or a different lens on each axis. */
 int standard=fabs(m.ratio_x-1.5862566)<=.003&&fabs(m.ratio_y-1.5862566)<=.003;
 int fs=fabs(m.ratio_x-1.7769014)<=.003&&fabs(m.ratio_y-1.7769014)<=.003;
 if(!standard&&!fs)return 7;
 /* Preserve current recoil/swing rotation within the measured normal envelope. */
 if((rotation_trace-1)*.5<0.9781476007338057)return 8;return 0;
}
int CriesViewmodelPlan(const CvFacts *f,const CvSettings *s,float output[16],CvResult *r) {
 if(r){memset(r,0,sizeof(*r));r->focal_scale=1;}
 if(!f||!s||!output||!r){if(r)r->reason=CV_BAD_ARGUMENT;return 0;}
 float original[16];memcpy(original,f->candidate_vp,sizeof(original));memmove(output,original,sizeof(original));
 if(s->enabled==0){r->reason=CV_DISABLED;return 0;}
 if((s->enabled!=1&&s->enabled!=3)||!isfinite(s->offset_x)||!isfinite(s->offset_y)||!isfinite(s->offset_z)||!isfinite(s->target_vertical_degrees)||
    fabsf(s->offset_x)>1||fabsf(s->offset_y)>1||fabsf(s->offset_z)>1||
    (s->target_vertical_degrees!=0&&(s->target_vertical_degrees<35||s->target_vertical_degrees>120))) {
  r->reason=CV_BAD_SETTINGS;return 0;
 }
 uint32_t reasons=0;
 if(!(f->verified_flags&CV_IDENTITY)||!f->context_generation||!f->program_generation||!f->link_generation)reasons|=CV_BAD_IDENTITY;
 if(!(f->verified_flags&CV_CONTEXT))reasons|=CV_BAD_IDENTITY;
 if(!(f->verified_flags&CV_VEC4_ARRAY))reasons|=CV_BAD_INTERFACE;
 if(!(f->verified_flags&CV_EXCLUSIVE_UNIFORM))reasons|=CV_NO_EXCLUSIVE_ACCESS;
 if(!(f->verified_flags&CV_FULL_DEPTH_RESET))reasons|=CV_NO_COVERAGE;
 if(!(f->verified_flags&CV_GAMEPLAY))reasons|=CV_NOT_GAMEPLAY;
 if(f->role!=CV_WEAPON&&f->role!=CV_ARMS)reasons|=CV_BAD_ROLE;
 if(!(f->verified_flags&CV_DRAW_STATE)||f->scene_framebuffer!=0||f->current_framebuffer!=0||
    memcmp(f->scene_viewport,f->current_viewport,sizeof(f->scene_viewport))||
    f->current_viewport[2]<=0||f->current_viewport[3]<=0)reasons|=CV_BAD_STATE;
 if(!f->scene_sequence||!(f->scene_sequence<f->reset_sequence&&f->reset_sequence<f->draw_sequence))reasons|=CV_BAD_ORDER;
 Features a,b;
 if(!features(f->scene_vp,&a)||!features(original,&b))reasons|=CV_BAD_CAMERA;
 else {
  double distance=0;for(unsigned i=0;i<3;i++){double d=a.center[i]-b.center[i];distance+=d*d;}
  if(distance>1e-6||fabs(b.focal[0]/a.focal[0]-1)<=1e-3||fabs(b.focal[1]/a.focal[1]-1)<=1e-3)reasons|=CV_BAD_CAMERA;
 }
 if(reasons){r->reason=reasons;return 0;}
 const double pi=3.14159265358979323846;
 r->original_vertical_degrees=atan(1/b.focal[1])*360/pi;
 double scale=s->target_vertical_degrees==0?1:(1/tan(s->target_vertical_degrees*pi/360))/b.focal[1];
 if(fabs(scale-1)<1e-6)scale=1;
 if(!isfinite(scale)||scale<=0){r->reason=CV_BAD_CAMERA;return 0;}
 r->focal_scale=scale;
 if(scale==1&&s->offset_x==0&&s->offset_y==0&&s->offset_z==0&&!(s->enabled&2)){r->reason=CV_NEUTRAL;return 0;}
 float changed[16];memcpy(changed,original,sizeof(changed));
 if(s->offset_z!=0){
  double w2=0,dot=0;for(unsigned c=0;c<3;c++){double w=original[c*4+3];w2+=w*w;dot+=original[c*4+2]*w;}
  double homogeneous=sqrt(w2),a=-dot/w2,bdepth=(original[14]+a*original[15])/homogeneous;
  if(!isfinite(a)||!isfinite(bdepth)||homogeneous<1e-9||a>=-1||bdepth>=0){r->reason=CV_BAD_CAMERA;return 0;}
  for(unsigned c=0;c<3;c++)if(fabs(original[c*4+2]+a*original[c*4+3])/homogeneous>1e-3){r->reason=CV_BAD_CAMERA;return 0;}
  double near=bdepth/(a-1),far=bdepth/(a+1);if(!isfinite(near)||!isfinite(far)||near<=0||far<=near){r->reason=CV_BAD_CAMERA;return 0;}
  double dz=s->offset_z*10*near,z=original[14]+homogeneous*a*dz,w=original[15]-homogeneous*dz;
  if(!isfinite(z)||!isfinite(w)||fabs(z)>FLT_MAX||fabs(w)>FLT_MAX){r->reason=CV_BAD_CAMERA;return 0;}
  changed[14]=(float)z;changed[15]=(float)w;
 }
 for(unsigned col=0;col<4;col++) {
  double x=scale*original[col*4]+s->offset_x*changed[col*4+3];
  if(s->enabled&2)x=-x;
  double y=scale*original[col*4+1]+s->offset_y*changed[col*4+3];
  if(!isfinite(x)||!isfinite(y)||fabs(x)>FLT_MAX||fabs(y)>FLT_MAX){r->reason=CV_BAD_CAMERA;return 0;}
  changed[col*4]=(float)x;changed[col*4+1]=(float)y;
 }
 memcpy(output,changed,sizeof(changed));
 r->adjusted=1;return 1;
}
