# 内核与组件的 DLL / LIB 构建形态

## 事实来源

- `CMakeLists.txt:77-80, 249-253, 295-317`（选项、配置生成、公共库列表）
- `config/config.h.in:7-34`（选项 → `LIB_CORE` / `DLL_CORE` / `LIB_SOUI_COM` / `DLL_SOUI_COM`）
- `__cmake/internal_utils.cmake:38-106`（CRT / wchar_t / Unicode / XP / 形态写入 `BUILD_CONF_*`）
- `__cmake/component-options.cmake`、`components/CMakeLists.txt`（组件开关与门控）
- `SOUI/CMakeLists.txt:44-50, 91-103`、`utilities/CMakeLists.txt:23-26`、`components/render-skia/CMakeLists.txt:28-32, 68-70`
- `__cmake/soui4-config.cmake.in:49-70, 80-127`（导入目标与静态依赖）
- `demos/demo/CMakeLists.txt:100-133`（demo 自己的链接策略）

## 两个总开关

| CMake 选项 | 默认 | OFF 时 | ON 时 | 生成的宏 |
| --- | --- | --- | --- | --- |
| `SOUI_ENABLE_CORE_LIB` | OFF | `soui4` / `utilities4` / `swinx` 为 `SHARED` | 三者为 `STATIC` | `DLL_CORE` / `LIB_CORE` |
| `SOUI_ENABLE_COM_LIB` | OFF | 各组件为 `SHARED` | 各组件为 `STATIC` | `DLL_SOUI_COM` / `LIB_SOUI_COM` |

`config/config.h.in` 用 `#cmakedefine` 把选项写进 `config/config.h`，再由其中的 `#ifdef` 定义互斥的形态宏。`__cmake/global.cmake:23-32` 会在 configure 时打印当前形态，先看来确认是否生效。

典型命令：

```bash
# 默认：内核 DLL + 组件 DLL（桌面常用，组件可单独替换）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# 全静态：单文件发布 / wasm / 嵌入式
cmake -S . -B build_static -DCMAKE_BUILD_TYPE=Release \
  -DSOUI_ENABLE_CORE_LIB=ON -DSOUI_ENABLE_COM_LIB=ON

# 混合：静态内核 + DLL 组件（注意 demo 不会 EnableScript）
cmake -S . -B build_mix -DSOUI_ENABLE_CORE_LIB=ON -DSOUI_ENABLE_COM_LIB=OFF
```

## 导出宏怎么配合形态

- 内核：`SOUI/include/soui_exp.h` 在 `DLL_CORE && _WIN32` 时把 `SOUI_EXP` 定义为 `__declspec(dllexport/dllimport)`（取决于 `SOUI_EXPORTS`），否则为空。`SOUI/CMakeLists.txt:1` 给内核目标加 `-DSOUI_EXPORTS`，`utilities/CMakeLists.txt:5` 同理。
- 组件：`utilities/include/sdef.h:38-48` 在 `LIB_SOUI_COM` 下把 `SOUI_COM_API` / `SOUI_COM_C` 定义为空；DLL 形态下 Windows 加 `__declspec(dllexport)` 与 `EXTERN_C`。组件源码统一用 `SOUI_COM_C BOOL SOUI_COM_API SCreateInstance(IObjRef**)` 导出工厂。
- **不要手工在应用工程里定义 `SOUI_EXPORTS` 或 `SOUI_COM_API`**；这些由库目标的定义决定，手工加会破坏 dllimport/dllexport 方向。

## 静态构建的依赖传播

静态归档不会把第三方依赖"吸收"进去，所以构建图用几个缓存变量把依赖传给最终消费者（`__cmake/global.cmake:59-65`）：

- `CORE_LIBS`：`soui4` 及内核侧附加库（静态 + RichEdit 时含 `msftedit`）。
- `COM_LIBS`：实际编进构建图的组件目标。
- `COM_DEP_LIBS`：组件第三方依赖，如 `skia` + GL 库、`lua-54`、`7z`、`zlib_static`、`curl`/`ssl`/`crypto`、`d2d1`/`dwrite`、`Winhttp.lib` 等。
- `SWINX_DEP_LIBS`：swinx 的静态依赖。
- `SOUI_PUBLIC_LIBS`：上述所有集合的并集，用于生成 `soui4-config.cmake` 与 pkg-config。

