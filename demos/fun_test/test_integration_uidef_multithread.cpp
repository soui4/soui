/**
 * Multi-UI-thread startup regression for the SUiDef lock / private-UiDef TLS
 * rework (simulates 启程输入法 isserver3 without starting the IME).
 *
 * Shape of the test:
 *   - one process-wide SApplication + one shared ZIP resource package;
 *   - 10 UI threads, each with its own SOUI message loop (like CSvrConnection
 *     in isserver3), all started at roughly the same time;
 *   - every thread creates 2 SHostWnd instances from layouts that declare
 *     their OWN private string/color/skin resources inline under <SOUI>;
 *   - a barrier keeps all 20 hosts alive simultaneously. This is the exact
 *     pattern that serialized for ~10s when bPrivate appended to the GLOBAL
 *     UiDef list and held the lock for the owner's window lifetime;
 *   - a click on host A's button creates a child SHostWnd from the C++ event
 *     handler (EVENT_NAME_COMMAND, same pattern as isserver3 dialogs), adding
 *     a third private UiDef to that thread's TLS stack;
 *   - hosts are released one by one, and resource lookups must walk back down
 *     the TLS stack: child -> B -> A -> global.
 *
 * Resource package: demos/fun_test/mtuires.zip, built from demos/fun_test/mtuires/
 * (iserver3-style uires.idx + uidef/init.xml + values + layout). Regenerate with
 * a short python zipfile one-liner that walks mtuires/ into mtuires.zip.
 *
 * Notes:
 *   - SHostWnd hides a layout's local UiDef once parsing finishes by default.
 *     LocalUiDefGuard opts into the IME behaviour where it lives for the whole
 *     window lifetime.
 *   - SResProviderZip's CZipArchive is not re-entrant, so the ZIP is opened
 *     once on the main thread; SResProviderMgr serializes later reads.
 *   - Native window creation AND teardown are parallel: this is also the
 *     regression for the swinx X11 WM_DESTROY lock cycle (each thread used to
 *     hold its own window lock while EnumWindows locked the other threads'
 *     windows). All resource lookup/private-UiDef work is parallel too.
 *   - macOS is out of scope: AppKit only allows NSWindow creation on the main
 *     thread, so the test body returns success there without creating hosts.
 */

#include <souistd.h>
#include <commgr2.h>
#include <resprovider-zip/zipresprovider-param.h>
#include <gtest/gtest.h>
#include <windows.h>
#include <souitest/souitest.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifndef _WIN32
#include <dlfcn.h>
#endif

#include "common.h"

using namespace SOUI;

namespace {

const int kUiThreads = 10;
const DWORD kReadyTimeout = 10000;
const DWORD kJoinTimeout = 30000;

static bool hasDisplay()
{
#ifdef _WIN32
    return true;
#else
    const char *pszDisplay = getenv("DISPLAY");
    return pszDisplay && *pszDisplay;
#endif
}

/** swinx's X11 backend does not call XInitThreads(); make libX11 re-entrant
 *  before any connection is opened. Dynamically resolved to avoid a hard X11
 *  link dependency in fun_test. */
static void initX11Threads()
{
#ifndef _WIN32
    typedef int (*PFN_XInitThreads)(void);
    PFN_XInitThreads pfn = (PFN_XInitThreads)dlsym(RTLD_DEFAULT, "XInitThreads");
    if (pfn)
        pfn();
#endif
}

/** SHostWnd hides a layout's own UiDef once parsing finishes by default;
 *  the IME needs it alive for the whole window lifetime. */
struct LocalUiDefGuard
{
    LocalUiDefGuard() { SHostWnd::SetHideLocalUiDef(FALSE); }
    ~LocalUiDefGuard() { SHostWnd::SetHideLocalUiDef(TRUE); }
};

struct MTAppEnv
{
    SComMgr2 comMgr;
    SAutoRefPtr<IRenderFactory> renderFactory;
    SAutoRefPtr<IImgDecoderFactory> imgDecoder;
    SApplication *app;
    SAutoRefPtr<IResProvider> zipProvider;

