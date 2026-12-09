#pragma once

// 组件掩码模板：放在入口 TU 的最前面，#include <commask.h> 之后、
// 任何包含 commgr2.h 的头（含 PCH）之前。
#include <commask.h>

// 位定义见 components/commask.h；桌面 DLL 构建不需要定义 SCOM_MASK，
// 只有 LIB_SOUI_COM（静态组件）才靠它裁剪链接依赖。
#ifndef SCOM_MASK

// 预设 A：桌面最小集（GDI + Stb + 任务循环 + 日志 + 翻译）
#define SOUI_MASK_DESKTOP_MIN \
    (scom_mask_render_gdi | scom_mask_imgdecoder_stb | scom_mask_taskloop | \
     scom_mask_log4z | scom_mask_translator)

// 预设 B：Skia 渲染 + zip 资源 + Lua 脚本
#define SOUI_MASK_DESKTOP_FULL \
    (scom_mask_render_skia | scom_mask_imgdecoder_stb | \
     scom_mask_resprovider_zip | scom_mask_script_lua | \
     scom_mask_log4z | scom_mask_taskloop | scom_mask_translator)

// 预设 C：服务端 / 无 UI（ games/cnchess/server 同款）
#define SOUI_MASK_SERVER (scom_mask_log4z | scom_mask_taskloop)

// 预设 D：wasm / 无 dlopen 平台（与 demos/wasm-demo 一致）
#define SOUI_MASK_WASM_MIN \
    (scom_mask_render_gdi | scom_mask_imgdecoder_stb | scom_mask_taskloop)

#if defined(SOUI_MASK_PRESET_SERVER)
#define SCOM_MASK SOUI_MASK_SERVER
#elif defined(SOUI_MASK_PRESET_WASM)
#define SCOM_MASK SOUI_MASK_WASM_MIN
#elif defined(SOUI_MASK_PRESET_FULL)
#define SCOM_MASK SOUI_MASK_DESKTOP_FULL
#else
#define SCOM_MASK SOUI_MASK_DESKTOP_MIN
#endif

#endif // SCOM_MASK

// 同步检查：CMake 侧必须有对应 SOUI_BUILD_*，否则静态链接仍会缺符号。
// 常见配套命令：
//   -DSOUI_BUILD_SCRIPT_LUA=OFF -DSOUI_BUILD_RES_7ZIP=OFF -DSOUI_BUILD_WS=OFF
