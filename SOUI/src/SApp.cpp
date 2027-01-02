#include "souistd.h"
#include "SApp.h"
#include <core/SNativeWnd.h>
#include "core/SWindowMgr.h"

#include "res.mgr/SFontPool.h"
#include "res.mgr/SUiDef.h"
#include "res.mgr/SObjDefAttr.h"

#include "helper/STimerGenerator.h"
#include "helper/SAutoBuf.h"
#include <helper/STls.h>
#include "helper/SToolTip.h"
#include "helper/SAppDir.h"
#include "helper/SwndFinder.h"
#include "helper/SHostMgr.h"
#include "event/SNotifyCenter.h"

#include "control/SMessageBox.h"
#include "helper/SplitString.h"

#include "core/SSkin.h"
#include "control/SouiCtrls.h"
#include "layout/SouiLayout.h"
#include "layout/SLinearLayout.h"
#include "layout/SGridLayout.h"
#include "layout/SAnchorLayout.h"
#include "layout/SFlowLayout.h"
#include "layout/SFrameLayout.h"
#include "core/SModalViewSession.h"

#include "animation/SInterpolatorImpl.h"
#include "core/SWndAccessible.h"

#include "msaa/SAccProxyWindow.h"
#include "msaa/SAccProxyCmnCtrl.h"
#include "control/SCmnCtrl.h"

#include "animation/SAnimation.h"
#include "animation/SAnimationSet.h"
#include "animation/ScaleAnimation.h"
#include "animation/SRotateAnimation.h"
#include "animation/SAlphaAnimation.h"
#include "animation/STranslateAnimation.h"
#include "valueAnimator/SValueAnimator.h"
#include "core/SHostPresenter.h"
#include "core/Svg.h"

SNSBEGIN

static void SouiLog_Callback(const char *tag, const char *pLogStr, int level, const char *file, int line, const char *fun, void *retAddr)
{
    SApplication *pApp = SApplication::getSingletonPtr();
    if (!pApp)
        return;
    ILogMgr *pLogMgr = pApp->GetLogManager();
    if (pLogMgr && pLogMgr->prePushLog(level))
    {
        pLogMgr->pushLog(level, tag, pLogStr, file, line, fun, retAddr);
    }
}

class SNullTranslator : public TObjRefImpl<ITranslatorMgr> {
  public:
    STDMETHOD_(BOOL, IsValid)(CTHIS) SCONST
    {
        return FALSE;
    }

    STDMETHOD_(void, SetLanguage)(THIS_ LPCWSTR strLang)
    {
    }
    STDMETHOD_(void, SetLanguageA)(THIS_ LPCSTR strLang)
    {
    }
    STDMETHOD_(void, GetLanguage)(THIS_ wchar_t szOut[TR_MAX_NAME_LEN]) SCONST
    {
        szOut[0] = 0;
    }
    STDMETHOD_(void, GetLanguageA)(THIS_ IStringA *out) SCONST
    {
    }

    STDMETHOD_(BOOL, CreateTranslator)(THIS_ ITranslator **ppTranslator)
    {
        return FALSE;
    }
    STDMETHOD_(BOOL, InstallTranslator)(THIS_ ITranslator *ppTranslator)
    {
        return FALSE;
    }
    STDMETHOD_(BOOL, UninstallTranslator)(THIS_ REFGUID id)
    {
        return FALSE;
    }
    STDMETHOD_(int, tr)
    (THIS_ const IStringW *strSrc, const IStringW *strCtx, wchar_t *pszOut, int nLen) SCONST
    {
        return 0;
    }
};

class SDefToolTipFactory : public TObjRefImpl<IToolTipFactory> {
  public:
    STDMETHOD_(IToolTip *, CreateToolTip)(THIS_ HWND hHost) OVERRIDE
    {
        STipCtrl *pTipCtrl = new STipCtrl;
        if (!pTipCtrl->Create())
        {
            pTipCtrl->Release();
            return NULL;
        }
        return pTipCtrl;
    }

    STDMETHOD_(void, DestroyToolTip)(THIS_ IToolTip *pToolTip) OVERRIDE
    {
        if (pToolTip)
        {
            pToolTip->Destroy();
            pToolTip->Release();
        }
    }
};

class SDefMsgLoopFactory : public TObjRefImpl<IMsgLoopFactory> {
  public:
    STDMETHOD_(HRESULT, CreateMsgLoop)(THIS_ IMessageLoop **ppRet, IMessageLoop *pParentLoop) OVERRIDE
    {
        *ppRet = new SMessageLoop(pParentLoop);
        return S_OK;
    }
};

