# 初始化与运行时语言切换

## 入口初始化（来自 xmusic `src/main.cpp`）

### 1. 组件开关（静态组件构建才需要）

```cpp
#include <commask.h>
#define SCOM_MASK (scom_mask_translator | scom_mask_log4z | scom_mask_taskloop | ...)
#include <commgr2.h>
```

静态组件构建漏掉 `scom_mask_translator` 会导致翻译组件不链接，`GetTranslator()` 返回空；DLL 组件不看掩码，但要保证 translator 模块可被加载。掩码必须在 `SAppCfg.h` / `commgr2.h` 之前定义，细节见 `soui-modules-build/references/component-mask.md`。xmusic 在 `src/stdafx.h` 里统一定义。

### 2. 启用多语言并指定默认语言包

```cpp
cfg.SetRender(Render_Skia)
   .SetImgDecoder(ImgDecoder_Stb)
   .SetLog(TRUE, 2, "XMusic")
   .EnableMultiLang(_T("lang:lang_cn"), TRUE);  // xmusic 的资源 ID
```

`langResId` 是**项目资源索引里的 ID**（xmusic 用 `lang:lang_cn`，demo 用 `translator:lang_cn`），不要跨项目照抄；语言包必须放在 `uires/lang/` 下并被资源索引收录。`cfg.DoConfig(&app)` 内部创建 `ITranslatorMgr`，加载该语言包并完成 `CreateTranslator` + `Load(node, 1)` + `InstallTranslator`。这只是默认语言，运行时仍可切换。资源后端（文件/PE/zip）的选择见 `soui-modules-build/references/resource-backends.md`。

### 3. 注册命名 ID

```cpp
if (!cfg.DoConfig(&app)) return -1;
app.InitXmlNamedID((const LPCWSTR *)&R.name, (const int *)&R.id,
                   sizeof(R.id) / sizeof(int));
```

必须在 `DoConfig` 之后、创建窗口之前，否则 `GETSTRING(R.string.xxx)` 与 `R.id.*` 都拿不到正确值；完整时序见 `soui-layout-ids/references/named-id-init.md`。

## 运行时切换（来自 xmusic `CMainDlg::OnLanguage`）

完整代码：

```cpp
void CMainDlg::OnLanguage(int nID)
{
    ITranslatorMgr* pTransMgr = SApplication::getSingletonPtr()->GetTranslator();
    if (!pTransMgr)
        return;

    m_LangID = nID;
    m_configManager.SetLanguageID(nID);
    bool bCnLang = (nID == R.id.lang_cn);

    SXmlDoc xmlDoc;
    SStringT langRes = bCnLang ? _T("lang:lang_cn") : _T("lang:lang_en");

    if (SApplication::getSingletonPtr()->LoadXmlDocment(xmlDoc, langRes))
    {
        SAutoRefPtr<ITranslator> lang;
        pTransMgr->CreateTranslator(&lang);
        SXmlNode xmlLang = xmlDoc.root().child(L"language");
        lang->Load(&xmlLang, 1);              // 1 = LD_XML
        wchar_t szName[64];
        lang->GetName(szName);
        SStringW strName(szName);
        pTransMgr->SetLanguage(strName);      // 必须在 InstallTranslator 之前
        pTransMgr->InstallTranslator(lang);

        SHostMgr::getSingletonPtr()->DispatchMessage(UM_SETLANGUAGE);  // 刷新已有控件

        SStringW strFontInfo;
        lang->getFontInfo(&strFontInfo);
        if (!strFontInfo.IsEmpty())
            GETUIDEF->SetDefFontInfo(strFontInfo);

        OnLanguageChanged();  // 业务侧补充刷新
    }
}
```

### 步骤拆解与理由

