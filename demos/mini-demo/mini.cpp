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
    SStringW strName;
    SStringW strKind;
    SStringW strStat;
    int nScore;
};

static const int kMaxRows = 16;
static MiniRow g_rows[kMaxRows];
static int g_nRowCount = 0;
static int g_nExtraSeq = 0;

static void AppendRow(const SStringW &strName, const SStringW &strKind, int nScore, const SStringW &strStat)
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
    AppendRow(L"GDI 渲染器", L"RENDER_GDI · 默认启用", 100, L"已启用");
    AppendRow(L"STB 图像解码", L"IMGDECODER_STB · 默认启用", 100, L"已启用");
    AppendRow(L"ZIP 资源提供器", L"RES_ZIP · 默认启用", 100, L"已启用");
    AppendRow(L"系统 RichEdit", L"edit → SRichEdit · 系统组件", 95, L"系统");
    AppendRow(L"标题栏 Caption", L"SCaption · 拖动与关闭按钮", 90, L"内置");
    AppendRow(L"页签控件", L"STabCtrl · 四态页签切换", 88, L"内置");
    AppendRow(L"MVC 列表", L"SListView · 行模板回收复用", 92, L"内置");
    AppendRow(L"滑块与进度", L"SSliderBar · 拖动联动", 84, L"内置");
    AppendRow(L"Lua 脚本", L"SCRIPT_LUA · 按需开启", 45, L"可选");
    AppendRow(L"Skia 渲染", L"RENDER_SKIA · 按需开启", 55, L"可选");
    AppendRow(L"7z 资源", L"RES_7ZIP · 按需开启", 35, L"可选");
    AppendRow(L"网络组件", L"HTTPCLIENT · 按需开启", 30, L"可选");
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
        SWindow *p = pItem->FindChildByName(L"item_initial");
        if (p)
            p->SetWindowText(row.strName.Left(1));
        p = pItem->FindChildByName(L"item_name");
        if (p)
            p->SetWindowText(row.strName);
        p = pItem->FindChildByName(L"item_kind");
        if (p)
            p->SetWindowText(row.strKind);
        p = pItem->FindChildByName(L"item_stat");
        if (p)
            p->SetWindowText(row.strStat);
        SProgress *pScore = sobj_cast<SProgress>(pItem->FindChildByName(L"item_score"));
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

    void SetStatus(const SStringW &strStatus)
    {
        SWindow *pText = FindChildByName(L"txt_status");
        if (pText)
            pText->SetWindowText(strStatus);
    }

    void UpdateSlider(int nPos)
    {
        SWindow *pText = FindChildByName(L"txt_slider");
        if (pText)
        {
            SStringW str;
            str.Format(L"%d%%", nPos);
            pText->SetWindowText(str);
        }
        SProgress *pProg = sobj_cast<SProgress>(FindChildByName(L"prog_demo"));
        if (pProg)
            pProg->SetValue(nPos);
    }

    void OnBtnClick()
    {
        ++m_nClicks;
        SWindow *pBtn = FindChildByName(L"btn_click");
        if (pBtn)
        {
            SStringW str;
            str.Format(L"点击计数 %d", m_nClicks);
            pBtn->SetWindowText(str);
        }
        SStringW strStatus;
        strStatus.Format(L"主按钮已点击 %d 次 · 全静态单文件运行中", m_nClicks);
        SetStatus(strStatus);
    }

    void OnBtnReset()
    {
        m_nClicks = 0;
        SWindow *pBtn = FindChildByName(L"btn_click");
        if (pBtn)
            pBtn->SetWindowText(L"点击计数 0");
        SSliderBar *pSlider = sobj_cast<SSliderBar>(FindChildByName(L"slider_demo"));
        if (pSlider)
            pSlider->SetValue(72);
        UpdateSlider(72);
        SetStatus(L"已重置 · 点击按钮、拖动滑块或切换选项");
    }

    void OnSliderPos(IEvtArgs *pEvt)
    {
        EventSliderPos *pEvt2 = sobj_cast<EventSliderPos>(pEvt);
        if (!pEvt2)
            return;
        UpdateSlider(pEvt2->nPos);
        SStringW strStatus;
        strStatus.Format(L"滑块位置 %d%% · 进度条同步更新", pEvt2->nPos);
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
        SWindow *pText = FindChildByName(L"mvc_status");
        if (!pText)
            return;
        SListView *pLv = FindChildByName2<SListView>(L"mvc_lv");
        int nSel = pLv ? pLv->GetSel() : -1;
        SStringW str;
        if (nSel >= 0 && nSel < g_nRowCount)
            str.Format(L"共 %d 项 · 已选中：%s", g_nRowCount, g_rows[nSel].strName.c_str());
        else
            str.Format(L"共 %d 项 · 点击列表行查看选中状态", g_nRowCount);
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
            SWindow *pText = FindChildByName(L"mvc_status");
            if (pText)
                pText->SetWindowText(L"已达到演示上限 16 行");
            return;
        }
        ++g_nExtraSeq;
        SStringW strName;
        strName.Format(L"新增条目 %d", g_nExtraSeq);
        AppendRow(strName, L"CUSTOM_ROW · 运行时追加", 60 + (g_nExtraSeq * 7) % 35, L"新增");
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
            SWindow *pText = FindChildByName(L"txt_size");
            if (pText)
            {
                int nCent = (int)((ullSize * 100 + 524288) / 1048576);
                SStringW strSize;
                strSize.Format(L"%d.%02d MiB", nCent / 100, nCent % 100);
                pText->SetWindowText(strSize);
            }
            SProgress *pBudget = sobj_cast<SProgress>(FindChildByName(L"prog_budget"));
            if (pBudget)
            {
                int nPct = (int)(ullSize * 100 / (1536ULL * 1024ULL)); // 预算 1.50 MiB
                if (nPct > 100)
                    nPct = 100;
                pBudget->SetValue(nPct);
            }
        }
        SWindow *pArch = FindChildByName(L"txt_arch");
        if (pArch)
        {
#ifdef _WIN64
            pArch->SetWindowText(L"x64");
#else
            pArch->SetWindowText(L"x86");
#endif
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

#ifdef _WIN32
static DWORD WINAPI SmokeCloseProc(LPVOID param)
{
    Sleep(600);
    PostMessageW((HWND)param, WM_CLOSE, 0, 0);
    return 0;
}
#endif

static int Fail(int nCode)
{
    return nCode;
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
        .SetImgDecoder(ImgDecoder_Stb)
        .SetAppResPeHandle(hInst);
    if (!cfg.DoConfig(&app))
        return Fail(1);

    CMiniDemoWnd wnd;
    // 无系统边框窗口：标题栏由布局里的 <caption> 绘制并处理拖动/双击最大化。
    if (!wnd.CreateEx(NULL, WS_POPUP | WS_CLIPCHILDREN, 0, 0, 0, 0, 0))
        return Fail(2);
    ApplyDemoScale(wnd, GetDemoScale());
    if (!wnd.FindChildByName(L"btn_click") || !wnd.FindChildByName(L"txt_status")
        || !wnd.FindChildByName(L"slider_demo") || !wnd.FindChildByName(L"txt_size")
        || !wnd.FindChildByName(L"edit_demo") || !wnd.FindChildByName(L"tab_main")
        || !wnd.FindChildByName(L"cap_main") || !wnd.FindChildByName2<SListView>(L"mvc_lv"))
        return Fail(3);
    wnd.InitDynamicInfo();
    wnd.ShowWindow(SW_SHOWNORMAL);

#ifdef _WIN32
    if (lpCmdLine && _tcsstr(lpCmdLine, _T("--smoke")))
    {
        DWORD dwThreadId = 0;
        CreateThread(NULL, 0, SmokeCloseProc, (LPVOID)wnd.m_hWnd, 0, &dwThreadId);
    }
#else
    (void)lpCmdLine;
#endif
    int nRet = app.Run(wnd.m_hWnd);
    // SHostWnd 在主窗口销毁时以 Quit(1) 结束消息循环；对外统一返回 0 表示正常退出。
    return nRet == 1 ? 0 : nRet;
}

#ifndef _WIN32
int main(int, char **)
{
    return _tWinMain(GetModuleHandle(NULL), NULL, NULL, SW_SHOWNORMAL);
}
#endif
