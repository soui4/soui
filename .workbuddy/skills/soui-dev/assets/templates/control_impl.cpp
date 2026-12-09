#include "stdafx.h"
#include "SFooCtrl.h"

SNSBEGIN

SFooCtrl::SFooCtrl(void) : m_strText()
{
}

SFooCtrl::~SFooCtrl(void)
{
}

HRESULT SFooCtrl::OnAttrText(const SStringW& strValue, BOOL bLoading)
{
    m_strText = strValue;
    return bLoading ? S_OK : S_OK;
}

void SFooCtrl::OnLButtonUp(UINT nFlags, CPoint point)
{
    // 处理鼠标抬起；需要让基类继续处理时调用 __super::OnLButtonUp(nFlags, point)。
    __super::OnLButtonUp(nFlags, point);
}

SNSEND
