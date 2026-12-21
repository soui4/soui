/**
 * SUiDef private-UiDef (TLS) regression tests.
 *
 * A private UiDef (PushUiDefInfo(p, TRUE)), used by SHostWnd's local skin and
 * by SUiDefInfo::Init2's in-package self reference, used to be appended to a
 * GLOBAL UiDef list and its critical section held for the owner's whole
 * window lifetime. Ten UI threads rebuilding an IME therefore serialized for
 * ~10s. Private UiDefs now live in a thread-local stack: visible only to the
 * pushing thread, looked up before the global list, with no cross-thread
 * lock hold.
 *
 * Cases below prove: thread isolation, no cross-thread blocking, private
 * precedence over global, and fallback after Pop.
 */

#include <souistd.h>
#include <res.mgr/SUiDef.h>
#include <gtest/gtest.h>
#include "common.h"

#include <cstring>
#include <windows.h>

using namespace SOUI;

// Build a minimal headless application so SUiDef's singleton exists.
struct LockTestApp
{
    SComMgr2 comMgr;
    SAutoRefPtr<IRenderFactory> renderFactory;
    SApplication *app;

    LockTestApp()
    {
        comMgr.CreateRender_GDI((IObjRef **)&renderFactory);
        app = new SApplication(renderFactory, NULL);
    }
    ~LockTestApp()
    {
        delete app;
        renderFactory = NULL;
    }
};

// Create a real IUiDefInfo and inject one named color through the public
// SNamedValue::Init(SXmlNode), which iterates the node's CHILDREN using each
// child's element name as the resource name and its "value" attribute.
// COLORREF is 0x00BBGGRR (RGBA macro used by SColorParser).
static IUiDefInfo *MakeUiDefWithColor(COLORREF value)
{
    IUiDefInfo *pUiDef = SUiDef::CreateUiDefInfo();
    char xml[256];
    _snprintf(xml, sizeof(xml), "<colors><tls_color value=\"#%02x%02x%02x\"/></colors>",
             (unsigned)GetRValue(value), (unsigned)GetGValue(value), (unsigned)GetBValue(value));
    SXmlDoc doc;
    if (!doc.load_buffer(xml, strlen(xml), xml_parse_default, enc_utf8))
        return pUiDef;
    pUiDef->GetNamedColor().Init(doc.root().child(L"colors"));
    return pUiDef;
}

// Build a UiDef and inject named string/font/color directly through the
// public SNamedValue::Init(SXmlNode) (which iterates the node's children),
// avoiding Init2's root-node conventions. Values encode the tag
// ("G"=global / "P"=private).
static IUiDefInfo *MakeUiDefWithResources(const char *tag)
{
    IUiDefInfo *pUiDef = SUiDef::CreateUiDefInfo();
    char buf[256];

    _snprintf(buf, sizeof(buf), "<strings><tls_str value=\"str_%s\"/></strings>", tag);
    SXmlDoc docStr;
    if (docStr.load_buffer(buf, strlen(buf), xml_parse_default, enc_utf8))
        pUiDef->GetNamedString().Init(docStr.root().child(L"strings"));

    _snprintf(buf, sizeof(buf), "<fonts><tls_font value=\"font_%s\"/></fonts>", tag);
    SXmlDoc docFont;
    if (docFont.load_buffer(buf, strlen(buf), xml_parse_default, enc_utf8))
        pUiDef->GetNamedFont().Init(docFont.root().child(L"fonts"));

    _snprintf(buf, sizeof(buf), "<colors><tls_color value=\"#010203\"/></colors>");
    SXmlDoc docColor;
    if (docColor.load_buffer(buf, strlen(buf), xml_parse_default, enc_utf8))
        pUiDef->GetNamedColor().Init(docColor.root().child(L"colors"));
    return pUiDef;
}

// Worker parameters: pushes its own private UiDef, signals ready, waits for
// the main thread to resolve the same color name, then reports what it saw.
struct PrivateWorkerCtx
{
    HANDLE hReady;
    HANDLE hGo;
    HANDLE hDone;
    COLORREF ownValue;    // value the worker sees from its own private UiDef
    COLORREF afterPopValue; // value the worker sees after popping its private UiDef
    DWORD pushElapsedMs;
};

