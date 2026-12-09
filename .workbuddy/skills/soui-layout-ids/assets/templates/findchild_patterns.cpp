// FindChild 常见场景速查（可直接复制片段改名）。
// 前提：入口已调用 InitXmlNamedID，且查找发生在控件树建立之后。

#include "resource.h"

void CMyDlg::DemoFindPatterns()
{
    // 1) 唯一控件，只要 SWindow*
    SWindow *pBtn = FindChildByID(R.id.btn_close);

    // 2) 唯一控件，需要具体类型 + 失败日志（推荐默认写法）
    SButton *pTyped = FindChildByID2<SButton>(R.id.btn_close);

    // 3) 编译期常量场景（case / 数组维度 / 模板参数）
    switch (m_nLastAction) {
    case R.ID.btn_close:   OnClose();   break;
    case R.ID.btn_min:     OnMin();     break;
    default: break;
    }

    // 4) name 运行时才知道
    const wchar_t *pszName = L"edit_track_3";
    SEdit *pEdit = FindChildByName2<SEdit>(pszName);

    // 5) 路径查找：解决多个同名控件
    SWindow *pNested = GetRoot()->FindChildByNamePath(L"page_eq/btn_reset");

    // 6) 只找直接子级，不递归
    SWindow *pDirect = FindChildByName(L"caption", 1);

    // 7) 按类型找，不关心 name/id
    SListCtrl *pList = FindChildByClass<SListCtrl>();

    // 8) 从子控件回到根再找
    SWindow *pRootBtn = GetRoot()->FindChildByID(R.id.btn_save);

    // 所有查找结果都要判空；异步回来后重新找，不缓存旧指针
    if (pBtn && pTyped && pEdit && pNested && pDirect && pList && pRootBtn) {
        // ...
    }
}

// 列表项 / 模板内：以项面板为根，避免命中别的项
void CMyDlg::InitItem(SWindow *pItem)
{
    SWindow   *pIndex = pItem->FindChildByID(R.id.txt_index);
    SProgress *pBar   = pItem->FindChildByID2<SProgress>(R.id.progress_mp3_convert);
    (void)pIndex; (void)pBar;
}
