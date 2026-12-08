#include "stdafx.h"
#include "GalleryAdapter.h"

CGalleryAdapter::CGalleryAdapter()
{
}

void CGalleryAdapter::setData(const std::vector<WallpaperInfo> &data)
{
    m_items = data;
    m_images.clear();
    m_elapsed.clear();
    m_failed.clear();
    m_loading.clear();
    m_progress.clear();
    m_spin.clear();
    notifyDataSetChanged();
}

void CGalleryAdapter::clearImages()
{
    m_images.clear();
    m_elapsed.clear();
    m_failed.clear();
    m_loading.clear();
    m_progress.clear();
    m_spin.clear();
    notifyDataSetChanged();
}

void CGalleryAdapter::onImage(int resourceId, IBitmapS *pImg, int elapsedMs, bool success)
{
    if (success && pImg)
    {
        m_images[resourceId] = pImg;
        m_elapsed[resourceId] = elapsedMs;
    }
    else
        m_failed.insert(resourceId);
    m_progress[resourceId] = 100;
    m_spin[resourceId] = 100;
    m_loading.erase(resourceId);
    // 只刷新这一项，避免整页重排打断滚动；完成后立即隐藏环形。
    int nIndex = indexOfResource(resourceId);
    if (nIndex >= 0)
        notifyItemDataChanged(nIndex);
    else
        notifyDataSetChanged();
}

void CGalleryAdapter::onProgress(int resourceId, int percent)
{
    if (resourceId < 0 || hasImage(resourceId) || isFailed(resourceId))
        return;
    if (percent < 0)
        percent = 0;
    if (percent > 100)
        percent = 100;
    int nOld = m_progress.find(resourceId) != m_progress.end() ? m_progress[resourceId] : -1;
    if (nOld == percent)
        return;
    m_progress[resourceId] = percent;
    if (percent > m_spin[resourceId])    // 真实进度追上动画时，以真实进度为准
        m_spin[resourceId] = percent;
    int nIndex = indexOfResource(resourceId);
    if (nIndex >= 0)
        notifyItemDataChanged(nIndex);
}

void CGalleryAdapter::tickProgress(int nDeltaMs)
{
    if (m_loading.empty())
        return;
    for (std::set<int>::iterator it = m_loading.begin(); it != m_loading.end(); ++it)
    {
        if (hasImage(*it) || isFailed(*it))
            continue;
        int &nSpin = m_spin[*it];
        if (nSpin >= 90)    // 留一点余量给真实完成事件，不要在下载中显示 100%
            continue;
        nSpin += nDeltaMs / 30;    // 200ms -> 约 6.7%，2.7 秒走到 90%
        if (nSpin > 90)
            nSpin = 90;
        int nIndex = indexOfResource(*it);
        if (nIndex >= 0)
            notifyItemDataChanged(nIndex);
    }
}

bool CGalleryAdapter::hasImage(int resourceId) const
{
    return m_images.find(resourceId) != m_images.end();
}

void CGalleryAdapter::markLoading(int resourceId)
{
    if (resourceId < 0 || hasImage(resourceId))
        return;
    m_failed.erase(resourceId);
    m_progress.erase(resourceId);
    m_spin[resourceId] = 0;
    m_loading.insert(resourceId);
    int nIndex = indexOfResource(resourceId);
    if (nIndex >= 0)
        notifyItemDataChanged(nIndex);
}

void CGalleryAdapter::markCancelled(int resourceId)
{
    if (m_loading.erase(resourceId) == 0)
        return;
    m_progress.erase(resourceId);
    m_spin.erase(resourceId);
    int nIndex = indexOfResource(resourceId);
    if (nIndex >= 0)
        notifyItemDataChanged(nIndex);
}

bool CGalleryAdapter::isLoading(int resourceId) const
{
    return m_loading.find(resourceId) != m_loading.end();
}

bool CGalleryAdapter::isFailed(int resourceId) const
{
    return m_failed.find(resourceId) != m_failed.end();
}

int CGalleryAdapter::queuedCount() const
{
    int nDone = (int)m_images.size() + (int)m_failed.size();
    int nQueued = (int)m_items.size() - nDone - (int)m_loading.size();
    return nQueued > 0 ? nQueued : 0;
}

