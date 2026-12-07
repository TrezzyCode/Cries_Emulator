#include "knife_mesh_policy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %u line %d: %s\n",checks,__LINE__,#x);exit(1);}}while(0)
static unsigned checks;
static void unhex(const char *hex,unsigned char value[32]){for(unsigned i=0;i<32;i++){unsigned v=0;sscanf(hex+2*i,"%2x",&v);value[i]=(unsigned char)v;}}
int main(void){
 CvExecutableIdentity e={0};e.identity=(CvProgramIdentity){1,2,3,4,5,0};unhex("e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf",e.vertex);unhex("0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5",e.fragment);
 CvTexturePreview t={0};t.schema=1;t.texture=8;t.program=5;t.base_width=t.base_height=t.width=t.height=256;t.preview_width=t.preview_height=120;t.bytes=57600;t.format=GL_RGBA8;unhex("a1517ca715e32dcb988663d97773b7cd894fee2547f3833d550e838ae9122cd7",t.digest);
 CHECK(CvKnifeMeshDiagnosticAllowed(&e,&t));CHECK(!CvKnifeMeshDiagnosticAllowed(NULL,&t));CHECK(!CvKnifeMeshDiagnosticAllowed(&e,NULL));
 for(unsigned i=0;i<32;i++){e.vertex[i]^=1;CHECK(!CvKnifeMeshDiagnosticAllowed(&e,&t));e.vertex[i]^=1;e.fragment[i]^=1;CHECK(!CvKnifeMeshDiagnosticAllowed(&e,&t));e.fragment[i]^=1;t.digest[i]^=1;CHECK(!CvKnifeMeshDiagnosticAllowed(&e,&t));t.digest[i]^=1;}
 for(unsigned variant=0;variant<14;variant++){CvTexturePreview bad=t;switch(variant){case 0:bad.schema=0;break;case 1:bad.reason=1;break;case 2:bad.texture=0;break;case 3:bad.program=6;break;case 4:bad.unit=1;break;case 5:bad.level=1;break;case 6:bad.base_width=512;break;case 7:bad.base_height=512;break;case 8:bad.width=128;break;case 9:bad.height=128;break;case 10:bad.format=GL_SRGB8_ALPHA8;break;case 11:bad.preview_width=119;break;case 12:bad.preview_height=119;break;default:bad.bytes=4;break;}CHECK(!CvKnifeMeshDiagnosticAllowed(&e,&bad));}
 for(unsigned variant=0;variant<6;variant++){CvExecutableIdentity bad=e;switch(variant){case 0:bad.identity.share_group=0;break;case 1:bad.identity.context_generation=0;break;case 2:bad.identity.program_generation=0;break;case 3:bad.identity.link_generation=0;break;case 4:bad.identity.program=0;break;default:bad.identity.pending_delete=1;break;}CHECK(!CvKnifeMeshDiagnosticAllowed(&bad,&t));}
 unhex("e75bf82e8ca423dfde15855f514c118ee2ca7037a76224c607532e6c45bc34ad",t.digest);CHECK(!CvKnifeMeshDiagnosticAllowed(&e,&t));
 printf("{\"knifeMeshReadPolicyChecks\":%u,\"replacementAllowed\":false,\"gameFilesChanged\":false}\n",checks);return 0;
}
