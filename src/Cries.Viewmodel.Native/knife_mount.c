#include "knife_mount.h"
#include <math.h>
#include <stdint.h>
#include <string.h>
static int bounded(const float *m){if(!m)return 0;for(unsigned i=0;i<16;i++)if(!isfinite(m[i])||fabsf(m[i])>1000000.0f)return 0;return 1;}
static int affine(const float *m){
 if(!bounded(m)||fabsf(m[3])>1e-6f||fabsf(m[7])>1e-6f||fabsf(m[11])>1e-6f||fabsf(m[15]-1)>1e-6f)return 0;
 double a=m[0],b=m[4],c=m[8],d=m[1],e=m[5],f=m[9],g=m[2],h=m[6],i=m[10];
 double determinant=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
 double scale=sqrt((a*a+d*d+g*g)*(b*b+e*e+h*h)*(c*c+f*f+i*i));
 return isfinite(scale)&&scale>1e-15&&fabs(determinant)>scale*1e-8;
}
int CvKnifeMountBuild(const float vp[16],const float world[16],const float grip[16],float palette[16],float projection[16]){
 if(!palette||!projection||!bounded(vp)||!affine(world)||!affine(grip))return 0;
 uintptr_t p=(uintptr_t)palette,q=(uintptr_t)projection;if(p<=q?q-p<64:p-q<64)return 0;
 if(fabsf(vp[3])+fabsf(vp[7])+fabsf(vp[11])+fabsf(vp[15])==0)return 0;
 float result[16],saved_vp[16];memcpy(saved_vp,vp,64);
 for(unsigned col=0;col<4;col++)for(unsigned row=0;row<4;row++){
  double sum=0;for(unsigned k=0;k<4;k++)sum+=(double)world[k*4+row]*grip[col*4+k];
  if(!isfinite(sum)||fabs(sum)>1000000.0)return 0;result[col*4+row]=(float)sum;
 }
 if(!affine(result))return 0;memcpy(palette,result,64);memcpy(projection,saved_vp,64);return 1;
}
