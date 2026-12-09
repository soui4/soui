# uiresbuilder 与资源索引

## 工具定位

`uiresbuilder`（源码在 `tools/src/uiresbuilder/`）是 SOUI 4 的离线资源构建器。它**只读** `uires.idx`，产出三份构建产物：

| 产物 | 参数 | 用途 |
| --- | --- | --- |
| `.rc2`（Win32 RC include） | `-r` | 被 `.rc` 脚本 `#include`，把 UI 资源以 RCDATA 编进 exe/dll |
| `resource.h` | `-h` | 定义 `_UIRES`（资源路径）与 `_R`（运行期控件/字符串/颜色常量） |
| `R.js` | `-j`（可选） | ESM `R { id, name, arrName, arrId }`，供鸿蒙/Web/Node 使用 |

**`uires.idx` 必须手工维护**，工具不会从零创建它；`uiresImporter` 只能回写图片等已有类型节点，不碰 `<LAYOUT>` 的逐条登记。新增/改名/删除资源后要自己改 `uires.idx`。

## 命令行

```bash
uiresbuilder -i <uires.idx 路径> [-p uires] [-r <out.rc2>] [-h <resource.h>] [-j <R.js>] [idtable]
```

- `-i`：必填，索引文件路径；根节点必须是 `<resource>`，解析失败退出码 2。
- `-p`：建议指定，拼进 `.rc2` 的资源根目录前缀（如 `uires`、`res/uires`）。
- `-r` / `-h`：桌面端必选。产物顶部标注"请勿手动修改"。
- `-j`：只在需要在 JS/TS 侧按 name/id 访问控件时生成。
- `idtable`：**生产构建务必加上**。启用后只有索引或被扫描的 XML 实际变更时才重写 `resource.h` / `R.js`，保证 ID 增量稳定。

仓库里的真实用法（`demos/demo` 构建前事件）：

```bash
uiresbuilder -p uires -i <dir>/uires/uires.idx -r <dir>/res/soui_res.rc2 -h <dir>/resource.h idtable
```

CMake 侧通常是 `add_custom_command(TARGET xxx PRE_BUILD ...)`，并把 `uires.idx` 列入 `DEPENDS`。Windows/Linux/macOS 三端共用同一份 `.rc2` / `resource.h`，不做平台判断（非 Windows 通过 `__cmake/windres.cmake` 把 COFF 转成 ELF/Mach-O）。Android / 鸿蒙 / iOS 侧**不调用** uiresbuilder，运行期由 `SResProviderAndroidAsset` / `SResProviderOhosRawFile` 直接解析打包进 APK assets / HAP rawfile 的 `uires.idx`，布局按 `"layout:dlg_main"` 字符串逻辑名加载。

## uires.idx 结构

```xml
<?xml version="1.0" encoding="utf-8"?>
<resource>
  <UIDEF>
    <file name="xml_init" path="uidef/init.xml" />
  </UIDEF>
  <values>
    <file name="string" path="values/string.xml" />
    <file name="color"  path="values/color.xml" />
  </values>
  <LAYOUT>
    <file name="dlg_main" path="xml/dlg_main.xml" />
    <file name="page_about" path="xml/page_about.xml" buildId="1" />
  </LAYOUT>
  <SMENU>
    <file name="menu_edit" path="smenu/menu_edit.xml" />
  </SMENU>
</resource>
```

- 每个子节点标签名就是资源类型名，会原样出现在 `UIRES.<类型名>.<资源名>` 上。
- `LAYOUT` / `SMENU` / `SMENUEX` **默认参与**控件 id/name 扫描。
- 其他自定义类型默认只打包不扫描；在 `<file>` 上加 `buildId="1"` 可开启扫描。
- `UIDEF` 特殊：解析子文件里的 `<string>` / `<color>` 生成 `R.string.*` / `R.color.*`。
- `values` / `ICON` / `IMGX` / `CURSOR` / `GIFX` / `FONT` 等只进 `.rc2` 和 `UIRES`。

## 扫描与 ID 分配算法

`ParseLayout`（`residbuilder.cpp`）的规则：

