# 模块配置与 DLL/LIB 构建的常见故障

## 1. 静态构建链接报未解析的 `SCreateInstance`

现象：链接期报 `RENDER_SKIA::SCreateInstance` / `TRANSLATOR::SCreateInstance` 等符号未定义。

原因与排查：

- `SCOM_MASK` 在 `commgr2.h` 之后才定义（或被 PCH 提前包含），默认全掩码把所有组件都引用了。
- CMake 侧 `SOUI_BUILD_*=OFF` 关掉了对应组件，但入口的 `SCOM_MASK` 仍置位。
- 静态构建漏链 `COM_DEP_LIBS`：组件本身进了，但它的第三方依赖（skia / lua-54 / 7z 等）没进。

修复：在包含 `SAppCfg.h` 之前 `#include <commask.h>` + `#define SCOM_MASK ...`；让掩码与 `SOUI_BUILD_*` 一一对应；消费端用 `soui::all`。

## 2. DLL 形态运行期加载失败，`DoConfig` 返回 FALSE

`com-loader.hpp` 按平台扩展名加载模块；失败时 `SComMgr2::Create*` 返回 `FALSE`，`SAppCfg::DoConfig` 记日志并返回 `FALSE`。

排查顺序：

1. 组件 DLL 是否在 exe 同目录 / macOS bundle 的 Frameworks 里。
2. 模块名是否正确：MSVC Windows 是 `render-skia`，其他平台是 `librender-skia`；不要写死文件名。
3. 是否用了 `SetDllPath(dir)` 指向自定义目录（静态构建里这个方法是空实现）。
4. 组件是否真的被 CMake 编出来（`SOUI_BUILD_*` 与第三方目标门控）。
5. 目标平台的后端是否可用：`Render_D2d` / `ImgDecoder_WIC` / `ImgDecoder_Gdip` 仅 Windows。

## 3. 组件编译了却没有任何功能

- **Lua**：先查 `demos/demo` 的 `EnableScript` 门控 `#if defined(DLL_CORE) || (defined(LIB_CORE) && defined(LIB_SOUI_COM))`；静态内核 + DLL 组件这个组合不会调用它。再查 `commgr2.h` 是否含已修复的 `CreateScrpit_Lua` 守卫（历史上错误地要求 `DLL_SOUI_COM`，静态 COM 下恒 FALSE 且无日志）。最后才查 Lua 绑定层。
- **日志**：`SetLog` 需要 `scom_mask_log4z` / `SOUI_BUILD_LOG4Z`。
- **翻译**：`EnableMultiLang` 需要 `scom_mask_translator` / `SOUI_BUILD_TRANSLATOR`；它只安装默认语言，运行时切换见 `soui-i18n`。
- **zip/7z 资源**：需要 `scom_mask_resprovider_zip` / `7z` 与对应 `SOUI_BUILD_*`；否则 `SResLoader` 加载失败。

## 4. API 名字照抄旧 demo 导致编译失败

`demos/demo/demo.cpp:155-157` 的 zip/7z 分支写的是 `SetAppResZipFile` / `SetAppRes7ZipFile`，而当前 `SAppCfg.h` 提供的是 `SetAppResZip` / `SetAppRes7z`。因为 `RES_TYPE` 默认是 `RESTYPE_FILE`（Debug）或 `RESTYPE_PE`（Release），这两行实际上不会进入编译。**生成代码时以 `SAppCfg.h` 的公开方法名为准**，不要照抄这两个旧名。

## 5. `ROBJ_IN_CPP` 与 `INIT_R_DATA` 搞反

当前 `residbuilder.cpp` 生成的是 `#ifdef INIT_R_DATA` 分支；`ROBJ_IN_CPP` 属于早期生成头（工具源码还残留 `ROBJ_DEF` 常量但不再输出）。入口 TU 写 `#define INIT_R_DATA` 再 include `resource.h`，其余 TU 只 include。`demos/uieditor/SouiEditor.cpp:18` 的注释和工具 README 的旧段落都曾误导过，已修正；详见 `soui-layout-ids` Skill。

## 6. 静态全链接的顺序与循环依赖

Unix 下全静态 SOUI 的 `soui4` 与 `swinx` 互相引用，手写 `target_link_libraries` 时按列表顺序解析会报未解析符号。`soui::all` 用 `LINKER:--start-group` / `--end-group` 包住解决；不要自己按"依赖在后"的经验排序。MSVC 链接器按构建时确定的顺序即可。

## 7. ABI 不一致的隐性故障

`SOUI_SHARED_CRT` / `SOUI_WCHAR_AS_DEFAULT` / `SOUI_USE_UNICODE` / `SOUI_XP_TOOLSET` 必须与库的构建一致。外部工程用 `find_package(soui4)` 后应读 `include/config/build.cfg` 并调用 `config_compiler_and_linker()`（`wizard/CmakeApp/CMakeLists.txt:71-77`）。典型症状：字符串乱码、跨模块分配/释放崩溃、`TCHAR` 宽度不匹配导致的资源路径找不到。

## 8. 资源后端叠加与时序

- `SetSysRes*` / `SetAppRes*` 多次调用是覆盖，不会叠加。
- `DoConfig` 之前资源提供器尚未就绪；`InitXmlNamedID`、`SetMessageBoxTemplateResId` 必须在其后。
- `ENABLE_BUILD_RESOURCE` 由 `target_compile_resources()` 定义；应用自己 `#define` 不会把资源编进 PE。
- 非 Windows 下解码器模块名带 `lib` 前缀，`SAppCfg::DoConfig` 已经自动处理；自己写 `SComMgr2::CreateImgDecoder("imgdecoder-stb")` 时 DLL 分支也能回退到 `libimgdecoder-stb.dll`，但不要依赖这个回退做跨平台。

## 9. 客户端 define 改变不了库行为

`SOUI_ENABLE_RELOAD`、`SOUI_EDIT_LITE`、`SOUI_ENABLE_SVG`、`SOUI_ENABLE_ACC`、`SOUI_ENABLE_SPY`、`SOUI_BUILD_RICHEDIT` 都是**库侧**开关（根 `CMakeLists.txt` 的 `add_definitions` / `option`）。应用工程自己 `#define SOUI_ENABLE_RELOAD` 不会让已编译的库获得 F5 热重载能力。需要这些能力时重新配置并构建 SOUI 库。
