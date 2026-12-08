#include "stdafx.h"
#include "MainDlg.h"

#define kLogTag "maindlg"
#define TIMER_STATS 1
#define MAX_PAGE 30

CMainDlg::CMainDlg()
    : SHostWnd(_T("LAYOUT:XML_MAINWND"))
    , m_page(1)
    , m_prefetchPage(2)
    , m_pGallery(NULL)
{
}

CMainDlg::~CMainDlg()
{
}

int CMainDlg::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    SetMsgHandled(FALSE);
    return 0;
}

BOOL CMainDlg::OnInitDialog(HWND hWnd, LPARAM lParam)
{
    STileView *pGallery = FindChildByName2<STileView>(L"gallery");
    SListView *pWorkers = FindChildByName2<SListView>(L"workers");
    SASSERT(pGallery && pWorkers);
    if (!pGallery || !pWorkers)
        return FALSE;

    m_galleryAdapter.Attach(new CGalleryAdapter);
    m_workerAdapter.Attach(new CWorkerAdapter(&m_taskCenter));
    pGallery->SetAdapter(m_galleryAdapter);
    pWorkers->SetAdapter(m_workerAdapter);
    m_pGallery = pGallery;
    // item 面板的双击事件以 EventOfPanel 转发，必须先登记该事件类型。
    pGallery->GetEventSet()->addEvent(EVENTID(EventOfPanel));
    pGallery->GetEventSet()->subscribeEvent(EVT_SCROLLVIEW_ORIGINCHANGED,
                                             Subscriber(&CMainDlg::OnGalleryScroll, this));

    m_taskCenter.start(WP_DEFAULT_WORKERS);
    updateWorkerText();
    updatePageText();
    setStatusU8("connecting to picsum.photos ...");
    SetTimer(TIMER_STATS, 200, NULL);

    m_taskCenter.loadPage(m_page, High);
    return TRUE;
}

void CMainDlg::OnClose()
{
    if (m_pGallery)
    {
        m_pGallery->GetEventSet()->unsubscribeEvent(EVT_SCROLLVIEW_ORIGINCHANGED,
                                                     Subscriber(&CMainDlg::OnGalleryScroll, this));
        m_pGallery = NULL;
    }
    KillTimer(TIMER_STATS);
    if (m_viewer.isOpen())
        m_viewer.ShowWindow(SW_HIDE);
    m_taskCenter.stop();
    SNativeWnd::DestroyWindow();
}

void CMainDlg::OnMaximize()
{
    SendMessage(WM_SYSCOMMAND, SC_MAXIMIZE);
}

void CMainDlg::OnRestore()
{
    SendMessage(WM_SYSCOMMAND, SC_RESTORE);
}

void CMainDlg::OnMinimize()
{
    SendMessage(WM_SYSCOMMAND, SC_MINIMIZE);
}

void CMainDlg::OnSize(UINT nType, CSize size)
{
    SetMsgHandled(FALSE);

    SWindow *pBtnMax = FindChildByName(L"btn_max");
    SWindow *pBtnRestore = FindChildByName(L"btn_restore");
    if (!pBtnMax || !pBtnRestore)
        return;

    if (nType == SIZE_MAXIMIZED)
    {
        pBtnRestore->SetVisible(TRUE);
        pBtnMax->SetVisible(FALSE);
    }
    else if (nType == SIZE_RESTORED)
    {
        pBtnRestore->SetVisible(FALSE);
        pBtnMax->SetVisible(TRUE);
    }
}

BOOL CMainDlg::OnGalleryScroll(EventArgs *e)
{
    syncVisibleTasks();
    return TRUE;
}

BOOL CMainDlg::OnGalleryEventOfPanel(EventArgs *e)
{
    EventOfPanel *evtOfPanel = sobj_cast<EventOfPanel>(e);
    if (!evtOfPanel || !evtOfPanel->pOrgEvt
        || evtOfPanel->pOrgEvt->GetID() != EventItemPanelDbclick::EventID)
        return FALSE;

    EventItemPanelDbclick *evtDbl = sobj_cast<EventItemPanelDbclick>(evtOfPanel->pOrgEvt);
    SItemPanel *pItem = evtDbl ? sobj_cast<SItemPanel>(evtDbl->Sender()) : NULL;
    if (!pItem)
        return TRUE;
    int nId = m_galleryAdapter->resourceAt((int)pItem->GetItemIndex());
    if (nId < 0)
        return TRUE;

	SStringT strAuthor = S_CA2T(m_galleryAdapter->authorById(nId),CP_UTF8);
    m_viewer.open(m_hWnd, nId, strAuthor,
                  m_galleryAdapter->imageById(nId));
    m_taskCenter.retryImage(nId, WPT_DETAIL, High, m_page);
    setStatusU8("HIGH detail task posted; viewer opened");
    return TRUE;
}

