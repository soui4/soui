#include <souistd.h>
#include <SAppCfg.h>
#include <core/SHostWnd.h>
#include <helper/SAdapterBase.h>
using namespace SOUI;

static ULONGLONG GetSelfFileSize()
{
    WCHAR szPath[MAX_PATH] = { 0 };
    if (!GetModuleFileNameW(NULL, szPath, MAX_PATH))
        return 0;
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(szPath, GetFileExInfoStandard, &fad))
        return 0;
    return ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
}

/* MVC 演示数据放在文件作用域：适配器与列表控件都可能比宿主窗口的成员活得久，
 * 回收复用的行面板在宿主析构过程中仍可能回调 getView。 */
struct MiniRow
{
    SStringT strName;
    SStringT strKind;
    SStringT strStat;
    int nScore;
};

static const int kMaxRows = 16;
static MiniRow g_rows[kMaxRows];
static int g_nRowCount = 0;
static int g_nExtraSeq = 0;

static void AppendRow(const SStringT &strName, const SStringT &strKind, int nScore, const SStringT &strStat)
{
    if (g_nRowCount >= kMaxRows)
        return;
    MiniRow &row = g_rows[g_nRowCount++];
    row.strName = strName;
    row.strKind = strKind;
    row.strStat = strStat;
    row.nScore = nScore;
}

static void InitMvcRows()
{
    if (g_nRowCount > 0)
        return;
    AppendRow(_T("GDI 渲染器"), _T("RENDER_GDI · 默认启用"), 100, _T("已启用"));
    AppendRow(_T("STB 图像解码"), _T("IMGDECODER_STB · 默认启用"), 100, _T("已启用"));
    AppendRow(_T("ZIP 资源提供器"), _T("RES_ZIP · 默认启用"), 100, _T("已启用"));
    AppendRow(_T("系统 RichEdit"), _T("edit → SRichEdit · 系统组件"), 95, _T("系统"));
    AppendRow(_T("标题栏 Caption"), _T("SCaption · 拖动与关闭按钮"), 90, _T("内置"));
    AppendRow(_T("页签控件"), _T("STabCtrl · 四态页签切换"), 88, _T("内置"));
    AppendRow(_T("MVC 列表"), _T("SListView · 行模板回收复用"), 92, _T("内置"));
    AppendRow(_T("滑块与进度"), _T("SSliderBar · 拖动联动"), 84, _T("内置"));
    AppendRow(_T("Lua 脚本"), _T("SCRIPT_LUA · 按需开启"), 45, _T("可选"));
    AppendRow(_T("Skia 渲染"), _T("RENDER_SKIA · 按需开启"), 55, _T("可选"));
    AppendRow(_T("7z 资源"), _T("RES_7ZIP · 按需开启"), 35, _T("可选"));
    AppendRow(_T("网络组件"), _T("HTTPCLIENT · 按需开启"), 30, _T("可选"));
}

static void ShuffleMvcRows()
{
    static unsigned int s_seed = 0x1234567u;
    for (int i = g_nRowCount - 1; i > 0; --i)
    {
        s_seed = s_seed * 1664525u + 1013904223u;
        int j = (int)((s_seed >> 16) % (unsigned int)(i + 1));
        if (i == j)
            continue;
        MiniRow tmp = g_rows[i];
        g_rows[i] = g_rows[j];
        g_rows[j] = tmp;
    }
}

/* MVC 适配器：listview 只为可视行创建 SItemPanel，滚动时回收复用。
 * 复用行已经有子控件时不能再次 InitFromXml，否则会叠出第二份模板。 */
class CMiniLvAdapter : public SAdapterBase
{
  public:
    STDMETHOD_(int, getCount)(THIS) OVERRIDE
    {
        return g_nRowCount;
    }

    STDMETHOD_(void, getView)(int position, SItemPanel *pItem, SXmlNode xmlTemplate) OVERRIDE
    {
        if (!pItem)
            return;
        if (pItem->GetChildrenCount() == 0)
            pItem->InitFromXml(&xmlTemplate);
        // 行背景默认透明；选中态使用浅靛蓝高亮（SItemPanel 默认选中色为深蓝）。
        pItem->SetColor(CR_INVALID, RGBA(224, 231, 255, 255));
        if (position < 0 || position >= g_nRowCount)
            return;

        const MiniRow &row = g_rows[position];
        SWindow *p = pItem->FindChildByName(_T("item_initial"));
        if (p)
            p->SetWindowText(row.strName.Left(1));
        p = pItem->FindChildByName(_T("item_name"));
        if (p)
            p->SetWindowText(row.strName);
        p = pItem->FindChildByName(_T("item_kind"));
        if (p)
            p->SetWindowText(row.strKind);
        p = pItem->FindChildByName(_T("item_stat"));
        if (p)
            p->SetWindowText(row.strStat);
        SProgress *pScore = sobj_cast<SProgress>(pItem->FindChildByName(_T("item_score")));
        if (pScore)
            pScore->SetValue(row.nScore);
    }
};

