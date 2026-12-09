#ifndef __LANGUAGE_SWITCH_H__
#define __LANGUAGE_SWITCH_H__

#include <souistd.h>
#include <helper/SHostMgr.h>
#include <res.mgr/SUiDef.h>

// 语言切换封装：范式来自 xmusic CMainDlg::OnLanguage。
// 使用时把 kLangs 数组里的 R.id.* / 资源名换成项目 uiresbuilder 生成的实际 ID。
class CLanguageSwitch
{
public:
    CLanguageSwitch();

    // nID 为 R.id.lang_cn / R.id.lang_en 等语言 ID。
    // 返回 TRUE 表示语言包已加载并安装。
    BOOL Switch(int nID);

    // 取当前语言 ID（未成功切换过返回 0）。
    int GetLanguageID() const { return m_nLangID; }

private:
    struct LangEntry
    {
        int id;
        LPCTSTR resId;
    };
    static const LangEntry m_langs[];
    static const int m_langCount;

    int m_nLangID;
};

#endif // __LANGUAGE_SWITCH_H__
