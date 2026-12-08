#pragma once
#ifndef WP_IMAGEVIEWERDLG_H
#define WP_IMAGEVIEWERDLG_H

// 大图预览窗口。由主窗口常驻持有，第一次点击卡片时创建，之后复用。
class CImageViewerDlg : public SHostWnd
    , public TAutoEventMapReg<CImageViewerDlg>
    , public SDpiHandler<CImageViewerDlg>
{
public:
    CImageViewerDlg();

    void open(HWND hwndParent, int resourceId, const SStringT &author,
              IBitmapS *pThumb);
    void setImage(int resourceId, IBitmapS *pImg, bool success,
                  const TCHAR *status);
    bool isOpen() const;
    int resourceId() const { return m_nResourceId; }

    void OnClose();
    void OnBtnClose();

protected:
    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_viewer_close", OnBtnClose)
    EVENT_MAP_END2(SHostWnd)

    BEGIN_MSG_MAP_EX(CImageViewerDlg)
        CHAIN_MSG_MAP(SDpiHandler<CImageViewerDlg>)
        MSG_WM_CLOSE(OnClose)
        CHAIN_MSG_MAP(SHostWnd)
        REFLECT_NOTIFICATIONS_EX()
    END_MSG_MAP()

private:
    int m_nResourceId;
    bool m_bCreated;
};
#endif // WP_IMAGEVIEWERDLG_H
