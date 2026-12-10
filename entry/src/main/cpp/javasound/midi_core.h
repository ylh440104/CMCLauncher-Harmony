/* JavaSound平台MIDI控制面。manager管理一个真实OH_MIDIClient及共享device；端口
 * 与Java可见设备分别用不复用的整数身份，既有对象不会因列表重新排序打开另一设备。
 * acquire/release跨整个JNI输入循环持有真实对象，但不持锁跨Java用户Receiver回调。
 */
#ifndef CMCL_MIDI_CORE_H
#define CMCL_MIDI_CORE_H
#include "midi_api.h"
#include "midi_callbacks.h"
#include "midi_stream.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct CmclMidiManager CmclMidiManager;
typedef struct CmclMidiUse CmclMidiUse;
typedef struct {
    int32_t token;
    OH_MIDIDeviceInformation device;
    OH_MIDIPortInformation port;
} CmclMidiEndpoint;
typedef struct {
    int isLong;
    uint32_t packed;
    int64_t microseconds;
    size_t length;
    uint8_t data[4096];
} CmclMidiMessage;
enum {
    CMCL_MIDI_STALE = -12101, CMCL_MIDI_MEMORY = -12102, CMCL_MIDI_CHANGED = -12103,
    CMCL_MIDI_INVALID = -12104, CMCL_MIDI_CLOSED = -12105, CMCL_MIDI_BUSY = -12106,
    CMCL_MIDI_TIMEOUT = -12107, CMCL_MIDI_ABI = -12108
};
/* api/table在manager成功销毁前均由调用方保活。失败Destroy可能已消费SDK句柄，
 * manager会记住该事实；不得重试原指针，返回非0时保留数据和两个映像租约。 */
int cmcl_midi_manager_create(CmclMidiManager** output, const CmclMidiApi* api, const CmclMidiCallbackAbiV1* table);
int cmcl_midi_manager_destroy(CmclMidiManager* manager);
int cmcl_midi_snapshot(CmclMidiManager* manager, int direction, CmclMidiEndpoint** output, size_t* count);
int cmcl_midi_open(CmclMidiManager* manager, int endpointToken, int direction, uint64_t* handle);
int cmcl_midi_close(CmclMidiManager* manager, uint64_t handle);
CmclMidiUse* cmcl_midi_acquire(CmclMidiManager* manager, uint64_t handle, int direction);
void cmcl_midi_release(CmclMidiUse* use);
int cmcl_midi_start(CmclMidiUse* use);
int cmcl_midi_stop(CmclMidiUse* use);
int64_t cmcl_midi_position(CmclMidiUse* use);
int cmcl_midi_send_short(CmclMidiUse* use, uint32_t packed, int64_t microseconds);
int cmcl_midi_send_long(CmclMidiUse* use, const uint8_t* bytes, size_t size, int64_t microseconds);
/* begin/end禁止同一端口出现两个读取者。next返回1消息/0已停/负或平台正错误码，
 * 只在成功情况下填写message。故障状态与“没有输入”不能混为一谈。 */
int cmcl_midi_read_begin(CmclMidiUse* use);
void cmcl_midi_read_end(CmclMidiUse* use);
int cmcl_midi_next(CmclMidiUse* use, CmclMidiMessage* message);
#ifdef __cplusplus
}
#endif
#endif