void SObjectDefaultRegister::RegisterWindows(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SWindow>();
    objFactory->TplRegisterFactory<SRootWindow>();
    objFactory->TplRegisterFactory<SPanel>();
    objFactory->TplRegisterFactory<SStatic>();
    objFactory->TplRegisterFactory<SButton>();
    objFactory->TplRegisterFactory<SImageWnd>();
    objFactory->TplRegisterFactory<SProgress>();
    objFactory->TplRegisterFactory<SImageButton>();
    objFactory->TplRegisterFactory<SHrLine>();
    objFactory->TplRegisterFactory<SCheckBox>();
    objFactory->TplRegisterFactory<SIconWnd>();
    objFactory->TplRegisterFactory<SRadioBox>();
    objFactory->TplRegisterFactory<SRadioGroup>();
    objFactory->TplRegisterFactory<SLink>();
    objFactory->TplRegisterFactory<SGroup>();
    objFactory->TplRegisterFactory<SAnimateImgWnd>();
    objFactory->TplRegisterFactory<SScrollView>();
    objFactory->TplRegisterFactory<SRealWnd>();
    objFactory->TplRegisterFactory<SToggle>();
    objFactory->TplRegisterFactory<STabCtrl>();
    objFactory->TplRegisterFactory<STabPage>();

    objFactory->TplRegisterFactory<SSplitPane>();
    objFactory->TplRegisterFactory<SSplitWnd>();
    objFactory->TplRegisterFactory<SSplitWnd_Col>();
    objFactory->TplRegisterFactory<SSplitWnd_Row>();
    objFactory->TplRegisterFactory<SSliderBar>();
    objFactory->TplRegisterFactory<STreeCtrl>();
    objFactory->TplRegisterFactory<SScrollBar>();
    objFactory->TplRegisterFactory<SHeaderCtrl>();
    objFactory->TplRegisterFactory<SListCtrl>();
    objFactory->TplRegisterFactory<SListBox>();
    objFactory->TplRegisterFactory<SHotKeyCtrl>();
    objFactory->TplRegisterFactory<SSpinButtonCtrl>();
    objFactory->TplRegisterFactory<SListView>();
    objFactory->TplRegisterFactory<SMCListView>();
    objFactory->TplRegisterFactory<STileView>();
    objFactory->TplRegisterFactory<STreeView>();
    objFactory->TplRegisterFactory<SCalendar>();
    objFactory->TplRegisterFactory<SDateTimePicker>();
    objFactory->TplRegisterFactory<SFrame>();
    objFactory->TplRegisterFactory<SStackView>();
    objFactory->TplRegisterFactory<SStackPage>();
#if !defined(SOUI_EDIT_LITE)
    objFactory->TplRegisterFactory<SRichEdit>();
#endif // !SOUI_EDIT_LITE
    objFactory->TplRegisterFactory<SEdit>();
    objFactory->TplRegisterFactory<SComboEdit>();
    objFactory->TplRegisterFactory<SComboBox>();
    objFactory->TplRegisterFactory<SComboView>();
    objFactory->TplRegisterFactory<SCaption>();
    objFactory->TplRegisterFactory<SMenuBar>();
    objFactory->TplRegisterFactory<SSwitch>();
    objFactory->TplRegisterFactory<SSearchDropdownList>();
    objFactory->TplRegisterFactory<SToolBar>();
    objFactory->TplRegisterFactory<SDockBar>();
    objFactory->TplRegisterFactory<SRebar>();
    objFactory->TplRegisterFactory<SKeyboardSpacer>();

    objFactory->TplRegisterFactory<SModalRoot>();
    objFactory->TplRegisterFactory<SModalView>();

#if defined(_WIN32) && !defined(__MINGW32__)
    objFactory->TplRegisterFactory<SActiveX>();
#endif // _WIN32
}

void SObjectMiniRegister::RegisterWindows(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SWindow>();
    objFactory->TplRegisterFactory<SPanel>();
    objFactory->TplRegisterFactory<SStatic>();
    objFactory->TplRegisterFactory<SButton>();
    objFactory->TplRegisterFactory<SImageWnd>();
    objFactory->TplRegisterFactory<SProgress>();
    objFactory->TplRegisterFactory<SImageButton>();
    objFactory->TplRegisterFactory<SHrLine>();
    objFactory->TplRegisterFactory<SCheckBox>();
    objFactory->TplRegisterFactory<SIconWnd>();
    objFactory->TplRegisterFactory<SRadioBox>();
    objFactory->TplRegisterFactory<SRadioGroup>();
    objFactory->TplRegisterFactory<SLink>();
    objFactory->TplRegisterFactory<SGroup>();
    objFactory->TplRegisterFactory<SScrollView>();
    objFactory->TplRegisterFactory<SRealWnd>();
    objFactory->TplRegisterFactory<SToggle>();
    objFactory->TplRegisterFactory<SCaption>();
    objFactory->TplRegisterFactory<STabCtrl>();
    objFactory->TplRegisterFactory<STabPage>();
    objFactory->TplRegisterFactory<SSplitPane>();
    objFactory->TplRegisterFactory<SSplitWnd>();
    objFactory->TplRegisterFactory<SSplitWnd_Col>();
    objFactory->TplRegisterFactory<SSplitWnd_Row>();
    objFactory->TplRegisterFactory<SSliderBar>();
    objFactory->TplRegisterFactory<SScrollBar>();
    objFactory->TplRegisterFactory<SListBox>();
    objFactory->TplRegisterFactory<SListView>();
    objFactory->TplRegisterFactory<SEdit>();
    objFactory->TplRegisterFactory<SComboBox>();
    objFactory->TplRegisterFactory<SComboView>();
    objFactory->TplRegisterFactory<SMenuBar>();
}

void SObjectDefaultRegister::RegisterSkins(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SSkinImgList>();
    objFactory->TplRegisterFactory<SSkinImgCenter>();
    objFactory->TplRegisterFactory<SSkinImgFrame>();
    objFactory->TplRegisterFactory<SSkinImgFrame2>();
    objFactory->TplRegisterFactory<SSkinButton>();
    objFactory->TplRegisterFactory<SSkinGradation>();
    objFactory->TplRegisterFactory<SSkinGradation2>();
    objFactory->TplRegisterFactory<SSkinScrollbar>();
    objFactory->TplRegisterFactory<SSkinColorRect>();
    objFactory->TplRegisterFactory<SSkinShape>();
    objFactory->TplRegisterFactory<SSKinGroup>();
    objFactory->TplRegisterFactory<SSKinGroup2>();
    objFactory->TplRegisterFactory<SSkinTreeLines>();
}

