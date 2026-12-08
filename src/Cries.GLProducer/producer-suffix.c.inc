typedef PROC(WINAPI *GetProcFn)(LPCSTR);
static PVOID volatile original_get_proc;
static PROC WINAPI forward_get_proc(LPCSTR name){
 DWORD entry_error=GetLastError();unsigned lease=call_begin(0,"wglGetProcAddress",GET_PROC_TAG);SetLastError(entry_error);PROC result=((GetProcFn)InterlockedCompareExchangePointer(&original_get_proc,NULL,NULL))(name);DWORD original_error=GetLastError();call_end(lease);
 PROC forwarded=(PROC)CvProducerResolve(name,(FARPROC)result);SetLastError(original_error);return forwarded;
}
/* Windows x64 resolver addresses are type-erased ONLY for storage/return.
   Every invocation above uses its exact declared APIENTRY/WINAPI prototype. */
typedef struct {const char *name;PVOID volatile *original;PVOID wrapper;} Slot;
static Slot slots[]={
SLOTS,
 {"wglGetProcAddress",&original_get_proc,(void*)forward_get_proc}

};
static int valid_proc(FARPROC p){return p&&p!=(FARPROC)1&&p!=(FARPROC)2&&p!=(FARPROC)3&&p!=(FARPROC)-1;}
static int read_or_irrelevant(const char *name){
 const char *safe[]={"glClearColor","glReadPixels","glReadBuffer","glPixelStorei","glPixelTransferf","glVertex3fv","glVertex3f","glEnableClientState","glDisableClientState","glVertexPointer","glFinish","glFlush","glIsEnabled","wglGetCurrentContext","wglGetCurrentDC",NULL};
 if(!strncmp(name,"glGet",5)||!strncmp(name,"glIs",4))return 1;
 for(unsigned i=0;safe[i];i++)if(!strcmp(name,safe[i]))return 1;
 return 0;
}

static CvResolvedSymbol symbols[512];static unsigned symbol_count,symbol_overflow;
static uint64_t symbol_calls[512];
static unsigned symbol_seen(const char *name,unsigned kind){
 size_t size=strnlen(name,96);if(!size||size>=96){symbol_overflow++;return 512;}
 for(unsigned i=0;i<symbol_count;i++)if(!strcmp(symbols[i].name,name)){symbols[i].requests++;return i;}
 if(symbol_count==512){symbol_overflow++;return 512;}
 unsigned index=symbol_count++;CvResolvedSymbol *entry=&symbols[index];memset(entry,0,sizeof(*entry));entry->kind=kind;entry->requests=1;memcpy(entry->name,name,size);return index;
}
static void call_seen(unsigned tag){if(tag<512){unsigned index=symbol_for_tag[tag];if(index<symbol_count)symbol_calls[index]++;}}
uint64_t CvProducerSymbolCalls(unsigned index){AcquireSRWLockShared(&gate);uint64_t value=index<symbol_count?symbol_calls[index]:0;ReleaseSRWLockShared(&gate);return value;}
int CvProducerOverlapGet(CvProducerOverlap *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);*out=first_overlap;ReleaseSRWLockShared(&gate);return 1;}
int CvProducerConcurrencyGet(CvProducerConcurrency *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);*out=concurrency;ReleaseSRWLockShared(&gate);return 1;}
int CvProducerConflictGet(CvProducerOverlap *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);*out=first_conflict;ReleaseSRWLockShared(&gate);return 1;}
#ifdef CV_TYPED_EXTRA_CALLS
extern FARPROC CvExtraResolve(const char *name,FARPROC original,int *tag);
unsigned CvProducerExtraEnter(const char *name,unsigned tag){
 if(pixel_dispatch_alias(name)){AcquireSRWLockExclusive(&gate);report.calls++;call_seen(tag);ReleaseSRWLockExclusive(&gate);return UINT32_MAX;}
 unsigned lease=call_begin(1,name,tag);if(!read_or_irrelevant(name)){AcquireSRWLockExclusive(&gate);report.coverage_incomplete=1;ReleaseSRWLockExclusive(&gate);}return lease;
}
void CvProducerExtraLeave(unsigned lease){if(lease!=UINT32_MAX)call_end(lease);}
unsigned CvProducerExtraTargetEnter(const char *name,unsigned tag,unsigned target){
 unsigned lease=call_begin_target(1,name,tag,target);
 AcquireSRWLockExclusive(&gate);report.coverage_incomplete=1;ReleaseSRWLockExclusive(&gate);return lease;
}
#endif
unsigned CvProducerSymbolCount(void){AcquireSRWLockShared(&gate);unsigned n=symbol_count;ReleaseSRWLockShared(&gate);return n;}
unsigned CvProducerSymbolOverflow(void){AcquireSRWLockShared(&gate);unsigned n=symbol_overflow;ReleaseSRWLockShared(&gate);return n;}
int CvProducerSymbolGet(unsigned index,CvResolvedSymbol *out,size_t bytes){if(!out||bytes!=sizeof(*out))return 0;AcquireSRWLockShared(&gate);int okay=index<symbol_count;if(okay)*out=symbols[index];ReleaseSRWLockShared(&gate);return okay;}