static DWORD WINAPI private_uidef_worker(LPVOID p)
{
    PrivateWorkerCtx *ctx = (PrivateWorkerCtx *)p;
    SUiDef *pUiDef = SUiDef::getSingletonPtr();

    DWORD t0 = GetTickCount();
    IUiDefInfo *pPrivate = MakeUiDefWithColor(RGB(0x01,0x02,0x03));
    if (!pPrivate)
    {
        SetEvent(ctx->hReady);
        SetEvent(ctx->hDone);
        return 1;
    }
    pUiDef->PushUiDefInfo(pPrivate, TRUE);
    ctx->pushElapsedMs = GetTickCount() - t0;
    pPrivate->Release();

    SetEvent(ctx->hReady);
    WaitForSingleObject(ctx->hGo, 5000);
    ctx->ownValue = pUiDef->GetColor(L"@color/tls_color");

    pUiDef->PopUiDefInfo(NULL, TRUE);
    ctx->afterPopValue = pUiDef->GetColor(L"@color/tls_color");

    STls::Cleanup(); // contract: a worker cleans its own TLS before exit
    SetEvent(ctx->hDone);
    return 0;
}

TEST(soui_uidef_tls, private_uidef_is_thread_local)
{
    LockTestApp env;
    ASSERT_TRUE(env.renderFactory);
    SUiDef *pUiDef = SUiDef::getSingletonPtr();
    ASSERT_TRUE(pUiDef);

    // A global UiDef defines tls_color as #AABBCC; the worker's private one
    // defines it as #010203. Each thread must see its own value.
    IUiDefInfo *pGlobal = MakeUiDefWithColor(RGB(0xAA,0xBB,0xCC));
    ASSERT_TRUE(pGlobal);
    pUiDef->SetUiDef(pGlobal, false);
    pGlobal->Release();
    EXPECT_EQ(pUiDef->GetColor(L"@color/tls_color"), (COLORREF)0xFFCCBBAA);

    PrivateWorkerCtx ctx = {0};
    ctx.hReady = CreateEvent(NULL, FALSE, FALSE, NULL);
    ctx.hGo = CreateEvent(NULL, FALSE, FALSE, NULL);
    ctx.hDone = CreateEvent(NULL, FALSE, FALSE, NULL);
    ASSERT_TRUE(ctx.hReady && ctx.hGo && ctx.hDone);

    HANDLE th = CreateThread(NULL, 0, private_uidef_worker, &ctx, 0, NULL);
    ASSERT_TRUE(th);
    ASSERT_EQ(WaitForSingleObject(ctx.hReady, 5000), WAIT_OBJECT_0);

    // Main thread has NO private UiDef, so it must see the global value even
    // while the worker holds its own private UiDef.
    EXPECT_EQ(pUiDef->GetColor(L"@color/tls_color"), (COLORREF)0xFFCCBBAA);

    SetEvent(ctx.hGo);
    ASSERT_EQ(WaitForSingleObject(ctx.hDone, 5000), WAIT_OBJECT_0);
    WaitForSingleObject(th, 5000);

    // Worker sees its own private value, then the global value after Pop.
    EXPECT_EQ(ctx.ownValue, (COLORREF)0xFF030201);
    EXPECT_EQ(ctx.afterPopValue, (COLORREF)0xFFCCBBAA);

    CloseHandle(th);
    CloseHandle(ctx.hReady);
    CloseHandle(ctx.hGo);
    CloseHandle(ctx.hDone);
}

TEST(soui_uidef_tls, private_push_does_not_block_other_thread)
{
    LockTestApp env;
    ASSERT_TRUE(env.renderFactory);
    SUiDef *pUiDef = SUiDef::getSingletonPtr();
    ASSERT_TRUE(pUiDef);

    IUiDefInfo *pGlobal = MakeUiDefWithColor(RGB(0xAA,0xBB,0xCC));
    ASSERT_TRUE(pGlobal);
    pUiDef->SetUiDef(pGlobal, false);
    pGlobal->Release();

    PrivateWorkerCtx ctx = {0};
    ctx.hReady = CreateEvent(NULL, FALSE, FALSE, NULL);
    ctx.hGo = CreateEvent(NULL, FALSE, FALSE, NULL);
    ctx.hDone = CreateEvent(NULL, FALSE, FALSE, NULL);
    ASSERT_TRUE(ctx.hReady && ctx.hGo && ctx.hDone);

    DWORD t0 = GetTickCount();
    HANDLE th = CreateThread(NULL, 0, private_uidef_worker, &ctx, 0, NULL);
    ASSERT_TRUE(th);
    ASSERT_EQ(WaitForSingleObject(ctx.hReady, 5000), WAIT_OBJECT_0);

    // The worker holds a private UiDef "for its window lifetime" (here until
    // hGo). A main-thread read must complete promptly; with the old scheme
    // this blocked on the global lock the worker held across its window.
    DWORD tRead = GetTickCount();
    EXPECT_EQ(pUiDef->GetColor(L"@color/tls_color"), (COLORREF)0xFFCCBBAA);
    DWORD readElapsed = GetTickCount() - tRead;
    EXPECT_LT(readElapsed, 1000u);

    SetEvent(ctx.hGo);
    ASSERT_EQ(WaitForSingleObject(ctx.hDone, 5000), WAIT_OBJECT_0);
    WaitForSingleObject(th, 5000);

    CloseHandle(th);
    CloseHandle(ctx.hReady);
    CloseHandle(ctx.hGo);
    CloseHandle(ctx.hDone);
}

