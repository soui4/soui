# 从零接入多语言 / 新增一门语言

## 场景 A：给现有 SOUI 应用接入多语言

按顺序执行：

1. **确认组件可用**：静态组件构建时 `SCOM_MASK` 含 `scom_mask_translator`，构建配置里 translator 组件参与编译；DLL 组件则确认 translator 模块可加载。
2. **建立源串表**：创建 `uires/values/string.xml`，把界面里写死的文本逐条抽出为 `<key value="英文源串"/>`。按功能分组加注释。
3. **生成命名 ID**：运行 uiresbuilder 重新生成 `resource.h`，确认 `R.string.*`、`R.id.*`、`R.name[]`、`R.id[]` 齐全。不要手改该文件。
4. **语言包**：创建 `uires/lang/lang_cn.xml`（和 `lang_en.xml`），按 `references/language-pack.md` 的结构逐条填 `<source>`/`<translation>`。
5. **入口配置**：`SAppCfg::EnableMultiLang(langResId, TRUE)`（ID 按本项目 `uires.idx` 填，xmusic 是 `lang:lang_cn`、demo 是 `translator:lang_cn`），`cfg.DoConfig(&app)` 后 `app.InitXmlNamedID(...)`。
6. **XML 改造**：每个窗口根节点加 `trCtx="..."`；文本属性改用 `@string/key`。局部需要不同译文的子树单独设 `trCtx`。
7. **代码改造**：`GETSTRING(R.string.key)` 取源串，需要译文时 `TR(src, L"ctx")`；结果用 `S_CW2T` 转 `SStringT`。
8. **切换逻辑**：实现 `OnLanguage(int nID)`（见 `switching-language.md`），提供菜单/按钮触发。
9. **持久化**：读写配置里的语言 ID；首次启动按系统语言探测。
10. **验证**：见本文件末尾。

## 场景 B：已有中英双语，新增第三门语言（如日语）

1. **复制模板**：以 `lang_en.xml` 为模板（源串是英文，条目最全），复制为 `lang_ja.xml`。
2. **改根节点属性**：`name="ja"`；`guid` 沿用同一值（前提是走 `SetLanguage` → `InstallTranslator` 流程）；`font` 改成支持目标语言的字体描述（如 `face:Yu Gothic,size:14,charset:128`）。
3. **逐条翻译 `<translation>`**：`<source>` 不要动，必须与 `string.xml` 的 `value` 逐字一致。占位符（`%s`、`{key}`）和 `\n` 原样保留。
4. **资源索引**：运行 uiresbuilder，`resource.h` 里应出现 `R.lang.lang_ja`。
5. **切换分支**：`OnLanguage` 里加资源选择分支：`nID == R.id.lang_cn ? ... : nID == R.id.lang_en ? ... : _T("lang:lang_ja")`。建议改成表驱动，避免多个 if 嵌套。
6. **菜单项**：`smenu/lang.xml` 加 `<menuItem id="1002" name="lang_ja" text="@string/japanese"/>`；`values/string.xml` 加 `<japanese value="Japanese"/>`；同步所有语言包加这条 source/translation。
7. **系统语言探测**：`DetectSystemLanguage()` 增加目标语言判断（如 `LANG_JAPANESE`），非 Windows 平台用对应 locale API。
8. **验证**：三语言往返切换，检查所有窗口、菜单、tooltip、列表项、toast。

## 表驱动的切换分支（推荐替代多重 if）

当语言多于两种时，用数组映射 ID 与资源名，避免遗漏：

```cpp
struct LangEntry { int id; LPCTSTR resId; };
static const LangEntry kLangs[] = {
    { R.id.lang_cn, _T("lang:lang_cn") },
    { R.id.lang_en, _T("lang:lang_en") },
    { R.id.lang_ja, _T("lang:lang_ja") },
};
LPCTSTR pszRes = NULL;
for (int i = 0; i < ARRAYSIZE(kLangs); ++i) {
    if (nID == kLangs[i].id) { pszRes = kLangs[i].resId; break; }
}
if (!pszRes) return;
```

新增语言时只改一处数组。

## 常见遗漏点

- `string.xml` 加了 key，但某个语言包没加对应 `<source>` → 该语言下显示英文源串，不报错。
- 新语言包文件放进 `lang/` 但没重新生成 `resource.h` → `LoadXmlDocment` 找不到资源，`OnLanguage` 静默返回。
- 菜单项文本写死"日本語"而不是 `@string/japanese` → 菜单不随语言切换。
- `DetectSystemLanguage` 只判断中文，其他一律英文 → 新语言用户首次启动看不到自己的语言。
- 字体 `font` 属性没改 → 目标语言字符显示为方块或乱码。
- 自定义控件缓存的字符串没在 `OnLanguageChanged` 里重翻译 → 切语言后部分文本残留旧语言。

## 验证步骤

1. **静态核对**：写个小脚本或手工比对 `string.xml` 的所有 `value` 是否在每个语言包的 `<source>` 中出现；占位符集合是否一致。
2. **构建**：按 `soui-dev` 的流程构建应用，确认资源索引、命名 ID 无错。
3. **运行验证**（人工或 GUI 自动化）：
   - 默认语言启动，界面文本、tooltip、菜单、toast、列表项均正确。
   - 切到另一语言，所有可见文本立即刷新（包括已打开的对话框、下拉菜单、列表项）。
   - 切回，无残留旧译文。
   - 重启应用，语言选择保持。
   - 改变系统语言后首次启动，探测结果符合预期。
4. **未自动覆盖的风险**：翻译措辞是否自然、字体是否合适、长文本是否溢出布局——这些需要目标语言使用者人工确认。
