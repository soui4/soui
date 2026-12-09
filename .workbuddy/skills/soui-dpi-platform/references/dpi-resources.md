# 多倍图皮肤、字体与原生资源的高分屏处理

## 多倍图皮肤（`demos/dpidemo` 实证）

`demos/dpidemo/uires/values/` 下有三套 skin 文件：

```
skin.xml        <skin>                  默认档，<imglist name="scale_pic" src="img:pic_100"/>
skin_125.xml    <skin scale="125">      同 name，src="img:pic_125"
skin_150.xml    <skin scale="150">      src="img:pic_150"
skin_200.xml    <skin scale="200">      src="img:pic_200"
```

关键规则：
- **skin 名字相同，用 `scale` 属性区分档位**。控件写 `skin="scale_pic"`，框架按当前 scale 选对应档。
- 默认档（无 scale 属性）作为 100% 使用。
- 图片资源要按档准备：`pic_100.png`、`pic_125.png`、`pic_150.png`、`pic_200.png`。

## `SSkinPool::GetSkin` 的查找逻辑

`SOUI/src/res.mgr/SSkinPool.cpp:162`：

1. 用 `(name, scale)` 精确查。
2. 未命中且 `m_bAutoScale == TRUE`：用 `SDpiScale::NormalizeScale(nScale)` 再查。
3. 仍未命中：遍历内建档位，找已有的 skin，按倍数关系选 `bestScale`，然后调 `pSkinSrc->Scale(nScale)` 动态生成。
4. `m_bAutoScale == FALSE` 时只精确匹配，不生成。

所以：
- 按 `{100,125,150,200,250,300}` 准备资源，命中率最高。
- 只准备 100 和 200 时，150 会走动态缩放（可能不如专门的 150 图清晰）。
- 代码里要按档取 skin 时用 `GETSKIN(L"name", scale)`。

## 代码里取缩放资源

### 皮肤

```cpp
// demos/WidgetsGallery/GalleryNative.h
SOUI::ISkinObj *skin = GETSKIN(L"gallery_icon_layout", scale);
```

### 字体

`SUiDef::GetFont(desc, scale)` 返回按档缓存的字体对象（`SDpiAwareFont` 机制）。`GETUIDEF->GetFont(L"", scale)` 取指定缩放的默认字体。

```cpp
// demos/WidgetsGallery/GalleryNative.h —— 原生子窗口创建时
const int scale = static_cast<int>(GetWindowLongPtr(window, GWLP_USERDATA));
SOUI::IFontPtr uiFont = GETUIDEF->GetFont(L"", scale > 0 ? scale : 100);
```

`SRealWnd` 的 scale 从 `GWLP_USERDATA` 取（`demos/WidgetsGallery/MainDlg.cpp:75` 创建原生预览时传入 `native->GetScale()`），再用它同时算图标尺寸和字体。

### 原生图标尺寸

```cpp
// demos/WidgetsGallery/GalleryNative.h
inline HICON CreateVectorIcon(int scale)
{
    const int size = MulDiv(32, scale, 100);
    ...
}
```

原生 GDI 绘制不会自动跟随 SOUI 的 scale，必须手动 `MulDiv(base, scale, 100)`。

## 菜单、tip、消息框的缩放

框架内部已处理，但有些需要传 scale：

```cpp
// demos/demo/MainDlg_Misc.cpp
menu.TrackPopupMenu(0, pt.x, pt.y, m_hWnd, GetScale());
STipWnd::ShowTip(rc.right, rc.top, STipWnd::AT_LEFT_BOTTOM, _T("..."), GetRoot()->GetScale());
```

`SMenuEx::GetScale()`、`SItemPanel::GetScale()` 都可取到当前档位。自定义菜单/气泡若自己实现，照此传入。

## uidef 里的字体定义

```xml
<!-- demos/dpidemo/uires/uidef/init.xml -->
<UIDEF>
  <font face="宋体" size="15" name="default"/>
  <string src="values:string" />
  <skin src="values:skin"/>
  ...
</UIDEF>
```

字体 size 也受 `defUnit` / scale 影响；`SFontPool::_GetFont(desc, scale)` 按档缓存。语言包切换字体时（`soui-i18n` 的 `font` 属性），会走 `GETUIDEF->SetDefFontInfo`，与 DPI 缩放是两个独立维度——切换语言后字体信息变了，但 scale 保持；缩放后字体按新 scale 重新取档。

## 动态缩放的图片

`imgframe2` / `.9.png` 九宫格图片会随控件尺寸自动拉伸，通常不需要多倍图；但位图内容（图标、插画）建议按档准备。`demos/dpidemo/uires/image/chat.9.png` 是九宫格例子。

## 检查清单

- [ ] 位图资源按 `{100,125,150,200,250,300}` 中实际使用的档准备
- [ ] 同名 skin 用 `scale="N"` 区分，默认档无 scale 属性
- [ ] 代码里按档取 skin/font 用 `GETSKIN(name, scale)` / `GETUIDEF->GetFont(desc, scale)`
- [ ] 原生 GDI 绘制的尺寸用 `MulDiv(base, scale, 100)`
- [ ] `SRealWnd` 子窗口把 scale 传进去（如写 `GWLP_USERDATA`）并用于图标/字体
- [ ] 动态生成资源的场合确认 `m_bAutoScale` 状态
