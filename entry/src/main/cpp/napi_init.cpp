#include <napi/native_api.h>
#include <hilog/log.h>
#include <string>

namespace {

constexpr int32_t RUNTIME_NOT_INSTALLED = -1001;

napi_value RuntimeVersion(napi_env env, napi_callback_info info) {
    napi_value result = nullptr;
    napi_create_string_utf8(env, "0.1.0", NAPI_AUTO_LENGTH, &result);
    return result;
}

napi_value Launch(napi_env env, napi_callback_info info) {
    size_t argc = 1;
    napi_value argv[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);

    std::string request;
    if (argc > 0) {
        size_t length = 0;
        napi_get_value_string_utf8(env, argv[0], nullptr, 0, &length);
        request.resize(length + 1);
        size_t copied = 0;
        napi_get_value_string_utf8(env, argv[0], request.data(), request.size(), &copied);
        request.resize(copied);
    }

    OH_LOG_INFO(LOG_APP, "cmc launch request length=%{public}zu", request.size());

    napi_value result = nullptr;
    napi_create_int32(env, RUNTIME_NOT_INSTALLED, &result);
    return result;
}

napi_value Init(napi_env env, napi_value exports) {
    napi_property_descriptor descriptors[] = {
        {"runtimeVersion", nullptr, RuntimeVersion, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"launch", nullptr, Launch, nullptr, nullptr, nullptr, napi_default, nullptr}
    };
    napi_define_properties(env, exports, sizeof(descriptors) / sizeof(descriptors[0]), descriptors);
    return exports;
}

}

static napi_module cmcRuntimeModule = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "cmc_runtime",
    .nm_priv = nullptr,
    .reserved = {0}
};

extern "C" __attribute__((constructor)) void RegisterCmcRuntimeModule(void) {
    napi_module_register(&cmcRuntimeModule);
}