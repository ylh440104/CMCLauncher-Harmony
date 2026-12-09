/** 跨DSO look端口只读身份检查；复用control映像/可执行地址探针，不复制执行状态。 */
#ifndef CMCL_LOOK_EXECUTION_CLIENT_H
#define CMCL_LOOK_EXECUTION_CLIENT_H
#include "look_execution.h"
#include "control_delivery_client.h"
static inline int32_t cmclLookExecutionResolveV1(const CmclLookExecutionPortV1** output){
    if(output)*output=NULL;if(!output)return CMCL_LOOK_REJECTED;
    const char* text=getenv(CMCL_LOOK_EXECUTION_ENV);if(!text)return CMCL_LOOK_NOT_READY;
    if(strncmp(text,CMCL_LOOK_EXECUTION_PREFIX,sizeof(CMCL_LOOK_EXECUTION_PREFIX)-1)!=0)return CMCL_LOOK_REJECTED;
    const char* number=text+sizeof(CMCL_LOOK_EXECUTION_PREFIX)-1;if(*number<'0'||*number>'9')return CMCL_LOOK_REJECTED;
    char* end=NULL;errno=0;const unsigned long long value=strtoull(number,&end,10);
    if(errno||end==number||*end||!value||value>=UINTPTR_MAX)return CMCL_LOOK_REJECTED;
    const uintptr_t address=(uintptr_t)value;uintptr_t base=0;uint32_t process=0;
#ifdef _WIN32
    HMODULE image=NULL;
    if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCSTR)address,&image)||(uintptr_t)GetProcAddress(image,"cmclLookExecutionGetPortV1")!=address)return CMCL_LOOK_REJECTED;
    base=(uintptr_t)image;process=(uint32_t)_getpid();
#else
    Dl_info info;if(!dladdr((const void*)address,&info)||info.dli_saddr!=(void*)address||!info.dli_sname||
        strcmp(info.dli_sname,"cmclLookExecutionGetPortV1")!=0)return CMCL_LOOK_REJECTED;
    const char* leaf=info.dli_fname?strrchr(info.dli_fname,'/'):NULL;leaf=leaf?leaf+1:info.dli_fname;
#ifndef CMCL_CONTROL_DELIVERY_HOST_TESTING
    if(!leaf||strcmp(leaf,"libcmcl_input_runtime.so")!=0)return CMCL_LOOK_REJECTED;
#else
    (void)leaf;
#endif
    base=(uintptr_t)info.dli_fbase;process=(uint32_t)getpid();
#endif
    if(!cmclControlAddressInOwner(address,base))return CMCL_LOOK_REJECTED;
    typedef const CmclLookExecutionPortV1*(*Getter)(void);const CmclLookExecutionPortV1* port=((Getter)address)();
    if(!port||port->magic!=CMCL_LOOK_EXECUTION_MAGIC||port->version!=1||port->size!=sizeof(*port)||
        port->pid!=process||!port->ownerHost)return CMCL_LOOK_REJECTED;
#define CMCL_LOOK_CHECK(name) if(!cmclControlAddressInOwner((uintptr_t)port->name,base))return CMCL_LOOK_REJECTED
    CMCL_LOOK_CHECK(verifyOwner);CMCL_LOOK_CHECK(bindSession);CMCL_LOOK_CHECK(publishMode);CMCL_LOOK_CHECK(applyPolicy);
    CMCL_LOOK_CHECK(openStream);CMCL_LOOK_CHECK(submitDelta);CMCL_LOOK_CHECK(submitVelocity);CMCL_LOOK_CHECK(advance);
    CMCL_LOOK_CHECK(sealPrefix);CMCL_LOOK_CHECK(retireStream);CMCL_LOOK_CHECK(retirePrefix);CMCL_LOOK_CHECK(bindConsumer);
    CMCL_LOOK_CHECK(prepare);CMCL_LOOK_CHECK(claim);CMCL_LOOK_CHECK(validate);CMCL_LOOK_CHECK(complete);
    CMCL_LOOK_CHECK(observePoll);CMCL_LOOK_CHECK(snapshot);CMCL_LOOK_CHECK(closeConsumer);
    CMCL_LOOK_CHECK(abandonPrefix);
    CMCL_LOOK_CHECK(physicalPrefix);
    CMCL_LOOK_CHECK(physicalPrefixByOrder);CMCL_LOOK_CHECK(setBackendActive);
#undef CMCL_LOOK_CHECK
    // 唯一Core descriptor核验是独立必要条件，另一个真实DSO也不能借同PID/合法代码骗owner。
    const int32_t result=port->verifyOwner(port->ownerHost);if(result<0)return result;*output=port;return 0;
}
#endif
