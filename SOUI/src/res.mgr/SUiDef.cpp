#include "include/souistd.h"
#include "res.mgr/SUiDef.h"
#include "helper/SplitString.h"
#include "helper/SAutoBuf.h"
#include "helper/STls.h"

SNSBEGIN

// Thread-local stack of private UiDefs. A private UiDef (pushed with
// bPrivate=TRUE) belongs to the calling thread only: it is looked up before
// the global list but is never visible to other threads. This replaces the
// old scheme where a private UiDef was appended to the global list and its
// critical section was held for the owner's whole window lifetime, which
// serialized every UI thread during IME restart.
//
// STls::Set is idempotent per slot and allocates the slot lazily, so a thread
// that never owns a private UiDef allocates nothing. STls remains only as the
// cleanup registry: STls::Cleanup releases stacks left behind by a thread
// that exits without popping them (as SApplication does).
static STlsId s_tlsPrivateUiDefs = 0;

typedef SList<IUiDefInfo *> SUiDefStack;

// Hot-path cache of the current thread's stack. STls::Get takes a process-wide
// mutex and scans a tid-keyed list, which is too expensive to run on every
// resource lookup. This compiler TLS variable is a plain thread-local read and
// is authoritative for the active stack: a new thread that reuses an old
// thread id starts with NULL instead of observing the previous thread's STls
// entry. STls is kept in sync only so Cleanup can still release the stack.
//
// A bare-metal FreeRTOS image is linked by arm-none-eabi, whose newlib does not
// provide __aeabi_read_tp: compiler TLS leaves an undefined symbol and a
// dangerous relocation there (exactly what the QEMU gate reports).  Bare metal
// runs the UI on a single task, so fall back to the STls tid-keyed registry --
// semantically equivalent, and already kept in sync with the compiler-TLS
// cache by the code below.  The hosted simulator defines FREERTOS_HOST and
// keeps the fast compiler TLS path.
#if defined(SOUI_PLATFORM_FREERTOS) && !defined(FREERTOS_HOST)
#define SOUIDEF_NO_COMPILER_TLS 1
#endif

#if defined(_MSC_VER)
#define SOUIDEF_TLS __declspec(thread)
#elif defined(__GNUC__) || defined(__clang__)
#define SOUIDEF_TLS __thread
#else
#define SOUIDEF_NO_COMPILER_TLS 1
#endif
#ifndef SOUIDEF_NO_COMPILER_TLS
static SOUIDEF_TLS SUiDefStack *t_pPrivateUiDefStack = NULL;
#endif

static void FreePrivateUiDefStack(void *value)
{
    SUiDefStack *pStack = (SUiDefStack *)value;
    if (!pStack)
        return;
#ifndef SOUIDEF_NO_COMPILER_TLS
    if (t_pPrivateUiDefStack == pStack)
        t_pPrivateUiDefStack = NULL;
#endif
    SPOSITION pos = pStack->GetHeadPosition();
    while (pos)
    {
        IUiDefInfo *pUiDef = pStack->GetNext(pos);
        pUiDef->Release();
    }
    delete pStack;
}

static SUiDefStack *GetPrivateUiDefStack(BOOL bCreate)
{
#ifdef SOUIDEF_NO_COMPILER_TLS
    SUiDefStack *pStack = (SUiDefStack *)STls::Get(&s_tlsPrivateUiDefs);
#else
    SUiDefStack *pStack = t_pPrivateUiDefStack;
#endif
    if (!pStack && bCreate)
    {
        pStack = new SUiDefStack;
        if (!STls::Set(&s_tlsPrivateUiDefs, pStack, FreePrivateUiDefStack))
        {
            delete pStack;
            pStack = NULL;
        }
#ifndef SOUIDEF_NO_COMPILER_TLS
        else
        {
            t_pPrivateUiDefStack = pStack;
        }
#endif
    }
    return pStack;
}

// Thread-local stack of skin pools currently being loaded by
// SSkinPool::LoadSkins. Keeping a loading pool off the global registry means
// a private UiDef's half-built pool (created inside Init2) is visible only to
// its owner thread for self references and never to other UI threads.
static STlsId s_tlsLoadingSkinPools = 0;
typedef SList<ISkinPool *> SLoadingSkinPoolStack;
#ifndef SOUIDEF_NO_COMPILER_TLS
static SOUIDEF_TLS SLoadingSkinPoolStack *t_pLoadingSkinPoolStack = NULL;
#endif

static void FreeLoadingSkinPoolStack(void *value)
{
    SLoadingSkinPoolStack *pStack = (SLoadingSkinPoolStack *)value;
    if (!pStack)
        return;
#ifndef SOUIDEF_NO_COMPILER_TLS
    if (t_pLoadingSkinPoolStack == pStack)
        t_pLoadingSkinPoolStack = NULL;
#endif
    SPOSITION pos = pStack->GetHeadPosition();
    while (pos)
    {
        ISkinPool *pPool = pStack->GetNext(pos);
        pPool->Release();
    }
    delete pStack;
}

