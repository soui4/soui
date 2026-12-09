# 自定义控件参考

基于 `controls.extend/SLightButton.h`、`controls.extend/SImageKnob.h`、`controls.extend/SCheckBox2.h` 的真实范式。自定义控件都是从 `SWindow`（或某个现成控件）派生，靠宏把 C++ 类、XML 标签、属性、消息绑在一起。

## 最小骨架

```cpp
#ifndef __SMYCTRL_H__
#define __SMYCTRL_H__

SNSBEGIN

class SMyCtrl : public SWindow
{
    DEF_SOBJECT(SWindow, L"myctrl")

  public:
    SMyCtrl(void);
    virtual ~SMyCtrl(void);

  protected:
    void OnPaint(IRenderTarget *pRT);

    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)
    SOUI_MSG_MAP_END()

  public:
    SOUI_ATTRS_BEGIN()
        ATTR_STRINGT(L"text", m_strText, TRUE)
        ATTR_COLOR(L"colorText", m_crText, TRUE)
    SOUI_ATTRS_END()

  protected:
    SStringT m_strText;
    COLORREF m_crText;
};

SNSEND

#endif // __SMYCTRL_H__
```

四个必备要素：

1. `DEF_SOBJECT(基类, L"标签名")` — 第二个参数决定 XML 里写什么标签。
2. `SOUI_MSG_MAP_BEGIN()` / `SOUI_MSG_MAP_END()` — 声明要处理的 Windows 消息。
3. `SOUI_ATTRS_BEGIN()` / `SOUI_ATTRS_END()` — 声明 XML 属性到成员/处理函数的映射。
4. 构造函数里若控件有自定义事件，注册事件（见 `events.md`）。

## 常用消息映射宏

| 宏 | 处理函数签名 |
|---|---|
| `MSG_WM_PAINT_EX(func)` | `void func(IRenderTarget *pRT)` |
| `MSG_WM_ERASEBKGND_EX(func)` | `BOOL func(IRenderTarget *pRT)` |
| `MSG_WM_LBUTTONDOWN(func)` | `void func(UINT nFlags, CPoint pt)` |
| `MSG_WM_LBUTTONUP(func)` | `void func(UINT nFlags, CPoint pt)` |
| `MSG_WM_MOUSEMOVE(func)` | `void func(UINT nFlags, CPoint pt)` |
| `MSG_WM_TIMER_EX(func)` | `void func(char cTimerID)` |
| `MSG_WM_KEYDOWN(func)` | `void func(UINT nChar, UINT nRepCnt, UINT nFlags)` |

绘制在 `OnPaint(IRenderTarget *pRT)` 里用 `IRenderTarget` 接口：`DrawText`、`DrawLine`、`FillRect`、`DrawRect` 等；取客户区用 `GetClientRect(&rc)`。不要直接拿 HDC 用 GDI 函数（`IRenderTarget` 抽象了 Skia/GDI 两种后端）。

## 属性映射宏

简单属性直接绑成员，第三个参数 `bRedraw` 表示属性变化时是否重绘：

```cpp
ATTR_BOOL(L"showRect", m_bShowRect, TRUE)
ATTR_INT(L"count", m_nCount, TRUE)
ATTR_FLOAT(L"min", m_min, TRUE)
ATTR_STRINGT(L"text", m_strText, TRUE)
ATTR_COLOR(L"colorText", m_crText, TRUE)
ATTR_LAYOUTSIZE(L"width", m_width, TRUE)
```

注意属性名是宽串字面量 `L"..."`；大小写按 XML 里实际写法。

复杂属性（需要解析字符串、校验范围、联动其他字段）用自定义处理函数：

```cpp
protected:
    HRESULT OnAttrStartAngle(const SStringW &value, BOOL bLoading);

    SOUI_ATTRS_BEGIN()
        ATTR_CUSTOM(L"startAngle", OnAttrStartAngle)
    SOUI_ATTRS_END()
```

实现里用 `AttrCracker` 一族函数解析，例如 `xsdToFloat` / `xsdToInt` / `S_CW2T(value)`，返回 `S_OK` 或 `E_FAIL`；`bLoading` 为 TRUE 表示 XML 加载阶段设置属性，为 FALSE 表示运行期调用 `SetAttribute`。具体解析函数从 `SOUI/include/helper/SAttrCracker.h` 和已有控件实现里找同名用法。

## 注册到框架

控件类要能被 XML 使用，必须注册。两种方式：

- 应用自己注册的窗口类：`app.RegisterWindowClass<SMyCtrl>();`（见 `app-init-and-resources.md`）。
- controls.extend 里随扩展库注册的控件：通过 `SCtrlsRegister::RegisterCtrls(&app)` 或对应工厂注册，具体看该控件所在模块的注册入口。

`DEF_SOBJECT` 只负责声明标签与类名的映射，不等于自动注册。忘记注册时，XML 里出现该标签会创建失败。

## 自定义事件

若控件要向外面抛事件（如值改变），按四步：

```cpp
// 1. 头文件里定义事件（放在 SNSBEGIN 内、类外）
DEF_EVT_EXT(EventMyValueChanged, EVT_EXTERNAL_BEGIN + 500, {
    float value;
})

// 2. 构造函数注册
SMyCtrl::SMyCtrl(void)
{
    GetEventSet()->addEvent(EVENTID(EventMyValueChanged));
}

// 3. 在合适的时机触发
EventMyValueChanged evt(this);
evt.value = newValue;
FireEvent(evt);

// 4. 使用方在事件映射表里处理
EVENT_NAME_HANDLER(L"myctrl1", EventMyValueChanged::EventID, OnMyValueChanged)
```

事件 ID 用 `EVT_EXTERNAL_BEGIN + N`，N 在应用内保持唯一，避免与已有事件冲突（`EVT_EXTERNAL_BEGIN` 是给外部/应用自定义事件的起始值）。详见 `events.md`。

## 常见错误

- 把 `OnPaint` 写成 `void OnPaint(HDC hdc)` — SOUI 用 `IRenderTarget*`。
- 属性宏第三个参数漏写或写成 `false` — 应为 `TRUE` / `FALSE`。
- `DEF_SOBJECT` 标签名用了窄串 `"myctrl"` — 必须是 `L"myctrl"`。
- 在控件里直接 `new` 资源却不析构 — 遵循 `OnDestroy` 或析构函数释放；持有接口用 `SAutoRefPtr`。
- 自定义事件只 `FireEvent` 没 `addEvent` — 事件不会被分发。