| 步骤 | 作用 | 漏掉的后果 |
|---|---|---|
| `GetTranslator()` | 拿到翻译管理器 | 空指针，无法切换 |
| `LoadXmlDocment(xmlDoc, langRes)` | 从资源加载语言包 XML | 静默不切换（if 分支不进） |
| `CreateTranslator(&lang)` | 创建翻译器对象，`SAutoRefPtr` 自动管理引用 | — |
| `lang->Load(&xmlLang, 1)` | 解析 `<language>` 节点，`1` 是 `LD_XML` | 翻译表为空 |
| `GetName` + `SetLanguage(name)` | 语言名变化时清空旧模块 | 顺序反了或名字不换，旧译文残留或新模块装不上 |
| `InstallTranslator(lang)` | 注册到管理器，`AddRef` | 查不到新译文 |
| `DispatchMessage(UM_SETLANGUAGE)` | 通知所有窗口重翻译文本与 tip | 新语言已装，但界面还是旧语言 |
| `getFontInfo` + `SetDefFontInfo` | 应用语言包里的字体（中文字体/字符集） | 中文乱码或字号不对 |
| `OnLanguageChanged()` | 业务侧自定义刷新（自绘文本、非 STrText 缓存） | 部分文本不更新 |

## SetLanguage 与 InstallTranslator 的顺序（重要）

`STranslatorMgr::InstallTranslator` 的逻辑：

```cpp
if (m_szLangName[0] == 0)
    pTranslator->GetName(m_szLangName);
if (!pTranslator->NameEqual(m_szLangName))
    return FALSE;                       // 语言名不匹配 → 拒绝安装
// 再检查 GUID 是否与已装模块冲突
```

`STranslatorMgr::SetLanguage` 的逻辑：

```cpp
if (_wcsicmp(m_szLangName, strLang) != 0) {
    // 语言名变了：释放所有已装翻译器，清空列表
}
wcscpy_s(m_szLangName, ..., strLang);
```

所以：**先 `SetLanguage` 改语言名并清理旧模块，再 `InstallTranslator` 装新模块**。反过来会：
- 名字相同 → 旧模块仍在，新模块因 GUID 冲突被拒绝；
- 名字不同但没清 → 两个模块同时在链上，先查到的旧译文覆盖新译文。

## 首次启动的语言选择

xmusic `ConfigManager` 的做法：

```cpp
int CConfigManager::DetectSystemLanguage()
{
    LANGID langID = GetUserDefaultUILanguage();
    WORD primaryLangID = PRIMARYLANGID(langID);
    if (primaryLangID == LANG_CHINESE)
        return R.id.lang_cn;
    return R.id.lang_en;
}
```

- 配置里没有语言记录时，用系统 UI 语言探测。
- `GetLanguageID()` / `SetLanguageID(int)` 存到配置文件（`xmusic.cfg`）。
- 主窗口 `OnInitDialog` 里：`LoadSettings(); OnLanguage(m_configManager.GetLanguageID());` —— 先读配置再切语言，保证界面首次显示就是正确语言。

跨平台注意：`GetUserDefaultUILanguage` 是 Windows API。非 Windows 平台用各平台的 locale API（如 `std::locale("")`、`NSLocale`），不要直接照抄。

## 语言切换菜单

xmusic 用 `smenu/lang.xml`：

```xml
<menuRoot ...>
  <menuItem id="1000" name="lang_cn" text="@string/chinese"/>
  <menuItem id="1001" name="lang_en" text="@string/english"/>
</menuRoot>
```

- 菜单项文本用 `@string/`，随语言切换自动翻译。
- ID 用 `R.id.lang_cn` / `R.id.lang_en` 或固定数值，点击后调用 `OnLanguage(id)`。

## 检查清单

- [ ] 静态组件构建时 `SCOM_MASK` 含 `scom_mask_translator`；DLL 组件确认 translator 模块可加载
- [ ] `EnableMultiLang` 指定默认语言包，`DoConfig` 成功
- [ ] `InitXmlNamedID` 在 `DoConfig` 之后
- [ ] 切换函数按 Load → Create → Load(XML) → GetName → SetLanguage → InstallTranslator → DispatchMessage → Font → 业务刷新 的顺序
- [ ] `SetLanguage` 在 `InstallTranslator` 之前
- [ ] 有 `DispatchMessage(UM_SETLANGUAGE)`
- [ ] 语言选择持久化，首次启动按系统语言或默认值
- [ ] 菜单/按钮触发切换时传入的语言 ID 与资源分支一致
