# Product identity is independent from optimization/debug information.
set(CMCL_BUILD_PRODUCT "" CACHE STRING "CMCL product identity (required)")
if(NOT CMCL_BUILD_PRODUCT MATCHES "^(default|sideload|store|desktop)$")
    message(FATAL_ERROR "CMCL_BUILD_PRODUCT must name a registered product")
endif()
set(CMCL_DEVELOPER_DIAGNOSTICS OFF)
if(CMCL_BUILD_PRODUCT STREQUAL "default")
    set(CMCL_DEVELOPER_DIAGNOSTICS ON)
endif()
if(MC_OHOS_BUILD_TESTS STREQUAL "AUTO")
    set(_tests OFF)
    if(CMCL_DEVELOPER_DIAGNOSTICS AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(_tests ON)
    endif()
    set(MC_OHOS_BUILD_TESTS ${_tests} CACHE BOOL "Build feasibility test modules" FORCE)
endif()
option(CMCL_INPUT_TRACE "Emit verbose per-event input diagnostics" OFF)
# Vulkan 逐资源 trace 单独显式申请；保持默认关闭，不随 Debug 或开发产品自动开启。
# 新诊断项只追加，保证旧发布记录中的 mask 位含义稳定，当前新项使用位 9（512）。
option(CMCL_VULKAN_WSI_TRACE "Emit Vulkan WSI resource and procedure diagnostics" OFF)
set(_diagnostic_flags MC_OHOS_BUILD_TESTS CMCL_INPUT_TRACE
    CMCL_MG_FRAME_STATS CMCL_MG_FRAME_STATS_GL_SCOPES CMCL_MG_FRAME_STATS_EXHAUSTIVE
    CMCL_MG_UPLOAD_PROBE CMCL_STACK_SAMPLER CMCL_INPUT_GATE0_TELEMETRY CMCL_VULKAN_WSI_TRACE)
set(CMCL_DIAGNOSTICS_MASK 0)
if(CMCL_DEVELOPER_DIAGNOSTICS)
    set(CMCL_DIAGNOSTICS_MASK 1)
endif()
set(_bit 2)
foreach(_flag IN LISTS _diagnostic_flags)
    if(${_flag})
        if(NOT CMCL_DEVELOPER_DIAGNOSTICS)
            message(FATAL_ERROR "${_flag} is default-only; rejected for ${CMCL_BUILD_PRODUCT}/${CMAKE_BUILD_TYPE}")
        endif()
        math(EXPR CMCL_DIAGNOSTICS_MASK "${CMCL_DIAGNOSTICS_MASK} | ${_bit}")
    endif()
    math(EXPR _bit "${_bit} * 2")
endforeach()
set(CMCL_DIAGNOSTICS_MARKER "CMCL_DIAGNOSTICS_V1:product=${CMCL_BUILD_PRODUCT};mask=${CMCL_DIAGNOSTICS_MASK};")
configure_file("${CMAKE_CURRENT_LIST_DIR}/product_diagnostics_config.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/product_diagnostics_config.h" @ONLY)
message(STATUS "${CMCL_DIAGNOSTICS_MARKER}")

set(CMCL_PRODUCT_HILOG_HEADER "${CMAKE_CURRENT_LIST_DIR}/../utils/product_hilog.h")
function(cmcl_apply_diagnostic_policy target)
    # 诊断option与mask只是配置身份，不会自动成为C++宏。消费回调的#if必须由这个
    # 已通过default-only校验的同一开关驱动；按原target私有定义0/1，保持默认关闭、
    # 非default拒绝与公共ABI不变，不能以mask写了ON替代生产正文实际编入。
    target_compile_definitions(${target} PRIVATE CMCL_INPUT_TRACE=$<BOOL:${CMCL_INPUT_TRACE}>)
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/utils/product_diagnostics_identity.cpp")
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_compile_options(${target} PRIVATE
        "-include" "${CMCL_PRODUCT_HILOG_HEADER}")
    if(NOT CMCL_INPUT_TRACE)
        target_compile_definitions(${target} PRIVATE CMCL_INPUT_TRACE_SAMPLE_INTERVAL=0)
    endif()
endfunction()
