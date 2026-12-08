#pragma once
#ifndef WP_GALLERYADAPTER_H
#define WP_GALLERYADAPTER_H

#include "../core/TaskCenter.h"
#include <map>
#include <vector>

class CGalleryAdapter : public SAdapterBase
{
public:
    CGalleryAdapter();

    void setData(const std::vector<WallpaperInfo> &data);
    void onImage(int resourceId, IBitmapS *pImg, int elapsedMs, bool success);
    void onProgress(int resourceId, int percent);
    // UI 定时器驱动动画进度：HTTP 回调还没给出百分比时，环形也要有可见变化。
    void tickProgress(int nDeltaMs);
    void clearImages();
    bool hasImage(int resourceId) const;
    void markLoading(int resourceId);
    void markCancelled(int resourceId);
    bool isLoading(int resourceId) const;
    bool isFailed(int resourceId) const;
    int loadedCount() const { return (int)m_images.size(); }
    int failedCount() const { return (int)m_failed.size(); }
    int loadingCount() const { return (int)m_loading.size(); }
    int queuedCount() const;
    int resourceAt(int index) const;
    int indexOfResource(int resourceId) const;
    IBitmapS *imageById(int resourceId) const;
    SStringA authorById(int resourceId) const;
    int count() const { return (int)m_items.size(); }

protected:
    STDMETHOD_(int, getCount)();
    STDMETHOD_(void, getView)(int position, SItemPanel *pItem, SXmlNode xmlTemplate);

private:
    std::vector<WallpaperInfo> m_items;
    std::map<int, SAutoRefPtr<IBitmapS> > m_images;
    std::map<int, int> m_elapsed;
    std::map<int, int> m_progress;      // HTTP 回调给出的真实百分比
    std::map<int, int> m_spin;          // UI 定时器驱动的动画百分比
    std::set<int> m_failed;
    std::set<int> m_loading;
};
#endif // WP_GALLERYADAPTER_H