    MTAppEnv() : app(NULL)
    {
        comMgr.CreateRender_GDI((IObjRef **)&renderFactory);
        if (renderFactory)
        {
            comMgr.CreateImgDecoder((IObjRef **)&imgDecoder);
            if (imgDecoder)
                renderFactory->SetImgDecoderFactory(imgDecoder);
        }
        app = new SApplication(renderFactory, NULL);
    }
    ~MTAppEnv()
    {
        delete app;
        imgDecoder = NULL;
        renderFactory = NULL;
        zipProvider = NULL;
    }

    BOOL loadZip()
    {
        if (!app || !renderFactory)
            return FALSE;
        if (!comMgr.CreateResProvider_ZIP((IObjRef **)&zipProvider))
            return FALSE;
        SStringT strZip = getSourceDir() + _T("/mtuires.zip");
        ZIPRES_PARAM param;
        ZipFile(&param, renderFactory, strZip.c_str(), NULL);
        if (!zipProvider->Init((WPARAM)&param, 0))
            return FALSE;
        // The default second argument loads mtuires.zip!uidef/init.xml, which
        // provides the global fallback values the private UiDefs must override.
        app->AddResProvider(zipProvider);
        return TRUE;
    }
};

class CChildUiHost : public SHostWnd
{
public:
    CChildUiHost() : SHostWnd("layout:WND_UI_CHILD") {}
};

/** Host A/B. EVENT_NAME_COMMAND mirrors isserver3's dialog pattern: the XML
 *  button has no script, the C++ handler creates and owns the child window. */
class CThreadUiHost : public SHostWnd
{
public:
    explicit CThreadUiHost(LPCSTR pszLayout)
        : SHostWnd(pszLayout), m_pChild(NULL), m_bChildCreated(FALSE)
    {
    }

    BOOL childCreated() const { return m_bChildCreated; }
    CChildUiHost *child() const { return m_pChild; }

    void OnSpawnChild()
    {
        if (m_pChild)
            return;
        CChildUiHost *pChild = new CChildUiHost;
        if (!pChild->Create(m_hWnd, 20, 20, 240, 80))
        {
            delete pChild;
            return;
        }
        m_pChild = pChild;
        m_bChildCreated = TRUE;
    }

    void DestroyChild()
    {
        if (m_pChild)
        {
            m_pChild->DestroyWindow();
            delete m_pChild;
            m_pChild = NULL;
        }
    }

    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_spawn", OnSpawnChild)
    EVENT_MAP_END2(SHostWnd)