static SLoadingSkinPoolStack *GetLoadingSkinPoolStack(BOOL bCreate)
{
#ifdef SOUIDEF_NO_COMPILER_TLS
    SLoadingSkinPoolStack *pStack = (SLoadingSkinPoolStack *)STls::Get(&s_tlsLoadingSkinPools);
#else
    SLoadingSkinPoolStack *pStack = t_pLoadingSkinPoolStack;
#endif
    if (!pStack && bCreate)
    {
        pStack = new SLoadingSkinPoolStack;
        if (!STls::Set(&s_tlsLoadingSkinPools, pStack, FreeLoadingSkinPoolStack))
        {
            delete pStack;
            pStack = NULL;
        }
#ifndef SOUIDEF_NO_COMPILER_TLS
        else
        {
            t_pLoadingSkinPoolStack = pStack;
        }
#endif
    }
    return pStack;
}

// Iterates the UiDefs visible to the calling thread: thread-local private
// stack first (tail -> head, so the most recently pushed wins), then the
// global stack (tail -> head).
//
// The private stack is thread-local and needs no lock. The global stack is
// guarded by m_csUiDef, which is taken LAZILY only once the private stack is
// exhausted. Resource lookups that hit a private UiDef -- the hot path while
// a window builds its UI on a dedicated thread -- therefore never acquire
// m_csUiDef, so N UI threads can resolve their own private resources
// concurrently instead of serializing on the global UiDef lock.
class SUiDefLookup
{
  public:
    // pLock == NULL means the caller already holds m_csUiDef (and takes care
    // of the uiDef -> skin/font lock order); the lookup then does not touch
    // the lock itself. Otherwise the lock is acquired lazily on first
    // global-stack access and released on destruction.
    SUiDefLookup(const SUiDefStack *pGlobal, SCriticalSection *pLock)
        : m_pPrivate(GetPrivateUiDefStack(FALSE))
        , m_posPrivate(m_pPrivate ? m_pPrivate->GetTailPosition() : NULL)
        , m_pGlobal(pGlobal)
        , m_posGlobal(NULL)
        , m_pLock(pLock)
        , m_bGlobalStarted(FALSE)
        , m_bGlobalLocked(FALSE)
    {
    }

    ~SUiDefLookup()
    {
        if (m_bGlobalLocked)
            m_pLock->Leave();
    }

    IUiDefInfo *Next()
    {
        if (m_posPrivate)
            return m_pPrivate->GetPrev(m_posPrivate);
        // Private stack exhausted: lock the global stack on first use and hold
        // it until destruction, so the global traversal stays atomic.
        // m_bGlobalStarted tracks initialization independently of
        // m_bGlobalLocked: when pLock==NULL the caller already owns m_csUiDef,
        // so no lock is taken and the destructor must not Leave().
        if (!m_bGlobalStarted)
        {
            m_bGlobalStarted = TRUE;
            if (m_pLock)
            {
                m_pLock->Enter();
                m_bGlobalLocked = TRUE;
            }
            m_posGlobal = m_pGlobal ? m_pGlobal->GetTailPosition() : NULL;
        }
        if (m_posGlobal)
            return m_pGlobal->GetPrev(m_posGlobal);
        return NULL;
    }

  private:
    SUiDefStack *m_pPrivate;
    SPOSITION m_posPrivate;
    const SUiDefStack *m_pGlobal;
    SPOSITION m_posGlobal;
    SCriticalSection *m_pLock;
    BOOL m_bGlobalStarted;
    BOOL m_bGlobalLocked;
};

const static WCHAR KNodeUidef[] = L"uidef";
const static WCHAR KNodeDefUnit[] = L"unit";
const static WCHAR KNodeCaret[] = L"caret";
const static WCHAR KNodeDefFont[] = L"deffont";
const static WCHAR KNodeFont[] = L"font";
const static WCHAR KNodeColor[] = L"color";
const static WCHAR KNodeDim[] = L"dim";
const static WCHAR KNodeSkin[] = L"skin";
const static WCHAR KNodeString[] = L"string";
const static WCHAR KNodeStyle[] = L"style";
const static WCHAR KNodeTemplate[] = L"template";
const static WCHAR KNodeObjAttr[] = L"objattr";
const static WCHAR KNodeGradient[] = L"gradient";

static SXmlNode GetSourceXmlNode(SXmlNode nodeRoot, SXmlDoc &docInit, IResProvider *pResProvider, const wchar_t *pszName)
{
    SXmlNode nodeData = nodeRoot.child(pszName, false);
    if (nodeData)
    {
        SXmlAttr attrSrc = nodeData.attribute(L"src", false);
        if (attrSrc)
        { // Prefer getting data from the src attribute
            if (SApplication::getSingletonPtr()->LoadXmlDocment(docInit, S_CW2T(attrSrc.as_string()), pResProvider))
            {
                nodeData = docInit.root().child(pszName);
            }
        }
    }
    return nodeData;
}