void SObjectDefaultRegister::RegisterLayouts(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SouiLayout>();
    objFactory->TplRegisterFactory<SLinearLayout>();
    objFactory->TplRegisterFactory<SHBox>();
    objFactory->TplRegisterFactory<SVBox>();
    objFactory->TplRegisterFactory<SGridLayout>();
    objFactory->TplRegisterFactory<SAnchorLayout>();
    objFactory->TplRegisterFactory<SFlowLayout>();
    objFactory->TplRegisterFactory<SHFlowBox>();
    objFactory->TplRegisterFactory<SVFlowBox>();
    objFactory->TplRegisterFactory<SFrameLayout>();
}

void SObjectDefaultRegister::RegisterInterpolator(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SLinearInterpolator>();
    objFactory->TplRegisterFactory<SAccelerateInterpolator>();
    objFactory->TplRegisterFactory<SDecelerateInterpolator>();
    objFactory->TplRegisterFactory<SAccelerateDecelerateInterpolator>();
    objFactory->TplRegisterFactory<SAnticipateInterpolator>();
    objFactory->TplRegisterFactory<SAnticipateOvershootInterpolator>();
    objFactory->TplRegisterFactory<SBounceInterpolator>();
    objFactory->TplRegisterFactory<SCycleInterpolator>();
    objFactory->TplRegisterFactory<SOvershootInterpolator>();
    objFactory->TplRegisterFactory<SQuadInOutInterpolator>();
    objFactory->TplRegisterFactory<SQuadInInterpolator>();
    objFactory->TplRegisterFactory<SQuadOutInterpolator>();
    objFactory->TplRegisterFactory<SCubicInOutInterpolator>();
    objFactory->TplRegisterFactory<SCubicInInterpolator>();
    objFactory->TplRegisterFactory<SCubicOutInterpolator>();
    objFactory->TplRegisterFactory<SSineInInterpolator>();
    objFactory->TplRegisterFactory<SSineOutInterpolator>();
    objFactory->TplRegisterFactory<SSineInOutInterpolator>();
    objFactory->TplRegisterFactory<SExpoInInterpolator>();
    objFactory->TplRegisterFactory<SExpoOutInterpolator>();
    objFactory->TplRegisterFactory<SExpoInOutInterpolator>();
    objFactory->TplRegisterFactory<SBackInInterpolator>();
    objFactory->TplRegisterFactory<SBackOutInterpolator>();
    objFactory->TplRegisterFactory<SBackInOutInterpolator>();
    objFactory->TplRegisterFactory<SQuintInOutInterpolator>();
    objFactory->TplRegisterFactory<SQuintInInterpolator>();
    objFactory->TplRegisterFactory<SQuintOutInterpolator>();
}

void SObjectDefaultRegister::RegisterAnimation(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SAnimation>();
    objFactory->TplRegisterFactory<SAnimationSet>();
    objFactory->TplRegisterFactory<SAlphaAnimation>();
    objFactory->TplRegisterFactory<SScaleAnimation>();
    objFactory->TplRegisterFactory<SRotateAnimation>();
    objFactory->TplRegisterFactory<STranslateAnimation>();
}
void SObjectDefaultRegister::RegisterValueAnimator(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SIntAnimator>();
    objFactory->TplRegisterFactory<SByteAnimator>();
    objFactory->TplRegisterFactory<SFloatAnimator>();
    objFactory->TplRegisterFactory<SColorAnimator>();
    objFactory->TplRegisterFactory<SPointAnimator>();
    objFactory->TplRegisterFactory<SSizeAnimator>();
    objFactory->TplRegisterFactory<SRectAnimator>();
}
void SObjectMiniRegister::RegisterSkins(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SSkinImgList>();
    objFactory->TplRegisterFactory<SSkinImgCenter>();
    objFactory->TplRegisterFactory<SSkinImgFrame>();
    objFactory->TplRegisterFactory<SSkinImgFrame2>();
    objFactory->TplRegisterFactory<SSkinButton>();
    objFactory->TplRegisterFactory<SSkinGradation>();
    objFactory->TplRegisterFactory<SSkinScrollbar>();
    objFactory->TplRegisterFactory<SSkinColorRect>();
    objFactory->TplRegisterFactory<SSkinShape>();
    objFactory->TplRegisterFactory<SSKinGroup>();
}

void SObjectMiniRegister::RegisterLayouts(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SouiLayout>();
    objFactory->TplRegisterFactory<SLinearLayout>();
    objFactory->TplRegisterFactory<SHBox>();
    objFactory->TplRegisterFactory<SVBox>();
    objFactory->TplRegisterFactory<SGridLayout>();
}

void SObjectMiniRegister::RegisterInterpolator(SObjectFactoryMgr *objFactory) const
{
    objFactory->TplRegisterFactory<SLinearInterpolator>();
    objFactory->TplRegisterFactory<SAccelerateInterpolator>();
    objFactory->TplRegisterFactory<SDecelerateInterpolator>();
    objFactory->TplRegisterFactory<SAccelerateDecelerateInterpolator>();
    objFactory->TplRegisterFactory<SAnticipateInterpolator>();
    objFactory->TplRegisterFactory<SAnticipateOvershootInterpolator>();
    objFactory->TplRegisterFactory<SBounceInterpolator>();
    objFactory->TplRegisterFactory<SCycleInterpolator>();
    objFactory->TplRegisterFactory<SOvershootInterpolator>();
}

///////////////////////////////////////////////////////////////////////
/** SApplication */
SApplication *SApplication::ms_Singleton = NULL;
SApplication &SApplication::getSingleton(void)
{
    assert(ms_Singleton);
    return *ms_Singleton;
}

