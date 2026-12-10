#ifndef CRIES_KNIFE_SIGNATURE_H
#define CRIES_KNIFE_SIGNATURE_H
#include <stdint.h>
#include <wchar.h>
/* Diagnostic only: these records never grant a replacement identity.
   Schema 2, little endian. Controller owns [0,64), native owns [64,bytes).
   Control: magic@0 schema@4 owner@8 bytes@12 sequence@16 enabled@20,
     deadline:u64@24 revision:u64@32 nativePid@40 capacity@44 stride@48
     headerBytes@52 startTick:u64@56. Lease is explicit and at most 20000 ms.
   Output: sequence@64 nativePid@68 revision:u64@72 unique:u64@80
     duplicates:u64@88 overflow:u64@96 attempts:u64@104 capacity@112
     stride@116 lastTick:u64@120. attempts=unique+duplicates+overflow.
   Entry (144 bytes): stage@0 fields[4]@4 presenceMask@20 revision:u64@24
     nativePid@32 ordinal@36 tick:u64@40 payload[32]@48 V[32]@80 F[32]@112.
   Output seqlock covers all entries and counters. Entries are immutable within
   one revision. A full table counts overflow without replacing earlier entries.
   Dedup key is stage, all fields, presence mask and all 96 digest bytes. */
enum {CV_KNIFE_SIGNATURE_SCHEMA=2,CV_KNIFE_SIGNATURE_CAPACITY=256,
 CV_KNIFE_SIGNATURE_ENTRY_BYTES=144,CV_KNIFE_SIGNATURE_HEADER_BYTES=128,
 CV_KNIFE_SIGNATURE_BYTES=128+256*144,CV_KNIFE_SIGNATURE_MAGIC=0x47534b43u};
void CvKnifeSignatureInitialize(const wchar_t *channel,uint32_t owner);
void CvKnifeSignatureShutdown(void);
/* Cheap lease check for callers before computing diagnostic-only digests. */
int CvKnifeSignatureRequested(void);
/* All non-NULL digest arguments point to exactly 32 bytes. NULL is represented
   by zero bytes plus a clear presence bit; all-NULL numeric diagnostics (stage
   28 included) are valid. Shape is the stage-21 payload-only convenience API. */
void CvKnifeSignatureShape(unsigned vertex_count,unsigned index_count,unsigned vertex_bytes,
 unsigned index_bytes,const void *payload);
void CvKnifeSignatureRecord(unsigned stage,unsigned vertex_count,unsigned index_count,
 unsigned vertex_bytes,unsigned index_bytes,const void *payload,const void *vertex_shader,
 const void *fragment_shader);
#endif