class SUiDefInfo : public TObjRefImpl<IUiDefInfo> {
    friend class SUiDef;

  private:
    SUiDefInfo()
    {
    }

  public:
    UINT Init(IResProvider *pResProvide, LPCTSTR pszUidef) override;
    UINT Init2(IXmlNode *pNode, BOOL bGlobalDomain, IResProvider *pResProvider = NULL) override;
    SSkinPool *GetSkinPool() override;
    SStylePool *GetStylePool() override;
    STemplatePool *GetTemplatePool() override;
    SGradientPool *GetGradientPool() override;
    SObjDefAttr *GetObjDefAttr() override;
    SNamedColor &GetNamedColor() override;
    SNamedString &GetNamedString() override;
    SNamedDimension &GetNamedDimension() override;
    SNamedFont &GetNamedFont() override;
    SStringW GetDefFontInfo() override;
    SXmlNode GetCaretInfo() override;

  protected:
    SAutoRefPtr<SSkinPool> pSkinPool;
    SAutoRefPtr<SStylePool> pStylePool;
    SAutoRefPtr<SObjDefAttr> objDefAttr;
    SAutoRefPtr<STemplatePool> templatePool;
    SAutoRefPtr<SGradientPool> gradientPool;
    SNamedColor namedColor;
    SNamedString namedString;
    SNamedDimension namedDim;
    SNamedFont namedFont;

    SStringW defFontInfo;
    SXmlDoc xmlCaret;
};

UINT SUiDefInfo::Init(IResProvider *pResProvider, LPCTSTR pszUidef)
{
    UINT bRet = 0;
    SStringTList strUiDef;
    if (2 != ParseResID(pszUidef, strUiDef))
    {
        SSLOGW() << "warning!!!! Add ResProvider Error.";
        return bRet;
    }

    size_t dwSize = pResProvider->GetRawBufferSize(strUiDef[0], strUiDef[1]);
    if (dwSize == 0)
    {
        SSLOGW() << "warning!!!! uidef was not found in the specified resprovider";
    }
    else
    {
        SXmlDoc docInit;
        SAutoBuf strXml;
        strXml.Allocate(dwSize);

        pResProvider->GetRawBuffer(strUiDef[0], strUiDef[1], strXml, dwSize);

        bool bLoad = docInit.load_buffer(strXml, strXml.size(), xml_parse_default, enc_auto);

        if (!bLoad)
        { // load xml failed
            SSLOGD() << "warning!!! load uidef as xml document failed";
        }
        else
        { // init named objects
            SXmlNode root = docInit.root().child(KNodeUidef, false);
            if (!root)
            {
                SSLOGD() << "warning!!! \"uidef\" element is not the root element of uidef xml";
            }
            else
            {
                bRet = Init2(&root, TRUE, pResProvider);
            }
        }
    }
    return bRet;
}

