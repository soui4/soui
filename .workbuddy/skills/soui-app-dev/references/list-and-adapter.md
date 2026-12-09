# MVC 控件与适配器参考

基于 `demos/demo/CAdapter.h`、`MainDlg_Init.cpp`、`MainDlg_List.cpp` 的真实范式。SOUI 的列表类控件大多采用 MVC：控件（View）只负责显示和交互，数据由适配器（Adapter）提供，事件把交互回传给控制代码。

## 控件与适配器基类对照

| 控件 | 适配器基类 / 接口 | 头文件 |
|---|---|---|
| `SListCtrl` | 不用适配器，直接 `InsertItem` / `SetItemText` | `control/SListCtrl.h` |
| `SListView` | `SAdapterBase` → `ILvAdapter` | `helper/SAdapterBase.h` |
| `SMCListView` | `SMcAdapterBase` → `IMcAdapter` | `helper/SAdapterBase.h` |
| `STileView` | `SAdapterBase` | `helper/SAdapterBase.h` |
| `STreeView` | `STreeAdapterBase<T>` | `helper/SAdapterBase.h` |
| `SComboView` | 内部 `SListView` + `ILvAdapter` | `control/SComboView.h` |

生成代码前先看目标控件头文件和 `CAdapter.h` 里对应基类的真实实现，不要凭记忆写接口方法。

## 固定行高列表适配器（SAdapterBase）

```cpp
class CTestAdapterFix : public SAdapterBase
{
  public:
    virtual int WINAPI getCount()
    {
        return 50000;
    }

    virtual void WINAPI getView(int position, SItemPanel *pItem, SXmlNode xmlTemplate)
    {
        if (pItem->GetChildrenCount() == 0)
            pItem->InitFromXml(&xmlTemplate);   // 首用初始化，不要每次重建

        SButton *pBtn = pItem->FindChildByName2<SButton>(L"btn_test");
        pBtn->SetWindowText(SStringT().Format(_T("button %d"), position));
        pBtn->GetRoot()->SetUserData(position); // 把位置挂到 item 根，事件里取回

        pBtn->GetEventSet()->subscribeEvent(EventCmd::EventID,
            Subscriber(&CTestAdapterFix::OnButtonClick, this));
    }

    BOOL OnButtonClick(EventCmd *pEvt)
    {
        SButton *pBtn = sobj_cast<SButton>(pEvt->Sender());
        int iItem = pBtn->GetRoot()->GetUserData();
        // 处理第 iItem 项的点击
        return TRUE;
    }
};
```

要点：

- `getCount()` 返回数据总数；`getView(position, pItem, xmlTemplate)` 由框架在绘制项时回调，负责把数据填进 item 面板。
- `pItem->GetChildrenCount() == 0` 时 `InitFromXml(&xmlTemplate)`：item 面板是复用的，**不能每次 getView 都重建子控件**。
- 通过 `FindChildByName2<T>(L"name")` 找 item 模板里的控件——这些 `name` 来自 item 的 XML 模板。
- `SubscribeEvent` + `Subscriber(&类::方法, this)` 是推荐写法（模板函数自动推导事件类型），处理函数收具体事件类型指针（如 `EventCmd*`）并返回 `BOOL`。
- 事件里靠 `pEvt->Sender()` 拿到触发控件，`GetRoot()->GetUserData()` 取回项索引。

## 多列列表适配器（SMcAdapterBase）

`CTestMcAdapterFix` 派生自 `SMcAdapterBase`，用于 `SMCListView`。除了 `getCount` / `getView`，还要按多列接口实现取列数据等方法。数据变化时调用 `qsort_s` 一族排序后刷新（见 demo 的 `SortCmp`）。具体纯虚方法以 `helper/SAdapterBase.h` 的 `SMcAdapterBase` 声明为准。

## 树形适配器（STreeAdapterBase）

```cpp
class CTreeViewAdapter : public STreeAdapterBase<TreeItemData *>
{
    // 实现取子节点、取项数据等方法；GetItemData(loc) 取节点数据
};
```

`STreeView` 的项索引是 `HSTREEITEM`（树节点句柄），不是普通 int。事件里取到的是 `HSTREEITEM`，用它换数据。见 `CAdapter.h::CTreeViewAdapter`。

## 绑定流程

```cpp
void CMainDlg::InitListViews()
{
    SListView *pLstViewFix = FindChildByName2<SListView>("lv_test_fix");
    if (pLstViewFix)
    {
        ILvAdapter *pAdapter = new CTestAdapterFix;
        pLstViewFix->SetAdapter(pAdapter);
        pAdapter->Release();   // SetAdapter 内部 AddRef，用完 Release
    }

    SMCListView *pMcListView = FindChildByName2<SMCListView>("mclv_test");
    if (pMcListView)
    {
        IMcAdapter *pAdapter = new CTestMcAdapterFix;
        pMcListView->SetAdapter(pAdapter);
        pAdapter->Release();
    }

    STreeView *pTreeView = FindChildByName2<STreeView>("room_tv");
    if (pTreeView)
    {
        CTreeViewAdapter *pAdapter = new CTreeViewAdapter;
        pTreeView->SetAdapter(pAdapter);
        pAdapter->Release();
    }
}
```

流程：在 `OnInitDialog` 里 `FindChildByName2` 拿控件 → `new` 适配器 → `SetAdapter` → `Release` 本地引用。适配器对象由控件持有引用，不必自己长期持有。

注意 demo 里 `FindChildByName2<SListView>("lv_test_fix")` 用的是窄串字面量（无 `L`）；框架对窄/宽串都能接受，但**生成代码时优先用 `L"..."` 宽串**，与控件名和事件绑定保持一致。

## 数据变更与刷新

- 数据集变化后（增删排序），调用控件的 `NotifyDataSetChanged()` 一族方法刷新，不要手动重绘。
- 适配器里缓存的数据（如 `m_pCbxSel` 数组）按 `getCount()` 分配，析构里释放。
- 固定行高（`SAdapterBase`）与变高适配器（`getView` 里算不同高度）实现不同，别混用。

## 列表事件

```cpp
EVENT_MAP_BEGIN()
    EVENT_NAME_HANDLER(L"mclv_test", EventItemSelChanged::EventID, OnSelChanged)
    EVENT_NAME_HANDLER(L"mclv_test", EVT_CTXMENU, OnCtxMenu)
    EVENT_NAME_HANDLER(L"mclv_test", EventOfPanel::EventID, OnPanelEvent)
EVENT_MAP_END2(SHostWnd)
```

`EventOfPanel` 是列表项内部控件抛出的事件经面板转发到外层，适合处理"行内按钮/复选框点击"。`OnSelChanged` 里从事件取行索引，刷新状态栏等。

## 常见错误

- 在 `getView` 里每次都 `InitFromXml` —— item 面板是复用的，会重复创建子控件、内存暴涨。
- 适配器对象做成绑定函数里的局部变量 —— 控件持有的是引用计数，但数据源本身（如内部数组）要活得够久；按 demo 方式 `new` + `SetAdapter` + `Release` 最稳妥。
- `SetItemData` 挂的指针不释放 —— `OnDestroy` 里按初始化逆序清理。
- 数据变化后不通知刷新 —— 界面不更新。
- 用 `SListCtrl` 的方式（InsertItem）去操作 `SListView` —— 两者接口完全不同。
- 树控件用 int 当项索引 —— 应该是 `HSTREEITEM`。
