#include "local_material_policy.h"
#include <string.h>
static int digest(const unsigned char *bytes,const char *hex){static const char digits[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(hex[i*2]!=digits[bytes[i]>>4]||hex[i*2+1]!=digits[bytes[i]&15])return 0;return 1;}
int CvLocalMaterialSeed(CvRenderTrim *s,const CvExecutableIdentity *e,const CvTexturePreview *t,uint64_t now){
 if(!s||s->valid||s->unsafe||!s->epoch||!e||!t||!now||e->identity.pending_delete||!e->identity.share_group||!e->identity.context_generation||!e->identity.program_generation||!e->identity.link_generation||!e->identity.program||t->schema!=1||t->reason||!t->texture||t->program!=e->identity.program||t->unit||t->base_width!=256||t->base_height!=256||t->width!=256||t->height!=256||t->level||t->format!=GL_RGBA8||t->preview_width!=120||t->preview_height!=120||t->bytes!=57600)return 0;
 if(!digest(e->vertex,"e2c56399fd01c336f54797e452ffd27e72374b65b8dbd3b2fc42d2982713ffcf")||!digest(e->fragment,"0c7150b96b6ba571935c2c5fca101ccfc78aa1ab7d69d6e4081f5a3a82e108b5")||!digest(t->digest,"e75bf82e8ca423dfde15855f514c118ee2ca7037a76224c607532e6c45bc34ad"))return 0;
 s->executable=*e;s->texture=t->texture;s->learned_epoch=s->epoch;s->captured=now;s->valid=1;return 1;
}
