#pragma once
#ifndef WP_EVENTS_H
#define WP_EVENTS_H

enum Events{
    EVT_TASK_DONE=EVT_EXTERNAL_BEGIN,
    EVT_TASK_PROGRESS,
};

// 任务种类：元数据 / 当前页缩略图 / 大图预览 / 低优先级预取
enum WallpaperTaskKind{
    WPT_META=1,
    WPT_THUMB,
    WPT_DETAIL,
    WPT_PREFETCH,
};

// 单个下载任务的真实进度，由 IHttpCallback 在 worker 线程产生。
// 应用层自定义事件必须用 DEF_EVT_EXT：DEF_EVT 带 SOUI_EXP，在 exe 里展开成
// __declspec(dllimport)，会把构造/析构和 DEF_SOBJECT 静态成员解析到 soui4.lib。
DEF_EVT_EXT(EventTaskProgress,EVT_TASK_PROGRESS,{
    int taskId;
    int kind;
    int resourceId;
    int page;
    int worker;
    int percent;
    int bytes;
    int total;
}
)

DEF_EVT_EXT(EventTaskDone,EVT_TASK_DONE,{
    int taskId;
    int kind;
    int worker;
    int priority;
    int page;
    int resourceId;
    std::string url;
    SStringA data;
    SAutoRefPtr<IBitmapS> image;
    bool success;
    bool cacheHit;
    int elapsedMs;
    int httpCode;
}
)
#endif // WP_EVENTS_H