class CMiniDemoWnd : public SHostWnd
{
  public:
    CMiniDemoWnd()
        : SHostWnd(_T("LAYOUT:MAIN"))
        , m_nClicks(0)
    {
    }

    void InitDynamicInfo()
    {
        InitMvcRows();
        SetupMvc();
        UpdateSizeInfo();
        UpdateMvcStatus();
    }

  protected:
    void OnClose()
    {
        PostMessage(WM_CLOSE);
    }

    void SetStatus(const SStringT &strStatus)
    {
        SWindow *pText = FindChildByName(_T("txt_status"));
        if (pText)
            pText->SetWindowText(strStatus);
    }

    void UpdateSlider(int nPos)
    {
        SWindow *pText = FindChildByName(_T("txt_slider"));
        if (pText)
        {
            SStringT str;
            str.Format(_T("%d%%"), nPos);
            pText->SetWindowText(str);
        }
        SProgress *pProg = sobj_cast<SProgress>(FindChildByName(_T("prog_demo")));
        if (pProg)
            pProg->SetValue(nPos);
    }

    void OnBtnClick()
    {
        ++m_nClicks;
        SWindow *pBtn = FindChildByName(L"btn_click");
        if (pBtn)
        {
            SStringT str;
            str.Format(_T("点击计数 %d"), m_nClicks);
            pBtn->SetWindowText(str);
        }
        SStringT strStatus;
        strStatus.Format(_T("主按钮已点击 %d 次 · 全静态单文件运行中"), m_nClicks);
        SetStatus(strStatus);
    }

    void OnBtnReset()
    {
        m_nClicks = 0;
        SWindow *pBtn = FindChildByName(L"btn_click");
        if (pBtn)
            pBtn->SetWindowText(_T("点击计数 0"));
        SSliderBar *pSlider = sobj_cast<SSliderBar>(FindChildByName(L"slider_demo"));
        if (pSlider)
            pSlider->SetValue(72);
        UpdateSlider(72);
        SetStatus(_T("已重置 · 点击按钮、拖动滑块或切换选项"));
    }

    void OnSliderPos(IEvtArgs *pEvt)
    {
        EventSliderPos *pEvt2 = sobj_cast<EventSliderPos>(pEvt);
        if (!pEvt2)
            return;
        UpdateSlider(pEvt2->nPos);
        SStringT strStatus;
        strStatus.Format(_T("滑块位置 %d%% · 进度条同步更新"), pEvt2->nPos);
        SetStatus(strStatus);
    }

    /* ---------- MVC 列表：SListView + SAdapterBase ---------- */
    void SetupMvc()
    {
        SListView *pLv = FindChildByName2<SListView>(L"mvc_lv");
        if (!pLv)
            return;
        // SetAdapter 内部 AddRef；宿主不保存裸指针，后续统一通过 GetAdapter() 访问。
        CMiniLvAdapter *pAdapter = new CMiniLvAdapter;
        pLv->SetAdapter(pAdapter);
        pAdapter->Release();
    }

    void NotifyMvc()
    {
        SListView *pLv = FindChildByName2<SListView>(L"mvc_lv");
        if (pLv && pLv->GetAdapter())
            static_cast<SAdapterBase *>(pLv->GetAdapter())->notifyDataSetChanged();
    }

    void UpdateMvcStatus()
    {
        SWindow *pText = FindChildByName(_T("mvc_status"));
        if (!pText)
            return;
        SListView *pLv = FindChildByName2<SListView>(L"mvc_lv");
        int nSel = pLv ? pLv->GetSel() : -1;
        SStringT str;
        if (nSel >= 0 && nSel < g_nRowCount)
            str.Format(_T("共 %d 项 · 已选中：%s"), g_nRowCount, g_rows[nSel].strName.c_str());
        else
            str.Format(_T("共 %d 项 · 点击列表行查看选中状态"), g_nRowCount);
        pText->SetWindowText(str);
    }

