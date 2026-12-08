# wallpaper · TaskLoop 壁纸实验室

这个 demo 用壁纸图库演示 SOUI 的 `ITaskLoop` 线程池：网络请求和图片解码都投递到多个 worker 线程执行，UI 线程只负责展示结果和采样统计。

## 数据源

使用 [Lorem Picsum](https://picsum.photos/) 的公开接口，无需 API Key，全 HTTPS：

- 元数据：`https://picsum.photos/v2/list?page=<page>&limit=30`
- 缩略图：`https://picsum.photos/id/<id>/360/240`
- 大图预览：`https://picsum.photos/id/<id>/1280/800`

原来的 360 壁纸接口返回 HTTP 图片地址且分类数据陈旧，已整体替换。

## 可以观察的线程池行为

- 顶部 `worker +/-` 可在 2~16 之间调整线程数；右侧列表实时显示每个 `ITaskLoop` 的队列深度、当前运行任务（来自 `getRunningTaskInfo`）和累计完成数。
- `刷新元数据 (High)` 与 `抢占任务 (High)` 以 `High` 优先级入队，会插到队首；`后台预取 (Low)` 以 `Low` 优先级抓取下一页，空闲 worker 才会处理；普通缩略图为 `Normal`。
- 图库使用 `STileView` 虚拟网格。下载状态显示在图片中央的环形进度上：排队时显示暗色环，下载中显示 libcurl 回调的真实百分比并叠加旋转亮弧，完成或失败后环形直接隐藏，不再占用卡片空间。右侧进度条仍汇总显示 `已完成 / 下载中 / 排队中`。
- 卡片滚出视野时，尚未开始的排队任务会被 `cancelTask` 取消并回到未提交状态；已经开始的任务继续跑完并写入缓存。翻页时同样取消旧页尚未开始的任务。
- 双击任意卡片打开大图预览窗口：先显示已缓存的缩略图，同时以 `High` 优先级提交 1280x800 详情图任务；详情图下载解码完成后自动替换。单击只改变选中状态，不会打开窗口。
- 底部统计显示已完成/已提交、排队/运行数、平均/最大任务耗时、缓存命中和下载流量；调整 worker 数量时保留正在运行的任务，只把被停掉 worker 的排队任务重新投递。
- 缩略图按 URL 的 MD5 缓存在工作目录的 `wallpaper_cache/`，缓存命中不产生网络请求；`清空缓存` 后再次加载可观察负载变化。
- 高分屏：XML 尺寸按 `dp` 解析，主窗口和大图窗口都接入 `SDpiHandler`；Windows 嵌入 PerMonitorV2 清单（MinGW 由 .rc 嵌入），macOS 可执行文件嵌入带 `NSHighResolutionCapable` 的 Info.plist。

## 构建与运行

在启用 `SOUI_BUILD_DEMOS` 和 `SOUI_BUILD_HTTPCLIENT` 的构建目录中编译 `wallpaper` 目标，运行前确保 `soui-sys-resource` 与 `libhttpclient` / `libtaskloop` 等组件在可访问路径中。运行时需要联网。

## 代码结构

- `core/TaskCenter.h/.cpp`：worker 池、任务投递与去重、缓存、统计采样。
- `core/WallpaperTask.h/.cpp`：自定义 `IRunnable`，在 worker 线程完成 HTTP、解码与结果事件。
- `ui/`：图库适配器、worker 监视适配器、主窗口与大图预览窗口。
