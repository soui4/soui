# games 客户端的真实持有范式

三个客户端（`games/junqi/client`、`games/cnchess/client`、`games/upgrade/client`）在引用计数用法上高度一致，可当作应用侧范本。

## 主题对象：自定义类 + 成员持有

```cpp
// games/junqi/client/SGameTheme.h:145
class SGameTheme : public TObjRefImpl<IObjRef>
{
    SAutoRefPtr<ISkinPool> m_pSkinPool;
    std::map<SStringW, SAutoRefPtr<IWindow> > m_mapWidgets;
    std::map<SStringW, SAutoRefPtr<IAnimation> > m_mapAnimations;
    ...
};

// games/junqi/client/main.cpp:76
SAutoRefPtr<SGameTheme> theme(new SGameTheme(), FALSE);
```

模式说明：

- `SGameTheme` 只需要引用计数，不需要 SOUI 的 RTTI/XML 属性，所以直接 `TObjRefImpl<IObjRef>`。
- `new` 出来后立刻 `FALSE` 构造接管，不做第二次 `AddRef`。
- 主题内部用 `SAutoRefPtr` 成员持有皮肤池和对象映射；`std::map` 的值类型是智能指针，容器析构会逐项释放。
- 创建皮肤池：`m_pSkinPool.Attach(SUiDef::CreateSkinPool(TRUE));`（`SGameTheme.cpp:11`）—— 工厂返回带引用的对象，用 `Attach`。

## 动画工具函数：以 SAutoRefPtr 作为返回类型

```cpp
// games/junqi/client/utils.h
static SAutoRefPtr<IValueAnimator> MoveSprite(IWindow *pSprite,
                                               AnchorPos fromPos,
                                               AnchorPos toPos,
                                               int nSpeed);

// games/junqi/client/utils.cpp:80-88
SAutoRefPtr<IValueAnimator> Util::MoveSprite(...)
{
    SLayoutSize pos[2] = { ... };
    SAutoRefPtr<IValueAnimator> pAnimator(
        SPropertyAnimator::ofPosition(pSprite, LayoutProperty::POSITION,
                                      pos, ARRAYSIZE(pos), sizeof(AnchorPos)),
        FALSE);
    ...
    return pAnimator;                 // 按值返回，拷贝 AddRef / 局部析构 Release
}
```

模式说明：

- 工厂 `ofPosition` / `ofFloat` / `ofPropertyValuesHolder` 返回带 1 个引用的裸指针，统一用 `FALSE` 构造接管。
- 多个 holder 也是同样的写法（`utils.cpp:109-113`：`ofPosition` + `ofByte` 两个 holder 都 `FALSE` 构造）。
- 函数返回 `SAutoRefPtr<T>` 是安全的：调用方得到恰好一份引用，不需要手动 `Release`。
- 变量 `typedef SMap<IWindow *, SAutoRefPtr<IValueAnimator> > MovingCardMap;`（`utils.cpp:7`）用智能指针作为映射值，避免动画对象在管理表中悬空。

## 动画组与卡牌容器

```cpp
// games/upgrade/client/UpgradeGame.cpp:922
SAutoRefPtr<IAnimatorGroup> group(new SAnimatorGroup(AGID_POSTCARD_DONE), FALSE);

// games/upgrade/client/SSpriteCard.cpp:69
m_pImg.Attach(LOADIMAGE2(value));

// games/upgrade/client/SSpriteCard.cpp:129
m_pLayoutParam.Attach(new SAnchorLayoutParam());

// games/upgrade/client/UpgradeGame.h:591
SList<SAutoRefPtr<IAnimatorGroup> > m_animatorGroupList;
```

模式说明：

- `new` + `FALSE` 与 `Attach(new ...)` 两种写法并存，语义相同。
- `m_pImg.Attach(LOADIMAGE2(value))` 同时完成"释放旧图 + 接管新图"，是替换资源的标准写法。
- 列表持有动画组，保证动画运行期间对象存活；动画结束回调里再从列表移除。

## 回调对象：多接口混合

```cpp
// games/junqi/client/LobbyHandler.h:16
class LobbyHandler : public TObjRefImpl<SObject>,
                     public WebSocketClient::IListener,
                     public IConnListener2
{ ... };

// games/junqi/client/WebSocketClient.h
SAutoRefPtr<IWebsocket> m_pWebsocket;
SAutoRefPtr<IWsClient> m_pWsClient;
SAutoRefPtr<WebSocketConnListener> m_pListener;
SAutoRefPtr<IMessageLoop> m_pLoop;
```

模式说明：

- 回调对象需要 RTTI/属性能力时混入 `SObject`，同时实现多个业务接口；引用计数由 `TObjRefImpl<SObject>` 提供。
- 网络和消息循环对象用成员智能指针持有，析构顺序决定回调是否安全：先停止循环/断开连接，再释放回调对象。
- `WebSocketConnListener : TObjRefImpl<IConnListener>`（`games/*/client/WebSocketClient.h:18`），交给 `SAutoRefPtr<WebSocketConnListener>` 管理。

## wasm 入口：全局主题

```cpp
// games/cnchess/client/wasm/cnchess_main.cpp:503
g_pTheme.Attach(new SGameTheme());
```

全局/静态 `SAutoRefPtr` 同样需要 `Attach` 接管 `new` 的初始引用。注意静态对象的析构发生在 `main` 返回之后，若此时还有异步回调在运行，需要显式清理并等待。

## 可提炼的通用结论

1. 三个客户端没有一处用 `std::shared_ptr` 管理 SOUI 接口，也没有手写 `Release()` 成对管理（除了明确说明的底层 holder 场景）。
2. `FALSE` 构造 / `Attach` 用于接管新建或工厂返回；默认构造用于建立独立持有。
3. 需要延长生命的资源、动画、回调对象一律用成员 `SAutoRefPtr` 或智能指针容器；纯临时查询保留裸指针。
4. 自定义可计数类优先 `TObjRefImpl<IObjRef>`（只要计数）或 `TObjRefImpl<SObject>`（要 RTTI），多接口时再考虑 `TObjRefImpl2`。
