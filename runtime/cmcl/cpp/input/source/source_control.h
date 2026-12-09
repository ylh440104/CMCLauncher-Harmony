/** 唯一 neutral 来源贡献 owner 的私有 producer 端口。标准游戏/consumer ABI 不变。
 * 所有跨 DSO 参数都是值 POD；容器、锁、router 和 allocator 均留在 neutral 映像。
 * accepted 是源候选已提交，transportAccepted 是全部边沿已经进入真实有序运输；
 * 两者均不等于 consumer cache/callback/SDL ADD，更不等于游戏独立 tick 采用。 */
#ifndef CMCL_SOURCE_CONTROL_H
#define CMCL_SOURCE_CONTROL_H
#include <stdint.h>
#include "../input_text_core_hook.h"
#if defined(__GNUC__)
#define CMCL_SOURCE_PUBLIC __attribute__((visibility("default")))
#else
#define CMCL_SOURCE_PUBLIC
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define CMCL_SOURCE_CONTROL_MAGIC 0x534f5531u
#define CMCL_SOURCE_CONTROL_ENV "CMCL_SOURCE_CONTROL_V1"
#define CMCL_SOURCE_CONTROL_PREFIX "CMCL_SOURCE_CONTROL_V1:"
enum { CMCL_SOURCE_ENTRY=1, CMCL_SOURCE_JAVA_COMPAT=2 };
enum { CMCL_SOURCE_ACQUIRE=1, CMCL_SOURCE_RELEASE=2, CMCL_SOURCE_ANONYMOUS=3,
    CMCL_SOURCE_OWNED_GROUP=4, CMCL_SOURCE_RELEASE_OWNER=5, CMCL_SOURCE_CANCEL_SOURCE=6,
    CMCL_SOURCE_PHYSICAL=7, CMCL_SOURCE_RESET_BEGIN=8, CMCL_SOURCE_RESET_END=9,
    CMCL_SOURCE_CLEAR_EXTERNAL=10, CMCL_SOURCE_CANCEL_ALL=11,
    CMCL_SOURCE_ISSUE_NATIVE=12, CMCL_SOURCE_OWNED_EDGE=13, CMCL_SOURCE_FLUSH_TERMINALS=14, CMCL_SOURCE_OWNED_TEXT_TAP=15 };
enum { CMCL_SOURCE_RETIRED_DEFERRED=2, CMCL_SOURCE_ACCEPTED_EDGE=1,
    CMCL_SOURCE_ACCEPTED_NO_EDGE=0, CMCL_SOURCE_REJECTED=-1,
    CMCL_SOURCE_NOT_READY=-2, CMCL_SOURCE_PRESSURE=-3 };
