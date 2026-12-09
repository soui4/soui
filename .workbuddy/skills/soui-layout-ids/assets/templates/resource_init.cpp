// 应用入口 .cpp 片段：定义 R/UIRES 实例 + 注册 name→ID 表。
// 只需要一个编译单元实例化全局对象；其余文件直接 #include "resource.h" 走 extern。
//
// 当前版本：入口里 #define INIT_R_DATA 再 include（下面的写法）。
// 老版本：生成头自带 ROBJ_IN_CPP 宏，cpp 里直接写 ROBJ_IN_CPP。
// 不要在新工程里用 ROBJ_IN_CPP；仓库里的 uieditor 注释和工具 README
// 仍残留旧说法，别被误导。

#define INIT_R_DATA
#include "resource.h"

#include <souistd.h>
#include <core/SApp.h>
#include <res.mgr/SNamedValue.h>

int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE, LPTSTR, int /*nCmdShow*/)
{
    SApplication app(hInstance, _T(""));

    // 1) 注册窗口类 ...（省略）

    // 2) 先建立资源提供器，布局资源此时才可按逻辑名解析
    SAppCfg cfg;
    // ... cfg 设置（sysResDir / uires 目录等）...
    if (!cfg.DoConfig(&app))
        return -1;

    // 3) 关键：把 R.name / R.id 两张平行表注册进 SOUI。
    //    必须在 DoConfig 之后、创建任何窗口之前。
    //    漏掉这一步：XML 里只有 name 的控件 ID 全为 0，FindChildByID / EVENT_ID_* 全部失效。
    app.InitXmlNamedID((const LPCWSTR *)&R.name,
                       (const int *)&R.id,
                       sizeof(R.id) / sizeof(int));

    // 4) 之后才创建宿主窗口（构造时即加载布局 XML，解析 name/id）
    SHostWnd wnd(UIRES.LAYOUT.dlg_main);
    // ... wnd.Create / Run ...

    return 0;
}
