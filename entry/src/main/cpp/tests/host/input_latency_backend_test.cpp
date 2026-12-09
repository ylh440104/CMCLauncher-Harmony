/** 直接编译生产collector的两pull ABI身份/终态反例。
 * 每个backend由独立进程在生产前冷选择，不添加生产reset；原v1另由原测试验证。
 * 故障注入只用既有HOST clock/mutex hook；本测试不授SDK/Java或设备实际执行。
 */
#include "input/input_latency_observation.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <atomic>
#include <new>
static bool allocationForbidden=false;
void* operator new(std::size_t bytes){if(allocationForbidden)throw std::bad_alloc();if(auto p=std::malloc(bytes))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
static void check(bool ok,const char* why){if(!ok){std::fprintf(stderr,"BACKEND LATENCY CHECK %s\n",why);std::exit(1);}}
static uint32_t backend,endpoint,success;
static CmclInputLatencyV1 rows[8];
static CmclInputLatencyStatsV1 stats;
/** 这些值均作为原值提交给真正表；po与ro故意不相等，不能用相同数伪关联。 */
static CmclInputLatencyV1 begin(uint64_t prefix){
    auto previous=cmclInputLatencyBeginV1(prefix+100);
    cmclInputLatencyAcceptV1(prefix,prefix*3,7,1);
    CmclInputLatencyV1 original{};original.prefix=prefix;original.ringSequence=prefix+17;original.ringOrder=prefix*3+1;
    cmclInputLatencyNoteV1(CMCL_ILAT_ENQUEUE,&original);cmclInputLatencyEndV1(previous,1);
    original.consumer=41;original.activation=23;original.target=59;original.ticket=prefix+101;
    return original;
}
static void readCache(const CmclInputLatencyV1& original){
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_READ,backend,endpoint,&original);
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_CACHE,backend,endpoint,&original);
}
static void terminal(const CmclInputLatencyV1& original){
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_RETURN,backend,endpoint,&original);
    cmclInputLatencyFinishBackendV2(backend,endpoint,&original,success);
}
/** 另一真实线程持同一生产诊断mutex；不拿单线程假忙标志代锁竞争。 */
template<class F>static void whileBusy(F action){
    std::atomic<bool> held{false},release{false};
    std::thread owner([&]{cmclInputLatencyTestHoldV1(1);held=true;while(!release.load())std::this_thread::yield();cmclInputLatencyTestHoldV1(0);});
    while(!held.load())std::this_thread::yield();action();release=true;owner.join();
}
int main(int argc,char** argv){
    check(argc==2||argc==3,"EXPLICIT_BACKEND_PROCESS");backend=static_cast<uint32_t>(std::atoi(argv[1]));check(backend==2||backend==3,"SUPPORTED_BACKEND");
    endpoint=backend==3?CMCL_ILAT_ENDPOINT_SDL_QUEUE_ADD:CMCL_ILAT_ENDPOINT_L2_POLL_VIEW;
    success=backend==3?CMCL_ILAT_SDL_QUEUE_COMMITTED:CMCL_ILAT_L2_POLL_VIEW_COPIED;
    const uint32_t other=backend==3?2:3,otherEndpoint=backend==3?CMCL_ILAT_ENDPOINT_L2_POLL_VIEW:CMCL_ILAT_ENDPOINT_SDL_QUEUE_ADD;
    if(argc==3){
        // 冷配置忙丢或生产已开始，只保旧未选择v1观测，不授新pull选择成功。
        const bool busy=std::strcmp(argv[2],"busy-configure")==0;
        check(busy||std::strcmp(argv[2],"late-configure")==0,"EXPLICIT_CONFIGURE_FAILURE_CASE");
        if(busy)whileBusy([&]{cmclInputLatencyConfigureBackendV2(backend,7);});
        auto unknown=begin(19);
        if(!busy)cmclInputLatencyConfigureBackendV2(backend,7);
        readCache(unknown);terminal(unknown);
        check(cmclInputLatencyDrainV1(rows,8,&stats)==0,"UNSELECTED_V1_RECORD_CANNOT_BECOME_PULL");
        cmclInputLatencyFinishV1(unknown.prefix,CMCL_ILAT_RETIRED);
        check(cmclInputLatencyDrainV1(rows,8,&stats)==1&&rows[0].outcome==CMCL_ILAT_RETIRED&&rows[0].mask==7,"FAILED_CONFIGURE_REMAINS_LEGACY_UNKNOWN_SCOPE");
        char unknownText[512];check(inputBridge_formatInputLatencyV1(&rows[0],unknownText,sizeof(unknownText))>0&&std::strncmp(unknownText,"ILAT1 ",6)==0,"UNKNOWN_SCOPE_NOT_FORGED_PULL_FORMAT");
        std::puts("BACKEND CONFIGURE PASS missing selection only; no input qualification change");return 0;
    }
    cmclInputLatencyConfigureBackendV2(backend,7);
    cmclInputLatencyConfigureBackendV2(other,7); // 冲突不能重签后来的sample。
    allocationForbidden=true;
    auto original=begin(1);
    cmclInputLatencyFinishV1(original.prefix,CMCL_ILAT_CALLBACK);
    cmclInputLatencyFinishV1(original.prefix,CMCL_ILAT_SKIPPED);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==0,"OLD_PREFIX_TERMINAL_CANNOT_RETIRE_SELECTED_PULL_BEFORE_CACHE");
    auto wrongRing=original;++wrongRing.ringSequence;
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_READ,backend,endpoint,&wrongRing);
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_READ,other,otherEndpoint,&original);
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_CACHE,other,otherEndpoint,&original);
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_RETURN,other,otherEndpoint,&original);
    cmclInputLatencyFinishBackendV2(other,otherEndpoint,&original,other==3?CMCL_ILAT_SDL_QUEUE_COMMITTED:CMCL_ILAT_L2_POLL_VIEW_COPIED);
    cmclInputLatencyNoteV1(CMCL_ILAT_READ,&original);
    cmclInputLatencyNoteV1(CMCL_ILAT_CACHE,&original);
    cmclInputLatencyNoteV1(CMCL_ILAT_RETURN,&original);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==0,"OLD_GLFW_OR_OTHER_BACKEND_CANNOT_STEAL_TIMESTAMPS");
    readCache(original);
    auto wrongTicket=original;++wrongTicket.ticket;
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_CACHE,backend,endpoint,&wrongTicket);
    terminal(wrongTicket);
    cmclInputLatencyFinishTicketV1(&original,CMCL_ILAT_CALLBACK);
    cmclInputLatencyFinishBackendV2(backend,endpoint,&original,backend==3?CMCL_ILAT_L2_POLL_VIEW_COPIED:CMCL_ILAT_SDL_QUEUE_COMMITTED);
    cmclInputLatencyFinishV1(original.prefix,CMCL_ILAT_RETIRED);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==0,"NO_ENDPOINT_YET_RETIRED_PREFIX_OR_WRONG_TICKET_CANNOT_DRAIN");
    terminal(original);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==1&&rows[0].outcome==success&&rows[0].mask==63&&rows[0].ticket==original.ticket,"REAL_EXACT_TICKET_TERMINAL_SIX_POINTS");
    char text[512]{};check(inputBridge_formatInputLatencyV1(&rows[0],text,sizeof(text))>0,"PULL_FORMAT");
    check(std::strncmp(text,"ILAT2 ",6)==0&&std::strstr(text,backend==3?"ILAT2 b=3 e=1":"ILAT2 b=2 e=2"),"EXPLICIT_BACKEND_ENDPOINT_NOT_CALLBACK");
    auto oldCache=begin(2);readCache(oldCache);
    cmclInputLatencyFinishBackendV2(backend,endpoint,&oldCache,CMCL_ILAT_SKIPPED);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==1&&rows[0].mask==31&&rows[0].outcome==(backend==3?CMCL_ILAT_SDL_CACHE_ONLY:CMCL_ILAT_L2_CACHE_UNOBSERVED),"OVERWRITTEN_CACHE_NOT_POLL_OR_QUEUE_ACK");
    auto retired=begin(3);readCache(retired);
    cmclInputLatencyFinishBackendV2(backend,endpoint,&retired,CMCL_ILAT_RETIRED);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==1&&rows[0].mask==31&&rows[0].outcome==(backend==3?CMCL_ILAT_SDL_RETIRED:CMCL_ILAT_L2_RETIRED),"EXPLICIT_LIFECYCLE_DIAGNOSTIC_RELEASE_WITHOUT_ENDPOINT");
    allocationForbidden=false;
    auto busyEnd=begin(4);readCache(busyEnd);
    whileBusy([&]{cmclInputLatencyNoteBackendV2(CMCL_ILAT_RETURN,backend,endpoint,&busyEnd);});
    cmclInputLatencyFinishBackendV2(backend,endpoint,&busyEnd,success);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==1&&rows[0].outcome==success&&rows[0].mask==31,"BUSY_TERMINAL_NOTE_SUCCESS_FINISH_CLOSES_WITHOUT_FABRICATING_TIME");
    auto clockGap=begin(5);
    cmclInputLatencyNoteBackendV2(CMCL_ILAT_READ,backend,endpoint,&clockGap);
    cmclInputLatencyTestClockV1(1);cmclInputLatencyNoteBackendV2(CMCL_ILAT_CACHE,backend,endpoint,&clockGap);cmclInputLatencyTestClockV1(0);
    auto changed=clockGap;++changed.target;
    terminal(changed);check(cmclInputLatencyDrainV1(rows,8,&stats)==0,"CACHE_CLOCK_GAP_STILL_FREEZES_ORIGINAL_TUPLE");
    terminal(clockGap);
    check(cmclInputLatencyDrainV1(rows,8,&stats)==1&&rows[0].mask==47&&rows[0].clockFailures==1&&rows[0].target==clockGap.target,"REAL_CLOCK_GAP_IS_MISSING_NOT_REBOUND");
    CmclInputLatencyV1 maximum{};maximum.id=maximum.session=maximum.stream=maximum.prefix=maximum.prefixOrder=maximum.ringSequence=
        maximum.ringOrder=maximum.consumer=maximum.activation=maximum.target=maximum.ticket=UINT64_MAX;
    for(auto& t:maximum.ns)t=UINT64_MAX;maximum.mask=63;maximum.outcome=success;maximum.contributions=maximum.clockFailures=UINT32_MAX;
    check(inputBridge_formatInputLatencyV1(&maximum,text,sizeof(text))>0,"MAX_PULL_RECORD_BOUNDED_512_BYTES");
    check(sizeof(CmclInputLatencyV1)==152&&cmclInputLatencyTestStorageV1()<=128*1024,"POD_AND_FIXED_STORAGE_BUDGET");
    std::printf("BACKEND LATENCY PASS backend=%u endpoint=%u rowBytes=%zu storage=%u; collector mechanisms, not SDK/device performance\n",backend,endpoint,sizeof(CmclInputLatencyV1),cmclInputLatencyTestStorageV1());
}
