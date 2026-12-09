#include "dpi_host.h"

CDpiHost::CDpiHost() : SHostWnd(_T("LAYOUT:XML_MAINWND"))
{
}

CDpiHost::~CDpiHost()
{
}

BOOL CDpiHost::OnInitDialog(HWND, LPARAM)
{
    // SDpiHandler 已经在 WM_INITDIALOG 时完成首屏缩放。
    // 需要按当前 scale 初始化的自定义逻辑放这里。
    return TRUE;
}

void CDpiHost::OnScaleChanged(int nScale)
{
    // 如果有手动按像素计算尺寸的控件/适配器，在这里重算并重建。
    // 参考 demos/wxDemo/src/ui/MainWindow.cpp 的 OnScaleChanged。
    (void)nScale;
    Invalidate();
}

void CDpiHost::OnSize(UINT, CSize)
{
    SetMsgHandled(FALSE);
}

void CDpiHost::OnClose()
{
    DestroyWindow();
}