UINT SUiDefInfo::Init2(IXmlNode *pNode, BOOL bGlobalDomain, IResProvider *pResProvider)
{
    UINT uRet = 0;
    // The UiDef is private to the parsing thread while Init2 populates its
    // resource pools/maps; once published (SetUiDef for a global UiDef, or
    // kept on the owner's TLS stack) those resources are read-only.
    GETUIDEF->PushUiDefInfo(this, TRUE); // make it possible for a uidef element to ref other uidef element in the same package.

    SXmlNode root(pNode);
    if (bGlobalDomain)
    {
        // parse default Unit
        SXmlNode xmlUnit;
        xmlUnit = root.child(KNodeDefUnit);
        if (xmlUnit)
        {
            SStringW strUnit = xmlUnit.attribute(L"defUnit").as_string(L"px");
            Unit unit = SLayoutSize::unitFromString(strUnit);
            if (unit != unknow)
                SLayoutSize::defUnit = unit;
        }

        xmlCaret.Reset();
        SXmlNode xmlCaretNode = root.child(KNodeCaret);
        if (xmlCaretNode)
            xmlCaret.root().append_copy(xmlCaretNode);

        // parse default font
        SXmlNode xmlFont;
        xmlFont = root.child(KNodeDefFont);
        if (xmlFont)
        {
            defFontInfo = xmlFont.attribute(L"value").as_string();
#ifdef __APPLE__
            const wchar_t *kPlatName = L"macos";
#elif defined(__linux__) || defined(__EMSCRIPTEN__)
            // wasm（Emscripten）与 Linux 走同一套文本栈：swinx 的 posix 系统层 +
            // src/gdi/cairo（freetype + fontconfig），字体名口径一致，所以复用
            // <deffont> 的 linux 子节点。不要给 wasm 单开一个 <wasm> 节点名：
            // 现有 uidef 里没有这个节点，而 <deffont> 自身的 value 是空的，
            // 找不到子节点就等于把默认字体清空了。
            const wchar_t *kPlatName = L"linux";
#else
            const wchar_t *kPlatName = L"win32";
#endif
            if (SXmlNode xmlPlat = xmlFont.child(kPlatName))
            {
                defFontInfo = xmlPlat.attribute(L"value").as_string();
            }
        }
        else
        {
            xmlFont = root.child(KNodeFont); // compatible to 4.4
            SXmlAttr attr = xmlFont.first_attribute();
            while (attr)
            {
                if (!defFontInfo.IsEmpty())
                    defFontInfo += L",";
                if (SStringW(attr.name()).CompareNoCase(L"face") == 0)
                {
                    defFontInfo += SStringW().Format(L"face:\'%s\'", attr.value());
                }
                else
                    defFontInfo += SStringW().Format(L"%s:%s", attr.name(), attr.value());
                attr = attr.next_attribute();
            }
        }

        // load SWindow default attribute
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeObjAttr);
        if (nodeData)
        {
            objDefAttr.Attach(new SObjDefAttr);
            objDefAttr->Init(nodeData);
            nodeData.set_userdata(1);
        }

        uRet |= UDI_GLOBAL;
    }
    // load named string
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeString);
        if (nodeData)
        {
            namedString.Init(nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_STRING;
        }
    }

    // load named color
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeColor);
        if (nodeData)
        {
            namedColor.Init(nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_COLOR;
        }
    }

    // load named color
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeGradient);
        if (nodeData)
        {
            gradientPool.Attach(new SGradientPool);
            gradientPool->Init(nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_GRADIENT;
        }
    }
    // load named dimension
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeDim);
        if (nodeData)
        {
            namedDim.Init(nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_DIMENSION;
        }
    }
    // load named font
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeFont);
        if (nodeData)
        {
            namedFont.Init(nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_FONT;
        }
    }
    // load named skin
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeSkin);
        if (nodeData)
        {
            pSkinPool.Attach(new SSkinPool(TRUE));
            pSkinPool->LoadSkins(&nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_SKIN;
        }
    }
    // load named style
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeStyle);
        if (nodeData)
        {
            pStylePool.Attach(new SStylePool);
            pStylePool->Init(nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_STYLE;
        }
    }
    // load named template
    {
        SXmlDoc docData;
        SXmlNode nodeData = GetSourceXmlNode(root, docData, pResProvider, KNodeTemplate);
        if (nodeData)
        {
            templatePool.Attach(new STemplatePool);
            templatePool->Init(nodeData);
            nodeData.set_userdata(1);
            uRet |= UDI_TEMPLATE;
        }
    }
    GETUIDEF->PopUiDefInfo(this, TRUE);

    return uRet;
}

SSkinPool *SUiDefInfo::GetSkinPool()
{
    return pSkinPool;
}
SStylePool *SUiDefInfo::GetStylePool()
{
    return pStylePool;
}
SNamedColor &SUiDefInfo::GetNamedColor()
{
    return namedColor;
}
SNamedString &SUiDefInfo::GetNamedString()
{
    return namedString;
}
SNamedDimension &SUiDefInfo::GetNamedDimension()
{
    return namedDim;
}

SNamedFont &SUiDefInfo::GetNamedFont()
{
    return namedFont;
}

SObjDefAttr *SUiDefInfo::GetObjDefAttr()
{
    return objDefAttr;
}
SStringW SUiDefInfo::GetDefFontInfo()
{
    return defFontInfo;
}

SXmlNode SUiDefInfo::GetCaretInfo()
{
    return xmlCaret.root().child(L"caret");
}

STemplatePool *SUiDefInfo::GetTemplatePool()
{
    return templatePool;
}

SGradientPool *SUiDefInfo::GetGradientPool()
{
    return gradientPool;
}
///////////////////////////////////////////////////////////////////////
SUiDef::SUiDef(IRenderFactory *fac)
    : SFontPool(fac)
{
    SAutoLock autolock(m_csUiDef);
    IUiDefInfo *emptyUiInfo = CreateUiDefInfo();
    SetUiDef(emptyUiInfo, false); // set empty uiinfo
    emptyUiInfo->Release();

    m_bulitinSkinPool.Attach(new SSkinPool(TRUE));
    m_lstSkinPools.AddTail(m_bulitinSkinPool);
    m_bulitinSkinPool->AddRef();
}