1. **只处理带 `name` 属性的节点**。没有 `name` 的控件不会生成 `R` 常量。
2. 起始 ID `KStartID = 0x00010000`，按扫描顺序递增。
3. 有 `id` 属性时：
   - `id="IDOK"` / `IDCANCEL` / `IDABORT` / `IDRETRY` / `IDIGNORE` / `IDYES` / `IDNO` / `IDCLOSE` / `IDHELP` / `IDTRYAGAIN` / `IDCONTINUE"` → 用对应系统 ID 常量值。
   - `id="401"` → `atoi` 得到 401。
   - 其他字符串（如 `id="btn_ok"`）→ `atoi` 得到 **0**，不是你想要的。要让工具分配 ID 就别写字符串 `id`，只写 `name`。
4. 无 `id` 属性 → 用当前 `nStartId`，然后 `nStartId++`。
5. 同名只登记第一次（`map<wstring,int>` 去重）。

因此 `R.name.btn_ok`（字符串）和 `R.id.btn_ok`（整数）来自同一次扫描，天然一一对应。`R.js` 的 `arrName` / `arrId` 提供有序对，可做 int⇄name 反向查表。

## resource.h 的三层结构

```cpp
struct _UIRES {
    struct _UIDEF { const TCHAR * XML_INIT; } UIDEF;
    struct _LAYOUT { const TCHAR * dlg_main; } LAYOUT;
    struct _values { const TCHAR * string; const TCHAR * color; } values;
    // ...
};

struct _R {
    struct _name { const wchar_t * btn_ok; } name;   // 字符串名
    struct _id   { int btn_ok; } id;                 // 运行期整数值
    struct _color { /* ... */ } color;
    struct _string{ /* ... */ } string;
#ifdef __cplusplus
    struct { enum { btn_ok = 65536, /* ... */ }; } ID; // 编译期常量
#endif
};

#ifdef INIT_R_DATA
struct _UIRES UIRES = { /* ... */ };
struct _R R = { /* ... */ };
#else
extern struct _UIRES UIRES;
extern struct _R R;
#endif
```

- `R.name.*` / `R.id.*` 是**平行数组**，入口靠 `(const LPCWSTR*)&R.name` 与 `(const int*)&R.id` 把两个结构体首地址当数组用，长度取 `sizeof(R.id)/sizeof(int)`。这依赖生成物里成员连续且顺序完全一致——所以新增控件必须重新生成，不能手写。
- `R.ID.*` 是 C++ 专属匿名 enum，值与 `R.id.*` 相同，但属于编译期常量。
- **实例化方式的新旧口径（容易搞反）**：
  - **当前版本**：在入口 `.cpp` 里 `#define INIT_R_DATA` 后再 `#include "resource.h"`，走 `#ifdef INIT_R_DATA` 分支输出全局 `R` / `UIRES` 本体。仓库里 demo、WidgetsGallery、SoTool、wallpaper、dpidemo、fundholdings 的入口全部是这种写法，当前 `residbuilder.cpp` 生成的也是 `#ifdef INIT_R_DATA`。
  - **老版本**：生成头自带 `ROBJ_IN_CPP` 宏（`#define ROBJ_IN_CPP const _R R; const _UIRES UIRES;`），cpp 里直接写 `ROBJ_IN_CPP` 完成实例化。工具源码里还留着 `ROBJ_DEF` 常量，但当前生成头已不再输出它。
  - `demos/uieditor/SouiEditor.cpp:18` 的注释"ROBJ_IN_CPP是resource.h中定义的宏"和工具 README 里的相关段落都是**旧版残留**——该文件下一行实际就是 `#define INIT_R_DATA`。新工程一律用 `INIT_R_DATA`；只有接手明确是老版本生成物的工程才用 `ROBJ_IN_CPP`。
- 生成物可以提交进仓库，但**提交后不要手改**；更推荐忽略并由构建机在 PRE_BUILD 生成。

## 常见错误

- 只加 `id="123"` 忘了 `name` → 工具不扫描，`R` 里没有这个常量。
- 把 `id="btn_ok"` 当字符串名写 → `atoi` 归零，ID 查找和事件全部失效。
- 新增控件后没重新生成 → `sizeof(R.id)` 与运行时 XML 不匹配，`FindChildByID(R.id.xxx)` 静默返回 NULL。
- 不加 `idtable` → 新增一行 XML 导致后续全部 ID 偏移，已发布的跨模块 ID 契约被破坏。
- 手工跨机器拷贝个别 XML 且 mtime 变新 → 触发 ID 重排；CI 上保持稳定的 `idtable` 构建。
- XML 有非 ASCII 字符却不带 UTF-8 BOM → tinyxml 解析失败；按 SOUI 约定保存为 UTF-8 + BOM。