void CMainDlg::OnTaskProgress(EventArgs *e)
{
    EventTaskProgress *evt = sobj_cast<EventTaskProgress>(e);
    if (!evt || evt->kind != WPT_THUMB || evt->page != m_page)
        return;
    m_galleryAdapter->onProgress(evt->resourceId, evt->percent);
    updateProgress();
}

// 只给可见行提交下载任务；已经滚出视野且尚未开始的排队任务取消。
// 已经开始的任务不能取消，让它跑完并写入缓存。
void CMainDlg::syncVisibleTasks()
{
    if (!m_pGallery || !m_galleryAdapter)
        return;

    int nCount = m_galleryAdapter->count();
    if (nCount <= 0)
    {
        updateProgress();
        return;
    }

    ITileViewItemLocator *pLocator = m_pGallery->GetItemLocator();
    CRect rcClient;
    m_pGallery->GetClientRect(&rcClient);
    int nPos = m_pGallery->GetScrollPos(TRUE);
    int nFirst = pLocator ? pLocator->Position2Item(nPos) : 0;
    // Position2Item 返回的是所在行的第一个元素；用底部最后一个像素定位，
    // 再补齐整行，否则底部只露出一半的一行只有第一张图会开始下载。
    int nLast = pLocator ? pLocator->Position2Item(nPos + rcClient.Height() - 1) : nCount - 1;
    if (pLocator)
    {
        int nPerRow = pLocator->GetCountInRow();
        if (nPerRow > 1)
            nLast += nPerRow - 1;
    }
    if (nFirst < 0)
        nFirst = 0;
    if (nFirst >= nCount)
        nFirst = nCount - 1;
    if (nLast < nFirst)
        nLast = nFirst;
    if (nLast >= nCount)
        nLast = nCount - 1;

    for (int i = 0; i < nCount; i++)
    {
        if (i >= nFirst && i <= nLast)
            continue;
        int nId = m_galleryAdapter->resourceAt(i);
        if (nId >= 0 && m_galleryAdapter->isLoading(nId)
            && m_taskCenter.cancelImage(nId, WPT_THUMB, m_page))
        {
            m_galleryAdapter->markCancelled(nId);
        }
    }
    for (int i = nFirst; i <= nLast; i++)
    {
        int nId = m_galleryAdapter->resourceAt(i);
        if (nId >= 0 && !m_galleryAdapter->hasImage(nId)
            && !m_galleryAdapter->isLoading(nId)
            && !m_galleryAdapter->isFailed(nId))
        {
            m_galleryAdapter->markLoading(nId);
            m_taskCenter.loadImage(nId, WPT_THUMB, Normal, m_page);
        }
    }
    updateProgress();
}

void CMainDlg::updateProgress()
{
    SWindow *pText = FindChildByName(L"txt_progress");
    SProgress *pBar = FindChildByName2<SProgress>(L"prog_download");
    if (!pText || !pBar)
        return;

    int nTotal = m_galleryAdapter ? m_galleryAdapter->count() : 0;
    int nDone = m_galleryAdapter ? m_galleryAdapter->loadedCount() + m_galleryAdapter->failedCount() : 0;
    int nLoading = m_galleryAdapter ? m_galleryAdapter->loadingCount() : 0;
    int nQueued = m_galleryAdapter ? m_galleryAdapter->queuedCount() : 0;
    pBar->SetRange(0, nTotal > 0 ? nTotal : 100);
    pBar->SetValue(nDone);

    SStringT str;
    if (nTotal <= 0)
        str = _T("waiting for metadata...");
    else
        str.Format(_T("%d / %d done  ·  %d downloading  ·  %d queued"),
                   nDone, nTotal, nLoading, nQueued);
    pText->SetWindowText(str);
}

void CMainDlg::setStatusU8(const char *pszText)
{
    SWindow *pStatus = FindChildByName(L"txt_status");
    if (pStatus)
        pStatus->SetWindowTextU8(pszText);
}

