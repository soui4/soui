---
name: soui-i18n
description: 为 SOUI 4 应用添加、修改或审查多语言翻译（国际化/本地化）时使用。包括 string.xml 源串表与 lang/lang_*.xml 译文表、@string/ 引用与 GETSTRING、trCtx 翻译上下文、运行时切换语言与 UM_SETLANGUAGE 刷新、字体切换、新增语言包、动态文本与占位符。当用户提到多语言、国际化、i18n、翻译、中英文切换、语言包、@string 引用、GETSTRING、TR()、trCtx 时使用。生成的翻译代码遵循 xmusic 项目的实证范式。
agent_created: true
---

# SOUI 应用多语言翻译

为基于 SOUI 4 的应用生成准确的多语言代码。范式来自 xmusic 项目实证（`src/uires/values/string.xml`、`src/uires/lang/lang_*.xml`、`src/MainDlg.cpp` 的 `OnLanguage`、`src/ConfigManager.cpp`、`src/main.cpp`），并与 SOUI 框架源码（`components/translator/translator.cpp`、`SOUI/src/core/Swnd.cpp`）核对。

## 与相邻 Skill 的边界

- 本 Skill 只管**多语言/翻译**：字符串资源、译文表、语言切换、上下文、字体、动态文本本地化。
- 通用界面生成（控件、窗口、事件、布局、资源加载、异步任务）用 `soui-app-dev`；框架本身维护、swinx、门禁、构建用 `soui-dev`。
- 一个任务若同时涉及界面与翻译，先按 `soui-app-dev` 生成界面骨架，再用本 Skill 处理其中的文本。

## 生成/修改前必须确认的四件事

1. **C++ 标准跟随用户项目**。本 Skill 不强制 C++03（那是框架维护期的要求），按用户项目的构建配置与既有风格生成。SOUI 自身的 API 形态（`STDMETHOD_`、`SCONST`、`BOOL`、`SAutoRefPtr`）保持原样。
2. **翻译是"源串 → 译文"，不是"键 → 译文"**。译文表用 `<source>`（英文源串文本）匹配，不是用 `key`。改 `string.xml` 的 `value` 等于改了匹配键，必须同步改所有语言包的 `<source>`，否则翻译静默失效、界面回退显示英文源串。
3. **每个设置文本的地方都要确定上下文**。XML 根窗口的 `trCtx`、代码里 `TR(str, ctx)` 的第二参数、译文表 `<context name="...">` 三者共同决定用哪条译文。上下文查不到会回退到无名 context，再查不到才回退源串。
4. **跨线程字符串用 `std::string`**。这不是本 Skill 特有规则但翻译场景常踩：`SStringA/W/T` 的引用计数非原子、写时复制非线程同步，跨线程边界一律 `std::string`，边界处才转 `SString`。详见 `soui-app-dev/references/async-tasks.md`。

## 场景路由

| 任务 | 先读 | 可复用模板 |
|---|---|---|
| 新增/整理 `values/string.xml` 源串、`R.string.*` 引用 | `references/string-table.md` | `assets/templates/string.xml` |
| 新增/修改语言包 `lang/lang_*.xml`、context、`source`/`translation` | `references/language-pack.md` | `assets/templates/lang_template.xml` |
| XML 布局里用 `@string/`、设置 `trCtx`、控件文本自动刷新 | `references/xml-and-context.md` | `assets/templates/window_with_i18n.xml` |
| 代码里取文本（`GETSTRING`）、带上下文翻译（`TR`）、动态文本与占位符 | `references/code-and-dynamic-text.md` | — |
| 初始化多语言、运行时切换语言、持久化语言选择、切换字体 | `references/switching-language.md` | `assets/templates/language_switch.h` / `.cpp` |
| 从零接入多语言、新增一门语言、检查遗漏 | `references/add-language-checklist.md` | 上面全部 |
| 翻译"明明写了却没生效"的排查 | `references/pitfalls.md` | — |

一次任务常跨多个场景（例如"给新窗口加中英双语"要读 string-table + language-pack + xml-and-context + code-and-dynamic-text）。按依赖顺序读，不必一次全读。

## SOUI 多语言链路（先建立整体认识）

```
values/string.xml   <key value="英文源串"/>          ← 源串，界面上写的 @string/key 指向它
        │ uiresbuilder 生成
        ▼
R.string.key / R.name[] / R.id[]                     ← InitXmlNamedID 注册
        │
        ├── XML: text="@string/key" → STrText::TranslateText() → SWindow::tr(src)
        │                                                  ↓
        └── 代码: GETSTRING(R.string.key) → 源串 → TR(src, ctx) ─┤
                                                                 ↓
lang/lang_xx.xml  <context name=ctx><message><source>源串</source><translation>译文</translation>
                                                                 ↓
                                    ITranslatorMgr → STranslator::tr(ctx, src)
                                                                 ↓
            切换语言: DispatchMessage(UM_SETLANGUAGE) → 各窗口 OnSetLanguage() → 自动重翻译 + 重布局
```