SUiDef::~SUiDef(void)
{
    // Teardown is assumed single-threaded (all UI threads have been joined),
    // so the skin/font domain locks are not taken here; the sections below
    // only keep the ordering obvious if destructors re-enter lookups.
    SAutoLock autolock(m_csUiDef);
    {
        SPOSITION pos = m_lstUiDefInfo.GetHeadPosition();
        while (pos)
        {
            IObjRef *p = m_lstUiDefInfo.GetNext(pos);
            p->Release();
        }
        m_lstUiDefInfo.RemoveAll();
        m_defUiDefInfo = NULL;
    }
    {
        SPOSITION pos = m_lstSkinPools.GetHeadPosition();
        while (pos)
        {
            ISkinPool *p = m_lstSkinPools.GetNext(pos);
            p->Release();
        }
        m_lstSkinPools.RemoveAll();
        m_bulitinSkinPool = NULL;
    }
}

BOOL SUiDef::InitDefUiDef(IResProvider *pResProvider, LPCTSTR pszUiDef)
{
    IUiDefInfo *pRet = CreateUiDefInfo();
    UINT uRet = pRet->Init(pResProvider, pszUiDef);
    if (uRet == 0)
    {
        pRet->Release();
        return FALSE;
    }
    SetUiDef(pRet, true);
    pRet->Release();
    return TRUE;
}

IUiDefInfo *SUiDef::GetUiDef()
{
    SAutoLock autolock(m_csUiDef);
    // Borrowed pointer (see SUiDef.h): the lock only protects the field read.
    // Callers that can race with SetUiDef() must take their own reference
    // while holding m_csUiDef.
    return m_defUiDefInfo;
}

void SUiDef::SetUiDef(IUiDefInfo *pUiDefInfo, bool bUpdateDefFont)
{
    SAutoLock autolock(m_csUiDef);
    SASSERT(pUiDefInfo);
    if (m_defUiDefInfo)
    {
        SASSERT(m_lstUiDefInfo.GetHead() == m_defUiDefInfo);
        IUiDefInfo *defUI = m_lstUiDefInfo.RemoveHead();
        defUI->Release();
        m_defUiDefInfo = NULL;
    }
    m_defUiDefInfo = pUiDefInfo;
    // add to uidef list.
    m_lstUiDefInfo.AddHead(pUiDefInfo);
    pUiDefInfo->AddRef();

    SetDefFontInfo(m_defUiDefInfo->GetDefFontInfo());
}

void SUiDef::PushUiDefInfo(IUiDefInfo *pUiDefInfo, BOOL bPrivate)
{
    if (bPrivate)
    {
        // Keep the UiDef on the calling thread only. No global list mutation
        // and, crucially, no cross-window lock hold: other UI threads stay
        // free to resolve their own resources while this thread builds its UI.
        SUiDefStack *pStack = GetPrivateUiDefStack(TRUE);
        if (pStack)
        {
            pStack->AddTail(pUiDefInfo);
            pUiDefInfo->AddRef();
        }
        return;
    }

    SAutoLock autolock(m_csUiDef);
    m_lstUiDefInfo.AddTail(pUiDefInfo);
    pUiDefInfo->AddRef();
}

BOOL SUiDef::PopUiDefInfo(IUiDefInfo *pUiDefInfo, BOOL bPrivate)
{
    if (bPrivate)
    {
        SUiDefStack *pStack = GetPrivateUiDefStack(FALSE);
        if (!pStack)
        {
            SSLOGW() << L"PopUiDefInfo(private) failed: no private UiDef on this thread";
            return FALSE;
        }
        SPOSITION pos;
        if (!pUiDefInfo)
        {
            if (pStack->IsEmpty())
            {
                SSLOGW() << L"PopUiDefInfo(private) failed: private UiDef stack is empty";
                return FALSE;
            }
            pos = pStack->GetTailPosition();
            pUiDefInfo = pStack->GetAt(pos);
        }
        else
        {
            pos = pStack->Find(pUiDefInfo);
            if (!pos)
            {
                SSLOGW() << L"PopUiDefInfo(private) failed: UiDef not found on this thread";
                return FALSE;
            }
        }
        pStack->RemoveAt(pos);
        pUiDefInfo->Release();
        // Free the per-thread stack once empty so a fully-popped thread keeps
        // no residue until the next private UiDef is pushed.
        if (pStack->IsEmpty())
        {
            STls::Set(&s_tlsPrivateUiDefs, NULL, NULL);
#ifndef SOUIDEF_NO_COMPILER_TLS
            if (t_pPrivateUiDefStack == pStack)
                t_pPrivateUiDefStack = NULL;
#endif
            delete pStack;
        }
        return TRUE;
    }

    SAutoLock autolock(m_csUiDef);
    if (!pUiDefInfo)
    {
        if (m_lstUiDefInfo.IsEmpty())
            return FALSE;
        pUiDefInfo = m_lstUiDefInfo.RemoveTail();
        pUiDefInfo->Release();
        return TRUE;
    }
    else
    {
        SPOSITION pos = m_lstUiDefInfo.Find(pUiDefInfo);
        if (!pos)
            return FALSE;
        m_lstUiDefInfo.RemoveAt(pos);
        pUiDefInfo->Release();
        return TRUE;
    }
}

