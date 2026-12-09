#ifndef __SFOOCTRL_H__
#define __SFOOCTRL_H__

SNSBEGIN

class SFooCtrl : public SWindow
{
    DEF_SOBJECT(SWindow, L"foo")

  public:
    SFooCtrl(void);
    ~SFooCtrl(void);

  protected:
    // 把 XML 属性映射到处理函数，属性名要与资源中的写法一致。
    HRESULT OnAttrText(const SStringW& strValue, BOOL bLoading);

    SOUI_ATTRS_BEGIN()
        ATTR_CUSTOM(L"text", OnAttrText)
    SOUI_ATTRS_END()

  protected:
    void OnLButtonUp(UINT nFlags, CPoint point);

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_LBUTTONUP(OnLButtonUp)
    SOUI_MSG_MAP_END()

  private:
    SStringW m_strText;
};

SNSEND

#endif // __SFOOCTRL_H__
