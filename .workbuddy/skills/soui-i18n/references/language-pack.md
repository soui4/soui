# 语言包 `lang/lang_*.xml`

## 作用

语言包是 SOUI 翻译器的输入：`ITranslator::Load(xmlNode, 1 /*LD_XML*/)` 解析它，得到"上下文 + 源串 → 译文"的查找表。xmusic 的实现：`src/uires/lang/lang_cn.xml`（798 行）、`lang_en.xml`（653 行）。

## 文件格式（来自 xmusic 实证）

```xml
<?xml version="1.0" encoding="utf-8"?>
<language name="ch" guid="{A1B2C3D4-E5F6-7890-ABCD-EF1234567890}" font="face:Microsoft YaHei,size:14,charset:134">
    <context>
        <!-- 无名 context：全局翻译 -->
        <message>
            <source>cut</source>
            <translation>剪切</translation>
        </message>
        <message>
            <source>Search music, artist, album...</source>
            <translation>搜索音乐、歌手、专辑...</translation>
        </message>
    </context>
    <context name="tip">
        <message>
            <source>Failed to delete file</source>
            <translation>删除文件失败</translation>
        </message>
    </context>
    <context name="dlg_main">
        <message>
            <source>Playlist saved to:\n%s</source>
            <translation>播放列表已保存到：\n%s</translation>
        </message>
    </context>
</language>
```

## 根节点属性

| 属性 | 作用 | 实证 |
|---|---|---|
| `name` | 语言名，`GetName()` 返回；`SetLanguage()` 用它判断是否清空旧模块 | xmusic 用 `ch` / `en` |
| `guid` | 语言模块 GUID，`InstallTranslator` 用它去重 | xmusic 两包共用同一 GUID：`{A1B2C3D4-E5F6-7890-ABCD-EF1234567890}` |
| `font` | 字体描述，切换后由 `getFontInfo()` 取出，经 `GETUIDEF->SetDefFontInfo()` 生效 | `face:Microsoft YaHei,size:14,charset:134` |

**GUID 的解释**：`STranslatorMgr::InstallTranslator` 会拒绝 GUID 相同的已装模块，但 `SetLanguage` 在语言名变化时先清空列表，所以 xmusic 两包共用 GUID 可以正常工作。新增语言时沿用同一 GUID 是安全的（前提是切换时严格按 `SetLanguage` → `InstallTranslator` 顺序）；若要同一语言同时装多个模块（例如基础包 + 插件包），才需要不同 GUID。

## context 机制（核心）

翻译器 `STranslator::tr` 的查找顺序（`components/translator/translator.cpp`）：

1. 用 `strCtx` 在 `<context name="...">` 数组里二分查找；找到后再在该 context 的 `<message>` 里按 `<source>` 二分查找。
2. 若指定 context 没找到，且 `strCtx` 非空，**递归回退到空 context**（`<context>` 无 `name` 属性）再查一次。
3. 都找不到返回 0，`SApplication::tr` 返回源串原文。

所以：

- **全局通用翻译放无名 `<context>`**——所有窗口、所有代码路径都能命中。
- **同一源串不同含义放不同具名 context**——例如 `close` 在窗口控制是"关闭窗口"、在按钮是"关闭"，就分别放不同 context。
- context 的匹配是精确字符串比较，大小写敏感。
- `<context name="dlg_main">` 对应 XML 根节点的 `trCtx="dlg_main"`，也对应代码 `TR(src, L"dlg_main")`。

xmusic 的 context 分组：`dlg_main`、`eq`、`dlg_tag_editor`、`dlg_about`、`batch_convert`、`dlg_lyrics_api`、`tip`、`ctrl_menu`。

## source / translation 规则

- `<source>` 必须**逐字等于** `values/string.xml` 里那条 key 的 `value`（或代码里传给 `TR()` 的字符串字面量）。精确匹配、大小写敏感。
- `<translation>` 是目标语言文本，可含占位符与 `\n`。
- 占位符规则：`%s`、`%d`、`{artist}` 等必须原样保留，数量一致；可按目标语言语序调整位置。
- 同名 `<source>` 在同一 context 内重复会导致 `bsearch` 命中不确定的一条——不要重复。
- 源串里含 `&`、`<` 时，XML 里要转义为 `&amp;`、`&lt;`。

## 中英文包对照要点

xmusic 的 `lang_en.xml` 里，很多 `<translation>` 与 `<source>` 相同（源串本身就是英文），但仍完整列出。这样做的价值：

- 语言包结构对称，新增语言时可以一份为模板逐条翻译。
- 少数需要"英文里也调整措辞"的条目（如 `order play` → `Sequential Play`）可以单独覆盖。

建议：即使源语言是英文，也保留完整的英文语言包，不要用"不装翻译器等于英文"来偷懒——那样无法统一处理字体和措辞微调。

## 生成检查清单

- [ ] 根节点 `<language name="..." guid="..." font="...">`，UTF-8 + BOM
- [ ] 通用翻译放无名 `<context>`，窗口/模块专属放具名 `<context name="...">`
- [ ] 每条 `<source>` 与 string.xml 的 `value` 或 `TR()` 字面量逐字一致
- [ ] 占位符与 `\n` 原样保留
- [ ] 同一 context 内无重复 source
- [ ] 新语言包已加入资源索引并重新生成 `resource.h`
- [ ] 语言名与 `R.lang.*` 资源 ID、`OnLanguage` 的资源选择分支一致
