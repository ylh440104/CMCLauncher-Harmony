/* CMCL 专用无窗口 SDL2 的进程/手柄更新边界，随同一 SDL2-compat 源码编译。 */
#ifdef _WIN32
static SRWLOCK cmcl_update_lock = SRWLOCK_INIT;
#define CMCL_PID() ((Uint64)GetCurrentProcessId())
#define CMCL_LOCK() AcquireSRWLockExclusive(&cmcl_update_lock)
#define CMCL_TRY_LOCK() TryAcquireSRWLockExclusive(&cmcl_update_lock)
#define CMCL_UNLOCK() ReleaseSRWLockExclusive(&cmcl_update_lock)
#else
#include <pthread.h>
#include <unistd.h>
static pthread_mutex_t cmcl_update_lock = PTHREAD_MUTEX_INITIALIZER;
#define CMCL_PID() ((Uint64)getpid())
#define CMCL_LOCK() ((void)pthread_mutex_lock(&cmcl_update_lock))
#define CMCL_TRY_LOCK() (pthread_mutex_trylock(&cmcl_update_lock) == 0)
#define CMCL_UNLOCK() ((void)pthread_mutex_unlock(&cmcl_update_lock))
#endif

/* 在实际库完成装载时发布一次，继承映像的子进程必须先拒绝，再访问 SDL TLS 或锁。 */
static Uint64 cmcl_loaded_pid;
static SDL_AtomicInt cmcl_worker_enabled;
static unsigned cmcl_closing_depth; /* 只由通过角色校验的 owner 使用。 */

static bool CMCL_CurrentProcess(void)
{
    return cmcl_loaded_pid && cmcl_loaded_pid == CMCL_PID();
}

static void CMCL_RefreshGamepads(void)
{
    if (SDL3_GetAtomicInt(&cmcl_worker_enabled) && CMCL_TRY_LOCK()) {
        /* 持锁后复核。另一轮正在更新或 owner 正在退出时本轮跳过，下一轮再读最新快照。 */
        if (SDL3_GetAtomicInt(&cmcl_worker_enabled)) {
            SDL3_UpdateJoysticks();
        }
        CMCL_UNLOCK();
    }
}

static void CMCL_PublishJoystickState(void)
{
    if (!cmcl_closing_depth) {
        SDL3_SetAtomicInt(&cmcl_worker_enabled, SDL3_WasInit(SDL_INIT_JOYSTICK) != 0);
    }
}

static void CMCL_BeginShutdown(void)
{
    if (cmcl_closing_depth++ == 0) {
        SDL3_SetAtomicInt(&cmcl_worker_enabled, 0);
        /* 先封新读，只等先前获准的 UpdateJoysticks 离开。随后销毁时不持本锁。 */
        CMCL_LOCK();
        CMCL_UNLOCK();
    }
}

static void CMCL_EndShutdown(bool partial)
{
    --cmcl_closing_depth;
    if (partial) {
        CMCL_PublishJoystickState();
    }
}