static FARPROC producer_resolve(const char *name,FARPROC original){
 if(!name||!valid_proc(original))return original;
 AcquireSRWLockExclusive(&gate);
 for(unsigned i=0;i<sizeof(slots)/sizeof(slots[0]);i++)if(!strcmp(name,slots[i].name)){
#ifdef CV_RENDER_TRIM_PREVIEW
  trim_operation_for_tag[i]=CvTrimClassify(name);
#endif
  symbol_for_tag[i]=symbol_seen(name,1);
  domain_for_tag[i]=CvOverlapDomain(name);
  if((PVOID)original==slots[i].wrapper){ReleaseSRWLockExclusive(&gate);return original;}
  PVOID before=InterlockedCompareExchangePointer(slots[i].original,(PVOID)original,NULL);
  if(!before||before==(PVOID)original){ReleaseSRWLockExclusive(&gate);return (FARPROC)slots[i].wrapper;}
  report.pointer_conflicts++;report.coverage_incomplete=1;lose_history();ReleaseSRWLockExclusive(&gate);return original;
 }
#ifdef CV_TYPED_EXTRA_CALLS
 int extra_tag=0;FARPROC forwarded=CvExtraResolve(name,original,&extra_tag);
 if(extra_tag>=64&&extra_tag<512){symbol_for_tag[extra_tag]=symbol_seen(name,read_or_irrelevant(name)?2:3);domain_for_tag[extra_tag]=CV_OVERLAP_UNKNOWN;
#ifdef CV_RENDER_TRIM_PREVIEW
 trim_operation_for_tag[extra_tag]=CvTrimClassify(name);
#endif
 ReleaseSRWLockExclusive(&gate);return forwarded;}
 if(extra_tag==-1){report.pointer_conflicts++;report.coverage_incomplete=1;lose_history();ReleaseSRWLockExclusive(&gate);return original;}
#endif
 symbol_seen(name,read_or_irrelevant(name)?2:3);report.unwrapped_symbols++;if(!read_or_irrelevant(name))report.coverage_incomplete=1;
#ifdef CV_TRAINING_PREVIEW
 CvTrainingNote(name);
#endif
#ifdef CV_SERIAL_HOST_PREVIEW
 /* A raw callable cannot participate in submission coordination, even when its
    name looks read-only. Resolving it poisons history before returning it. */
 report.coverage_incomplete=1;lose_history();
#endif
 ReleaseSRWLockExclusive(&gate);return original;
}
FARPROC CvProducerResolve(const char *name,FARPROC original){
 DWORD saved=GetLastError();int independent=pixel_dispatch_alias(name)||(name&&!strcmp(name,"wglCreateLayerContext"));if(!independent)submission_enter();FARPROC result=producer_resolve(name,original);if(!independent)submission_leave();SetLastError(saved);return result;
}
static int producer_start(const CvObservedCatalog *catalog,size_t count){
 if(count>16||(!catalog&&count))return 0;
 AcquireSRWLockExclusive(&gate);if(observer||InterlockedCompareExchange(&active_calls,0,0)){ReleaseSRWLockExclusive(&gate);return 0;}
 if(!system_gl){wchar_t path[MAX_PATH];UINT size=GetSystemDirectoryW(path,MAX_PATH);if(!size||size+14>=MAX_PATH){ReleaseSRWLockExclusive(&gate);return 0;}wcscat(path,L"\\opengl32.dll");system_gl=LoadLibraryW(path);}
 if(!system_gl){ReleaseSRWLockExclusive(&gate);return 0;}
 actual_current=(CurrentFn)(void*)GetProcAddress(system_gl,"wglGetCurrentContext");if(!actual_current){ReleaseSRWLockExclusive(&gate);return 0;}
 actual_integer=(IntegerFn)(void*)GetProcAddress(system_gl,"glGetIntegerv");if(!actual_integer){ReleaseSRWLockExclusive(&gate);return 0;}
 CvObservedCatalog diagnostic[16];for(size_t i=0;i<count;i++){diagnostic[i]=catalog[i];diagnostic[i].transform_accepted=0;}
#ifdef CV_OWNED_APPLICATION_FIXTURE
 extern int CvOwnedFixtureCatalogAccepted(const CvObservedCatalog*,size_t);
 if(CvOwnedFixtureCatalogAccepted(catalog,count))for(size_t i=0;i<count;i++)diagnostic[i].transform_accepted=catalog[i].transform_accepted;
#endif
 observer=CvObserverCreate(diagnostic,count);if(!observer){ReleaseSRWLockExclusive(&gate);return 0;}
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 memset(&submitted_recorder,0,sizeof(submitted_recorder));submitted_draw_sequence=0;
#endif
 memset(active_records,0,sizeof(active_records));memset(&first_overlap,0,sizeof(first_overlap));memset(symbol_for_tag,0xff,sizeof(symbol_for_tag));memset(symbol_calls,0,sizeof(symbol_calls));memset(symbols,0,sizeof(symbols));symbol_count=symbol_overflow=0;memset(&report,0,sizeof(report));memset(bindings,0,sizeof(bindings));report.abi=1;report.read_only=1;report.recording=1;
 memset(domain_for_tag,0,sizeof(domain_for_tag));memset(&concurrency,0,sizeof(concurrency));memset(&first_conflict,0,sizeof(first_conflict));memset(pbuffers,0,sizeof(pbuffers));concurrency.abi=1;
#ifdef CV_CONTEXT_LOCAL_OVERLAP
 concurrency.policy_enabled=1;
#endif
#ifdef CV_SERIAL_HOST_PREVIEW
 concurrency.policy_enabled=2;
#endif
 /* Attaching after an existing context is already current is incomplete. */
 if(actual_current()){report.context_mismatches++;lose_history();report.coverage_incomplete=1;}
 InterlockedExchange(&recording_flag,1);
#ifdef CV_HOST_VIEWMODEL_APPLICATION
 application_start();
#endif
#ifdef CV_HOST_RESET_DIAGNOSTIC
 reset_start();
#endif
 ReleaseSRWLockExclusive(&gate);return 1;
}
int CvProducerStart(const CvObservedCatalog *catalog,size_t count){
 DWORD saved=GetLastError();submission_enter();int result=producer_start(catalog,count);submission_leave();SetLastError(saved);return result;
}
void CvProducerStop(void){submission_enter();AcquireSRWLockExclusive(&gate);
#ifdef CV_HOST_RESET_DIAGNOSTIC
 /* Native reentry must not free scopes held by its outer draw. The ordinary
    outside-driver stop waits for submission quiescence and can finish later. */
 if(submission_depth>1){lose_history();ReleaseSRWLockExclusive(&gate);submission_leave();return;}
 reset_stop();
#endif
 InterlockedExchange(&recording_flag,0);sync_health();
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
 submitted_record_poll();CvSubmittedRecordStop(&submitted_recorder);CvObserverSubmittedEnd(observer);
#endif
 if(observer){CvObserverDestroy(observer);observer=NULL;}report.recording=0;ReleaseSRWLockExclusive(&gate);submission_leave();}
