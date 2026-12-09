#ifndef CRIES_KNIFE_SIGNATURE_H
#define CRIES_KNIFE_SIGNATURE_H
#include <stdint.h>
#include <wchar.h>
/* Near-miss signature channel. When a weapon draw matches the CS rig entry
   conditions but its reviewed shape does not, the producer publishes the shape
   it actually saw here. Nothing is accepted or replaced from this data; the
   controller decides whether to persist it (explicit learning request) and a
   human still has to review before anything enters the identity profile. */
enum {CV_KNIFE_SIGNATURE_BYTES=256,CV_KNIFE_SIGNATURE_MAGIC=0x47534b43u};
void CvKnifeSignatureInitialize(const wchar_t *channel,uint32_t owner);
/* stage 21: mesh shape/payload mismatched. stage 22: frame-level shader pair
   mismatched at dispatch (counts/payload unknown, shaders published instead).
   Fields left NULL are published as zeros. */
/* Shape record: full 32-byte payload digest at offsets 40..71 so a reviewed
   entry can be written from live data instead of being guessed. */
void CvKnifeSignatureShape(unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,
 unsigned index_bytes,const void *payload);
void CvKnifeSignatureRecord(unsigned stage,unsigned vertex_count,unsigned index_count,
 unsigned vertex_bytes,unsigned index_bytes,const void *payload,const void *vertex_shader,
 const void *fragment_shader);
#endif
