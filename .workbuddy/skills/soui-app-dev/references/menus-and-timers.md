# 弹出菜单、提示与定时器

补上"窗口/事件"之外的三类高频交互设施。范式来自 `demos/demo`、`demos/wxDemo`，并与 `SOUI/include/helper/SMenuEx.h` 核对。

## 菜单：优先 SMenuEx，不要默认用原生 SMenu

`demos/demo/demo.cpp:207-210` 明确记录：当前编译环境下 `SMenuWndHook` 截不到原生 `#32768` 菜单窗口，仍是系统蓝框，且 GDI BitBlt 会把圆角 alpha=0 像素染黑。demo 里所有弹出菜单改用 `SMenuEx` + `menuRoot` 格式资源。生成自绘菜单时照这个范式：

```cpp
#include <helper/SMenuEx.h>

void CMyDlg::OnBtnMenu()
{
    CPoint pt;
    GetCursorPos(&pt);
    SMenuEx menu;
    menu.LoadMenu(_T("SMenu:menu_test"));                // 资源 ID 来自 uires.idx
    menu.TrackPopupMenu(0, pt.x, pt.y, m_hWnd, GetScale()); // 高分屏要传当前 scale
}
```

对应菜单模板 `uires/smenu/menu_test.xml`（`menuRoot` 格式，不是旧 `SMenu` 的 `<menu>` 根）：

```xml
<menuRoot skin="skin_menu_bg" padding="10,8,10,8"
          itemSkin="skin_menu_item" itemHeight="32"
          sepSkin="skin_menu_sep" arrowSkin="skin_menu_arrow"
          font="face:微软雅黑,size:13" colorText="@color/clr_text">
  <menuItem id="5">关于</menuItem>
  <sep size="-2,9" margin="12,4,12,4"/>
  <menuItem id="6">退出(X)</menuItem>
</menuRoot>
```

要点：

- `SMenuEx` 的 `LoadMenu` 用 `SMenu:xxx` 资源 ID；菜单项 `id` 是命令 ID。`TrackPopupMenu` 第五个参数是 scale，宿主继承 `SDpiHandler` 时用 `GetScale()`，否则高分屏下菜单字号/行高不对。
- 菜单项命令走宿主的原生消息表：`MSG_WM_COMMAND(OnCommand)`，`void OnCommand(UINT uNotifyCode, int nID, HWND)`，按 `nID` 分支；DUI 控件自己的按钮命令仍走 `EVENT_ID_COMMAND` / `EVENT_NAME_COMMAND`，两条路不要混。见 `demos/demo/MainDlg.cpp:102` 与 `MainDlg.h:379`。
- 菜单文本要走多语言时写 `text="@string/key"`，并给菜单 XML 根或对应节点设 `trCtx`；运行时切语言需要 `DispatchMessage(UM_SETLANGUAGE)`，见 `soui-i18n/references/switching-language.md`。
- 若确实需要动态填充菜单（如 wxDemo 的表情面板），用 `SMenuEx` 的 `GetMenuItem` / `GetSubMenu` 与 `WM_INITMENUPOPUP` 回调；不要在回调里保存菜单裸指针跨生命周期使用。

## 提示（tooltip）

- `STipWnd::SetLayout(_T("layout:dlg_tip"))` 在入口指定 tip 窗口布局；不设置则用默认布局，样式与字号不可控。见 `demos/demo/demo.cpp:221`。
- 控件的 tip 文本放到资源/布局里，切语言时随 `UM_SETLANGUAGE` 一起刷新；自绘文本缓存要在 `OnLanguageChanged()` 里手动刷新。
- tip 布局的尺寸仍遵守 `layout-rules.md`，不要给线性布局排列轴写 `-2`。

## 定时器

宿主窗口定时器与 DUI 控件定时器是两套独立机制（`MSG_WM_TIMER` / `UINT_PTR` 与 `MSG_WM_TIMER_EX` / `char`），另有 `ITimer` 事件槽辅助层。完整选型、生命周期与故障定位见 `timers.md`；本页不再重复。

## 生成检查清单

- [ ] 自绘菜单用 `SMenuEx` + `menuRoot` 资源，资源 ID 与 `uires.idx` 一致。
- [ ] `TrackPopupMenu` 传了当前 scale；菜单命令在宿主的 `MSG_WM_COMMAND` 中按 ID 分发。
- [ ] 菜单文本用 `@string/` 并设 `trCtx`（若应用启用多语言）。
- [ ] 涉及定时器时按 `timers.md` 选择宿主/控件机制并成对停止。
