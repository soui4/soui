#ifndef __SMYCTRL_H__
#define __SMYCTRL_H__

SNSBEGIN

// 自定义业务事件：ID 用 EVT_EXTERNAL_BEGIN + N，N 在本应用内保持唯一
DEF_EVT_EXT(EventMyCtrlValueChanged, EVT_EXTERNAL_BEGIN + 500, {
    float value;
})

class SMyCtrl : public SWindow
{
    DEF_SOBJECT(SWindow, L"myctrl")

  public:
    SMyCtrl(void);
    virtual ~SMyCtrl(void);

    float GetValue() const;
    void SetValue(float v);

  protected:
    void OnPaint(IRenderTarget *pRT);
    void OnLButtonDown(UINT nFlags, CPoint pt);

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
        MSG_WM_LBUTTONDOWN(OnLButtonDown)
    SOUI_MSG_MAP_END()

  public:
    SOUI_ATTRS_BEGIN()
        ATTR_STRINGT(L"text", m_strText, TRUE)
        ATTR_COLOR(L"colorText", m_crText, TRUE)
        ATTR_FLOAT(L"min", m_min, TRUE)
        ATTR_FLOAT(L"max", m_max, TRUE)
    SOUI_ATTRS_END()

  protected:
    SStringT m_strText;
    COLORREF m_crText;
    float m_min;
    float m_max;
    float m_value;
};

SNSEND

#endif // __SMYCTRL_H__
