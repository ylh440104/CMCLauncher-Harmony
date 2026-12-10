#ifndef CMCL_HOST_TEST_HILOG_LOG_H
#define CMCL_HOST_TEST_HILOG_LOG_H

#include <utility>

namespace cmcl_hilog_stub {
template <typename... Args>
inline void Log(Args&&...) {}
}  // namespace cmcl_hilog_stub

#define LOG_APP 0
#define OH_LOG_INFO(...) ::cmcl_hilog_stub::Log(__VA_ARGS__)
#define OH_LOG_WARN(...) ::cmcl_hilog_stub::Log(__VA_ARGS__)
#define OH_LOG_ERROR(...) ::cmcl_hilog_stub::Log(__VA_ARGS__)
#define OH_LOG_DEBUG(...) ::cmcl_hilog_stub::Log(__VA_ARGS__)

#endif