int CGalleryAdapter::resourceAt(int index) const
{
    if (index < 0 || index >= (int)m_items.size())
        return -1;
    return m_items[index].id;
}

int CGalleryAdapter::indexOfResource(int resourceId) const
{
    for (size_t i = 0; i < m_items.size(); i++)
    {
        if (m_items[i].id == resourceId)
            return (int)i;
    }
    return -1;
}

IBitmapS *CGalleryAdapter::imageById(int resourceId) const
{
    std::map<int, SAutoRefPtr<IBitmapS> >::const_iterator it = m_images.find(resourceId);
    return it != m_images.end() ? it->second : NULL;
}

SStringA CGalleryAdapter::authorById(int resourceId) const
{
    for (size_t i = 0; i < m_items.size(); i++)
    {
        if (m_items[i].id == resourceId)
            return m_items[i].author;
    }
    return SStringA();
}

int CGalleryAdapter::getCount()
{
    return (int)m_items.size();
}

void CGalleryAdapter::getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
{
    if (pItem->GetChildrenCount() == 0)
        pItem->InitFromXml(&xmlTemplate);

    SImageWnd *pImg = pItem->FindChildByName2<SImageWnd>(L"thumb");
    SWindow *pAuthor = pItem->FindChildByName(L"author");
    SWindow *pMeta = pItem->FindChildByName(L"meta");
    CWallpaperRing *pRing = pItem->FindChildByName2<CWallpaperRing>(L"card_ring");
    if (!pImg || !pAuthor || !pMeta || !pRing)
        return;

    if (position < 0 || position >= (int)m_items.size())
    {
        pImg->SetImage(NULL);
        pAuthor->SetWindowTextU8("");
        pMeta->SetWindowTextU8("");
        pRing->SetSpinEnabled(false);
        pRing->SetVisible(FALSE);
        return;
    }

    const WallpaperInfo &info = m_items[position];
    std::map<int, SAutoRefPtr<IBitmapS> >::iterator itImg = m_images.find(info.id);
    pImg->SetImage(itImg != m_images.end() ? itImg->second : NULL);
    pAuthor->SetWindowTextU8(info.author.c_str());

    SStringA strMeta;
    if (itImg != m_images.end())
    {
        // 完成：停掉动画并隐藏环形，不再占用卡片中心。
        pRing->SetSpinEnabled(false);
        pRing->SetVisible(FALSE);
        strMeta.Format("#%d  %dx%d  %dms", info.id, info.width,
                       info.height, m_elapsed[info.id]);
    }
    else if (m_failed.find(info.id) != m_failed.end())
    {
        pRing->SetSpinEnabled(false);
        pRing->SetVisible(FALSE);
        strMeta.Format("#%d  failed", info.id);
    }
    else if (m_loading.find(info.id) != m_loading.end())
    {
        int nReal = m_progress.find(info.id) != m_progress.end() ? m_progress[info.id] : 0;
        int nSpin = m_spin.find(info.id) != m_spin.end() ? m_spin[info.id] : 0;
        int nPercent = nReal > nSpin ? nReal : nSpin;
        pRing->SetAttribute(L"colorFore", L"#f0b429");
        pRing->SetAttribute(L"colorSpin", L"rgba(255,255,255,0.85)");
        pRing->SetAttribute(L"showText", L"1");
        pRing->SetValue(nPercent);
        pRing->SetVisible(TRUE);
        pRing->SetSpinEnabled(true);
        strMeta.Format("#%d  downloading %d%%", info.id, nPercent);
    }
    else
    {
        // 排队态不显示 0%，否则与“下载中但进度没动”看起来完全一样。
        pRing->SetAttribute(L"colorFore", L"#4a5a72");
        pRing->SetAttribute(L"colorSpin", L"rgba(138,160,190,0.55)");
        pRing->SetAttribute(L"showText", L"0");
        pRing->SetValue(0);
        pRing->SetVisible(TRUE);
        pRing->SetSpinEnabled(false);
        strMeta.Format("#%d  queued...", info.id);
    }
    pMeta->SetWindowTextU8(strMeta);
}
