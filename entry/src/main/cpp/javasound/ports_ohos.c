/*
 * 普通应用真实 OHAudio 设备 → JavaSound Port 快照。
 * 所有 SDK 数组在本次调用释放；内存仅保留必要的设备字符串副本和已打开 handle。
 * 无系统回调指针、后台线程或本地音量状态。请求失败与空设备列表是不同结果。
 */
#include "ports_ohos.h"
#include <ohaudio/native_audio_routing_manager.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 这些上限限制异常供应者数据的资源使用；超限明确失败，不截断名字或悄悄丢设备。 */
#define CMCL_PORTS_MAX_DEVICES 4096u
#define CMCL_PORTS_MAX_TEXT 65536u
#ifndef CMCL_PORTS_ALLOC
#define CMCL_PORTS_ALLOC calloc
#endif

__attribute__((used, section(".cmcl.ports")))
static const char cmcl_ports_marker[] = "CMCL_PORTS_OHOS_API20_DEVICES_V1";

typedef struct CmclPortHandle {
    uint64_t id;
    CmclPortInfo info;
    struct CmclPortHandle *next;
} CmclPortHandle;

static pthread_mutex_t ports_lock = PTHREAD_MUTEX_INITIALIZER;
static CmclPortInfo *current;
static size_t current_count;
static uint64_t current_generation;
static uint64_t next_token = 1, next_handle = 1;
static CmclPortHandle *handles;
static size_t handle_count;

/* SDK 名称是借用指针，ReleaseDevices 后失效。空名仍用实际 id/type/role 描述，
 * 不凭空补“speaker”等硬件；保留所有非空原文与非 BMP UTF-8。 */
static int copy_text(const char *value, char **copy)
{
    size_t size = 0;
    *copy = NULL;
    if (!value) return CMCL_PORTS_INVALID;
    while (size < CMCL_PORTS_MAX_TEXT && value[size]) ++size;
    if (size == CMCL_PORTS_MAX_TEXT) return CMCL_PORTS_INVALID;
    *copy = (char *)CMCL_PORTS_ALLOC(size + 1, 1);
    if (!*copy) return CMCL_PORTS_NO_MEMORY;
    memcpy(*copy, value, size + 1);
    return CMCL_PORTS_OK;
}

void cmcl_ports_info_free(CmclPortInfo *info)
{
    if (!info) return;
    free(info->name); free(info->address); memset(info, 0, sizeof(*info));
}

static void free_list(CmclPortInfo *list, size_t count)
{
    size_t i;
    for (i = 0; i < count; ++i) cmcl_ports_info_free(&list[i]);
    free(list);
}

static int clone_info(const CmclPortInfo *source, CmclPortInfo *target)
{
    int result;
    memset(target, 0, sizeof(*target));
    target->token = source->token; target->device_id = source->device_id;
    target->role = source->role; target->type = source->type;
    result = copy_text(source->name, &target->name);
    if (result == CMCL_PORTS_OK) result = copy_text(source->address, &target->address);
    if (result != CMCL_PORTS_OK) cmcl_ports_info_free(target);
    return result;
}

/* id+role 决定排序，名称/类型/地址决定身份是否保持；不把同数目的换设备当作缓存命中。 */
static int compare_id(const void *left, const void *right)
{
    const CmclPortInfo *a = left, *b = right;
    if (a->device_id != b->device_id) return a->device_id < b->device_id ? -1 : 1;
    return a->role < b->role ? -1 : a->role > b->role;
}

static int same_device(const CmclPortInfo *a, const CmclPortInfo *b)
{
    return a->device_id == b->device_id && a->role == b->role && a->type == b->type &&
        strcmp(a->name, b->name) == 0 && strcmp(a->address, b->address) == 0;
}

/* mutex 内先构造完整候选，所有 SDK 返回值及描述符都核实后才发布。OOM、坏数组、
 * 重复身份或 ReleaseDevices 失败均保留原缓存并返回错误，绝不发布半份列表。 */
