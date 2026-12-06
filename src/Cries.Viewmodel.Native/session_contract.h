#ifndef CV_SESSION_CONTRACT_H
#define CV_SESSION_CONTRACT_H
#include <stdint.h>
static inline int CvSessionHeaderValid(uint32_t magic,uint32_t schema,uint64_t deadline,uint64_t now,int release){
 if(magic!=0x43544635u)return 0;
 if(release)return schema==3&&deadline==0;
 return schema==2&&deadline>now&&deadline-now<=900000;
}
static inline int CvSessionLeaseValid(uint32_t flags,uint64_t lease,uint64_t revision,uint64_t now){
 return !(flags&~3u)&&!(flags&2u)&&revision&&lease>now&&lease-now<=2500;
}
#endif