## 高频硬规则（不要违反）

### 译文表

- `<source>` 写 `string.xml` 里的**英文 `value` 原文**，一字不差（含大小写、标点、空格、`\n`、`%s`）。不是写 `key`。
- 译文里的占位符（`%s`、`%d`、`{artist}`）和换行 `\n` 必须原样保留；占位符顺序可按目标语言语序调整，但数量与名称不能变。
- 同名源串在不同窗口含义不同时，放进不同 `<context name="...">`，不要让一个 source 承担两种译文。
- 查表是精确匹配（`bsearch` + `StringCmp`），没有模糊匹配、没有复数规则。源串改一个空格就查不到。

### 上下文

- 每个窗口 XML 根节点设置 `trCtx="窗口名"`（如 `trCtx="dlg_main"`），与译文表的 `<context name="dlg_main">` 对应。
- 列表项、菜单、弹出层若要独立上下文，在对应节点单独设 `trCtx`（xmusic 的 listview 用 `trCtx="playlist"`、eq 区用 `trCtx="eq"`）。
- 代码里运行时拼出的文本（菜单项、tip、toast）用 `TR(源串, L"context")` 显式指定；context 要与译文表一致，不写就走空 context。
- 同一个 `source` 若既想在窗口里翻译、又想在代码里翻译，要么两处用同一 context，要么在译文表里都放一份。

### 语言切换

- 入口 `SAppCfg::EnableMultiLang(langResId, TRUE)` 指定默认语言包；`langResId` 是**项目资源索引里的 ID**（xmusic 用 `lang:lang_cn`，demo 用 `translator:lang_cn`），不要跨项目照抄。**静态组件构建**时 `SCOM_MASK` 必须包含 `scom_mask_translator`，否则翻译组件不链接；DLL 组件不看掩码，但要保证 translator 模块可被加载。
- 注册命名 ID：`app.InitXmlNamedID((const LPCWSTR*)&R.name, (const int*)&R.id, sizeof(R.id)/sizeof(int))`，必须放在 `cfg.DoConfig(&app)` 之后。
- 运行时切换的正确顺序：`CreateTranslator` → `LoadXmlDocment` → `lang->Load(&xmlLang, 1)` → `GetName` → `SetLanguage(名称)` → `InstallTranslator` → `SHostMgr::DispatchMessage(UM_SETLANGUAGE)` → 字体 → 业务侧 `OnLanguageChanged()`。
- `SetLanguage` 必须在 `InstallTranslator` 之前：语言名相同则保留已装模块，不同则清空旧模块；顺序反了会装不上（GUID 冲突）或留下旧译文。
- `DispatchMessage(UM_SETLANGUAGE)` 不能漏。漏了新语言包虽已安装，但已经创建的控件文本不会更新。
- 切换后若语言包带 `font` 属性，要 `getFontInfo` + `GETUIDEF->SetDefFontInfo(strFontInfo)`，否则中文字号/字符集不对。

### 交付自检

- [ ] 新增的每条源串都在**所有**语言包里有对应 `<source>`/`<translation>`；缺少的列出并说明。
- [ ] 源串文本与 `string.xml` 的 `value` 逐字一致（含标点、`\n`、占位符）。
- [ ] `%s`/`%d`/`{key}` 占位符数量、名称、顺序在译文中正确。
- [ ] 每个新 XML 根窗口有 `trCtx`；代码里的 `TR` 第二个参数与译文表 context 对得上。
- [ ] 入口已 `EnableMultiLang`（资源 ID 按项目填）；静态组件构建含 `scom_mask_translator`，`InitXmlNamedID` 在 `DoConfig` 之后（顺序正确）。
- [ ] 切换语言的完整链路齐全，包括 `UM_SETLANGUAGE` 分发和字体更新。
- [ ] 语言选择已持久化（xmusic 用 `ConfigManager::GetLanguageID/SetLanguageID`），首次启动按系统语言探测。
- [ ] 新增/修改的 XML 与源码为 UTF-8 + BOM；`string.xml` / `lang_*.xml` 的 XML 声明是 `encoding="utf-8"`。
- [ ] 若改了 `string.xml` 或资源文件，`resource.h` 已由 uiresbuilder 重新生成（该文件头部有"由uiresbuilder生成，请不要手动修改"）。

## 验证边界

本 Skill 生成的是资源文件与代码骨架，结构、BOM、源串/译文配对可静态核对；**实际翻译显示、字体、切换时机需要运行应用人工验证**。生成后按 `soui-dev` 的流程构建，并至少验证：默认语言启动显示正确 → 切到另一语言全部文本刷新 → 重启后语言选择保持。
