/** 实际DSO与dlmopen负例，证明客户端发现的是宿主已发布owner而不是自己的静态副本。 */
#include "../audio_runtime.h"
#include "../../tests/host/test_check.h"
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
#include <link.h>
int main(int argc, char **argv) {
    CMCL_TEST_CHECK(argc == 3);
    auto *host = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    CMCL_TEST_CHECK(host);
    auto early = reinterpret_cast<int (*)()>(dlsym(host, "cmclAudioHostPublishEarlyV1"));
    auto begin = reinterpret_cast<int (*)(uint64_t, CmclAudioRecordPermissionV1, void *, int)>(
        dlsym(host, "cmclAudioHostBeginV1"));
    auto getter = reinterpret_cast<const CmclAudioApiV1 *(*)()>(dlsym(host, "cmclAudioHostGetV1"));
    auto end = reinterpret_cast<int (*)(uint64_t)>(dlsym(host, "cmclAudioHostEndV1"));
    CMCL_TEST_CHECK(early && begin && getter && end);
    CMCL_TEST_CHECK(early() == 0 && getter() == nullptr);
    const char *discovery = getenv(CMCL_AUDIO_HOST_ENV);
    CMCL_TEST_CHECK(discovery);
    void *clients[2]{dlopen(argv[2], RTLD_NOW | RTLD_LOCAL),
                     dlmopen(LM_ID_NEWLM, argv[2], RTLD_NOW | RTLD_LOCAL)};
    for (auto *client : clients) {
        CMCL_TEST_CHECK(client);
        auto install = reinterpret_cast<void (*)(const char *)>(dlsym(client, "testInstallAudioDiscovery"));
        auto resolve = reinterpret_cast<const CmclAudioApiV1 *(*)()>(dlsym(client, "testResolveAudio"));
        CMCL_TEST_CHECK(install && resolve);
        install(discovery);
        CMCL_TEST_CHECK(resolve() == nullptr);
    }
    CMCL_TEST_CHECK(begin(789, nullptr, nullptr, 1) == 0);
    const auto *actual = getter();
    CMCL_TEST_CHECK(actual && actual->session == 789);
    for (auto *client : clients) {
        auto resolve = reinterpret_cast<const CmclAudioApiV1 *(*)()>(dlsym(client, "testResolveAudio"));
        CMCL_TEST_CHECK(resolve() == actual);
    }
    CMCL_TEST_CHECK(end(789) == 0);
    for (auto *client : clients) {
        auto resolve = reinterpret_cast<const CmclAudioApiV1 *(*)()>(dlsym(client, "testResolveAudio"));
        CMCL_TEST_CHECK(resolve() == nullptr);
        dlclose(client);
    }
    CMCL_TEST_CHECK(begin(790, nullptr, nullptr, 1) == CMCL_AUDIO_INVALID);
    std::puts("PASS actual DSO host/client: early discovery, inactive/active/revoked, separate namespace "
              "same owner, no JVM reuse");
    // Runtime按生产生命周期存活至进程结束，不能在它的worker运行时dlclose代码。
}