    void OnMvcShuffle()
    {
        ShuffleMvcRows();
        NotifyMvc();
        UpdateMvcStatus();
    }

    void OnMvcAdd()
    {
        if (g_nRowCount >= kMaxRows)
        {
            SWindow *pText = FindChildByName(_T("mvc_status"));
            if (pText)
                pText->SetWindowText(_T("已达到演示上限 16 行"));
            return;
        }
        ++g_nExtraSeq;
        SStringT strName;
        strName.Format(_T("新增条目 %d"), g_nExtraSeq);
        AppendRow(strName, _T("CUSTOM_ROW · 运行时追加"), 60 + (g_nExtraSeq * 7) % 35, _T("新增"));
        NotifyMvc();
        SListView *pLv = FindChildByName2<SListView>(L"mvc_lv");
        if (pLv)
        {
            pLv->EnsureVisible(g_nRowCount - 1);
            pLv->SetSel(g_nRowCount - 1, TRUE);
        }
        UpdateMvcStatus();
    }

    void OnMvcSel(IEvtArgs *pEvt)
    {
        EventLVSelChanged *pSel = sobj_cast<EventLVSelChanged>(pEvt);
        if (!pSel)
            return;
        UpdateMvcStatus();
    }

    void UpdateSizeInfo()
    {
        ULONGLONG ullSize = GetSelfFileSize();
        if (ullSize > 0)
        {
            SWindow *pText = FindChildByName(_T("txt_size"));
            if (pText)
            {
                int nCent = (int)((ullSize * 100 + 524288) / 1048576);
                SStringT strSize;
                strSize.Format(_T("%d.%02d MiB"), nCent / 100, nCent % 100);
                pText->SetWindowText(strSize);
            }
            SProgress *pBudget = sobj_cast<SProgress>(FindChildByName(_T("prog_budget")));
            if (pBudget)
            {
                int nPct = (int)(ullSize * 100 / (1536ULL * 1024ULL)); // 预算 1.50 MiB
                if (nPct > 100)
                    nPct = 100;
                pBudget->SetValue(nPct);
            }
        }
        SWindow *pArch = FindChildByName(_T("txt_arch"));
        if (pArch)
        {
            pArch->SetWindowText(sizeof(void*) == 8 ? _T("x64") : _T("x86"));
        }
    }

    EVENT_MAP_BEGIN()
        EVENT_ID_COMMAND(1, OnClose)
        EVENT_NAME_COMMAND(L"btn_click", OnBtnClick)
        EVENT_NAME_COMMAND(L"btn_reset", OnBtnReset)
        EVENT_NAME_COMMAND(L"btn_mvc_shuffle", OnMvcShuffle)
        EVENT_NAME_COMMAND(L"btn_mvc_add", OnMvcAdd)
        EVENT_NAME_HANDLER(L"slider_demo", EventSliderPos::EventID, OnSliderPos)
        EVENT_NAME_HANDLER(L"mvc_lv", EventLVSelChanged::EventID, OnMvcSel)
    EVENT_MAP_END2(SHostWnd)

  private:
    int m_nClicks;
};
static int Fail(int nCode)
{
    return nCode;
}

/* 资源定位：Windows/Linux 默认把 mini.rc 编进可执行文件，由 PE 资源读取；
 * macOS 不使用可执行文件内嵌的 PE 资源，改为读取 .app bundle 下的 mini-res 目录；
 * Linux 未安装 windres 时同样回退到可执行文件同目录的 mini-res。 */
static SStringT GetMiniAppResDir()
{
#ifdef __APPLE__
    char szBundlePath[1024] = { 0 };
    if (GetAppleBundlePath(szBundlePath, sizeof(szBundlePath)))
        return SStringT(S_CA2T(szBundlePath)) + _T("/mini-res");
    return SStringT(_T("mini-res"));
#else
    TCHAR szModule[MAX_PATH] = { 0 };
    if (!GetModuleFileName(NULL, szModule, MAX_PATH))
        return SStringT(_T("mini-res"));
    SStringT strPath = szModule;
    const int nSlash = strPath.ReverseFind(PATH_SLASH);
    if (nSlash >= 0)
        strPath = strPath.Left(nSlash + 1);
    else
        strPath.Empty();
    return strPath + _T("mini-res");
#endif
}