根 `CMakeLists.txt:305-308` 把它们汇总，`__cmake/soui4-config.cmake.in` 生成 `soui::all` 导入目标。Unix 下 `soui::all` 用 `LINKER:--start-group ... LINKER:--end-group` 包住，解决 `soui4` 与 `swinx` 的循环依赖；MSVC 保持有序列表即可。

应用侧（demo 的做法）：

```cmake
add_dependencies(demo ${COM_LIBS})          # 保证组件先构建，DLL 形态也需要
target_link_libraries(demo soui4 utilities4 ExtendCtrls)
if(SOUI_ENABLE_COM_LIB)
    target_link_libraries(demo ${COM_LIBS} ${COM_DEP_LIBS})  # 静态才真正需要
endif()
```

消费已安装版本时直接 `target_link_libraries(app soui::all)`，由 `soui::all` 统一处理两静态一动态与依赖顺序。

## 形态差异对照

| 关注点 | DLL 形态 | 静态 LIB 形态 |
| --- | --- | --- |
| 组件选择 | `SComMgr2::Create*` 按模块名动态加载；没调用就不加载 | `SCOM_MASK` 编译期裁剪；未置位的 `Create*` 恒 `FALSE` |
| 部署 | 组件库必须与 exe 同目录 / macOS bundle 的 Frameworks | 全部并进可执行文件 |
| 替换组件 | 换 DLL 即可，无需重编主程序 | 必须重编/重链 |
| 依赖库 | 已封装在 DLL 内 | `COM_DEP_LIBS` / `SWINX_DEP_LIBS` 由消费者链接 |
| `SetDllPath` | 有效 | 空实现 |
| 脚本模块 | `DLL_CORE` 时 demo 会 `EnableScript` | 仅 `LIB_CORE && LIB_SOUI_COM` 时 demo 会 `EnableScript` |
| wasm / 移动端 | 不可用（无 `dlopen`） | 必须 |

## WASM 的硬约束

`__cmake/wasm-lib-config.cmake:9-24`：浏览器没有 `dlopen`，组件必须编进同一个 wasm 模块，因此强制

```cmake
set(SOUI_ENABLE_CORE_LIB ON CACHE BOOL ...)
set(SOUI_ENABLE_COM_LIB  ON CACHE BOOL ...)
```

同时 `SOUI_WASM_MINIMAL=ON`，第三方库不进图，组件白名单由 `SOUI_BUILD_*` 在 app 顶层挑选；入口 `SCOM_MASK` 必须同步收窄（见 `component-mask.md`）。Android / OHOS 走 assets / rawfile 资源提供器，不消费 `.rc2` / `resource.h`，但库形态同样由 app 的 CMake 决定。

## 与此相关的其他开关（`internal_utils.cmake`）

- `SOUI_SHARED_CRT`：MSVC 下 `/MD` 还是 `/MT`；跨 DLL 边界传 STL/CRT 对象时必须全链路一致。
- `SOUI_WCHAR_AS_DEFAULT`：关闭时加 `/Zc:wchar_t-`；影响 ABI。
- `SOUI_USE_UNICODE`：Windows 默认 ON（定义 `UNICODE/_UNICODE`），其他平台默认 OFF（`_MBCS`）。
- `SOUI_XP_TOOLSET`：XP 兼容工具集。
- `SOUI_BUILD_RICHEDIT` / `SOUI_EDIT_LITE`：静态内核开启 RichEdit 时 `soui4` 加 `INIT_RICHEDIT` 并链 `msftedit`。
- `SOUI_ENABLE_SVG` / `SOUI_ENABLE_RELOAD` / `SOUI_ENABLE_ACC` / `SOUI_ENABLE_SPY`：能力开关，客户端 `#define` 改变不了已编译库的行为，必须在库侧设置。

这些值在 `config/build.cfg.in` 中生成 `build.cfg`；跨工程消费时按 `consume-installed-soui.md` 对齐。
