#include "stdafx.h"
#include "ImageViewerDlg.h"

CImageViewerDlg::CImageViewerDlg()
    : SHostWnd(_T("LAYOUT:XML_VIEWER"))
    , m_nResourceId(-1)
    , m_bCreated(false)
{
}

void CImageViewerDlg::open(HWND hwndParent, int resourceId,
                           const SStringT &author, IBitmapS *pThumb)
{
    if (!m_bCreated)
    {
        Create(hwndParent, WS_POPUP, 0ul);
        SendMessage(WM_INITDIALOG);
        m_bCreated = true;
    }

    m_nResourceId = resourceId;

    SWindow *pTitle = FindChildByName(L"viewer_title");
    if (pTitle)
    {
        SStringT strTitle;
        strTitle.Format(_T("preview #%d  ·  %s"), resourceId, author.c_str());
        pTitle->SetWindowText(strTitle);
    }

    SImageWnd *pImage = FindChildByName2<SImageWnd>(L"viewer_image");
    if (pImage)
        pImage->SetImage(pThumb);

    setImage(resourceId, NULL, false, _T("loading 1280x800 detail via taskloop..."));

    if (hwndParent)
        CenterWindow(hwndParent);
    ShowWindow(SW_SHOW);
}

void CImageViewerDlg::setImage(int resourceId, IBitmapS *pImg, bool success,
                               const TCHAR *status)
{
    if (resourceId != m_nResourceId)
        return;

    SImageWnd *pImage = FindChildByName2<SImageWnd>(L"viewer_image");
    if (pImage && pImg)
        pImage->SetImage(pImg);
    else if (pImage && success)
        pImage->SetImage(NULL);

    SWindow *pStatus = FindChildByName(L"viewer_status");
    if (pStatus && status)
        pStatus->SetWindowText(status);
}

bool CImageViewerDlg::isOpen() const
{
    return m_bCreated && IsWindow() && ::IsWindowVisible(m_hWnd) ? true : false;
}

void CImageViewerDlg::OnBtnClose()
{
    OnClose();
}

void CImageViewerDlg::OnClose()
{
    if (IsWindow())
        ShowWindow(SW_HIDE);
}
