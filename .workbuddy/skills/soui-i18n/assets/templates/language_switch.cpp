#include "language_switch.h"
#include <SApp.h>
#include <interface/STranslator-i.h>

// 换成项目 uiresbuilder 生成的 R.id.* 与 lang/ 资源名。
const CLanguageSwitch::LangEntry CLanguageSwitch::m_langs[] = {
    { 1000, _T("lang:lang_cn") },   // 例：R.id.lang_cn
    { 1001, _T("lang:lang_en") },   // 例：R.id.lang_en
};
const int CLanguageSwitch::m_langCount = sizeof(m_langs) / sizeof(m_langs[0]);

CLanguageSwitch::CLanguageSwitch() : m_nLangID(0)
{
}

BOOL CLanguageSwitch::Switch(int nID)
{
    ITranslatorMgr *pTransMgr = SApplication::getSingletonPtr()->GetTranslator();
    if (!pTransMgr)
        return FALSE;

    LPCTSTR pszResId = NULL;
    for (int i = 0; i < m_langCount; ++i)
    {
        if (m_langs[i].id == nID)
        {
            pszResId = m_langs[i].resId;
            break;
        }
    }
    if (!pszResId)
        return FALSE;

    SXmlDoc xmlDoc;
    if (!SApplication::getSingletonPtr()->LoadXmlDocment(xmlDoc, pszResId))
        return FALSE;

    SAutoRefPtr<ITranslator> lang;
    pTransMgr->CreateTranslator(&lang);
    SXmlNode xmlLang = xmlDoc.root().child(L"language");
    lang->Load(&xmlLang, 1);    // 1 = LD_XML

    wchar_t szName[64] = { 0 };
    lang->GetName(szName);
    SStringW strName(szName);

    // 顺序至关重要：先 SetLanguage 清空旧模块，再 InstallTranslator 装新模块。
    pTransMgr->SetLanguage(strName);
    pTransMgr->InstallTranslator(lang);

    // 通知所有宿主窗口重翻译已有控件文本与 tip；漏掉则界面不刷新。
    SHostMgr::getSingletonPtr()->DispatchMessage(UM_SETLANGUAGE);

    // 应用语言包里的字体（中文字体/字符集）。
    SStringW strFontInfo;
    lang->getFontInfo(&strFontInfo);
    if (!strFontInfo.IsEmpty())
        GETUIDEF->SetDefFontInfo(strFontInfo);

    m_nLangID = nID;
    return TRUE;
}