/* DPI 支持：无系统边框 + 全部布局尺寸使用 dp 单位（UIDEF <unit defUnit="dp"/>），
 * 在窗口创建前开启进程 DPI 感知，再按系统 DPI 换算 scale 交给 SHostWnd::SetScale。
 * 布局与字体随 scale 重排，SVG 皮肤按 scale 光栅化，文字/图标在高分屏上保持矢量清晰。 */
typedef BOOL (WINAPI *PFN_SetProcessDPIAware)();

static int GetDemoScale()
{
    // DPI 感知必须在任何窗口创建之前声明，否则系统会对整窗做位图拉伸（发虚）。
    // 动态加载以兼容旧 SDK，且不新增导入表条目。
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    PFN_SetProcessDPIAware pfnDpiAware =
        (PFN_SetProcessDPIAware)GetProcAddress(hUser32, "SetProcessDPIAware");
    if (pfnDpiAware)
        pfnDpiAware();

    // MINI_DEMO_SCALE 环境变量可覆盖系统 DPI（验证缩放用），如 150 表示 150%。
    WCHAR szEnv[16] = { 0 };
    if (GetEnvironmentVariableW(L"MINI_DEMO_SCALE", szEnv, 16) > 0)
    {
        int nScale = _wtoi(szEnv);
        if (nScale >= 50 && nScale <= 400)
            return nScale;
    }

    HDC hdc = GetDC(NULL);
    int nDpi = hdc ? GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc)
        ReleaseDC(NULL, hdc);
    return nDpi ? MulDiv(nDpi, 100, 96) : 100;
}

static void ApplyDemoScale(SHostWnd &host, int nScale)
{
    if (nScale == 100)
        return;
    CRect rcWnd = host.GetWindowRect();
    int cx = rcWnd.Width() * nScale / 100;
    int cy = rcWnd.Height() * nScale / 100;
    // 居中到主屏工作区，避免放大后超出屏幕
    RECT rcWork = { 0, 0, 0, 0 };
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rcWork, 0);
    int left = rcWork.left + ((rcWork.right - rcWork.left) - cx) / 2;
    int top = rcWork.top + ((rcWork.bottom - rcWork.top) - cy) / 2;
    CRect rcNew(left, top, left + cx, top + cy);
    host.SetScale(nScale, &rcNew);
}

int WINAPI _tWinMain(HINSTANCE hInst, HINSTANCE, LPTSTR lpCmdLine, int)
{
    // mini 模式下注册哪些内容由业务层决定：传入框架提供的 mini 注册器
    // SObjectMiniRegister（32 类基础控件 + 基础皮肤/布局/插值器，动画不注册），
    // 业务层可从它派生补充或替换注册内容。
    SApplication app(hInst, _T("SOUI4HOST"), SObjectMiniRegister());
    SAppCfg cfg;
    cfg.SetRender(Render_Gdi)
        .SetImgDecoder(ImgDecoder_Stb);
#if defined(__APPLE__)
    cfg.SetAppResFile(GetMiniAppResDir());
#elif defined(ENABLE_BUILD_RESOURCE) || defined(_WIN32)
    cfg.SetAppResPeHandle(hInst);
#else
    cfg.SetAppResFile(GetMiniAppResDir());
#endif
    if (!cfg.DoConfig(&app))
        return Fail(1);

    CMiniDemoWnd wnd;
    // 无系统边框窗口：标题栏由布局里的 <caption> 绘制并处理拖动/双击最大化。
    if (!wnd.CreateEx(NULL, WS_POPUP | WS_CLIPCHILDREN, 0, 0, 0, 0, 0))
        return Fail(2);
    ApplyDemoScale(wnd, GetDemoScale());
    if (!wnd.FindChildByName(L"btn_click") || !wnd.FindChildByName(_T("txt_status"))
        || !wnd.FindChildByName(L"slider_demo") || !wnd.FindChildByName(_T("txt_size"))
        || !wnd.FindChildByName(_T("edit_demo")) || !wnd.FindChildByName(_T("tab_main"))
        || !wnd.FindChildByName(_T("cap_main")) || !wnd.FindChildByName2<SListView>(L"mvc_lv"))
        return Fail(3);
    wnd.InitDynamicInfo();
    wnd.ShowWindow(SW_SHOWNORMAL);

    int nRet = app.Run(wnd.m_hWnd);
    return nRet == 1 ? 0 : nRet;
}

#ifndef _WIN32
int main(int, char **)
{
    return _tWinMain(GetModuleHandle(NULL), NULL, NULL, SW_SHOWNORMAL);
}
#endif