SApplication *SApplication::getSingletonPtr(void)
{
    return ms_Singleton;
}

void SApplication::_InitApp(const ISystemObjectRegister &sysObjRegister)
{
    assert(!ms_Singleton);
    ms_Singleton = this;
#if defined(_WIN32) && !defined(FREERTOS_HOST)
    SWndSurface::Init();
#endif // _WIN32 && !FREERTOS_HOST
#if !defined(SOUI_EDIT_LITE)
    SRichEdit::InitTextService();
#endif // !SOUI_EDIT_LITE
    memset(m_pSingletons, 0, sizeof(m_pSingletons));
    _CreateSingletons();

    m_translator.Attach(new SNullTranslator);
    m_tooltipFactory.Attach(new SDefToolTipFactory);
    m_msgLoopFactory.Attach(new SDefMsgLoopFactory);

    SAppDir appDir(m_hInst);
    m_strAppDir = appDir.AppDir();

    SAutoRefPtr<IMessageLoop> pMsgLoop;
    GetMsgLoopFactory()->CreateMsgLoop(&pMsgLoop);
    AddMsgLoop(pMsgLoop);
    sysObjRegister.RegisterLayouts(this);
    sysObjRegister.RegisterSkins(this);
    sysObjRegister.RegisterWindows(this);
    sysObjRegister.RegisterInterpolator(this);
    sysObjRegister.RegisterAnimation(this);
    sysObjRegister.RegisterValueAnimator(this);
}

SApplication::SApplication(IRenderFactory *pRendFactory, HINSTANCE hInst, LPCTSTR pszHostClassName, const ISystemObjectRegister &sysObjRegister, BOOL bImeApp)
    : m_hInst(hInst)
    , m_RenderFactory(pRendFactory)
    , m_hMainWnd(NULL)
    , m_cbCreateObj(NULL)
    , m_cbCreateTaskLoop(NULL)
{
    SNativeWnd::InitWndClass(m_hInst, pszHostClassName, bImeApp);
    _InitApp(sysObjRegister);
}

SApplication::SApplication(HINSTANCE hInst, LPCTSTR pszHostClassName, const ISystemObjectRegister &sysObjRegister, BOOL bImeApp)
    : m_hInst(hInst)
    , m_RenderFactory(NULL)
    , m_hMainWnd(NULL)
    , m_cbCreateObj(NULL)
    , m_cbCreateTaskLoop(NULL)
{
    SNativeWnd::InitWndClass(m_hInst, pszHostClassName, bImeApp);
    _InitApp(sysObjRegister);
}

SApplication::~SApplication(void)
{
    SResProviderMgr::RemoveAll();
    _DestroySingletons();
#if !defined(SOUI_EDIT_LITE)
    SRichEdit::UninitTextService();
#endif // !SOUI_EDIT_LITE
    SNativeWndHelper::instance()->Uninit();
    STls::Cleanup();
    ms_Singleton = NULL;
}

void SApplication::_CreateSingletons()
{
    m_pSingletons[SUiDef::GetType()] = new SUiDef(m_RenderFactory);
    m_pSingletons[SWindowMgr::GetType()] = new SWindowMgr();
    m_pSingletons[STimerGenerator::GetType()] = new STimerGenerator();
    m_pSingletons[SHostMgr::GetType()] = new SHostMgr();
}

#define DELETE_SINGLETON(x)                  \
    delete (x *)m_pSingletons[x::GetType()]; \
    m_pSingletons[x::GetType()] = NULL;

void SApplication::_DestroySingletons()
{
    if (m_pSingletons[SNotifyCenter::GetType()])
        DELETE_SINGLETON(SNotifyCenter);

    DELETE_SINGLETON(SHostMgr);
    DELETE_SINGLETON(SUiDef);
    DELETE_SINGLETON(STimerGenerator);
    DELETE_SINGLETON(SWindowMgr);
}