void SUiDef::PushSkinPool(ISkinPool *pSkinPool)
{
    // Explicit process-wide registration for completed pools. Loading pools
    // use PushLoadingSkinPool (thread-local) instead.
    SAutoLock autolock(m_csSkin);
    if (pSkinPool == m_bulitinSkinPool)
        return;
    m_lstSkinPools.AddTail(pSkinPool);
    pSkinPool->AddRef();
}

BOOL SUiDef::PopSkinPool(ISkinPool *pSkinPool)
{
    SAutoLock autolock(m_csSkin);
    if (pSkinPool == m_bulitinSkinPool)
        return FALSE;
    SPOSITION pos = m_lstSkinPools.Find(pSkinPool);
    if (!pos)
        return FALSE;

    m_lstSkinPools.RemoveAt(pos);
    pSkinPool->Release();
    return TRUE;
}

void SUiDef::PushLoadingSkinPool(ISkinPool *pSkinPool)
{
    if (!pSkinPool)
        return;
    // Thread-local only: no skin lock is needed because no other thread can
    // observe this stack or the not-yet-published pool.
    SLoadingSkinPoolStack *pStack = GetLoadingSkinPoolStack(TRUE);
    if (!pStack)
        return;
    pSkinPool->AddRef();
    pStack->AddTail(pSkinPool);
}

BOOL SUiDef::PopLoadingSkinPool(ISkinPool *pSkinPool)
{
    SLoadingSkinPoolStack *pStack = GetLoadingSkinPoolStack(FALSE);
    if (!pStack || pStack->IsEmpty())
        return FALSE;
    SPOSITION pos = pStack->GetTailPosition();
    ISkinPool *pTail = pStack->GetAt(pos);
    if (pSkinPool && pTail != pSkinPool)
        return FALSE;
    pStack->RemoveAt(pos);
    pTail->Release();
    if (pStack->IsEmpty())
    {
        STls::Set(&s_tlsLoadingSkinPools, NULL, NULL);
#ifndef SOUIDEF_NO_COMPILER_TLS
        if (t_pLoadingSkinPoolStack == pStack)
            t_pLoadingSkinPoolStack = NULL;
#endif
        delete pStack;
    }
    return TRUE;
}

ISkinObj *SUiDef::GetSkin(const SStringW &strSkinName, int nScale)
{
    if (strSkinName.IsEmpty() || strSkinName.CompareNoCase(L"none") == 0)
        return NULL;

    // 1) Skin pools currently being loaded on THIS thread. LoadSkins keeps
    //    the pool on this thread's loading stack instead of the global
    //    registry, so a private UiDef's half-built pool is invisible to other
    //    UI threads while same-pool self references still resolve here
    //    (checked before the global registry, matching the old "loading pool
    //    appended last" precedence). Only m_csSkin is needed.
    {
        SAutoLock skinLock(m_csSkin);
        SLoadingSkinPoolStack *pLoading = GetLoadingSkinPoolStack(FALSE);
        if (pLoading)
        {
            SPOSITION pos = pLoading->GetTailPosition();
            while (pos)
            {
                ISkinPool *pSkinPool = pLoading->GetPrev(pos);
                if (ISkinObj *pSkin = pSkinPool->GetSkin(strSkinName, nScale))
                    return pSkin;
            }
        }
    }

    // 2) Global skin-pool registry (built-in pool + explicit PushSkinPool
    //    registrations). Only m_csSkin is needed.
    {
        SAutoLock skinLock(m_csSkin);
        SPOSITION pos = m_lstSkinPools.GetTailPosition();
        while (pos)
        {
            ISkinPool *pSkinPool = m_lstSkinPools.GetPrev(pos);
            if (ISkinObj *pSkin = pSkinPool->GetSkin(strSkinName, nScale))
                return pSkin;
        }
    }

    // 3) Calling thread's private UiDef stack (TLS, no UI-def lock). This is
    //    the per-window hot path: holding only m_csSkin (and never m_csUiDef)
    //    across pool GetSkin/Scale keeps other threads' global UiDef accesses
    //    running while skins are resolved.
    {
        SAutoLock skinLock(m_csSkin);
        SUiDefStack *pStack = GetPrivateUiDefStack(FALSE);
        if (pStack)
        {
            SPOSITION pos = pStack->GetTailPosition();
            while (pos)
            {
                IUiDefInfo *pUiInfo = pStack->GetPrev(pos);
                SSkinPool *pSkinPool = pUiInfo->GetSkinPool();
                if (!pSkinPool)
                    continue;
                if (ISkinObj *pSkin = pSkinPool->GetSkin(strSkinName, nScale))
                    return pSkin;
            }
        }
    }

    // 4) Global UiDef stack. Snapshot candidates with AddRef under m_csUiDef
    //    and release it before resolving skins, so a slow Scale() does not
    //    block every other thread's global UiDef access. Taking the locks
    //    one at a time (never skin -> uiDef) preserves the global lock order.
    //    Reading GetSkinPool() after releasing m_csUiDef relies on the
    //    contract that a published UiDef's resources are read-only (assigned
    //    inside Init2 before publication).
    SList<SAutoRefPtr<IUiDefInfo> > lstGlobalUiDefs;
    {
        SAutoLock uiDefLock(m_csUiDef);
        SPOSITION pos = m_lstUiDefInfo.GetTailPosition();
        while (pos)
        {
            IUiDefInfo *pUiInfo = m_lstUiDefInfo.GetPrev(pos);
            lstGlobalUiDefs.AddTail(SAutoRefPtr<IUiDefInfo>(pUiInfo));
        }
    }
    {
        SAutoLock skinLock(m_csSkin);
        SPOSITION pos = lstGlobalUiDefs.GetHeadPosition();
        while (pos)
        {
            SAutoRefPtr<IUiDefInfo> &refUiInfo = lstGlobalUiDefs.GetNext(pos);
            SSkinPool *pSkinPool = refUiInfo->GetSkinPool();
            if (!pSkinPool)
                continue;
            if (ISkinObj *pSkin = pSkinPool->GetSkin(strSkinName, nScale))
                return pSkin;
        }
    }

    if (wcscmp(strSkinName, L"") != 0)
    {
        SSLOGW() << L"GetSkin[" << strSkinName.c_str() << L"] Failed!";
    }
    return NULL;
}

