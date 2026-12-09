# 控制代码分模块组织参考

基于 `demos/SoTool/` 的真实范式。窗口逻辑膨胀时，把"按功能页/功能区"拆成独立 Handler，主窗口只做串联。这是 SoTool 管理十几个工具页的方式。

## 核心机制

SoTool 的 `CMainDlg` 只有一个薄壳，把每个功能页的控制逻辑放到独立 Handler 类：

```cpp
// MainDlg.h
class CMainDlg : public SOUI::SHostWnd
{
protected:
    EVENT_MAP_BEGIN()
        EVENT_NAME_COMMAND(L"btn_close", OnClose)
        // ...窗口级少量命令...
        CHAIN_EVENT_MAP_MEMBER(m_imgMergerHandler)
        CHAIN_EVENT_MAP_MEMBER(m_codeLineCounter)
        CHAIN_EVENT_MAP_MEMBER(m_2UnicodeHandler)
        CHAIN_EVENT_MAP_MEMBER(m_folderScanHandler)
        CHAIN_EVENT_MAP_MEMBER(m_calcMd5Handler)
        CHAIN_EVENT_MAP_MEMBER(m_windowHelperHander)
    EVENT_MAP_END2(SOUI::SHostWnd)

    BEGIN_MSG_MAP_EX(CMainDlg)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_CLOSE(OnClose)
        MSG_WM_SIZE(OnSize)
        CHAIN_MSG_MAP(SHostWnd)
        REFLECT_NOTIFICATIONS_EX()
    END_MSG_MAP()

protected:
    CImageMergerHandler     m_imgMergerHandler;
    CCodeLineCounterHandler m_codeLineCounter;
    C2UnicodeHandler        m_2UnicodeHandler;
    CFolderScanHandler      m_folderScanHandler;
    CCalcMd5Handler         m_calcMd5Handler;
    CWindowHelperHander     m_windowHelperHander;
};
```

```cpp
// MainDlg.cpp - 每个 Handler 自己初始化
BOOL CMainDlg::OnInitDialog(HWND hWnd, LPARAM lParam)
{
    m_imgMergerHandler.OnInit(GetRoot());
    m_codeLineCounter.OnInit(GetRoot());
    m_2UnicodeHandler.OnInit(GetRoot());
    // ...
    return 0;
}
```

每个 Handler 是一个成员对象，在自己的事件表里处理自己页的控件：

```cpp
// CodeLineCounterHandler.h
class CCodeLineCounterHandler : public CFolderHander
{
    friend class CMainDlg;
public:
    void OnInit(SOUI::SWindow *pRoot);
protected:
    void OnBtnGo();

    EVENT_MAP_BEGIN()
        EVENT_CHECK_SENDER_ROOT(m_pPageRoot)   // 关键：只处理自己页的事件
        EVENT_NAME_COMMAND(L"btn_go", OnBtnGo)
    EVENT_MAP_END2(CFolderHander)              // 链式到基类 Handler

    SOUI::SWindow * m_pPageRoot;
};
```

```cpp
// CodeLineCounterHandler.cpp
void CCodeLineCounterHandler::OnInit(SWindow *pRoot)
{
    m_pPageRoot = pRoot->FindChildByName(L"page_codeline");
    SASSERT(m_pPageRoot);
    // 初始化自己页的数据...
}
```

## 四个关键点

1. **`CHAIN_EVENT_MAP_MEMBER(member)`**：把成员 Handler 的事件表接入主窗口事件分发链。没有这一步，Handler 里的事件处理函数永远不会被调用。

2. **`EVENT_CHECK_SENDER_ROOT(m_pPageRoot)`**：限定只处理来自自己页根节点的事件。多页共用相同 `name`（如多个页都有 `btn_go`）时，这个宏防止 A 页的点击触发 B 页的处理函数。宏展开里会检查 `pEvt->Sender()` 是否是 `m_pPageRoot` 或其后代。

3. **Handler 的 `OnInit(GetRoot())`**：传入主窗口根控件，Handler 自己 `FindChildByName(L"page_xxx")` 找到自己的页，之后所有查找都限定在自己的页根下。SoTool 里 Handler 之间还有继承（`CCodeLineCounterHandler : public CFolderHander`），子 Handler 复用父 Handler 的初始化逻辑。

4. **Handler 生命周期**：作为主窗口成员对象，随主窗口构造/析构。需动态资源时在 Handler 的 `OnInit` 里建、在析构或窗口 `OnDestroy` 里清理。

## 什么时候用这种结构

- 一个窗口有多个 tab 页/功能区，每区有独立的一批控件和逻辑（SoTool 的十几个工具页）。
- 单文件里事件映射和成员函数膨胀到难以维护。
- 多个页有同名控件（靠 `EVENT_CHECK_SENDER_ROOT` 隔离）。

简单窗口（一页、少量控件）不必拆，直接写在窗口类里更清晰。

## 另一种拆分：按功能拆多个 .cpp

`demos/demo/MainDlg` 用的是"同一个类、成员函数拆到多个编译单元"：

- `MainDlg.h` 声明所有消息映射、事件映射、成员函数。
- `MainDlg.cpp` 放消息映射主干、OnCreate/OnDestroy/OnCommand。
- `MainDlg_Init.cpp` 放 `OnInitDialog` 和各 Init 子函数。
- `MainDlg_List.cpp` / `MainDlg_Nav.cpp` / `MainDlg_Skin.cpp` / `MainDlg_Animation.cpp` 等按功能分组。

这种方式适合**单个复杂窗口**（逻辑多但共享状态），SoTool 的 Handler 方式适合**多个相对独立的功能页**。两者可以组合：Handler 内部再按功能拆 .cpp。

## 生成代码时的选择

- 用户说"多个工具页/多个功能区" → 用 Handler + `CHAIN_EVENT_MAP_MEMBER` + `EVENT_CHECK_SENDER_ROOT`。
- 用户说"一个窗口代码太多想拆分" → 用同类的多 .cpp 拆分，头文件集中声明映射表。
- 都不要漏 `EVENT_MAP_END2(基类)` 和 `CHAIN_MSG_MAP(基类)` 的收尾。

## 常见错误

- Handler 写了事件表但主窗口没 `CHAIN_EVENT_MAP_MEMBER` —— 事件永远不触发。
- 多页同名控件没用 `EVENT_CHECK_SENDER_ROOT` —— 点击 A 页触发 B 页逻辑。
- Handler 的 `OnInit` 没传 `GetRoot()` 或找错页根 —— 后续查找全落在错误节点。
- Handler 做成局部变量 —— 主窗口成员必须是持久对象，事件分发时要能访问。
