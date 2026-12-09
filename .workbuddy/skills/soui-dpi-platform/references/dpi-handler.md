# SDpiHandler：窗口跟随系统 DPI

## 框架提供的机制

`SOUI/include/helper/SDpiHelper.hpp` 定义模板类 `SDpiHandler<T>`，专门处理宿主窗口的 DPI 适配。demo 里 `demos/demo`、`demos/WidgetsGallery`、`demos/uieditor/Dialog/FindDlg.h`、`demos/fundholdings`、`demos/wxDemo`、`demos/wallpaper`、`SOUI/include/control/SMessageBox.h` 都用了它。

## 接入方式

### 1. 继承

```cpp
#include <helper/SDpiHelper.hpp>

class CMainDlg : public SHostWnd
               , public SDpiHandler<CMainDlg>
{
    ...
};
```

`SDpiHandler<T>` 的 `T` 必须是最终窗口类，因为内部用 `static_cast<T*>(this)` 调 `GetRoot()` / `SetScale()`。

### 2. 消息映射里串上 handler

```cpp
BEGIN_MSG_MAP_EX(CMainDlg)
    CHAIN_MSG_MAP(SDpiHandler<CMainDlg>)   // 必须在 MSG_WM_INITDIALOG 之前
    MSG_WM_CREATE(OnCreate)
    MSG_WM_INITDIALOG(OnInitDialog)
    MSG_WM_CLOSE(OnClose)
    MSG_WM_SIZE(OnSize)
    ...
END_MSG_MAP()
```

**顺序是硬要求**（fundholdings `MainDlg.h` 的注释）：

> 必须在 MSG_WM_INITDIALOG 之前：SDpiHandler 要在首屏用 GetWindowScale 把逻辑尺寸放大到当前 DPI，随后才执行我们的初始化；MSG_WM_INITDIALOG 一旦置 bHandled 就会短路后续 CHAIN_MSG_MAP。

### 3. 消息映射结束宏

宿主窗口用 `END_MSG_MAP()`（或 `END_MSG_MAP_EX()`），与项目现有写法一致。事件映射表 `EVENT_MAP_*` 是另一套，不受影响。

## 内部做了什么

`SDpiHandler<T>::ProcessWindowMessage` 处理两个消息：

- **WM_INITDIALOG**：调 `ScaleHost(hWnd)`。
  - `GetWindowScale(hWnd)` 取当前 DPI 换算的 scale（swinx 里对应 `GetDpiForWindow`，返回 dpi×100/96）。
  - `IsDpiAware()==false` 时强制 scale=100。
  - `SDpiScale::NormalizeScale(nScale)` 归一化。
  - 以窗口中心为基准，按 `nScale/100` 放大矩形，调 `HandleScaleChange(nScale, &rc)`。
- **WM_DPICHANGED**：`OnDpiChanged(HIWORD(wParam), (RECT*)lParam)`。
  - 同样归一化后调 `HandleScaleChange(nScale, desRect)`，其中 `desRect` 是系统建议的新窗口矩形。

默认 `HandleScaleChange`：

```cpp
virtual void HandleScaleChange(WORD nScale, const RECT *desRect)
{
    T *pT = static_cast<T *>(this);
    if (nScale != pT->GetRoot()->GetScale())
        pT->SetScale(nScale, desRect);
}
```

`SetScale` 做什么：设置宿主缩放、按 `desRect` 调整窗口、向控件树分发 `UM_SETSCALE`，触发各控件 `OnScaleChanged` 和重布局。

## 缩放档位归一化

`SOUI/src/helper/SDpiScale.cpp`：

```cpp
static const int KBuiltinScales[] = { 100, 125, 150, 200, 250, 300 };
int SDpiScale::NormalizeScale(int nScale) {
    for (int i = 1; i < ARRAYSIZE(KBuiltinScales); i++)
        if (nScale < KBuiltinScales[i]) return KBuiltinScales[i - 1];
    return KBuiltinScales[300];
}
```

语义是"选比指定值小一档的标准档"：

| 系统 DPI | 原始 scale | 归一后 |
|---|---|---|
| 96 | 100 | 100 |
| 120 | 125 | 125 |
| 144 | 150 | 150 |
| 168 | 175 | **150** |
| 192 | 200 | 200 |
| 288 | 300 | 300 |
| 384 | 400 | **300**（封顶） |

所以不要假设 175% 会按 175 缩放。准备多倍图资源时也按这 6 档准备。

## 自定义响应缩放变化

### 重写 OnScaleChanged

窗口收到 `UM_SETSCALE` 时会调 `OnScaleChanged(int nScale)`。自定义控件、适配器如果手动按像素计算（行高、图标尺寸、绘制坐标），在这里重算：

```cpp
// demos/wxDemo/src/ui/MainWindow.h / .cpp
// System DPI changed (SDpiHandler already applied the new scale): push it
// to the adapters that measure rows manually, then rebuild the lists.
virtual void OnScaleChanged(int nScale);
```

wxDemo 的实现把新 scale 推给手动测量行的适配器，然后重建列表。

### 重写 HandleScaleChange

需要改变窗口矩形计算方式时重写。wasm 的例子（`demos/wasm-demo/soui_main.cpp`）：

```cpp
virtual void HandleScaleChange(WORD nScale, const RECT *desRect) OVERRIDE
{
    (void)desRect;
    // SDpiHandler 归一后的档位可能小于帧缓冲档位；以帧缓冲档位为准，
    // 否则"画布比布局大"，右下留黑边。
    int nWant = g_nWasmDpiScale > 0 ? g_nWasmDpiScale : (int)nScale;
    if (nWant == GetRoot()->GetScale()) return;
    SetScale(nWant, &fbRect);
}
```

桌面版以窗口中心放大 desRect 可能产生负原点；wasm 宿主钉在 (0,0)、尺寸必须等于帧缓冲物理分辨率，所以只借 SDpiHandler 的档位计算，不用它的 desRect。

### 关闭 DPI 自适应

```cpp
virtual bool IsDpiAware() const { return false; }
```

此时 `ScaleHost` 用 100，`WM_DPICHANGED` 不处理。

## 不要做的事

- 不要自己处理 `WM_DPICHANGED` 同时让 `SDpiHandler` 也处理——会缩放两次。
- 不要用连续浮点 scale（如 1.75f）。SOUI 的 scale 是整数百分比且归一化到档位。
- 不要在 `OnInitDialog` 里手动 `SetScale` 覆盖——`SDpiHandler` 已经在 WM_INITDIALOG 时做过了。
- 不要漏 `CHAIN_MSG_MAP`，否则 handler 完全不生效且没有报错。

## 模板

`assets/templates/dpi_host.h` / `.cpp` 提供可直接改名的宿主窗口骨架，含继承、消息映射顺序、`OnScaleChanged` 重写。