TEST(soui_uidef_tls, private_uidef_precedes_global_on_owner)
{
    LockTestApp env;
    ASSERT_TRUE(env.renderFactory);
    SUiDef *pUiDef = SUiDef::getSingletonPtr();
    ASSERT_TRUE(pUiDef);

    IUiDefInfo *pGlobal = MakeUiDefWithColor(RGB(0xAA,0xBB,0xCC));
    ASSERT_TRUE(pGlobal);
    pUiDef->SetUiDef(pGlobal, false);
    pGlobal->Release();

    IUiDefInfo *pPrivate = MakeUiDefWithColor(RGB(0x01,0x02,0x03));
    ASSERT_TRUE(pPrivate);
    pUiDef->PushUiDefInfo(pPrivate, TRUE);
    pPrivate->Release();

    EXPECT_EQ(pUiDef->GetColor(L"@color/tls_color"), (COLORREF)0xFF030201);

    ASSERT_TRUE(pUiDef->PopUiDefInfo(NULL, TRUE));
    EXPECT_EQ(pUiDef->GetColor(L"@color/tls_color"), (COLORREF)0xFFCCBBAA);
}

// A private UiDef is built lazily by SHostWnd::InitFromXml via Init2, whose
// <skin> section calls SSkinPool::LoadSkins. LoadSkins must not publish the
// half-built pool into the process-wide skin-pool registry: another thread
// resolving a private skin of its own could otherwise see (and serialize on)
// this thread's still-loading private pool. Same-thread self references
// inside the pool must keep working while loading.
namespace {

struct LoadingSkinGate
{
    volatile LONG calls;
    HANDLE hBlocked;
    HANDLE hRelease;
    BOOL selfLookupOk;
};

LoadingSkinGate *s_pLoadingSkinGate = NULL;

// Blocks the second skin creation inside LoadSkins, after the first skin has
// already been inserted into the pool under construction. Returning NULL lets
// SApplication fall back to the registered factory.
IObject *blockingCreateObject(const IApplication *, LPCWSTR pszName, SObjectType nType)
{
    LoadingSkinGate *pGate = s_pLoadingSkinGate;
    if (!pGate || nType != Skin || !pszName || wcscmp(pszName, L"colorrect") != 0)
        return NULL;
    LONG n = InterlockedIncrement(&pGate->calls);
    if (n == 2)
    {
        // Same-thread lookup during LoadSkins must see the first skin.
        pGate->selfLookupOk = (GETUIDEF->GetSkin(L"skin_loading_first", 100) != NULL);
        SetEvent(pGate->hBlocked);
        WaitForSingleObject(pGate->hRelease, 10000);
    }
    return NULL;
}

struct LoadingSkinWorkerCtx
{
    LoadingSkinGate *gate;
    BOOL ok;
};

static DWORD WINAPI loading_skin_worker(LPVOID lp)
{
    LoadingSkinWorkerCtx *ctx = (LoadingSkinWorkerCtx *)lp;
    static const char kXml[] = "<uidef><skin>"
                               "<colorrect name=\"skin_loading_first\" normal=\"#ff0000\"/>"
                               "<colorrect name=\"skin_loading_second\" normal=\"#00ff00\"/>"
                               "</skin></uidef>";
    SXmlDoc doc;
    if (!doc.load_buffer(kXml, strlen(kXml), xml_parse_default, enc_utf8))
        return 1;
    SXmlNode node = doc.root().child(L"uidef");
    if (!node)
        return 1;
    IUiDefInfo *pUiDef = SUiDef::CreateUiDefInfo();
    if (!pUiDef)
        return 1;
    UINT nRet = pUiDef->Init2(&node, FALSE, NULL);
    pUiDef->Release();
    STls::Cleanup(); // contract: a worker that used private UiDefs cleans TLS
    ctx->ok = (nRet & UDI_SKIN) != 0;
    return 0;
}

} // namespace

