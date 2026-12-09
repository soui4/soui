# 源串表 `values/string.xml`

## 作用

`values/string.xml` 是 SOUI 应用的**源串表**：定义"逻辑 key → 英文源串"。它不负责翻译，只提供两样东西：

1. XML 布局里 `@string/key` 能解析到的源串文本（`SNamedString::Get` 去掉 `@string/` 前缀后查表）。
2. 通过 uiresbuilder 生成 `R.string.key` 常量，供 C++ 代码用 `GETSTRING(R.string.key)` 取源串。

xmusic 的实现：`src/uires/values/string.xml`（236 行，约 130 条），对应 `src/res/resource.h` 由 uiresbuilder 生成。

## 文件格式

```xml
<?xml version="1.0" encoding="utf-8"?>
<string>
    <app_name value="XMusic Player"/>
    <search_hint value="Search music, artist, album..."/>
    <tip_playlist_saved_to value="Playlist saved to:\n%s"/>
    <lyrics_api_key_desc value="Supported Keys: {artist}, {title}, {album},{genre}, {duration}"/>
</string>
```

- 根节点必须是 `<string>`。
- 每个条目是 `<key value="源串"/>`，key 即 `R.string.key` 的名字。
- 注释用 `<!-- -->` 按功能分组（xmusic 分成 Window Controls / Playlist / Equalizer / Lyrics / Tag Editor / Batch Convert 等）。
- 源串统一写英文——这是译文表 `<source>` 的匹配基准，也是"源语言"。

## 命名约定（来自 xmusic）

| 类别 | 前缀/示例 | 说明 |
|---|---|---|
| 窗口标题 | `app_name`、`about_title`、`tag_editor_title` | 用作窗口 `title="@string/..."` |
| 普通文本 | `playlist_title`、`all_music`、`welcome_title` | 用作 `text="@string/..."` |
| 提示语/tooltip | `tip_close`、`tip_add_songs`、`tip_play` | 用作 `tip="@string/..."` 或 toast |
| 菜单项 | `menu_about`、`menu_exit`、`menu_favorite` | 菜单 `text` |
| 设置/标签 | `eq_enable`、`api_name_label` | 表单标签 |
| 语言名 | `chinese`、`english`、`language_tip` | 语言切换菜单用 |

命名建议：全小写 + 下划线，前缀表明用途（`tip_` / `menu_` / `btn_` / `msg_` / `confirm_`），便于分组和排查。

## 占位符与转义

- `\n` 在 XML 属性里写成字面的反斜杠 + n，SOUI 的 `STrText::EscapeString` 会在翻译后转成真换行。译文表里也必须写 `\n`（xmusic：`tip_playlist_saved_to` 的 value 是 `Playlist saved to:\n%s`，`lang_cn.xml` 的 translation 是 `播放列表已保存到：\n%s`）。
- `%s`、`%d` 等 printf 占位符写在源串里，译文必须保留。
- `{artist}`、`{title}` 这类花括号占位符是应用自己的替换协议（xmusic 的歌词 API URL 模板），SOUI 翻译器不理解它们，只会原样搬运，译文里必须原样保留。
- 特殊 XML 字符（`&`、`<`、`>`）按 XML 规则转义为 `&amp;` 等。

## 源串改动的影响（最容易出错）

译文表是按 `<source>` 的**文本值**匹配的，不是按 key。因此：

- 改 `value="Playlist"` → `value="My Playlist"`，所有语言包里 `<source>Playlist</source>` 都失配，界面回退显示英文 `My Playlist`。
- 改一个空格、一个点号、大小写，同样失配。
- 删除一条源串前，先检查所有语言包和代码里 `R.string.xxx` 的引用。

**流程**：新增/修改源串 → 同步所有语言包的 `<source>`/`<translation>` → 重新运行 uiresbuilder 生成 `resource.h` → 构建验证。

## uiresbuilder 与命名 ID

`resource.h` 头部注明"该文件由uiresbuilder生成，请不要手动修改"。它包含：

- `R.string.*`：string.xml 各 key 对应的字符串资源 ID
- `R.id.*`：所有命名控件的 ID
- `R.lang.lang_cn` / `R.lang.lang_en`：`lang/` 下的语言包资源 ID
- `R.name[]` / `R.id[]`：名字与 ID 的并行数组，供 `InitXmlNamedID` 用

CMake 里的工具路径：`set(RESBUILD_EXE ${SOUI_PREFIX}/bin/${CMAKE_BUILD_TYPE}/uiresbuilder)`。新增语言包文件后，资源索引变化，必须重新生成。

不要手写 `resource.h` 条目——下次生成会覆盖。

## 生成检查清单

- [ ] `<string>` 根节点、UTF-8 + BOM、XML 声明 encoding="utf-8"
- [ ] key 命名有前缀、全小写下划线
- [ ] 每条新增源串已同步到所有语言包（否则显示英文）
- [ ] `\n`、`%s`、`{key}` 按约定书写
- [ ] `resource.h` 已重新生成，未手改
