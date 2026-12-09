# 多语言常见陷阱与排查

## "翻译没生效"排查顺序

按链路逐段查，每段都有对应的静默失败点：

1. **组件是否加载**：静态组件构建时 `SCOM_MASK` 有没有 `scom_mask_translator`？DLL 组件是否可加载？`GetTranslator()` 是否非空？
2. **语言包是否加载**：`LoadXmlDocment(xmlDoc, langRes)` 返回 TRUE 吗？资源 ID 对吗？`lang/` 文件是否进了资源索引？
3. **翻译器是否解析**：`lang->Load(&xmlLang, 1)` 的第二参数必须是 `1`（LD_XML）。`xmlLang = xmlDoc.root().child(L"language")` 是否找得到节点？
4. **语言名与安装**：`SetLanguage` 是否在 `InstallTranslator` 之前？名字是否与 `<language name="...">` 一致？GUID 是否与已装模块冲突？
5. **刷新是否分发**：切换后有没有 `SHostMgr::DispatchMessage(UM_SETLANGUAGE)`？没有的话，新语言已装但界面不更新。
6. **源串是否匹配**：`<source>` 与 `string.xml` 的 `value` 是否逐字一致？改过 value 没同步语言包？
7. **上下文是否匹配**：窗口根 `trCtx` 与译文表 `<context name>` 是否一致？代码里 `TR(src, L"ctx")` 的 ctx 对不对？指定 context 没找到会回退空 context，空 context 也没有才回退源串。
8. **文本是否由 STrText 管理**：自定义控件缓存的字符串不会自动刷新。

## 高频错误清单

### 把 key 写进 `<source>`

错误：

```xml
<!-- string.xml: <playlist_title value="Playlist"/> -->
<message>
  <source>playlist_title</source>     <!-- 错！这是 key，不是源串 -->
  <translation>播放列表</translation>
</message>
```

正确：`<source>Playlist</source>`。翻译器按源串文本查找，不认识 key。

### 改了源串没同步语言包

`<playlist_title value="Playlists"/>` 一改，`<source>Playlist</source>` 全部失配，界面显示英文 `Playlists`。所有语言包都要同步改。

### 漏 `DispatchMessage(UM_SETLANGUAGE)`

典型表现：切换语言后日志显示成功，但界面还是旧语言；手动触发重绘也不变。补上消息分发即可。

### `SetLanguage` 与 `InstallTranslator` 顺序颠倒

典型表现：第二次切换后译文不更新，或同时出现两种语言的文本。原因是旧模块没清理或新模块被 GUID 冲突拒绝。顺序必须是 SetLanguage → InstallTranslator。

### 窗口没设 `trCtx`

典型表现：某个窗口的文本不翻译，其他窗口正常。根元素补 `trCtx="窗口名"` 并在语言包里建同名 context，或把通用译文放进无名 `<context>`。

### 代码里只 `GETSTRING` 没 `TR`

`GETSTRING` 返回的是源串。菜单、toast、消息框里直接用，显示的就是英文。必须再过一次 `TR(src, ctx)`。

### 译文里丢了占位符

`<translation>播放列表已保存</translation>` 漏了 `\n%s`，格式化时参数丢失或崩溃。占位符必须原样保留。

### 译文里 `\n` 写成真换行

XML 属性里的 `\n` 是字面两字符（反斜杠 + n），由 `STrText::EscapeString` 转成换行。在 `<translation>` 元素文本里写 `\n` 也是字面两字符。若直接写 `<translation>播放列表已保存到：
%s</translation>`（真换行），转义行为不同，可能显示异常。

### 菜单不随语言切换

菜单资源（`smenu/*.xml`）的 `menuItem text` 若写死中文/英文就不会切换。用 `@string/key`，并给 `<menuRoot>` 设 `trCtx`。

### 列表项/树节点文本残留

`SListView` / `STreeView` / `STileView` 会把 `UM_SETLANGUAGE` 转发给 item panel，但如果适配器缓存了字符串而不是放进 `STrText`，需要在 `OnLanguageChanged()` 里重翻译，并让 item 失效重绘。

### 字体没切换导致中文乱码/方块

语言包根节点 `font` 属性写了中文字体，但切换代码没调 `getFontInfo` + `GETUIDEF->SetDefFontInfo`，中文会显示为方块。非 Windows 平台还要确认字体文件可用（xmusic 在 `main.cpp` 里对非 Windows 调用 `AddFontResource` 加载 simsun.ttc）。

### 跨线程传 `SString`

`SStringA/W/T` 的引用计数 `nRefs` 是非原子 `int`，`AddRef()` 直接 `nRefs++`，写时复制也不是跨线程同步。后台任务取到译文后跨线程回传，必须用 `std::string` / `std::wstring`，在线程边界转换。详见 `soui-app-dev/references/async-tasks.md`。

### 手改 `resource.h`

`resource.h` 由 uiresbuilder 生成，头部明确写了"请不要手动修改"。手加的条目下次生成会被覆盖。改 string.xml 或加语言包后重新运行工具。

### 同名 source 在同一 context 重复

`STranslator` 用 `qsort` + `bsearch` 查找，重复 key 命中哪条不确定。同一 context 内 source 必须唯一；不同含义的同名 source 拆到不同 context。

## 调试建议

- 在 `OnLanguage` 里打印 `LoadXmlDocment` 的返回值、`lang->GetName()`、`pTransMgr->InstallTranslator()` 的返回值。
- 用 `TR(L"某条源串", L"ctx")` 在切换后立即验证翻译器本身是否工作，排除界面刷新问题。
- 若某条翻译在空 context 生效、具名 context 不生效，说明 `<context name>` 拼写或 `trCtx` 不一致。
- 检查 `SWindow::GetTrCtx()` 返回值：断点看控件实际继承到的 context 是否符合预期。