TEST(soui_uidef_tls, private_skin_pool_hidden_from_other_threads_while_loading)
{
    LockTestApp env;
    ASSERT_TRUE(env.renderFactory);
    ASSERT_TRUE(env.app);
    SUiDef *pUiDef = SUiDef::getSingletonPtr();
    ASSERT_TRUE(pUiDef);

    LoadingSkinGate gate;
    ZeroMemory(&gate, sizeof(gate));
    gate.hBlocked = CreateEvent(NULL, FALSE, FALSE, NULL);
    gate.hRelease = CreateEvent(NULL, FALSE, FALSE, NULL);
    ASSERT_TRUE(gate.hBlocked && gate.hRelease);

    LoadingSkinWorkerCtx ctx;
    ZeroMemory(&ctx, sizeof(ctx));
    ctx.gate = &gate;

    s_pLoadingSkinGate = &gate;
    env.app->SetCreateObjectCallback(blockingCreateObject);
    HANDLE th = CreateThread(NULL, 0, loading_skin_worker, &ctx, 0, NULL);
    ASSERT_TRUE(th);
    ASSERT_EQ(WaitForSingleObject(gate.hBlocked, 5000), WAIT_OBJECT_0);

    // The worker has inserted skin_loading_first into its private UiDef's
    // pool and is blocked before finishing the load. This thread must not see
    // that half-built private pool.
    EXPECT_TRUE(pUiDef->GetSkin(L"skin_loading_first", 100) == NULL);
    EXPECT_TRUE(gate.selfLookupOk);

    SetEvent(gate.hRelease);
    ASSERT_EQ(WaitForSingleObject(th, 5000), WAIT_OBJECT_0);
    EXPECT_TRUE(ctx.ok);

    env.app->SetCreateObjectCallback(NULL);
    s_pLoadingSkinGate = NULL;

    CloseHandle(th);
    CloseHandle(gate.hBlocked);
    CloseHandle(gate.hRelease);
}

// Covers the remaining SUiDefLookup-based lookups (GetString/GetFontDesc)
// plus GetColor, proving private-precedence and global-fallback hold for
// every named resource type that shares the lazy-lock lookup iterator.
TEST(soui_uidef_tls, all_named_lookups_prefer_private_then_fallback)
{
    LockTestApp env;
    ASSERT_TRUE(env.renderFactory);
    SUiDef *pUiDef = SUiDef::getSingletonPtr();
    ASSERT_TRUE(pUiDef);

    IUiDefInfo *pGlobal = MakeUiDefWithResources("G");
    ASSERT_TRUE(pGlobal);
    pUiDef->SetUiDef(pGlobal, false);
    pGlobal->Release();

    // No private UiDef: every lookup must resolve the global values.
    EXPECT_EQ(pUiDef->GetString(L"@string/tls_str"), SStringW(L"str_G"));
    EXPECT_EQ(pUiDef->GetFontDesc(L"@font/tls_font"), SStringW(L"font_G"));
    EXPECT_EQ(pUiDef->GetColor(L"@color/tls_color"), (COLORREF)0xFF030201);

    // Private UiDef overrides the same names.
    IUiDefInfo *pPrivate = MakeUiDefWithResources("P");
    ASSERT_TRUE(pPrivate);
    pUiDef->PushUiDefInfo(pPrivate, TRUE);
    pPrivate->Release();

    EXPECT_EQ(pUiDef->GetString(L"@string/tls_str"), SStringW(L"str_P"));
    EXPECT_EQ(pUiDef->GetFontDesc(L"@font/tls_font"), SStringW(L"font_P"));

    ASSERT_TRUE(pUiDef->PopUiDefInfo(NULL, TRUE));
    EXPECT_EQ(pUiDef->GetString(L"@string/tls_str"), SStringW(L"str_G"));
    EXPECT_EQ(pUiDef->GetFontDesc(L"@font/tls_font"), SStringW(L"font_G"));
}