#ifdef SOUI_ENABLE_ACC
IAccProxy *SApplication::CreateAccProxy(IWindow *pWnd) const
{
    if (pWnd->IsClass(SProgress::GetClassName()))
    {
        return new SAccProxyProgress(pWnd);
    }
    else if (pWnd->IsClass(SSliderBar::GetClassName()))
    {
        return new SAccProxySlideBar(pWnd);
    }
    else if (pWnd->IsClass(SButton::GetClassName()) || pWnd->IsClass(SImageButton::GetClassName()))
    {
        return new SAccProxyButton(pWnd);
    }
    else if (pWnd->IsClass(SComboBox::GetClassName()))
    {
        return new SAccProxyCombobox(pWnd);
    }
#if !defined(SOUI_EDIT_LITE)
    else if (pWnd->IsClass(SRichEdit::GetClassName()))
    {
        return new SAccProxyEdit(pWnd);
    }
#endif // !SOUI_EDIT_LITE
    else if (pWnd->IsClass(SCheckBox::GetClassName()))
    {
        return new SAccProxyCheckButton(pWnd);
    }
    else if (pWnd->IsClass(SRadioBox::GetClassName()))
    {
        return new SAccProxyRadioButton(pWnd);
    }
    else if (pWnd->IsClass(SStatic::GetClassName()))
    {
        return new SAccProxyStatic(pWnd);
    }
    else if (pWnd->IsClass(SLink::GetClassName()))
    {
        return new SAccProxyLink(pWnd);
    }
    else if (pWnd->IsClass(SImageWnd::GetClassName()))
    {
        return new SAccProxyImage(pWnd);
    }
    else if (pWnd->IsClass(SIconWnd::GetClassName()))
    {
        return new SAccProxyIcon(pWnd);
    }
    else if (pWnd->IsClass(SHrLine::GetClassName()))
    {
        return new SAccProxyHrLine(pWnd);
    }
    else if (pWnd->IsClass(SGroup::GetClassName()))
    {
        return new SAccProxyGroup(pWnd);
    }
#ifdef _WIN32
    else if (pWnd->IsClass(SActiveX::GetClassName()))
    {
        return new SAccProxyActiveX(pWnd);
    }
#endif // _WIN32
    else if (pWnd->IsClass(SCalendar::GetClassName()))
    {
        return new SAccProxyCalendar(pWnd);
    }
    else if (pWnd->IsClass(SCaption::GetClassName()))
    {
        return new SAccProxyCaption(pWnd);
    }
    else if (pWnd->IsClass(SListCtrl::GetClassName()))
    {
        return new SAccProxyListCtrl(pWnd);
    }
    else if (pWnd->IsClass(SDateTimePicker::GetClassName()))
    {
        return new SAccProxyDateTimePicker(pWnd);
    }
    else if (pWnd->IsClass(SDockBar::GetClassName()))
    {
        return new SAccProxyDockBar(pWnd);
    }
    else if (pWnd->IsClass(SComboBase::GetClassName()))
    {
        return new SAccProxyDropDown(pWnd);
    }
    else if (pWnd->IsClass(SFrame::GetClassName()))
    {
        return new SAccProxyFrame(pWnd);
    }
    else if (pWnd->IsClass(SHeaderCtrl::GetClassName()))
    {
        return new SAccProxyHeaderCtrl(pWnd);
    }
    else if (pWnd->IsClass(SHotKeyCtrl::GetClassName()))
    {
        return new SAccProxyHotKeyCtrl(pWnd);
    }
    else if (pWnd->IsClass(SListView::GetClassName()))
    {
        return new SAccProxyListView(pWnd);
    }
    else if (pWnd->IsClass(SListBox::GetClassName()))
    {
        return new SAccProxyListBox(pWnd);
    }
    else if (pWnd->IsClass(SMCListView::GetClassName()))
    {
        return new SAccProxyMCListView(pWnd);
    }
    else if (pWnd->IsClass(SMenuBar::GetClassName()))
    {
        return new SAccProxyMenuBar(pWnd);
    }
    else if (pWnd->IsClass(SRealWnd::GetClassName()))
    {
        return new SAccProxyRealWnd(pWnd);
    }
    else if (pWnd->IsClass(SScrollBar::GetClassName()))
    {
        return new SAccProxyScrollBar(pWnd);
    }
    else if (pWnd->IsClass(SSearchDropdownList::GetClassName()))
    {
        return new SAccProxySearchDropdownList(pWnd);
    }
    else if (pWnd->IsClass(SSpinButtonCtrl::GetClassName()))
    {
        return new SAccProxySpinButtonCtrl(pWnd);
    }
    else if (pWnd->IsClass(SSplitWnd::GetClassName()))
    {
        return new SAccProxySplitWnd(pWnd);
    }
    else if (pWnd->IsClass(SStackView::GetClassName()))
    {
        return new SAccProxyStackView(pWnd);
    }
    else if (pWnd->IsClass(SSwitch::GetClassName()))
    {
        return new SAccProxySwitch(pWnd);
    }
    else if (pWnd->IsClass(STabCtrl::GetClassName()))
    {
        return new SAccProxyTabCtrl(pWnd);
    }
    else if (pWnd->IsClass(STileView::GetClassName()))
    {
        return new SAccProxyTileView(pWnd);
    }
    else if (pWnd->IsClass(SToolBar::GetClassName()))
    {
        return new SAccProxyToolBar(pWnd);
    }
    else if (pWnd->IsClass(STreeCtrl::GetClassName()))
    {
        return new SAccProxyTreeCtrl(pWnd);
    }
    else if (pWnd->IsClass(STreeView::GetClassName()))
    {
        return new SAccProxyTreeView(pWnd);
    }
    return new SAccProxyWindow(pWnd);
}

IAccessible *SApplication::CreateAccessible(IWindow *pWnd) const
{
    return new SAccessible(pWnd);
}
#endif /**< SOUI_ENABLE_ACC */

void *SApplication::GetInnerSingleton(SingletonType nType)
{
    if (nType < 0 || nType >= SINGLETON_COUNT)
        return NULL;
    return m_pSingletons[nType];
}

BOOL SApplication::_LoadXmlDocment(LPCTSTR pszXmlName, LPCTSTR pszType, SXmlDoc &xmlDoc, IResProvider *pResProvider /**< = NULL */)
{
    SAutoBuf xmlBuf;
    if (!LoadRawBuffer(pszType, pszXmlName, pResProvider, xmlBuf))
        return FALSE;
    xmlDoc.Reset();
    bool bLoad = xmlDoc.load_buffer(xmlBuf, xmlBuf.size(), xml_parse_default, enc_auto);
    if (!bLoad)
    {
        XmlParseResult result;
        xmlDoc.GetParseResult(&result);
        SStringA strMsg = SStringA().Format("parse xml error! xmlName=%s,desc=%s,offset=%d", S_CT2A(pszXmlName).c_str(), SXmlDoc::GetErrDesc(result.status), (int)result.offset);
        SASSERT_MSGA(bLoad, strMsg);
    }
    return bLoad;
}

IXmlDoc *SApplication::LoadXmlDocment(LPCTSTR strResId)
{
    SXmlDoc *xmlDoc = new SXmlDoc;
    BOOL bRet = LoadXmlDocment(*xmlDoc, strResId);
    if (bRet)
    {
        return xmlDoc;
    }
    else
    {
        delete xmlDoc;
        return NULL;
    }
}

