#include "../../../utils/cmcl_log.h"

// 策略测试只验证决策，不启动文件系统 writer；日志持久性另由真实 writer 探针验证。
extern "C" void cmclLogWrite(CmclLogLevel, const char*, const char*, ...) {}
extern "C" void cmclLogPrint(CmclLogLevel, unsigned int, const char*, const char*, ...) {}