void CMainDlg::setStatus(const TCHAR *pszText)
{
	SWindow *pStatus = FindChildByName(L"txt_status");
	if (pStatus)
		pStatus->SetWindowText(pszText);
}

void CMainDlg::updatePageText()
{
    SWindow *pPage = FindChildByName(L"txt_page");
    if (!pPage)
        return;
    SStringT str;
    str.Format(_T("page %d / %d  ·  %d photos"), m_page, MAX_PAGE, WP_PAGE_SIZE);
    pPage->SetWindowText(str);
}

void CMainDlg::updateWorkerText()
{
    SWindow *pCount = FindChildByName(L"txt_workers_count");
    if (!pCount)
        return;
    SStringA str;
    str.Format("%d workers", m_taskCenter.getWorkerCount());
    pCount->SetWindowTextU8(str);
}

void CMainDlg::OnTaskDone(EventArgs *e)
{
    EventTaskDone *evt = sobj_cast<EventTaskDone>(e);
    if (!evt)
        return;
    // 翻页后旧页的元数据/预取结果不再影响当前页。
    if ((evt->kind == WPT_META && evt->page != m_page)
        || (evt->kind == WPT_PREFETCH && evt->page == m_page))
        return;

    const char *pszPriority = evt->priority == High ? "HIGH"
                              : (evt->priority == Low ? "LOW" : "NORM");
    SStringT strStatus;

    if (evt->kind == WPT_META || evt->kind == WPT_PREFETCH)
    {
        if (!evt->success || evt->data.IsEmpty())
        {
            strStatus.Format(_T("metadata failed: HTTP %d, check network"), evt->httpCode);
            setStatus(strStatus);
            return;
        }

        Json::Reader reader;
        Json::Value root;
        std::vector<WallpaperInfo> items;
        if (!reader.parse(evt->data.c_str(), root) || !root.isArray())
        {
            setStatusU8("metadata parse failed");
            return;
        }

        for (Json::ArrayIndex i = 0; i < root.size(); i++)
        {
            Json::Value &v = root[i];
            WallpaperInfo info;
            std::string strId = v["id"].asString();
            info.id = atoi(strId.c_str());
            info.width = v["width"].asInt();
            info.height = v["height"].asInt();
            std::string strAuthor = v["author"].asString();
            info.author = strAuthor.c_str();
            info.originalUrl = v["url"].asString();

            SStringA url;
            url.Format("https://picsum.photos/id/%d/360/240", info.id);
            info.thumbUrl = url.c_str();
            url.Format("https://picsum.photos/id/%d/1280/800", info.id);
            info.fullUrl = url.c_str();
            items.push_back(info);
        }

        if (evt->kind == WPT_META)
        {
            m_page = evt->page;
            m_galleryAdapter->setData(items);
            updatePageText();
            syncVisibleTasks();
            strStatus.Format(_T("%d photos arrived; visible thumbnails posted"), (int)items.size());
        }
        else
        {
            for (size_t i = 0; i < items.size(); i++)
                m_taskCenter.loadImage(items[i].id, WPT_THUMB, Low, evt->page);
            strStatus.Format(_T("prefetch page %d: %d LOW tasks queued"), evt->page, (int)items.size());
        }
        setStatus(strStatus);
        return;
    }

    if (evt->kind == WPT_DETAIL)
    {
        if (evt->success && evt->image)
            strStatus.Format(_T("1280x800  ·  %d KB  ·  %dms  ·  %s"),
                             evt->data.GetLength() / 1024, evt->elapsedMs,
                             evt->cacheHit ? _T("cache") : _T("network"));
        else
            strStatus.Format(_T("detail failed: HTTP %d"), evt->httpCode);
        if (m_viewer.isOpen() && m_viewer.resourceId() == evt->resourceId)
            m_viewer.setImage(evt->resourceId, evt->image, evt->success, strStatus);
        setStatus(strStatus);
        return;
    }

    if (evt->page == m_page)
        m_galleryAdapter->onImage(evt->resourceId, evt->image, evt->elapsedMs, evt->success);

    const char *pszKind = "THUMB";
    const char *pszResult = evt->cacheHit ? "cache" : (evt->success ? "network" : "failed");
    strStatus.Format(_T("worker %02d  ·  %s  ·  %s  ·  %dms  ·  %s"),
                     evt->worker + 1, pszPriority, pszKind, evt->elapsedMs, pszResult);
    setStatus(strStatus);
}