enum { CMCL_SOURCE_ALLOW_RETIRE=1u };
typedef struct CmclSourceOutputV1 { uint32_t kind; int32_t code; } CmclSourceOutputV1;
typedef struct CmclSourceRequestV1 {
    uint32_t size, operation;
    int32_t source, action;
    uint32_t count, flags;
    uint64_t owner, device;
    uint32_t rawControl, bridgeAvailable;
    int32_t scancode, mods;
    char control[513];
    CmclSourceOutputV1 outputs[6];
    /** 仅OWNED_TEXT_TAP使用的原Core文字scope；不是OS/device/owner token，不从current补填。 */
    uint64_t textScope;
    /** 新owned文字键的原Keyboard资源scope；仅L2使用，prepare前捕获，不从current补填。 */
    uint64_t keyboardScope;
} CmclSourceRequestV1;
typedef struct CmclSourceResultV1 {
    uint32_t size, accepted, sourceRetired, transportAccepted;
    uint32_t finalEdges, deferredEdges;
    int32_t status, physicalOutcome, routedCode;
    uint32_t reserved;
    uint64_t owner;
} CmclSourceResultV1;
/** 单次 query 在 source 事务锁下复制，计数不可把 desired held 当成实际输出缓存。 */
typedef struct CmclSourceSnapshotV1 {
    uint32_t size, resetting, owners, outputs, physical, maxSameSource, deferredEdges, owns;
    uint32_t held[5], acquired[5], released[5];
} CmclSourceSnapshotV1;
typedef struct CmclSourceControlPortV1 {
    uint32_t magic, version, size, pid;
    uint64_t ownerHost;
    int32_t (*verifyOwner)(uint64_t ownerHost);
    int32_t (*openProducer)(uint32_t role, uint64_t* producer);
    /** 只读已准入句柄；冷缺席返回 NotReady，不初始化 state 或分配 producer。 */
    int32_t (*preparedProducer)(uint32_t role, uint64_t* producer);
    int32_t (*transact)(uint64_t producer, const CmclSourceRequestV1*, CmclSourceResultV1*);
    int32_t (*query)(uint64_t producer, uint64_t owner, const CmclSourceOutputV1*, CmclSourceSnapshotV1*);
    /** 私有尾能力：原textSession资格的一次逻辑tap；Submitted只表示整pair运输接受，
     * 不代表cache/ADD/next/game采用。旧64字节表不得借作新72字节能力，冷混搭明确拒绝。 */
    int32_t (*ownedTextKeyTap)(uint64_t producer, uint64_t textSession, uint64_t textScope, int32_t key, CmclSourceResultV1*);
    /** 新80字节私有尾：同时冻结文字与L2键资源。旧72表/请求exact size冷拒。
     * 旧尾对L2明确NotReady，不能把缺少原key scope的调用静默贴到新Keyboard。 */
    int32_t (*ownedTextKeyTapForKeyboard)(uint64_t producer,uint64_t textSession,uint64_t textScope,uint64_t keyboardScope,int32_t key,CmclSourceResultV1*);
    /** 只读行为查询：1持有、0不持有、负值未准入。owner=0查询聚合；不生成诊断统计。
     * 私有表按exact size协商，缺此尾的旧producer/owner不得互借，公开游戏ABI不变。 */
    int32_t (*owns)(uint64_t producer,uint64_t owner,const CmclSourceOutputV1* output);
} CmclSourceControlPortV1;
CMCL_SOURCE_PUBLIC const CmclSourceControlPortV1* cmclSourceControlGetPortV1(void);
CMCL_SOURCE_PUBLIC void cmclSourceControlPublishV1(void);
/** 冷准备返回 1 已准入、0 未准入。只借预线程发布的唯一 port，不构造本 namespace owner。 */
CMCL_SOURCE_PUBLIC int cmclSourceControlPrepareV1(void);
/** Java 固定兼容 source0，旧 NAPI source0 同一匿名持有权威。公开 Java 签名保留。 */
CMCL_SOURCE_PUBLIC int cmclSourceControlCompatEdgeV1(uint32_t kind,int32_t code,int32_t scan,int32_t action,int32_t mods);
/** consumer 泵入口维护未交付 terminal，纯 query/getter 不推进状态。没有新按键也可恢复末松。 */
CMCL_SOURCE_PUBLIC int cmclSourceControlDrainTerminalsV1(void);
/** 精确因原Keyboard资源退休而丢弃的末松计数；不计作真实consumer UP完成。 */
CMCL_SOURCE_PUBLIC uint64_t cmclSourceControlRetiredKeyTerminalsV1(void);
/** neutral 内部 bridge 私有预算口，成功后须同线程调用既有 endLookAction。 */
CMCL_SOURCE_PUBLIC int inputBridge_beginSourceActionV1(uint32_t edges);
/** 已预留Source批内的key复制，显式携原Keyboard scope；不另取锁/不在途中通知。 */
CMCL_SOURCE_PUBLIC void inputBridge_pushKeyScopedV1(int key,int scan,int action,int mods,uint64_t originalScope);
#ifdef __cplusplus
}
#endif
#endif
