#include "submitted_transform.h"
#include <math.h>
#include <string.h>

static const char *base="hlslcc_mtx4x4unity_ObjectToWorld";
static const char *names[4]={"hlslcc_mtx4x4unity_ObjectToWorld[0]","hlslcc_mtx4x4unity_ObjectToWorld[1]","hlslcc_mtx4x4unity_ObjectToWorld[2]","hlslcc_mtx4x4unity_ObjectToWorld[3]"};
static int key_valid(const CvSubmittedKey *k){return k&&k->context_generation&&k->share_group&&k->program_generation&&k->link_generation&&k->program;}
static int equal(const CvSubmittedKey *a,const CvSubmittedKey *b){return key_valid(a)&&key_valid(b)&&a->context_generation==b->context_generation&&a->share_group==b->share_group&&a->program_generation==b->program_generation&&a->link_generation==b->link_generation&&a->program==b->program;}
static void clear_values(CvSubmittedTransform *c){c->columns=0;c->last_submit=0;memset(c->matrix,0,sizeof(c->matrix));}
static void broken(CvSubmittedTransform *c){c->bad=1;c->deadline=0;clear_values(c);}
static int owner(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t now){
 if(!c||!c->bound)return 0;
 if(!equal(&c->key,key)||now<c->clock){broken(c);return 0;}
 c->clock=now;return !c->bad;
}
static int event(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now){
 if(!owner(c,key,now))return 0;
 if(!sequence||sequence<=c->sequence){broken(c);return 0;}
 c->sequence=sequence;return 1;
}
static int leased(CvSubmittedTransform *c,uint64_t now){
 if(!c->deadline)return 0;
 if(now>=c->deadline){CvSubmittedEnd(c);return 0;}return 1;
}
static int column(const char *name){
 if(!name)return -1;if(!strcmp(name,base))return 0;
 for(unsigned i=0;i<4;i++)if(!strcmp(name,names[i]))return (int)i;
 return -1;
}
int CvSubmittedBind(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now){
 if(!c)return 0;memset(c,0,sizeof(*c));
 if(!key_valid(key)||!sequence)return 0;
 c->key=*key;c->bound=1;c->sequence=sequence;c->clock=now;return 1;
}
int CvSubmittedBegin(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t now,uint64_t deadline){
 if(!owner(c,key,now)||deadline<=now||deadline-now>12500)return 0;
 if(leased(c,now))return 0;
 clear_values(c);c->deadline=deadline;return 1;
}
void CvSubmittedEnd(CvSubmittedTransform *c){if(c){c->deadline=0;clear_values(c);}}
void CvSubmittedInvalidate(CvSubmittedTransform *c){if(c){broken(c);c->interface_known=0;c->location_mask=0;c->other_count=0;}}
int CvSubmittedRecontext(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t now){
 if(!c||!c->bound||c->bad)return 0;
 if(!key_valid(key)||now<c->clock||key->share_group!=c->key.share_group||key->program_generation!=c->key.program_generation||key->link_generation!=c->key.link_generation||key->program!=c->key.program){CvSubmittedInvalidate(c);return 0;}
 c->clock=now;if(key->context_generation!=c->key.context_generation){clear_values(c);c->key=*key;}return 1;
}
void CvSubmittedInterface(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now,const char *name,unsigned type,int size){
 if(!event(c,key,sequence,now)||!name)return;
 if(strcmp(name,base)&&strcmp(name,names[0]))return;
 if(type!=0x8b52||size!=4){broken(c);return;}c->interface_known=1;
}
void CvSubmittedLocation(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now,const char *name,int location){
 if(!event(c,key,sequence,now)||!name||location<0)return;
 int col=column(name);
 if(col<0){
  for(unsigned i=0;i<4;i++)if((c->location_mask&(1u<<i))&&c->locations[i]==location){broken(c);return;}
  for(unsigned i=0;i<c->other_count;i++)if(c->other_locations[i]==location)return;
  if(c->other_count==32){broken(c);return;}c->other_locations[c->other_count++]=location;return;
 }
 for(unsigned i=0;i<c->other_count;i++)if(c->other_locations[i]==location){broken(c);return;}
 for(unsigned i=0;i<4;i++)if((c->location_mask&(1u<<i))&&((i!=(unsigned)col&&c->locations[i]==location)||(i==(unsigned)col&&c->locations[i]!=location))){broken(c);return;}
 c->locations[col]=location;c->location_mask|=1u<<col;
}
void CvSubmittedUniform4(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now,int location,int count,const float *values){
 if(!event(c,key,sequence,now)||!leased(c,now))return;
 if(location<0)return; /* GL's ignored location -1 does not mutate a uniform. */
 int col=-1;for(unsigned i=0;i<4;i++)if((c->location_mask&(1u<<i))&&c->locations[i]==location)col=(int)i;
 if(col<0){if(c->location_mask!=15)clear_values(c);return;}
 if(!c->interface_known||c->location_mask!=15||count<1||count>4-col||!values){clear_values(c);return;}
 float copy[16];memcpy(copy,values,(unsigned)count*4*sizeof(float));
 for(int i=0;i<count*4;i++)if(!isfinite(copy[i])||fabsf(copy[i])>1000000){clear_values(c);return;}
 memcpy(c->matrix+col*4,copy,(unsigned)count*4*sizeof(float));
 for(int i=0;i<count;i++)c->columns|=1u<<(col+i);
 c->last_submit=now;
}
void CvSubmittedUnknown(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t sequence,uint64_t now){
 if(event(c,key,sequence,now))clear_values(c);
}
int CvSubmittedRead(CvSubmittedTransform *c,const CvSubmittedKey *key,uint64_t now,CvSubmittedSnapshot *out){
 if(!out)return 0;memset(out,0,sizeof(*out));
 if(!owner(c,key,now)||!leased(c,now)||!c->interface_known||c->location_mask!=15||c->columns!=15)return 0;
 if(fabsf(c->matrix[3])>1e-5f||fabsf(c->matrix[7])>1e-5f||fabsf(c->matrix[11])>1e-5f||fabsf(c->matrix[15]-1)>1e-5f)return 0;
 out->key=c->key;out->sequence=c->sequence;out->last_submit=c->last_submit;memcpy(out->matrix,c->matrix,64);return 1;
}
