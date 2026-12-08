#include "rig_camera.h"
#include <math.h>
#include <string.h>
static double dot(const double *a,const double *b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static void cross(const double *a,const double *b,double *c){c[0]=a[1]*b[2]-a[2]*b[1];c[1]=a[2]*b[0]-a[0]*b[2];c[2]=a[0]*b[1]-a[1]*b[0];}
static int bounded(const float *m){if(!m)return 0;for(unsigned i=0;i<16;i++)if(!isfinite(m[i])||fabsf(m[i])>1000000)return 0;return 1;}
int CvRigCameraProjection(const float original[16],const float active[16],float near_plane,float far_plane,float output[16]){
 if(!output||!bounded(original)||!bounded(active)||!isfinite(near_plane)||!isfinite(far_plane)||near_plane<.001f||near_plane>1||far_plane<=near_plane||far_plane>1000)return 0;
 double n[3]={original[3],original[7],original[11]},x[3]={original[0],original[4],original[8]},y[3]={original[1],original[5],original[9]};
 double w=sqrt(dot(n,n));if(w<1e-8)return 0;for(unsigned i=0;i<3;i++)n[i]/=w;
 double ax=dot(x,n),ay=dot(y,n);for(unsigned i=0;i<3;i++){x[i]-=ax*n[i];y[i]-=ay*n[i];}
 double fx=sqrt(dot(x,x)),fy=sqrt(dot(y,y));if(fx<1e-8||fy<1e-8)return 0;for(unsigned i=0;i<3;i++){x[i]/=fx;y[i]/=fy;}
 if(fabs(dot(x,y))>1e-5||fabs(dot(x,n))>1e-5||fabs(dot(y,n))>1e-5)return 0;
 double columns[3][3];cross(y,n,columns[0]);cross(n,x,columns[1]);cross(x,y,columns[2]);double determinant=dot(x,columns[0]);if(fabs(determinant)<.999)return 0;
 for(unsigned c=0;c<3;c++)for(unsigned r=0;r<3;r++)columns[c][r]/=determinant;
 double z=-original[15]/w,camera_x=(-original[12]-ax*z)/fx,camera_y=(-original[13]-ay*z)/fy;
 double frame[16]={0};for(unsigned r=0;r<3;r++){frame[r]=-columns[0][r];frame[4+r]=columns[1][r];frame[8+r]=columns[2][r];frame[12+r]=camera_x*columns[0][r]+camera_y*columns[1][r]+z*columns[2][r];}frame[15]=1;
 double projected[16]={0};for(unsigned c=0;c<4;c++)for(unsigned r=0;r<4;r++)for(unsigned k=0;k<4;k++)projected[c*4+r]+=(double)active[k*4+r]*frame[c*4+k];
 double scale=projected[11];if(!isfinite(scale)||scale<1e-8||fabs(projected[3])>scale*1e-5||fabs(projected[7])>scale*1e-5)return 0;
 for(unsigned i=0;i<16;i++)projected[i]/=scale;
 double a=((double)far_plane+near_plane)/(far_plane-near_plane),b=-2.0*far_plane*near_plane/(far_plane-near_plane);
 for(unsigned c=0;c<4;c++)projected[c*4+2]=a*projected[c*4+3]+(c==3?b:0);
 float result[16];for(unsigned i=0;i<16;i++){if(!isfinite(projected[i])||fabs(projected[i])>1000000)return 0;result[i]=(float)projected[i];}memcpy(output,result,64);return 1;
}