static const wchar_t *BUILDIN_SKIN_NAMES[] = {
    L"_skin.sys.checkbox",     L"_skin.sys.radio",       L"_skin.sys.focuscheckbox", L"_skin.sys.focusradio", L"_skin.sys.btn.normal", L"_skin.sys.scrollbar",  L"_skin.sys.border",      L"_skin.sys.dropbtn",   L"_skin.sys.tree.toggle", L"_skin.sys.tree.checkbox", L"_skin.sys.tree.lines", L"_skin.sys.tab.page", L"_skin.sys.tab.header", L"_skin.sys.header",  L"_skin.sys.split.vert", L"_skin.sys.split.horz", L"_skin.sys.prog.bkgnd",  L"_skin.sys.prog.bar", L"_skin.sys.vert.prog.bkgnd", L"_skin.sys.vert.prog.bar", L"_skin.sys.slider.thumb", L"_skin.sys.btn.close",
    L"_skin.sys.btn.minimize", L"_skin.sys.btn.maxmize", L"_skin.sys.btn.restore",   L"_skin.sys.menu.check", L"_skin.sys.menu.sep",   L"_skin.sys.menu.arrow", L"_skin.sys.menu.border", L"_skin.sys.menu.skin", L"_skin.sys.icons",       L"_skin.sys.wnd.bkgnd",     L"_skin.sys.btn.prev",   L"_skin.sys.btn.next", L"_skin.sys.spin.down",  L"_skin.sys.spin.up", L"_skin.sys.switch",     L"_skin.sys.switch_bg",  L"_skin.sys.btn.setting", L"_skin.sys.btn.skin", L"_skin.sys.btn.mini.close",  L"_skin.sys.list.item",     L"_skin.sys.selband",
};

ISkinObj *SUiDef::GetBuiltinSkin(SYS_SKIN uID, int nScale)
{
    SAutoLock autolock(m_csSkin);
    return GetBuiltinSkinPool()->GetSkin(BUILDIN_SKIN_NAMES[uID], nScale);
}

ISkinPool *SUiDef::GetBuiltinSkinPool()
{
    SAutoLock autolock(m_csSkin);
    return m_bulitinSkinPool;
}

SXmlNode SUiDef::GetStyle(const SStringW &strName)
{
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiInfo = lookup.Next())
    {
        SStylePool *pStylePool = pUiInfo->GetStylePool();
        if (!pStylePool)
            continue;
        SXmlNode style = pStylePool->GetStyle(strName);
        if (style)
            return style;
    }
    return SXmlNode();
}

SStringW SUiDef::GetTemplateString(const SStringW &strName) const
{
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiInfo = lookup.Next())
    {
        STemplatePool *pPool = pUiInfo->GetTemplatePool();
        if (!pPool)
            continue;
        SStringW strRet = pPool->GetTemplateString(strName);
        if (!strRet.IsEmpty())
            return strRet;
    }
    return SStringW();
}

