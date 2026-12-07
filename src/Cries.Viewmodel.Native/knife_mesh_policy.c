#include "knife_mesh_policy.h"
static int matches(const unsigned char *value,const char *hex){static const char digits[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(hex[i*2]!=digits[value[i]>>4]||hex[i*2+1]!=digits[value[i]&15])return 0;return 1;}
int CvKnifeMeshDiagnosticAllowed(const CvExecutableIdentity *e,const CvTexturePreview *t){
 if(!e||!t||!e->identity.context_generation||!e->identity.share_group||!e->identity.program_generation||!e->identity.link_generation||!e->identity.program||e->identity.pending_delete||t->schema!=1||t->reason||!t->texture||t->program!=e->identity.program||t->unit||t->level||t->base_width!=256||t->base_height!=256||t->width!=256||t->height!=256||t->format!=GL_RGBA8||t->preview_width!=120||t->preview_height!=120||t->bytes!=57600)return 0;
 return matches(e->vertex,"e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf")&&matches(e->fragment,"0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5")&&matches(t->digest,"a1517ca715e32dcb988663d97773b7cd894fee2547f3833d550e838ae9122cd7");
}
