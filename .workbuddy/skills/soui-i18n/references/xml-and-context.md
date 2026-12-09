# XML 布局中的多语言与 trCtx 上下文

## `@string/` 引用

SOUI 的文本属性支持 `@string/key` 语法。`SNamedString::Get` 去掉 `@string/` 前缀，从命名字符串表里取出源串，再由 `STrText::TranslateText()` 交给翻译器。

xmusic 的真实用法：

```xml
<SOUI trCtx="dlg_main" title="@string/app_name" ...>
    <edit cueText="@string/search_hint" .../>
    <imgbtn name="btn_language" tip="@string/language_tip" .../>
    <text text="@string/welcome_title" .../>
    <page title="@string/all_music" .../>
</SOUI>
```

- `text`、`title`、`tip`、`cueText` 等文本属性都可用 `@string/`。
- 非文本属性（如 `skin`、`name`、`class`）不要写 `@string/`。
- `@string/key` 解析出的源串会经过翻译器；直接写死的字面文本也会经过翻译器（见下），所以两者都能被翻译，但只有 `@string/` 能统一由 string.xml 管理。

## 翻译哪些文本

`STrText::SetText` 存的是 `strRaw`，`TranslateText()` 调用 `pOwner->tr()` 翻译。`SWindow::OnLanguageChanged()` 对 `m_strText` 和 `m_strToolTipText` 两个 `STrText` 重翻译。因此：

- 控件的 `text`、`tip` 等由 `STrText` 管理的属性，切换语言时**自动更新**。
- 列表项文本、表头、`edit` 的 cue 也有各自的 `TranslateText()` 调用（`SListbox.cpp`、`SHeaderCtrl.cpp`、`SEditLite.cpp`）。
- 自定义控件如果自己维护了字符串成员（不是 `STrText`），切换语言时不会自动更新，必须在 `OnLanguageChanged()` 里手动重翻译。

## trCtx：决定用哪条译文

`SWindow::GetTrCtx()` 的查找顺序（`SOUI/src/core/Swnd.cpp`）：

1. 自身 `m_strTrCtx`（XML 属性 `trCtx="..."`）
2. 父窗口的 `GetTrCtx()`（向上继承）
3. 容器的 `GetTranslatorContext()`

**规则：每个窗口 XML 根节点设置 `trCtx`，值与译文表的 `<context name="...">` 一致。**

xmusic 实证：

| XML 文件 | 根 `trCtx` | 说明 |
|---|---|---|
| `xml/dlg_main.xml` | `dlg_main` | 主窗口 |
| `xml/dlg_about.xml` | `dlg_about` | 关于对话框 |
| `xml/dlg_tag_editor.xml` | `dlg_tag_editor` | 标签编辑 |
| `xml/dlg_batch_convert.xml` 等 4 个 | `batch_convert` | 批量转换系列共用一个 context |
| `xml/dlg_lyrics_api.xml` | `dlg_lyrics_api` | 歌词 API 设置 |
| `smenu/desklrc_ctrmenu.xml` | `ctrl_menu` | 菜单 |

局部覆盖（子元素设自己的 `trCtx`）：

```xml
<listview name="playlist_all" trCtx="playlist" .../>
<window trCtx="eq" .../>
<menuRoot trCtx="ctrl_menu" ...>
```

- 子树继承最近的 `trCtx`；局部设置只影响该节点及其子树。
- 菜单资源（`smenu/*.xml`）同样支持 `trCtx`，`SMenuEx::GetTranslatorContext()` 会返回根节点的设置。
- 若根窗口不设 `trCtx`，文本会走空 context；空 context 查不到时回退源串——表现为"翻译没生效但也不报错"。

## 切换语言时的自动刷新

`SHostMgr::getSingletonPtr()->DispatchMessage(UM_SETLANGUAGE)` 会把消息分发到所有宿主窗口。`SWindow::OnSetLanguage()` 收到后：

```cpp
HRESULT SWindow::OnSetLanguage(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    HRESULT hr = OnLanguageChanged();
    if (hr == S_FALSE) Invalidate();                 // 尺寸不变，只重绘
    else if (hr == S_OK) RequestRelayout(m_swnd, TRUE); // 可能变尺寸（wrapContent），重布局
    return 0;
}
```

`SWindow::OnLanguageChanged()` 默认实现重翻译 `m_strText` 和 `m_strToolTipText`，返回 `wrapContent` 相关状态决定是否需要重布局。列表、树、tile view 还会把 `UM_SETLANGUAGE` 转发给 item panel。

**结论**：只要文本走 `STrText` 且 `trCtx` 正确，运行时切换语言不需要逐个控件手动 `SetWindowText`。只处理那些自己缓存了字符串的地方。

## 自定义控件的语言刷新

如果自定义控件有非 `STrText` 的文本成员（例如自己拼接的显示串、缓存的提示语），在控件类里重写：

```cpp
HRESULT CMyControl::OnLanguageChanged()
{
    HRESULT hr = __baseCls::OnLanguageChanged();  // 先让基类刷新标准文本
    m_strCached = S_CW2T(TR(L"some source string", L"my_ctx"));
    Invalidate();
    return hr;
}
```

注意返回值的语义：`S_OK` 表示需要重布局，`S_FALSE` 表示只需重绘，`S_OK/S_FALSE` 之外的 `HRESULT` 走默认不处理。

## 生成检查清单

- [ ] 每个窗口 XML 根节点有 `trCtx`，与语言包的 context 对应
- [ ] 局部有特殊译文的子树单独设了 `trCtx`
- [ ] 文本用 `@string/key` 或明确的源串字面量，不混用难以追踪的拼接
- [ ] 自定义控件缓存的字符串在 `OnLanguageChanged()` 里重翻译
- [ ] UI 里 `@string/` key 都在 string.xml 中定义，且所有语言包都有对应 source