    BEGIN_MSG_MAP_EX(CThreadUiHost)
        CHAIN_MSG_MAP(SHostWnd)
    END_MSG_MAP()

private:
    CChildUiHost *m_pChild;
    BOOL m_bChildCreated;
};

struct UiThreadCtx
{
    int index;
    volatile LONG *pCreated;
    HANDLE hAllCreated;
    HANDLE hGo;
    BOOL ok;
    char error[256];
};

static void setError(UiThreadCtx *ctx, const char *pszMsg)
{
    if (ctx->error[0] == 0)
        _snprintf(ctx->error, sizeof(ctx->error), "%s", pszMsg);
}

static void checkThat(UiThreadCtx *ctx, BOOL bCond, const char *pszMsg)
{
    if (!bCond)
        setError(ctx, pszMsg);
}

static DWORD WINAPI uiThreadWorker(LPVOID lp)
{
    UiThreadCtx *ctx = (UiThreadCtx *)lp;
    SApplication *app = SApplication::getSingletonPtr();
    SUiDef *uid = SUiDef::getSingletonPtr();

    CThreadUiHost hostA("layout:WND_UI_A");
    CThreadUiHost hostB("layout:WND_UI_B");
    SAutoRefPtr<IMessageLoop> msgLoop;
    BOOL bLoopAdded = FALSE;
    int nResult = 1;

    do
    {
        if (!app || !uid)
        {
            setError(ctx, "SApplication/SUiDef singleton missing");
            break;
        }

        // isserver3: each IPC connection thread owns its own message loop.
        if (FAILED(app->GetMsgLoopFactory()->CreateMsgLoop(&msgLoop, NULL)) || !msgLoop)
        {
            setError(ctx, "CreateMsgLoop failed");
            break;
        }
        if (!app->AddMsgLoop(msgLoop))
        {
            setError(ctx, "AddMsgLoop failed");
            break;
        }
        bLoopAdded = TRUE;

        // Two hosts on this thread; InitFromXml pushes a private UiDef built
        // from each layout node, so the TLS stack order is [A, B].
        HWND hWndA = hostA.CreateEx(NULL, WS_POPUP, 0,
            60 + ctx->index * 2, 60, 320, 140);
        if (!hWndA)
        {
            setError(ctx, "create host A failed");
            break;
        }
        HWND hWndB = hostB.CreateEx(NULL, WS_POPUP, 0,
            60 + ctx->index * 2, 260, 320, 100);
        if (!hWndB)
        {
            setError(ctx, "create host B failed");
            break;
        }

        checkThat(ctx, uid->GetString(SStringW(L"@string/thread_owner")) == SStringW(L"private-B"),
            "top private UiDef after two hosts is not B");
        checkThat(ctx, uid->GetColor(SStringW(L"@color/thread_mark")) == (COLORREF)0xFF00FF00,
            "B private color not resolved");
        checkThat(ctx, uid->GetSkin(SStringW(L"skin_btn_b"), 100) != NULL,
            "B private skin not resolved");

        // Barrier: all 2*N windows must coexist. With the old global lock the
        // first thread held it for its whole window lifetime and the rest
        // never got here.
        if (InterlockedIncrement(ctx->pCreated) == kUiThreads)
            SetEvent(ctx->hAllCreated);
        if (WaitForSingleObject(ctx->hGo, kReadyTimeout) != WAIT_OBJECT_0)
        {
            setError(ctx, "co-existence barrier timed out (global lock hold?)");
            break;
        }

        // Framework-level click: WM_LBUTTONDOWN/UP through SWindow::SSendMessage
        // fires the C++ handler without touching libX11's global capture state.
        SWindow *pBtn = hostA.FindChildByName("btn_spawn");
        if (!pBtn)
        {
            setError(ctx, "btn_spawn not found in host A");
            break;
        }
        SouiTest::mouseClick(pBtn);

        checkThat(ctx, hostA.childCreated() && hostA.child() && hostA.child()->IsWindow(),
            "button click did not create the child SHostWnd");
        checkThat(ctx, uid->GetString(SStringW(L"@string/thread_owner")) == SStringW(L"private-Child"),
            "child private UiDef is not on top");
        checkThat(ctx, uid->GetColor(SStringW(L"@color/thread_mark")) == (COLORREF)0xFF00FFFF,
            "child private color not resolved");

        // Release separately, in reverse order, and watch the TLS stack unwind:
        // child -> B -> A -> global. All 10 UI threads tear down in parallel:
        // this also exercises swinx's cross-thread WM_DESTROY fix.
        hostA.DestroyChild();
        checkThat(ctx, uid->GetString(SStringW(L"@string/thread_owner")) == SStringW(L"private-B"),
            "pop(child) did not reveal host B's UiDef");

        hostB.DestroyWindow();
        checkThat(ctx, uid->GetString(SStringW(L"@string/thread_owner")) == SStringW(L"private-A"),
            "pop(B) did not reveal host A's UiDef");
        checkThat(ctx, uid->GetColor(SStringW(L"@color/thread_mark")) == (COLORREF)0xFFFF0000,
            "A private color not resolved after pop(B)");

        hostA.DestroyWindow();
        checkThat(ctx, uid->GetString(SStringW(L"@string/thread_owner")) == SStringW(L"global-owner"),
            "pop(A) did not reveal the global UiDef");

        nResult = ctx->error[0] ? 0 : 1;
    } while (0);

    hostA.DestroyChild();
    if (hostB.IsWindow())
        hostB.DestroyWindow();
    if (hostA.IsWindow())
        hostA.DestroyWindow();
    if (bLoopAdded && app)
        app->RemoveMsgLoop();
    msgLoop = NULL;
    STls::Cleanup(); // workers that used private UiDefs must clean their TLS
    ctx->ok = (nResult == 1);
    return (DWORD)nResult;
}

} // namespace

