#include "local_material_policy.h"
#include <stdio.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void unhex(const char *hex,unsigned char out[32]){for(unsigned i=0;i<32;i++){unsigned v=0;sscanf(hex+i*2,"%2x",&v);out[i]=(unsigned char)v;}}
int main(void){
 CvExecutableIdentity e={0};e.identity=(CvProgramIdentity){1,2,3,4,5,0};unhex("e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf",e.vertex);unhex("0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5",e.fragment);
 CvTexturePreview t={0};t.schema=1;t.texture=8;t.program=5;t.base_width=t.base_height=t.width=t.height=256;t.preview_width=t.preview_height=120;t.bytes=57600;t.format=GL_RGBA8;unhex("e75bf82e8ca423dfde15855f514c118ee2ca7037a76224c607532e6c45bc34ad",t.digest);
 CvRenderTrim s;CvTrimReset(&s);CHECK(CvLocalMaterialSeed(&s,&e,&t,100)&&s.valid&&s.texture==8);CHECK(!CvLocalMaterialSeed(&s,&e,&t,101));CHECK(CvTrimMatch(&s,&e,8,101,1000));
 CvTrimUpload2D(&s,1,1,9);CHECK(s.valid);CvTrimParameter2D(&s,1,1,9);CHECK(s.valid);CvTrimCopy2D(&s,1,1,9);CHECK(s.valid);
 CvTrimUpload2D(&s,1,1,8);CHECK(!s.valid&&!CvTrimMatch(&s,&e,8,102,1000));CHECK(CvLocalMaterialSeed(&s,&e,&t,103)&&s.learned_epoch==2);
 CvTrimOperation(&s,CV_TRIM_MUTATION,0,0);CHECK(!s.valid);CvTrimOperation(&s,CV_TRIM_UNSAFE,0,0);CHECK(!CvLocalMaterialSeed(&s,&e,&t,104));
 CvTrimReset(&s);unsigned char saved=e.vertex[0];e.vertex[0]^=1;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));e.vertex[0]=saved;
 saved=e.fragment[0];e.fragment[0]^=1;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));e.fragment[0]=saved;
 saved=t.digest[0];t.digest[0]^=1;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));t.digest[0]=saved;
 t.unit=1;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));t.unit=0;t.level=1;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));t.level=0;t.format=GL_SRGB8_ALPHA8;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));t.format=GL_RGBA8;t.program=6;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));t.program=5;e.identity.pending_delete=1;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));e.identity.pending_delete=0;t.base_width=128;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));t.base_width=256;t.reason=1;CHECK(!CvLocalMaterialSeed(&s,&e,&t,100));t.reason=0;
 CHECK(!CvLocalMaterialSeed(&s,&e,&t,0));CHECK(CvLocalMaterialSeed(&s,&e,&t,100));CHECK(!CvTrimMatch(&s,&e,8,1000,1000));
 CvTrimParameter2D(&s,1,1,8);CHECK(!s.valid);CHECK(CvLocalMaterialSeed(&s,&e,&t,1100));CvTrimOperation(&s,CV_TRIM_MUTATION,0,0);CHECK(!s.valid&&!CvTrimMatch(&s,&e,8,1101,2000));
 printf("{\"passed\":%u,\"scope\":\"Owned exact fingerprint metadata, distinct writes retained, selected mutation/reuse/aliases/expired lease refused; no filtering/game admission\"}\n",checks);return 0;
}