void CMainDlg::OnBtnRefresh()
{
    m_taskCenter.loadPage(m_page, High);
    setStatus(_T("HIGH priority metadata refresh posted"));
}

void CMainDlg::OnBtnPrevPage()
{
    if (m_page <= 1)
        return;
    m_taskCenter.cancelPage(m_page);
    m_page--;
    m_taskCenter.cancelPage(m_page);
    updatePageText();
    m_galleryAdapter->setData(std::vector<WallpaperInfo>());
    updateProgress();
    m_taskCenter.loadPage(m_page, High);
    setStatus(_T("loading previous page"));
}

void CMainDlg::OnBtnNextPage()
{
    if (m_page >= MAX_PAGE)
        return;
    m_taskCenter.cancelPage(m_page);
    m_page++;
    m_taskCenter.cancelPage(m_page);
    updatePageText();
    m_galleryAdapter->setData(std::vector<WallpaperInfo>());
    updateProgress();
    m_taskCenter.loadPage(m_page, High);
    setStatus(_T("loading next page"));
}

void CMainDlg::OnBtnWorkerMinus()
{
    if (m_taskCenter.getWorkerCount() <= 2)
        return;
    m_taskCenter.setWorkerCount(m_taskCenter.getWorkerCount() - 1);
    updateWorkerText();
    m_workerAdapter->notifyDataSetChanged();
    setStatus(_T("thread pool shrunk; queued tasks rescheduled"));
}

void CMainDlg::OnBtnWorkerPlus()
{
    if (m_taskCenter.getWorkerCount() >= WP_MAX_WORKERS)
        return;
    m_taskCenter.setWorkerCount(m_taskCenter.getWorkerCount() + 1);
    updateWorkerText();
    m_workerAdapter->notifyDataSetChanged();
    setStatusU8("thread pool grew; new tasks spread across more workers");
}

void CMainDlg::OnBtnPriorityHigh()
{
    int nCount = m_galleryAdapter->count();
    if (nCount > 12)
        nCount = 12;
    for (int i = 0; i < nCount; i++)
    {
        int nId = m_galleryAdapter->resourceAt(i);
        if (nId >= 0)
            m_taskCenter.retryImage(nId, WPT_THUMB, High, m_page);
    }
    int nFirst = m_galleryAdapter->resourceAt(0);
    if (nFirst >= 0)
        m_taskCenter.loadImage(nFirst, WPT_DETAIL, High, m_page);
    setStatusU8("HIGH priority tasks posted, including one 1280x800 detail");
}

void CMainDlg::OnBtnPriorityLow()
{
    m_prefetchPage = m_page + 1;
    if (m_prefetchPage > MAX_PAGE)
        m_prefetchPage = 1;
    m_taskCenter.loadPage(m_prefetchPage, Low);
}

void CMainDlg::OnBtnClearCache()
{
    m_taskCenter.clearCache();
    m_galleryAdapter->clearImages();
    syncVisibleTasks();
    setStatusU8("disk cache cleared; downloading again");
}

void CMainDlg::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent != TIMER_STATS)
        return;
    syncVisibleTasks();
    // 图片通常几百毫秒就下完，HTTP 百分比回调很稀疏；用 UI 时钟补一段可见动画。
    m_galleryAdapter->tickProgress(200);

    TaskSnapshot snap;
    m_taskCenter.snapshot(snap);

    SWindow *pTasks = FindChildByName(L"txt_stat_tasks");
    if (pTasks)
    {
        SStringT str;
        str.Format(_T("%d / %d"), snap.finished, snap.submitted);
        pTasks->SetWindowText(str);
    }
    SWindow *pQueue = FindChildByName(L"txt_stat_queue");
    if (pQueue)
    {
        SStringT str;
        str.Format(_T("%d queued  ·  %d running"), snap.queueTotal, snap.runningCount);
        pQueue->SetWindowText(str);
    }
    SWindow *pTime = FindChildByName(L"txt_stat_time");
    if (pTime)
    {
        SStringT str;
        str.Format(_T("%d / %d ms"), snap.avgMs, snap.maxMs);
        pTime->SetWindowText(str);
    }
    SWindow *pCache = FindChildByName(L"txt_stat_cache");
    if (pCache)
    {
        SStringT str;
        str.Format(_T("%d hits  ·  %d KB"), snap.cacheHits, snap.bytes / 1024);
        pCache->SetWindowText(str);
    }
    m_workerAdapter->notifyDataSetChanged();
    updateProgress();
}