BOOL SApplication::LoadXmlDocment(SXmlDoc &xmlDoc, const SStringT &strResId, IResProvider *pResProvider /**< =NULL */)
{
    SStringTList strLst;
    if (2 == ParseResID(strResId, strLst))
        return _LoadXmlDocment(strLst[1], strLst[0], xmlDoc, pResProvider);
    else
        return _LoadXmlDocment(strResId, NULL, xmlDoc, pResProvider);
}

IAnimation *SApplication::LoadAnimation(LPCTSTR strResId)
{
    SXmlDoc xml;
    if (!LoadXmlDocment(xml, strResId))
        return NULL;
    IAnimation *pRet = CreateAnimationByName(xml.root().first_child().name());
    if (!pRet)
        return NULL;
    SXmlNode xmlNode = xml.root().first_child();
    pRet->InitFromXml(&xmlNode);
    return pRet;
}

IValueAnimator *SApplication::LoadValueAnimator(LPCTSTR strResId)
{
    SXmlDoc xml;
    if (!LoadXmlDocment(xml, strResId))
        return NULL;
    IValueAnimator *pRet = CreateValueAnimatorByName(xml.root().first_child().name());
    if (!pRet)
        return NULL;
    SXmlNode xmlNode = xml.root().first_child();
    pRet->InitFromXml(&xmlNode);
    return pRet;
}

ITranslator *SApplication::LoadTranslator(THIS_ LPCTSTR strResId)
{
    if (!GetTranslator())
        return NULL;
    SXmlDoc xml;
    if (!LoadXmlDocment(xml, strResId))
        return NULL;
    ITranslator *pRet = NULL;
    if (!GetTranslator()->CreateTranslator(&pRet))
        return NULL;
    SXmlNode xmlNode = xml.root().child(L"language");
    pRet->Load(&xmlNode, 1); // LD_XML==1
    return pRet;
}

BOOL SApplication::InstallTranslator(THIS_ ITranslator *trModule)
{
    ITranslatorMgr *pTransMgr = GetTranslator();
    if (!pTransMgr)
        return FALSE;
    if (!pTransMgr->InstallTranslator(trModule))
        return FALSE;

    SStringW strFontInfo;
    trModule->getFontInfo(&strFontInfo);
    if (!strFontInfo.IsEmpty())
    {
        GETUIDEF->SetDefFontInfo(strFontInfo);
    }
    SHostMgr::getSingletonPtr()->DispatchMessage(UM_SETLANGUAGE);
    return TRUE;
}

BOOL SApplication::UnnstallTranslator(THIS_ REFGUID langId)
{
    ITranslatorMgr *pTransMgr = GetTranslator();
    if (!pTransMgr)
        return FALSE;
    return pTransMgr->UninstallTranslator(langId);
}

UINT SApplication::LoadSystemNamedResource(IResProvider *pResProvider)
{
    UINT uRet = 0;
    AddResProvider(pResProvider, NULL);
    // load system skins
    {
        SXmlDoc xmlDoc;
        if (_LoadXmlDocment(_T("SYS_XML_SKIN"), _T("XML"), xmlDoc, pResProvider))
        {
            ISkinPool *p = GETUIDEF->GetBuiltinSkinPool();
            SXmlNode xmlSkin = xmlDoc.root().child(L"skin");
            p->LoadSkins(&xmlSkin);
        }
        else
        {
            uRet |= 0x01;
        }
    }
    // load edit context menu
    {
        if (!SetEditCtxMenuTemplateResId(_T("XML:SYS_XML_EDITMENU"), pResProvider))
        {
            uRet |= 0x02;
        }
    }
    // load messagebox template
    {
        if (!SetMessageBoxTemplateResId(_T("XML:SYS_XML_MSGBOX"), pResProvider))
        {
            uRet |= 0x04;
        }
    }
    // load 4 theme color
    {
        SXmlDoc xmlDoc;
        if (_LoadXmlDocment(_T("THEME_COLOR"), _T("XML"), xmlDoc, pResProvider))
        {
            GETUIDEF->InitThemeColors(xmlDoc.root().child(L"color"));
            uRet |= 0x08;
        }
    }
    RemoveResProvider(pResProvider);
    return uRet;
}

int SApplication::Run(HWND hMainWnd)
{
    m_hMainWnd = hMainWnd;
    SAutoRefPtr<IMessageLoop> pMsgLoop = GetMsgLoop();
    SASSERT(pMsgLoop);
    int nRet = pMsgLoop->Run();
    if (::IsWindow(m_hMainWnd))
    {
        DestroyWindow(m_hMainWnd);
    }
    return nRet;
}

void SApplication::Quit(int nCode)
{
    SAutoLock autoLock(m_cs);
    SPOSITION pos = m_msgLoopMap.GetStartPosition();
    while (pos)
    {
        IMessageLoop *pMsgLoop = m_msgLoopMap.GetNextValue(pos);
        pMsgLoop->Quit(nCode);
    }
}

HMODULE SApplication::GetModule() const
{
    return m_hInst;
}

void SApplication::SetTranslator(ITranslatorMgr *pTrans)
{
    m_translator = pTrans;
}

ITranslatorMgr *SApplication::GetTranslator()
{
    return m_translator;
}

void SApplication::SetScriptFactory(IScriptFactory *pScriptFactory)
{
    m_pScriptFactory = pScriptFactory;
}

IScriptFactory *SApplication::GetScriptFactory(CTHIS) const
{
    return m_pScriptFactory;
}

HRESULT SApplication::CreateScriptModule(IScriptModule **ppScriptModule)
{
    if (!m_pScriptFactory)
        return E_FAIL;
    return m_pScriptFactory->CreateScriptModule(ppScriptModule);
}

