#pragma once
#include <stddef.h>
#include <stdint.h>

// Process-local, immutable ABI. UI objects never cross this boundary.
#define CMCL_DESKTOP_HOST_MAGIC 0x414d434c44455331ULL
#define CMCL_DESKTOP_MAX_DISPLAYS 16
enum CmclDesktopCommandKind {
    CMCL_DESKTOP_RESIZE = 1, CMCL_DESKTOP_MOVE, CMCL_DESKTOP_FULLSCREEN,
    CMCL_DESKTOP_MINIMIZE, CMCL_DESKTOP_RESTORE, CMCL_DESKTOP_MAXIMIZE,
    CMCL_DESKTOP_SHOW, CMCL_DESKTOP_HIDE, CMCL_DESKTOP_TITLE,
    CMCL_DESKTOP_LIMITS, CMCL_DESKTOP_DECORATED, CMCL_DESKTOP_RESIZABLE, CMCL_DESKTOP_ASPECT,
    CMCL_DESKTOP_CLIPBOARD_PERMISSION
};
typedef struct CmclDesktopGamepad {
    uint64_t generation, events;
    int32_t connected;
    char id[128], name[128];
    float axes[6];
    unsigned char buttons[18], hats[1];
} CmclDesktopGamepad;
typedef struct CmclDesktopDisplay {
    int64_t id;
    int32_t x, y, width, height, workX, workY, workWidth, workHeight;
    float scale, refreshRate, widthMM, heightMM;
    char name[128];
} CmclDesktopDisplay;
typedef struct CmclDesktopSnapshot {
    uint64_t generation, accepted, completed, failed;
    int32_t active, windowId, status, decorated, resizable, lastError, closeRequested;
    int64_t displayId;
    int32_t x, y, width, height, displayCount;
    int32_t frameLeft, frameTop, frameRight, frameBottom;
    CmclDesktopDisplay displays[CMCL_DESKTOP_MAX_DISPLAYS];
} CmclDesktopSnapshot;
typedef struct CmclDesktopHostV1 {
    uint64_t magic;
    uint32_t size, pid;
    uint64_t (*submit)(int32_t, int32_t, int32_t, int32_t, int32_t, const char*);
    void (*snapshot)(CmclDesktopSnapshot*);
    void (*requestClose)(int32_t);
    int32_t (*clipboardRead)(char*, size_t);
    int32_t (*clipboardWrite)(const char*);
    int32_t (*gamepadRead)(int32_t, CmclDesktopGamepad*);
    uint64_t (*eventEpoch)();
    int32_t (*waitEvents)(uint64_t, int64_t);
    void (*wakeEvents)();
    int32_t (*takeDrop)(char*, size_t);
} CmclDesktopHostV1;

// Returns null on a mobile host or before desktop activation. A resolved API
// remains pinned for the process lifetime, even after its Window detaches.
#ifdef __cplusplus
extern "C"
#endif
#if defined(__GNUC__)
__attribute__((visibility("default")))
#endif
const CmclDesktopHostV1* cmclDesktopHostResolve();