SXmlNode SUiDef::GetTemplate(const SStringW &strName) const
{
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiInfo = lookup.Next())
    {
        STemplatePool *pPool = pUiInfo->GetTemplatePool();
        if (!pPool)
            continue;
        SXmlNode xmlTemp = pPool->GetTemplate(strName);
        if (xmlTemp)
            return xmlTemp;
    }
    return SXmlNode();
}
IGradient *SUiDef::GetGradient(const SStringW &strName)
{
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiInfo = lookup.Next())
    {
        SGradientPool *pPool = pUiInfo->GetGradientPool();
        if (!pPool)
            continue;
        IGradient *pRet = pPool->GetGradient(strName);
        if (pRet)
            return pRet;
    }
    return NULL;
}

COLORREF SUiDef::GetColor(const SStringW &strColor)
{
    COLORREF cr = CR_INVALID;
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiDefInfo = lookup.Next())
    {
        if (pUiDefInfo->GetNamedColor().Get(strColor, cr))
            return cr;
    }
    if (cr == CR_INVALID)
    {
        // m_themeColor belongs to the UI-definition domain. The lookup above
        // already holds m_csUiDef after exhausting the global list, but take
        // it explicitly so the protection stays obvious if the lookup scope
        // is ever narrowed.
        SAutoLock lock(m_csUiDef);
        m_themeColor.Get(strColor, cr);
    }
    return cr;
}

COLORREF SUiDef::GetColor(int idx)
{
    SAutoLock autolock(m_csUiDef);
    return m_defUiDefInfo->GetNamedColor().Get(idx);
}

SStringW SUiDef::GetString(const SStringW &strString)
{
    SStringW ret;
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiDefInfo = lookup.Next())
    {
        if (pUiDefInfo->GetNamedString().Get(strString, ret))
            return ret;
    }
    ret = strString;
    return ret;
}

SStringW SUiDef::GetString(int idx)
{
    SAutoLock autolock(m_csUiDef);
    return m_defUiDefInfo->GetNamedString().Get(idx);
}

SLayoutSize SUiDef::GetLayoutSize(const SStringW &strSize)
{
    SLayoutSize ret;
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiDefInfo = lookup.Next())
    {
        if (pUiDefInfo->GetNamedDimension().Get(strSize, ret))
            return ret;
    }
    return ret;
}

SLayoutSize SUiDef::GetLayoutSize(int idx)
{
    SAutoLock autolock(m_csUiDef);
    return m_defUiDefInfo->GetNamedDimension().Get(idx);
}

SStringW SUiDef::GetFontDesc(const SStringW &strFont)
{
    SStringW ret;
    SUiDefLookup lookup(&m_lstUiDefInfo, &m_csUiDef);
    while (IUiDefInfo *pUiDefInfo = lookup.Next())
    {
        if (pUiDefInfo->GetNamedFont().Get(strFont, ret))
            return ret;
    }
    ret = strFont;
    return ret;
}

SStringW SUiDef::GetFontDesc(int idx)
{
    SAutoLock autolock(m_csUiDef);
    return m_defUiDefInfo->GetNamedFont().Get(idx);
}

IUiDefInfo *SUiDef::CreateUiDefInfo()
{
    return new SUiDefInfo();
}

ISkinPool *SUiDef::CreateSkinPool(BOOL bAutoScale)
{
    return new SSkinPool(bAutoScale);
}

IFontPtr SUiDef::GetFont(const SStringW &strFont, int scale)
{
    // Resolve the description through the lazy private-first lookup: a hit in
    // the calling thread's private UiDef never takes m_csUiDef. GetFontDesc
    // releases its own lock before m_csFont is acquired, so the two critical
    // sections are not nested here.
    SStringW strFontDesc = GetFontDesc(strFont);
    SAutoLock lock(m_csFont);
    return SFontPool::_GetFontByDesc(strFontDesc, scale);
}

void SUiDef::SetDefFontInfo(const SStringW &strFontInfo)
{
    // _SetDefFontInfo dispatches UM_UPDATEFONT synchronously; a handler may
    // re-enter SUiDef, which is safe because every section here is recursive.
    SAutoLock uiDefLock(m_csUiDef);
    SAutoLock lock(m_csFont);
    SFontPool::_SetDefFontInfo(strFontInfo);
}

FontInfo SUiDef::GetDefFontInfo() const
{
    // m_defFontInfo is only mutated under m_csFont (_SetDefFontInfo), so the
    // font lock alone is enough; do not take m_csUiDef on this read path.
    SAutoLock lock(m_csFont);
    return SFontPool::_GetDefFontInfo();
}

void SUiDef::InitThemeColors(SXmlNode xmlColors)
{
    // m_themeColor is part of the UI-definition domain and can be rewritten
    // at runtime, so it shares m_csUiDef with the UiDef chain.
    SAutoLock lock(m_csUiDef);
    m_themeColor.Init(xmlColors);
}

SNSEND
