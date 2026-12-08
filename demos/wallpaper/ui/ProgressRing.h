#pragma once
#ifndef WP_PROGRESSRING_H
#define WP_PROGRESSRING_H

#include <SProgressRing.h>
#include <interface/STimelineHandler-i.h>

SNSBEGIN

// 卡片中央的环形进度：在 SProgressRing 的真实百分比之上叠加一段旋转亮弧，
// 让下载过程在小图瞬间完成的情况下也能看到变化。下载完成后由适配器直接隐藏。
// SProgress 已实现 ITimelineHandler，这里直接复用它的时间轴注册。
class CWallpaperRing : public SProgressRing
{
    DEF_SOBJECT(SProgressRing, L"wpRing")

  public:
    CWallpaperRing(void);
    ~CWallpaperRing(void);

    // 只有真正下载中的卡片才开启动画，排队态不每帧重绘。
    void SetSpinEnabled(bool bEnable);

    SOUI_ATTRS_BEGIN()
        ATTR_COLOR(L"colorSpin", m_crSpin, TRUE)
    SOUI_ATTRS_END()

    STDMETHOD_(void, OnNextFrame)(THIS_) OVERRIDE;

  protected:
    void OnPaint(IRenderTarget *pRT);
    void OnShowWindow(BOOL bShow, UINT nStatus);
    void OnDestroy();

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
        MSG_WM_SHOWWINDOW(OnShowWindow)
        MSG_WM_DESTROY(OnDestroy)
    SOUI_MSG_MAP_END()

  private:
    void startSpin();
    void stopSpin();
    void updateSpin();

    COLORREF m_crSpin;
    float m_fAngle;
    bool m_bSpinEnabled;
    bool m_bSpinning;
};

SNSEND
#endif // WP_PROGRESSRING_H