IRenderFactory *SApplication::GetRenderFactory()
{
    return m_RenderFactory;
}

BOOL SApplication::SetRenderFactory(THIS_ IRenderFactory *renderFac)
{
    if (m_RenderFactory || !renderFac)
        return FALSE;
    m_RenderFactory = renderFac;
    GETUIDEF->SetRenderFactory(renderFac);
    return TRUE;
}

void SApplication::SetRealWndHandler(IRealWndHandler *pRealHandler)
{
    m_pRealWndHandler = pRealHandler;
}

IRealWndHandler *SApplication::GetRealWndHander()
{
    return m_pRealWndHandler;
}

IToolTipFactory *SApplication::GetToolTipFactory()
{
    return m_tooltipFactory;
}

void SApplication::SetToolTipFactory(IToolTipFactory *pToolTipFac)
{
    m_tooltipFactory = pToolTipFac;
}

HWND SApplication::GetMainWnd()
{
    return m_hMainWnd;
}

BOOL SApplication::SetMsgLoopFactory(IMsgLoopFactory *pMsgLoopFac)
{
    m_msgLoopFactory = pMsgLoopFac;
    RemoveMsgLoop();
    SAutoRefPtr<IMessageLoop> pMsgLoop;
    m_msgLoopFactory->CreateMsgLoop(&pMsgLoop);
    AddMsgLoop(pMsgLoop);
    return TRUE;
}

IMsgLoopFactory *SApplication::GetMsgLoopFactory()
{
    return m_msgLoopFactory;
}

void SApplication::InitXmlNamedID(const SNamedID::NAMEDVALUE *pNamedValue, int nCount, BOOL bSorted)
{
    m_namedID.Init2(pNamedValue, nCount, bSorted);
}

void SApplication::InitXmlNamedID(const LPCWSTR *pNames, const int *nIds, int nCount)
{
    m_namedID.Init3(pNames, nIds, nCount, TRUE);
}

int SApplication::Str2ID(const SStringW &str)
{
    return m_namedID.String2Value(str);
}

SStringW SApplication::tr(const SStringW &strSrc, const SStringW &strCtx) const
{
    int nRet = m_translator->tr(&strSrc, &strCtx, NULL, 0);
    if (nRet == 0)
        return strSrc;
    SStringW strRet;
    wchar_t *pBuf = strRet.GetBufferSetLength(nRet - 1);
    m_translator->tr(&strSrc, &strCtx, pBuf, nRet);
    strRet.ReleaseBuffer();
    return strRet;
}

IWindow *SApplication::CreateWindowByName(LPCWSTR pszWndClass) const
{ // Supports creating controls using control names like button.ok; for this format, button.ok is automatically applied as the class attribute.
    SStringW strClsName = pszWndClass;
    int nPos = strClsName.ReverseFind(L'.');
    if (nPos != -1)
        strClsName = strClsName.Left(nPos);
    IWindow *pRet = (IWindow *)CreateObject(strClsName, Window);
    if (pRet && nPos != -1)
    {
        pRet->SetAttribute(L"class", pszWndClass, TRUE);
    }
    return pRet;
}

ISkinObj *SApplication::CreateSkinByName(LPCWSTR pszSkinClass) const
{
    return (ISkinObj *)CreateObject(pszSkinClass, Skin);
}

IInterpolator *SApplication::CreateInterpolatorByName(LPCWSTR pszName) const
{
    return (IInterpolator *)CreateObject(pszName, Interpolator);
}

IAnimation *SApplication::CreateAnimationByName(LPCWSTR pszName) const
{
    return (IAnimation *)CreateObject(pszName, Animation);
}

IValueAnimator *SApplication::CreateValueAnimatorByName(LPCWSTR pszName) const
{
    return (IValueAnimator *)CreateObject(pszName, ValueAnimator);
}

void SApplication::SetLogManager(ILogMgr *pLogMgr)
{
    m_logManager = pLogMgr;
    if (m_logManager)
    {
        SLog::setLogCallback(SouiLog_Callback);
    }
    else
    {
        SLog::setLogCallback(NULL);
    }
}

ILogMgr *SApplication::GetLogManager()
{
    return m_logManager;
}

SStringT SApplication::GetAppDir() const
{
    return m_strAppDir;
}

void SApplication::SetAppDir(const SStringT &strAppDir)
{
    m_strAppDir = strAppDir;
}

IAttrStorageFactory *SApplication::GetAttrStorageFactory()
{
    return m_pAttrStroageFactory;
}

void SApplication::SetAttrStorageFactory(IAttrStorageFactory *pAttrStorageFactory)
{
    m_pAttrStroageFactory = pAttrStorageFactory;
}

BOOL SApplication::AddMsgLoop(IMessageLoop *pMsgLoop, BOOL bReplace)
{
    SAutoLock autoLock(m_cs);
    SASSERT(pMsgLoop != NULL);
    tid_t dwThreadID = ::GetCurrentThreadId();
    if (m_msgLoopMap.Lookup(dwThreadID) != NULL && !bReplace)
        return false; // in map yet

    m_msgLoopMap[dwThreadID] = pMsgLoop;
    return true;
}

BOOL SApplication::RemoveMsgLoop()
{
    SAutoLock autoLock(m_cs);
    MsgLoopMap::CPair *p = m_msgLoopMap.Lookup(::GetCurrentThreadId());
    if (!p)
    {
        return FALSE;
    }
    m_msgLoopMap.RemoveKey(p->m_key);
    return TRUE;
}