int CvProducerReportGet(CvProducerReport *output,size_t bytes){if(!output||bytes!=sizeof(*output))return 0;AcquireSRWLockExclusive(&gate);sync_health();*output=report;ReleaseSRWLockExclusive(&gate);return 1;}
#ifdef CV_SUBMITTED_TRANSFORM_TRACE
int CvProducerSubmittedBegin(uint64_t duration){
 DWORD saved=GetLastError();int okay=0;submission_enter();AcquireSRWLockExclusive(&gate);sync_health();uint64_t now=GetTickCount64();
 if(submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE&&observer&&report.recording&&!report.history_lost&&!report.coverage_incomplete&&duration&&duration<=12500&&now<=UINT64_MAX-duration)okay=CvObserverSubmittedBegin(observer,now,now+duration);
 ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);return okay;
}
void CvProducerSubmittedEnd(void){DWORD saved=GetLastError();submission_enter();AcquireSRWLockExclusive(&gate);if(submitted_recorder.report.status==CV_SUBMITTED_ACTIVE)CvSubmittedRecordCancel(&submitted_recorder);CvObserverSubmittedEnd(observer);ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);}
int CvProducerSubmittedRead(CvSubmittedSnapshot *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));DWORD saved=GetLastError();int okay=0;submission_enter();AcquireSRWLockExclusive(&gate);
 if(observer&&actual_current)verify_current(actual_current());sync_health();
 if(observer&&report.recording&&!report.history_lost&&!report.coverage_incomplete)okay=CvObserverSubmittedRead(observer,thread_id(),GetTickCount64(),out);
 else CvObserverSubmittedEnd(observer);
 ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);return okay;
}
int CvProducerSubmittedRecordBegin(uint64_t request,uint64_t duration){
 DWORD saved=GetLastError();int okay=0;submission_enter();AcquireSRWLockExclusive(&gate);sync_health();submitted_record_poll();uint64_t now=GetTickCount64();
 if(observer&&report.recording&&!report.history_lost&&!report.coverage_incomplete&&request>submitted_recorder.last_request&&duration&&duration<=12500&&now<=UINT64_MAX-duration&&submitted_recorder.report.status!=CV_SUBMITTED_ACTIVE&&CvObserverSubmittedBegin(observer,now,now+duration)){
  okay=CvSubmittedRecordArm(&submitted_recorder,GetCurrentProcessId(),request,now,now+duration);if(!okay)CvObserverSubmittedEnd(observer);
 }
 ReleaseSRWLockExclusive(&gate);submission_leave();SetLastError(saved);return okay;
}
int CvProducerSubmittedRecordReport(uint64_t request,CvSubmittedRecordReport *out,size_t bytes){
 if(!out||bytes!=sizeof(*out))return 0;memset(out,0,sizeof(*out));DWORD saved=GetLastError();int okay=0;AcquireSRWLockExclusive(&gate);sync_health();submitted_record_poll();
 if(request&&request==submitted_recorder.report.request){*out=submitted_recorder.report;okay=1;}
 ReleaseSRWLockExclusive(&gate);SetLastError(saved);return okay;
}
unsigned CvProducerSubmittedRecordDrain(uint64_t request,CvSubmittedRecord *out,size_t bytes){
 if(!out||!bytes||bytes%sizeof(*out)||bytes/sizeof(*out)>CV_SUBMITTED_DRAIN)return 0;
 DWORD saved=GetLastError();unsigned n;AcquireSRWLockExclusive(&gate);sync_health();submitted_record_poll();
 n=CvSubmittedRecordDrain(&submitted_recorder,GetCurrentProcessId(),request,out,(unsigned)(bytes/sizeof(*out)));
 ReleaseSRWLockExclusive(&gate);SetLastError(saved);return n;
}
void CvProducerSubmittedRecordCancel(uint64_t request){
 DWORD saved=GetLastError();AcquireSRWLockExclusive(&gate);
 if(request&&request==submitted_recorder.report.request){CvSubmittedRecordCancel(&submitted_recorder);CvObserverSubmittedEnd(observer);}
 ReleaseSRWLockExclusive(&gate);SetLastError(saved);
}
#endif
/* Private seam used by the owned import-binder mechanism test. */
int CvProducerAcceptModule(HMODULE module){return module&&module==system_gl;}
