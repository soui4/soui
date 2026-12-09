# 代码里取文本、上下文翻译与动态文本

## 两种取文本的入口

### 1. `GETSTRING(id)` — 取源串

```cpp
#define GETSTRING(x) GETUIDEF->GetString(x)   // SOUI/include/res.mgr/SUiDef.h
```

- 参数通常是 `R.string.xxx`（`InitXmlNamedID` 注册后的 int ID），也可以是源串文本本身。
- 返回 `SStringW`（宽串）。
- `GETSTRING(R.string.key)` 取到的是**源串**，不是译文。译文由后续 `TR()` 完成。
- xmusic 用法：

```cpp
SStringW strUrl    = GETSTRING(R.string.url_home);
SStringW strQQ     = GETSTRING(R.string.qq_group_number);
SStringW strTip    = GETSTRING(stringId);  // 运行时才知道的 ID
```

### 2. `TR(src, ctx)` — 带上下文翻译

```cpp
#define TR(p1, p2) SNS::SApplication::getSingleton().tr(p1, p2)   // SOUI/include/SApp.h
```

- 第一参数：源串文本（`SStringW` 或可隐式转换的宽串字面量）
- 第二参数：上下文名（`const SStringW &`，写 `L"dlg_main"` 这种字面量）
- 返回 `SStringW`：命中译文则返回译文，否则返回源串原文。

xmusic 实证：

```cpp
// 菜单项文本，按 dlg_main 上下文翻译
menu.ModifyMenuString(R.id.menu_favorite, MF_BYCOMMAND,
                      S_CW2T(TR(strText, L"dlg_main")));

// toast 提示，按 tip 上下文翻译
void CMainDlg::PlayTip2(int stringId) {
    SStringW strTip = GETSTRING(stringId);
    strTip = TR(strTip, L"tip");
    PlayTip(S_CW2T(strTip));
}
```

**典型组合**：`GETSTRING(R.string.key)` 取源串 → `TR(src, L"context")` 翻译 → `S_CW2T` 转 `SStringT` → 设置给控件或用于消息框。

## 什么时候必须显式 TR

- 代码里动态生成的文本（菜单项、tooltip、toast、消息框、日志展示文本）。
- 字符串不来自 `STrText` 管理的控件属性（因为那些会自动翻译）。
- 需要指定与窗口根 `trCtx` 不同的上下文时。

不需要 `TR` 的情况：XML 里的 `text`/`tip` 属性、列表项由 `STrText` 管理的文本——切换语言时框架自动处理。

## 宽窄转换

`GETSTRING` / `TR` 都返回 `SStringW`。设置给接受 `SStringT` 的控件 API 时要转换：

```cpp
SStringW str = GETSTRING(R.string.tray_no_playing);
pMenu->FindChildByID(R.id.menu_txt_songname)->SetWindowText(S_CW2T(str));
```

- Unicode 构建下 `SStringT` 就是 `SStringW`，`S_CW2T` 是空转换；非 Unicode 构建下会做宽窄转换。
- 始终写 `S_CW2T(...)`，不要假设构建配置。

## 动态文本与占位符

### 固定格式串 + 运行时参数

在 `string.xml` 定义带占位符的源串，语言包里译文保留占位符，代码里取译文后格式化：

```xml
<!-- string.xml -->
<tip_playlist_saved_to value="Playlist saved to:\n%s"/>
```

```xml
<!-- lang_cn.xml -->
<message>
  <source>Playlist saved to:\n%s</source>
  <translation>播放列表已保存到：\n%s</translation>
</message>
```

```cpp
SStringW strFmt = TR(GETSTRING(R.string.tip_playlist_saved_to), L"tip");
SStringW strMsg = SStringW().Format(strFmt, sPath.c_str());
```

注意：
- 译文里的 `\n` 会经 `EscapeString` 转成真换行，但如果格式化发生在 `TR` 之后，`\n` 已是字面反斜杠+n，`Format` 不会转换。需要用 `STrText::EscapeString` 或自行替换。更稳妥的做法是让文本经过 `STrText`（`SetWindowText` 的源串形式）而不是直接 `Format` 后塞进去。
- 占位符数量与顺序必须一致；中文等语言的语序可能与英文不同，所以译文里可以调整 `%s` 的位置，但不要改名字。

### 花括号占位符

xmusic 的歌词 API URL 模板用 `{artist}` / `{title}` / `{album}` / `{duration}`：

```xml
<lyrics_api_key_desc value="Supported Keys: {artist}, {title}, {album},{genre}, {duration}"/>
```

SOUI 翻译器不理解花括号，只是原样搬运。应用自己做替换。译文里必须原样保留这些占位符，否则功能失效。

### 数字/单位/日期

SOUI 没有内置复数规则和 locale 格式化。多语言应用需要自己处理：

- 复数：在 string.xml 里准备不同源串（如 `items_one` / `items_many`），代码按数量选择。
- 日期/数字：用标准库或平台 API 按目标 locale 格式化，不要硬编码格式。
- 单位：`%d MB` 这类写法在译文里调整语序。

## 翻译上下文的传入细节

`TR()` 第二参数是 `const SStringW &`。写 `L"tip"` 会隐式构造临时 `SStringW`，可以正常绑定 const 引用。若上下文来自运行时变量，确保它活到调用结束。

`SWindow::tr()` 是单参数的，内部用 `GetTrCtx()`：

```cpp
SStringW SWindow::tr(const SStringW &strSrc) const {
    if (strSrc.IsEmpty()) return strSrc;
    return TR(strSrc, GetTrCtx());
}
```

控件自己翻译时优先用 `tr(src)`（自动继承上下文），只有在需要跨上下文时才用 `TR(src, L"ctx")`。

## 生成检查清单

- [ ] `GETSTRING` 只用于取源串；需要译文时再过 `TR`
- [ ] 动态文本用 `TR(src, L"ctx")`，context 与语言包一致
- [ ] 设置给控件前做了 `S_CW2T` 转换
- [ ] 占位符/花括号在译文里原样保留
- [ ] 没有把需要翻译的字面量硬编码成最终显示文本（例如直接 `MessageBox(L"Save failed")`）