static int refresh_locked(int *native_error)
{
    OH_AudioRoutingManager *manager = NULL;
    OH_AudioDeviceDescriptorArray *array = NULL;
    CmclPortInfo *candidate = NULL;
    size_t count = 0, i, j;
    int result = CMCL_PORTS_OK, changed;
    OH_AudioCommon_Result status;
    *native_error = 0;
    status = OH_AudioManager_GetAudioRoutingManager(&manager);
    if (status != AUDIOCOMMON_RESULT_SUCCESS || !manager) {
        *native_error = (int)status; return CMCL_PORTS_PLATFORM_ERROR;
    }
    status = OH_AudioRoutingManager_GetDevices(manager, AUDIO_DEVICE_FLAG_ALL, &array);
    if (status != AUDIOCOMMON_RESULT_SUCCESS) { *native_error = (int)status; result = CMCL_PORTS_PLATFORM_ERROR; goto done; }
    if (!array || array->size > CMCL_PORTS_MAX_DEVICES || (array->size && !array->descriptors)) {
        result = CMCL_PORTS_INVALID; goto done;
    }
    if (array->size) {
        candidate = CMCL_PORTS_ALLOC(array->size, sizeof(*candidate));
        if (!candidate) { result = CMCL_PORTS_NO_MEMORY; goto done; }
    }
    for (i = 0; i < array->size; ++i) {
        OH_AudioDeviceDescriptor *descriptor = array->descriptors[i];
        OH_AudioDevice_Role role;
        OH_AudioDevice_Type type;
        uint32_t id;
        char *name = NULL, *address = NULL;
        CmclPortInfo *entry;
        char unnamed[96];
        if (!descriptor) { result = CMCL_PORTS_INVALID; goto done; }
#define GET_DEVICE(call) do { status = (call); if (status != AUDIOCOMMON_RESULT_SUCCESS) { \
    *native_error = (int)status; result = CMCL_PORTS_PLATFORM_ERROR; goto done; } } while (0)
        GET_DEVICE(OH_AudioDeviceDescriptor_GetDeviceRole(descriptor, &role));
        GET_DEVICE(OH_AudioDeviceDescriptor_GetDeviceType(descriptor, &type));
        GET_DEVICE(OH_AudioDeviceDescriptor_GetDeviceId(descriptor, &id));
        /* DEFAULT/INVALID 是选择占位符，不是具体硬件端口。其他真实类型保留为未知typed Port。 */
        if (type == AUDIO_DEVICE_TYPE_INVALID || type == AUDIO_DEVICE_TYPE_DEFAULT) continue;
        if (role != AUDIO_DEVICE_ROLE_INPUT && role != AUDIO_DEVICE_ROLE_OUTPUT) { result = CMCL_PORTS_INVALID; goto done; }
        GET_DEVICE(OH_AudioDeviceDescriptor_GetDeviceName(descriptor, &name));
        GET_DEVICE(OH_AudioDeviceDescriptor_GetDeviceAddress(descriptor, &address));
#undef GET_DEVICE
        if (!name || !address) { result = CMCL_PORTS_INVALID; goto done; }
        if (!name[0]) {
            snprintf(unnamed, sizeof(unnamed), "OHAudio device %u (type %d, role %d)", id, (int)type, (int)role);
            name = unnamed;
        }
        entry = &candidate[count++]; entry->device_id = id; entry->type = (int)type; entry->role = (int)role;
        result = copy_text(name, &entry->name);
        if (result == CMCL_PORTS_OK) result = copy_text(address, &entry->address);
        if (result != CMCL_PORTS_OK) goto done;
    }
done:
    if (array) {
        status = OH_AudioRoutingManager_ReleaseDevices(manager, array);
        if (status != AUDIOCOMMON_RESULT_SUCCESS && result == CMCL_PORTS_OK) {
            *native_error = (int)status; result = CMCL_PORTS_PLATFORM_ERROR;
        }
    }
    if (result != CMCL_PORTS_OK) { free_list(candidate, count); return result; }
    if (count > 1) qsort(candidate, count, sizeof(*candidate), compare_id);
    for (i = 1; i < count; ++i) if (compare_id(&candidate[i - 1], &candidate[i]) == 0) {
        free_list(candidate, count); return CMCL_PORTS_INVALID;
    }
    changed = current_generation == 0 || count != current_count;
    /* 两份列表按真实id/role排序，用线性合并保持token，避免设备数增长时二次扫描。 */
    j = 0;
    for (i = 0; i < count; ++i) {
        while (j < current_count && compare_id(&current[j], &candidate[i]) < 0) ++j;
        if (j < current_count && same_device(&candidate[i], &current[j])) candidate[i].token = current[j].token;
        if (!candidate[i].token) {
            /* Java使用有符号jlong；到正数边界明确失败，不能转换为负值或复用旧token。 */
            if (next_token >= INT64_MAX) { free_list(candidate, count); return CMCL_PORTS_INVALID; }
            candidate[i].token = next_token++; changed = 1;
        }
    }
    if (changed && current_generation >= INT64_MAX) { free_list(candidate, count); return CMCL_PORTS_INVALID; }
    if (changed) ++current_generation;
    free_list(current, current_count); current = candidate; current_count = count;
    return CMCL_PORTS_OK;
}

int cmcl_ports_refresh(size_t *count, uint64_t *generation, int *native_error)
{
    int result;
    if (!count || !generation || !native_error) return CMCL_PORTS_INVALID;
    pthread_mutex_lock(&ports_lock); result = refresh_locked(native_error);
    if (result == CMCL_PORTS_OK) { *count = current_count; *generation = current_generation; }
    pthread_mutex_unlock(&ports_lock); return result;
}

