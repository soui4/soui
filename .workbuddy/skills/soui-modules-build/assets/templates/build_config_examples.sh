#!/usr/bin/env bash
# SOUI 内核/组件构建形态示例。按需挑一条执行，不要混用同一个 build 目录。
set -e

# 1) 默认桌面形态：内核 DLL + 组件 DLL，全部组件默认开启。
#    组件可独立替换；入口不需要定义 SCOM_MASK。
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

# 2) 全静态：单文件发布。必须让入口的 SCOM_MASK 与 SOUI_BUILD_* 同步；
#    COM_DEP_LIBS / SWINX_DEP_LIBS 由 soui::all 传给最终消费者。
cmake -S . -B build_static -DCMAKE_BUILD_TYPE=Release \
  -DSOUI_ENABLE_CORE_LIB=ON \
  -DSOUI_ENABLE_COM_LIB=ON
cmake --build build_static --config Release

# 3) 混合形态：静态内核 + DLL 组件。注意 demo 的 EnableScript 门控
#    （DLL_CORE || LIB_CORE+LIB_SOUI_COM）在这个组合下不会启用脚本。
cmake -S . -B build_mix -DCMAKE_BUILD_TYPE=Release \
  -DSOUI_ENABLE_CORE_LIB=ON \
  -DSOUI_ENABLE_COM_LIB=OFF
cmake --build build_mix --config Release

# 4) 裁剪组件：关掉不需要的后端。入口若仍调用对应 Create*，静态下恒 FALSE，
#    DLL 下运行期加载失败。SCOM_MASK 必须同步去位。
cmake -S . -B build_min -DCMAKE_BUILD_TYPE=Release \
  -DSOUI_BUILD_SCRIPT_LUA=OFF \
  -DSOUI_BUILD_WS=OFF \
  -DSOUI_BUILD_RES_7ZIP=OFF \
  -DSOUI_BUILD_RENDER_D2D=OFF
cmake --build build_min --config Release

# 5) 只构建库，不构建 demo/games/tools（做 SDK 发布时用）。
cmake -S . -B build_sdk -DCMAKE_BUILD_TYPE=Release \
  -DSOUI_BUILD_DEMOS=OFF -DSOUI_BUILD_GAMES=OFF -DSOUI_BUILD_TOOLS=OFF
cmake --build build_sdk --config Release
cmake --install build_sdk --config Release --prefix /path/to/soui-install

# 验证当前形态：configure 时 global.cmake 会打印
#   ---Building [soui] with LIB_CORE / DLL_CORE
#   ---Building [soui components] with LIB_SOUI_COM / DLL_SOUI_COM