TEST(soui_uidef_mt, ten_ui_threads_create_hosts_and_child)
{
#if defined(__APPLE__)
    // AppKit 要求 NSWindow 只能在主线程初始化；这个用例故意让 10 个工作线程
    // 各自创建宿主窗口，macOS 上属于不支持的用法，不纳入测试范围。
    SUCCEED() << "multi-UI-thread native window test is Windows/Linux only";
    return;
#endif
    if (!hasDisplay())
    {
        SUCCEED() << "no display connection; native SHostWnd test skipped";
        return;
    }
    initX11Threads();

    LocalUiDefGuard localUiDef;
    MTAppEnv env;
    ASSERT_TRUE(env.renderFactory);
    ASSERT_TRUE(env.app);
    ASSERT_TRUE(env.loadZip()) << "cannot open mtuires.zip";

    SUiDef *uid = SUiDef::getSingletonPtr();
    ASSERT_TRUE(uid);
    EXPECT_EQ(uid->GetString(SStringW(L"@string/thread_owner")), SStringW(L"global-owner"));
    EXPECT_EQ(uid->GetColor(SStringW(L"@color/thread_mark")), (COLORREF)0xFF0000FF);

    volatile LONG created = 0;
    HANDLE hAllCreated = ::CreateEvent(NULL, TRUE, FALSE, NULL);
    HANDLE hGo = ::CreateEvent(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(hAllCreated && hGo);

    UiThreadCtx ctxs[kUiThreads];
    HANDLE threads[kUiThreads];
    memset(ctxs, 0, sizeof(ctxs));
    memset(threads, 0, sizeof(threads));

    DWORD t0 = GetTickCount();
    for (int i = 0; i < kUiThreads; ++i)
    {
        ctxs[i].index = i;
        ctxs[i].pCreated = &created;
        ctxs[i].hAllCreated = hAllCreated;
        ctxs[i].hGo = hGo;
        threads[i] = ::CreateThread(NULL, 0, uiThreadWorker, &ctxs[i], 0, NULL);
        ASSERT_TRUE(threads[i]);
    }

    DWORD dwWait = ::WaitForSingleObject(hAllCreated, kReadyTimeout);
    BOOL bAllCreated = (dwWait == WAIT_OBJECT_0);

    // Original symptom: a main-thread resource read blocked for ~10s while
    // UI threads held the global UiDef lock across their windows.
    DWORD tRead = GetTickCount();
    EXPECT_EQ(uid->GetString(SStringW(L"@string/thread_owner")), SStringW(L"global-owner"));
    DWORD readMs = GetTickCount() - tRead;
    EXPECT_LT(readMs, 2000u) << "global lookup blocked by a private UiDef owner";

    ::SetEvent(hGo); // release the barrier even on timeout so threads can exit

    for (int i = 0; i < kUiThreads; ++i)
    {
        if (threads[i])
        {
            EXPECT_EQ(::WaitForSingleObject(threads[i], kJoinTimeout), (DWORD)WAIT_OBJECT_0)
                << "UI thread " << i << " did not exit";
            ::CloseHandle(threads[i]);
        }
    }
    DWORD elapsed = GetTickCount() - t0;

    EXPECT_TRUE(bAllCreated)
        << "only " << (int)InterlockedExchangeAdd(&created, 0) << "/" << kUiThreads
        << " threads reached the window co-existence barrier";

    for (int i = 0; i < kUiThreads; ++i)
        EXPECT_TRUE(ctxs[i].ok) << "UI thread " << i << ": " << ctxs[i].error;

    EXPECT_EQ(uid->GetString(SStringW(L"@string/thread_owner")), SStringW(L"global-owner"));
    EXPECT_EQ(uid->GetColor(SStringW(L"@color/thread_mark")), (COLORREF)0xFF0000FF);

    ::CloseHandle(hAllCreated);
    ::CloseHandle(hGo);

    SUCCEED() << "10 UI threads, 20 hosts + 10 children, elapsed ms: " << elapsed;
}
