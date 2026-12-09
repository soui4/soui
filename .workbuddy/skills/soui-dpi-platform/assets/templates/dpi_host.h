#ifndef __DPI_HOST_H__
#define __DPI_HOST_H__

#include <souistd.h>
#include <core/SHostWnd.h>
#include <helper/SDpiHelper.hpp>

// 高分屏宿主窗口模板：继承 SDpiHandler，消息映射顺序见 .cpp。
class CDpiHost : public SHostWnd
               , public SDpiHandler<CDpiHost>
{
public:
    CDpiHost();
    virtual ~CDpiHost();

    // 系统 DPI 变化后，SDpiHandler 已应用新 scale，这里处理自定义像素计算。
    virtual void OnScaleChanged(int nScale);

    BEGIN_MSG_MAP_EX(CDpiHost)
        // 必须在 MSG_WM_INITDIALOG 之前：首屏由 SDpiHandler 缩放，
        // INITDIALOG 一旦置 bHandled 会短路后续 CHAIN_MSG_MAP。
        CHAIN_MSG_MAP(SDpiHandler<CDpiHost>)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        MSG_WM_SIZE(OnSize)
    END_MSG_MAP()

private:
    BOOL OnInitDialog(HWND wndFocus, LPARAM lInitParam);
    void OnClose();
    void OnSize(UINT nType, CSize size);
};

#endif // __DPI_HOST_H__