uint64_t cmcl_ports_generation(void)
{
    uint64_t generation;
    pthread_mutex_lock(&ports_lock); generation = current_generation; pthread_mutex_unlock(&ports_lock);
    return generation;
}

int cmcl_ports_info_at(size_t index, uint64_t generation, CmclPortInfo *info)
{
    int result;
    if (!info) return CMCL_PORTS_INVALID;
    memset(info, 0, sizeof(*info)); pthread_mutex_lock(&ports_lock);
    result = generation != current_generation || index >= current_count ? CMCL_PORTS_STALE : clone_info(&current[index], info);
    pthread_mutex_unlock(&ports_lock); return result;
}

int cmcl_ports_open(uint64_t token, uint64_t *handle, int *native_error)
{
    int result;
    size_t i;
    CmclPortHandle *entry = NULL;
    if (!token || !handle || !native_error) return CMCL_PORTS_INVALID;
    *handle = 0; pthread_mutex_lock(&ports_lock); result = refresh_locked(native_error);
    if (result != CMCL_PORTS_OK) goto done;
    for (i = 0; i < current_count && current[i].token != token; ++i) { }
    if (i == current_count) { result = CMCL_PORTS_STALE; goto done; }
    if (next_handle >= INT64_MAX || handle_count >= CMCL_PORTS_MAX_DEVICES) { result = CMCL_PORTS_INVALID; goto done; }
    entry = CMCL_PORTS_ALLOC(1, sizeof(*entry));
    if (!entry) { result = CMCL_PORTS_NO_MEMORY; goto done; }
    result = clone_info(&current[i], &entry->info);
    if (result != CMCL_PORTS_OK) { free(entry); goto done; }
    entry->id = next_handle++; entry->next = handles; handles = entry; ++handle_count; *handle = entry->id;
done:
    pthread_mutex_unlock(&ports_lock); return result;
}

int cmcl_ports_close(uint64_t handle)
{
    CmclPortHandle **link, *entry; int found;
    pthread_mutex_lock(&ports_lock); link = &handles;
    while (*link && (*link)->id != handle) link = &(*link)->next;
    entry = *link; found = entry != NULL;
    if (entry) { *link = entry->next; --handle_count; cmcl_ports_info_free(&entry->info); free(entry); }
    pthread_mutex_unlock(&ports_lock);
    return found ? CMCL_PORTS_OK : CMCL_PORTS_STALE;
}

int cmcl_ports_handle_info(uint64_t handle, CmclPortInfo *info)
{
    CmclPortHandle *entry; int result;
    if (!info) return CMCL_PORTS_INVALID;
    memset(info, 0, sizeof(*info)); pthread_mutex_lock(&ports_lock);
    for (entry = handles; entry && entry->id != handle; entry = entry->next) { }
    result = entry ? clone_info(&entry->info, info) : CMCL_PORTS_STALE;
    pthread_mutex_unlock(&ports_lock); return result;
}

int cmcl_ports_check_present(uint64_t handle, int *native_error)
{
    CmclPortHandle *entry; size_t i; int result;
    if (!native_error) return CMCL_PORTS_INVALID;
    pthread_mutex_lock(&ports_lock); result = refresh_locked(native_error);
    if (result != CMCL_PORTS_OK) goto done;
    for (entry = handles; entry && entry->id != handle; entry = entry->next) { }
    if (!entry) { result = CMCL_PORTS_STALE; goto done; }
    for (i = 0; i < current_count && current[i].token != entry->info.token; ++i) { }
    if (i == current_count) result = CMCL_PORTS_STALE;
done:
    pthread_mutex_unlock(&ports_lock); return result;
}

/* 真正模块卸载释放有界缓存和所有剩余句柄；正常调用由Java close同步保护。
 * 不注册应用生命周期回调，不延长系统descriptor寿命。 */
__attribute__((destructor)) static void release_ports_cache(void)
{
    CmclPortHandle *entry;
    pthread_mutex_lock(&ports_lock);
    while ((entry = handles) != NULL) { handles = entry->next; cmcl_ports_info_free(&entry->info); free(entry); }
    free_list(current, current_count); current = NULL; current_count = 0; handle_count = 0; current_generation = 0;
    pthread_mutex_unlock(&ports_lock);
}

#ifdef CMCL_PORTS_TEST
void cmcl_ports_test_reset(void) { release_ports_cache(); }
size_t cmcl_ports_test_handles(void) { size_t n; pthread_mutex_lock(&ports_lock); n=handle_count; pthread_mutex_unlock(&ports_lock); return n; }
uint64_t cmcl_ports_test_handle_sequence(void) { uint64_t n; pthread_mutex_lock(&ports_lock); n=next_handle-1; pthread_mutex_unlock(&ports_lock); return n; }
#endif