IMessageLoop *SApplication::GetMsgLoop(tid_t dwThreadID /**< = ::GetCurrentThreadId() */) const
{
    SAutoLock autoLock(m_cs);
    const MsgLoopMap::CPair *p = m_msgLoopMap.Lookup(dwThreadID);
    if (!p)
        return NULL;
    return p->m_value;
}

IResProviderMgr *SApplication::GetResProviderMgr(THIS)
{
    return this;
}

void SApplication::EnableNotifyCenter(THIS_ BOOL bEnable, int interval)
{
    if (bEnable)
    {
        if (m_pSingletons[SINGLETON_NOTIFYCENTER])
            return;
        m_pSingletons[SINGLETON_NOTIFYCENTER] = new SNotifyCenter(interval);
    }
    else
    {
        if (m_pSingletons[SINGLETON_NOTIFYCENTER])
        {
            DELETE_SINGLETON(SNotifyCenter);
        }
    }
}

IObject *SApplication::CreateObject(LPCWSTR pszName, SObjectType nType) const
{
    if (m_cbCreateObj)
    {
        IObject *pRet = m_cbCreateObj(this, pszName, nType);
        if (pRet)
        {
            return pRet;
        }
    }
    SObjectInfo objInfo;
    ObjInfo_New(&objInfo, pszName, nType);
    return SObjectFactoryMgr::CreateObject(objInfo);
}

void SApplication::SetCreateObjectCallback(THIS_ FunCreateObject cbCreateObj)
{
    m_cbCreateObj = cbCreateObj;
}

BOOL SApplication::RegisterObjFactory(THIS_ const IObjectFactory *objFac, BOOL bReplace)
{
    return RegisterFactory(objFac, bReplace);
}

BOOL SApplication::UnregisterObjFactory(THIS_ const IObjectFactory *objFac)
{
    SObjectInfo objInfo;
    objFac->GetObjectInfo(&objInfo);
    return UnregisterFactory(objInfo);
}

void SApplication::SetDefaultFontInfo(THIS_ LPCWSTR pszFontInfo)
{
    GETUIDEF->SetDefFontInfo(pszFontInfo);
}

void SApplication::SetCreateTaskLoopCallback(THIS_ FunCrateTaskLoop cbCreateTaskLoop)
{
    m_cbCreateTaskLoop = cbCreateTaskLoop;
}

BOOL SApplication::CreateTaskLoop(THIS_ int nCount, Priority priority, BOOL bAutoStart)
{
    if (!m_cbCreateTaskLoop)
        return FALSE;
    if (!m_lstTaskLoop.IsEmpty())
        return FALSE;
    m_lstTaskLoop.SetCount(nCount);
    for (int i = 0; i < nCount; i++)
    {
        m_lstTaskLoop[i].Attach(m_cbCreateTaskLoop());
        if (bAutoStart && m_lstTaskLoop[i])
        {
            m_lstTaskLoop[i]->start(SStringA().Format("taskloop_%d", i).c_str(), priority);
        }
    }
    return TRUE;
}

ITaskLoop *SApplication::GetTaskLoop(THIS_ int iTaskLoop)
{
    if (iTaskLoop >= 0 && iTaskLoop < (int)m_lstTaskLoop.GetCount())
    {
        return m_lstTaskLoop[iTaskLoop];
    }
    else
    {
        return NULL;
    }
}

SXmlNode SApplication::GetMessageBoxTemplate() const
{
    return m_xmlMessageBoxTemplate.root().child(L"soui");
}

SXmlNode SApplication::GetEditCtxMenuTemplate() const
{
    return m_xmlEditCtxMenuTemplate.root().first_child();
}

BOOL SApplication::SetEditCtxMenuTemplateResId(THIS_ LPCTSTR resId, IResProvider *pResProvider)
{
    return LoadXmlDocment(m_xmlEditCtxMenuTemplate, resId, pResProvider);
}

BOOL SApplication::SetMessageBoxTemplateResId(THIS_ LPCTSTR resId, IResProvider *pResProvider)
{
    if (!LoadXmlDocment(m_xmlMessageBoxTemplate, resId, pResProvider))
        return FALSE;
    SXmlNode uiRoot = m_xmlMessageBoxTemplate.root().child(L"soui");
    if (!uiRoot)
        return FALSE;
    if (!uiRoot.attribute(L"minSize").value()[0])
    {
        m_xmlMessageBoxTemplate.Reset();
        return FALSE;
    }
    return TRUE;
}

void SApplication::SetAttrAlias(THIS_ IAttrAlias *pAttrAlias)
{
    m_pAttrAlias = pAttrAlias;
}
const IAttrAlias *SApplication::GetAttrAlias() const
{
    return m_pAttrAlias;
}

BOOL SApplication::GetBaseClassName(THIS_ LPCWSTR pszClassName, int objType, wchar_t pszBaseClassName[MAX_OBJNAME]) const
{
    SObjectInfo objInfo;
    ObjInfo_New(&objInfo, pszClassName, objType);
    SObjectInfo baseClassInfo = BaseObjectInfoFromObjectInfo(objInfo);
    if (!ObjInfo_IsValid(&baseClassInfo))
        return FALSE;
    wcscpy_s(pszBaseClassName, MAX_OBJNAME, baseClassInfo.szName);
    return TRUE;
}

LPCWSTR SOUI_EXP GetAttrAlias(LPCWSTR pszAttr, IObject *pObject)
{
    if (const IAttrAlias *pAttrAlias = SApplication::getSingletonPtr()->GetAttrAlias())
    {
        return pAttrAlias->GetAttrAlias(pszAttr, pObject->GetObjectClass(), pObject->GetObjectType());
    }
    else
    {
        return pszAttr;
    }
}

SNSEND