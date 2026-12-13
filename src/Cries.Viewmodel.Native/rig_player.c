#include "rig_player.h"
#ifdef CV_SKIN_DIRECT_GL
#include "skinned_direct_gl.h"
#endif
#include <string.h>
struct CvRigPlayer {HGLRC context;unsigned ready;void *resource;CvRigActionPack pack;CvSkinPreview *meshes[CV_RIG_PARTS];CvSkinTarget *target;float blend[CV_RIG_PARTS][CV_SKIN_BONES*16];};
static int owner(CvRigPlayer *p){return p&&p->context==wglGetCurrentContext();}
int CvRigPlayerDestroy(CvRigPlayer *p){
 if(!p)return 1;if(!owner(p))return 0;
 for(unsigned i=0;i<CV_RIG_PARTS;i++)if(p->meshes[i]){if(!CvSkinPreviewDestroy(p->meshes[i]))return 0;p->meshes[i]=NULL;}
 if(!CvSkinTargetDestroy(p->target))return 0;if(p->resource)HeapFree(GetProcessHeap(),0,p->resource);HeapFree(GetProcessHeap(),0,p);return 1;
}
CvRigPlayer *CvRigPlayerCreate(CvSkinResolve resolve,const void *resource,size_t bytes,unsigned width,unsigned height){
 DWORD error=GetLastError();CvRigPlayer *p=NULL;
 if(!resolve||!resource||bytes<96||bytes>CV_RIG_BYTES||!wglGetCurrentContext()||width<64||width>1920||height<64||height>1080)goto done;
 p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*p));if(!p)goto done;p->context=wglGetCurrentContext();p->resource=HeapAlloc(GetProcessHeap(),0,bytes);if(!p->resource)goto fail;memcpy(p->resource,resource,bytes);
 if(!CvRigActionPackDecode(p->resource,bytes,&p->pack))goto fail;
 const CvRigScene *scene=&p->pack.actions[0].scene;
 for(unsigned i=0;i<scene->count;i++){const CvRigPart *part=scene->parts+i;p->meshes[i]=CvSkinPreviewCreate(resolve,part->vertices,part->vertex_count,part->indices,part->index_count,part->bones);if(!p->meshes[i])goto fail;}
 p->target=CvSkinTargetCreate(resolve,width,height);if(!p->target)goto fail;goto done;
fail:CvRigPlayerDestroy(p);p=NULL;
done:SetLastError(error);return p;
}
int CvRigPlayerRender(CvRigPlayer *p,uint32_t id,uint64_t elapsed,const float projection[16],unsigned flags,CvRigPlaybackReport *out){
 DWORD error=GetLastError();CvRigPlaybackReport local={0};CvRigPlaybackReport *report=out?out:&local;memset(report,0,sizeof(*report));report->render.restored=1;int okay=0;
 if(!owner(p))goto done;p->ready=0;const CvRigAction *action=CvRigActionFind(&p->pack,id);uint32_t frame,mask;unsigned finished;
 if(!CvRigActionSample(action,elapsed,&frame,&mask,&finished)||!action||mask!=((1u<<action->scene.count)-1))goto done;
 report->action=id;report->frame=frame;report->visibility=mask;report->finished=finished;
 uint32_t first=frame,second=frame;float alpha=0;if(!CvRigSceneBlend(action->scene.frames,action->duration_ms,elapsed,action->loop,&first,&second,&alpha))goto done;
 if(CvRigSceneVisibility(&action->scene,second)!=mask)alpha=0;
 CvSkinTargetPart parts[CV_RIG_PARTS]={0};for(unsigned i=0;i<action->scene.count;i++){const CvRigPart *source=action->scene.parts+i;parts[i].mesh=p->meshes[i];parts[i].bones=source->bones;{const float *a=CvRigScenePalette(&action->scene,i,first),*b=CvRigScenePalette(&action->scene,i,second);if(!a||!b||!source->bones||source->bones>CV_SKIN_BONES)goto done;if(alpha>0){for(uint32_t k=0;k<source->bones*16;k++)p->blend[i][k]=a[k]+(b[k]-a[k])*alpha;a=p->blend[i];}parts[i].palette=a;}memcpy(parts[i].color,source->color,sizeof(source->color));}
 okay=CvSkinTargetRenderChecked(p->target,parts,action->scene.count,projection,flags,&report->render);p->ready=okay&&report->render.complete&&report->render.restored;
done:SetLastError(error);return okay;
}
unsigned CvRigPlayerTexture(CvRigPlayer *p){return owner(p)&&p->ready?CvSkinTargetTexture(p->target):0;}
int CvRigPlayerComposite(CvRigPlayer *p,CvSkinComposite *composite,unsigned flags){return owner(p)&&p->ready&&composite&&CvSkinCompositeDraw(composite,p->target,flags);}

int CvRigPlayerCompositeChecked(CvRigPlayer *p,CvSkinComposite *composite,unsigned flags,CvSkinCompositeReport *out){if(out){out->drawn=0;out->restored=1;}return owner(p)&&p->ready&&composite&&CvSkinCompositeDrawChecked(composite,p->target,flags,out);}
unsigned CvRigPlayerPartCount(CvRigPlayer *p){return owner(p)?p->pack.actions[0].scene.count:0;}
unsigned CvRigPlayerActionCount(CvRigPlayer *p){return owner(p)?p->pack.count:0;}
uint32_t CvRigPlayerActionDuration(CvRigPlayer *p,uint32_t id){const CvRigAction *a=owner(p)?CvRigActionFind(&p->pack,id):NULL;return a?a->duration_ms:0;}

unsigned CvRigPlayerLastRefusal(CvRigPlayer *p){return owner(p)?CvSkinTargetLastRefusal(p->target):0xffff;}
