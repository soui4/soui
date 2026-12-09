# 宿主窗口与对话框参考

基于 `demos/demo/MainDlg.h`、`MainDlg.cpp`、`MainDlg_Init.cpp` 的真实范式。SOUI 应用窗口分两类：**非模式窗口从 `SHostWnd` 派生，模式窗口从 `SHostDialog` 派生**。窗口类把 UI 交给 XML 描述，自己只负责消息映射、事件映射和初始化逻辑。

## 窗口类骨架

```cpp
#ifndef __MYDIALOG_H__
#define __MYDIALOG_H__

#include <core/SHostWnd.h>

class CMyDialog : public SHostWnd
{
  public:
    CMyDialog() : SHostWnd(UIRES.LAYOUT.mydlg)
    {
    }

  protected:
    LRESULT OnInitDialog(HWND hWnd, LPARAM lParam);
    void OnClose();
    void OnDestroy();

    // UI 控件事件表
    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_ok", OnBtnOk)
        EVENT_NAME_COMMAND(L"btn_cancel", OnBtnCancel)
    EVENT_MAP_END2(SHostWnd)

    // 宿主窗口消息表
    BEGIN_MSG_MAP_EX(CMyDialog)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        MSG_WM_DESTROY(OnDestroy)
        CHAIN_MSG_MAP(SHostWnd)
        REFLECT_NOTIFICATIONS_EX()
    END_MSG_MAP()

  private:
    void OnBtnOk();
    void OnBtnCancel();
};

#endif // __MYDIALOG_H__
```

要点：

- 构造函数用 `UIRES.LAYOUT.mydlg` 指定布局资源；这个名字来自 uiresbuilder 生成的资源索引（见 `app-init-and-resources.md`）。也可直接传 XML 路径或资源 ID 字符串。
- `SHostWnd` 派生类对应非模式窗口；`SHostDialog` 对应模式对话框（用 `DoModal()` 显示）。
- 类不必放在 `SNSBEGIN`/`SNSEND` 里——应用类通常直接用全局命名，`SNSBEGIN` 是给 SOUI 库内部类型用的。

## 两套映射表

SOUI 窗口有**两套**独立的映射表，别混淆：

1. **事件映射表** `EVENT_MAP_*`：处理 DUI 控件抛出的事件（点击、值改变、自定义事件）。宏在 `SOUI/include/event/SEventCrack.h`。
2. **宿主消息映射表** `BEGIN_MSG_MAP_EX` / `END_MSG_MAP()`：处理原生 Windows 消息（WM_CREATE、WM_SIZE、WM_TIMER、WM_CLOSE）。宏来自 WTL 风格的消息映射机制。

事件映射表以 `EVENT_MAP_END2(SHostWnd)` 收尾，宿主消息表以 `CHAIN_MSG_MAP(SHostWnd)` 加 `REFLECT_NOTIFICATIONS_EX()` 收尾。漏掉收尾宏会导致消息或事件断链。

## 事件映射宏速查

| 宏 | 处理函数签名 | 用途 |
|---|---|---|
| `EVENT_NAME_COMMAND(name, func)` | `void func()` | 按控件 name 处理命令（点击） |
| `EVENT_ID_COMMAND(id, func)` | `void func()` | 按控件 id 处理命令 |
| `EVENT_NAME_HANDLER(name, cd, func)` | `void func(IEvtArgs *pEvt)` | 按 name + 事件 ID 处理任意事件 |
| `EVENT_ID_HANDLER(id, cd, func)` | `void func(IEvtArgs *pEvt)` | 按 id + 事件 ID |
| `EVENT_HANDLER(cd, func)` | `void func(IEvtArgs *pEvt)` | 不区分来源，按事件 ID |
| `EVENT_NAME_CONTEXTMENU(name, func)` | `BOOL func(CPoint pt)` | 右键菜单，返回 TRUE 取消 |
| `EVENT_ID_COMMAND_RANGE(min, max, func)` | `void func(int nID)` | 一段 ID 共用一个处理 |

`EVENT_NAME_COMMAND` 匹配的是事件来源控件的 `name`，因此 XML 里的 `name` 必须与宏里的宽串完全一致。命令事件只对 `EVT_CMD` 生效（按钮点击会发这个事件）。

## 宿主消息映射宏速查

`MSG_WM_INITDIALOG(OnInitDialog)`、`MSG_WM_CREATE(OnCreate)`、`MSG_WM_DESTROY(OnDestroy)`、`MSG_WM_CLOSE(OnClose)`、`MSG_WM_SIZE(OnSize)`、`MSG_WM_TIMER(OnTimer)`、`MSG_WM_COMMAND(OnCommand)`。

自定义消息用 `MESSAGE_HANDLER(uMsg, func)`。

## 消息继续传递

宿主窗口处理消息时，如果基类还需要继续处理，用 `SetMsgHandled(FALSE)`：

```cpp
int CMyDialog::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    ModifyStyle(WS_BORDER, 0);
    SetMsgHandled(FALSE);   // 让 SHostWnd 继续默认处理
    return 0;
}

void CMyDialog::OnSize(UINT nType, CSize size)
{
    SetMsgHandled(FALSE);   // 布局、DPI 自适应依赖 SHostWnd 继续处理
    // ...自己的逻辑...
}
```

或者显式调用基类：`SHostWnd::OnSize(nType, size)`。两者选一，`SetMsgHandled(FALSE)` 更简洁通用。漏掉时常见症状：窗口边框/圆角不对、缩放后布局不更新、DPI 不适配。

## 初始化里查找控件

`OnInitDialog` 在窗口创建完成后调用，是查找子控件、绑定数据、订阅事件的正确时机（构造阶段 XML 控件树还没建好）。

```cpp
LRESULT CMyDialog::OnInitDialog(HWND hWnd, LPARAM lParam)
{
    SButton *pBtn = FindChildByName2<SButton>(L"btn_ok");
    if (pBtn)
        pBtn->SetWindowText(_T("确定"));

    SWindow *pTitle = FindChildByID(R.id.txt_title);
    if (pTitle)
        pTitle->SetWindowText(GETSTRING(R.string.title));
    return 0;
}
```

三种查找方式：`FindChildByName2<T>(L"name")`、`FindChildByID(R.id.xxx)`、`FindChildByID2<T>(R.id.xxx)`。要判空。类型明确时用 `2<T>` 版本避免强转。

## 显示窗口

- 非模式：`CMyDialog *pWnd = new CMyDialog(); pWnd->Create(NULL); pWnd->ShowWindow(SW_SHOW);`
- 模式：`CMyDialog dlg; dlg.DoModal();`
- 关闭：`DestroyWindow()`；退出应用：`PostMessage(WM_CLOSE)` 或 `GetNative()->SendMessage(WM_SYSCOMMAND, SC_CLOSE)`。

## 常见错误

- 在构造函数里 `FindChildByName` — 此时控件树还没创建，返回 `NULL`。
- 只有 `EVENT_MAP` 没有 `BEGIN_MSG_MAP_EX`（或反过来）— 一类消息完全不响应。
- `EVENT_MAP_END2` 里写的基类不对（如混用 `SHostDialog`）— 事件不会冒泡到基类。
- `OnClose` 里只 `DestroyWindow()` 但不释放成员指针 — 在 `OnDestroy` 里按初始化逆序清理。
- 宿主消息处理函数忘了 `SetMsgHandled(FALSE)` — 基类行为丢失。
