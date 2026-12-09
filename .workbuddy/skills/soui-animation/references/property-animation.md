# 属性动画：SPropertyAnimator 与关键帧

属性动画把求值结果写进 `IWindow` 的真实属性。工厂在 `SOUI/include/valueAnimator/SPropertyAnimator.h`，属性名常量在 `SOUI/include/core/SWnd.h` 的 `LayoutProperty` / `WindowProperty` 命名空间。

## 工厂与属性名

| 工厂 | 值类型 | 常用属性 |
|---|---|---|
| `ofFloat(target, prop, floats, n)` | `float` | `WindowProperty::SCALE` / `SCALE_X` / `ROTATE`、`LayoutProperty::WIDTH` / `HEIGHT` / `WEIGHT` |
| `ofInt(target, prop, ints, n)` | `int` | 整型布局属性 |
| `ofLayoutSize(target, prop, LAYOUTSIZE[], n)` | `LAYOUTSIZE` | `LayoutProperty::WIDTH` / `HEIGHT`，值用 `SLayoutSize(v, dp)` 显式单位 |
| `ofPosition(target, prop, AnchorPos[], n, sizeof(AnchorPos))` | `AnchorPos` | `LayoutProperty::POSITION` / `POSITION_X` / `POSITION_Y`，要求 AnchorLayout |
| `ofByte(target, prop, BYTE[], n)` | `BYTE` | `WindowProperty::ALPHA` |
| `ofPropertyValuesHolder(target, holders[], n)` | 混合 | 多属性同一时间线 |

完整常量：`LayoutProperty::{WIDTH,HEIGHT,OFFSET_X,OFFSET_Y,WEIGHT,EXTEND_*,ROW_WEIGHT,COL_WEIGHT,LEFT,TOP,RIGHT,BOTTOM,POSITION,POSITION_X,POSITION_Y}`；`WindowProperty::{ALPHA,COLOR_BKGND,COLOR_TEXT,SCALE,SCALE_X,SCALE_Y,ROTATE,TRANSLATE,TRANSLATE_X,TRANSLATE_Y}`。

## 单属性范式

`games/junqi/client/utils.cpp::ScaleSprite` / `ChangeSpriteHeight`：

```cpp
float values[] = { from, to };
SAutoRefPtr<IValueAnimator> animator(
    SPropertyAnimator::ofFloat(pSprite, WindowProperty::SCALE, values, ARRAYSIZE(values)), FALSE);
animator->setDuration(nSpeed);
Util::StartAnimator(animator, pSprite);   // 内部先 end 旧动画，再 addListener + start(container)
```

改变真实尺寸用 `SPropertyAnimator::ofLayoutSize(pTarget, LayoutProperty::WIDTH, layoutSizes, 2)`；值用 `SLayoutSize(100.f, dp)`，不要只写裸 float。

## 多属性 holder：同一帧同时生效

"移动并淡出"（`games/junqi/client/utils.cpp::MoveAndHideSprite`）：

```cpp
AnchorPos pos[] = { fromPos, toPos };
SAutoRefPtr<IPropertyValuesHolder> pPos(
    SPropertyValuesHolder::ofPosition(LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos)), FALSE);
SAutoRefPtr<IPropertyValuesHolder> pAlpha(
    SPropertyValuesHolder::ofByte(WindowProperty::ALPHA, alpha, 2), FALSE);
IPropertyValuesHolder *holders[] = { pPos, pAlpha };
SAutoRefPtr<IValueAnimator> animator(
    SPropertyAnimator::ofPropertyValuesHolder(pSprite, holders, ARRAYSIZE(holders)), FALSE);
animator->setDuration(nSpeed);
Util::StartAnimator(animator, pSprite);
```

不要为位置和透明度分别启动两个 animator：两帧之间会出现"已到位但还没淡出"的撕裂。

## 关键帧与权重

路径动画给多个关键帧；权重决定帧间耗时（`games/junqi/client/JunqiGame.cpp::MoveChessman`）：

```cpp
// lstPos[i] 是每一步的 AnchorPos，lstRotate[i] 是对应朝向
IPropertyValuesHolder *pPos = SPropertyValuesHolder::ofPosition(
    LayoutProperty::POSITION, lstPos.data(), lstPos.size(), sizeof(AnchorPos));
IPropertyValuesHolder *pRot = SPropertyValuesHolder::ofFloat(
    WindowProperty::ROTATE, lstRotate.data(), lstRotate.size());

// 权重取相邻关键帧距离：路程长的段花更多时间
for (int i = 0; i < lstCell.size(); i++) {
    if (i > 0) {
        lstWeight[i-1] = distance(lstCell[i], lstCell[i-1]);
        fTotalWeight += lstWeight[i-1];
    }
}
pPos->SetKeyFrameWeights(lstWeight.data(), lstWeight.size());
pRot->SetKeyFrameWeights(lstWeight.data(), lstWeight.size());

IPropertyValuesHolder *holders[] = { pPos, pRot };
SAutoRefPtr<IPropertyAnimator> animator(
    SPropertyAnimator::ofPropertyValuesHolder(pPiece, holders, 2), FALSE);
pPos->Release();
pRot->Release();
animator->setDuration(100 * fTotalWeight);
animator->SetID(ANI_MOVE);
animator->addListener(this);
animator->addUpdateListener(this);
Util::StartAnimator(animator, pPiece);
if (!m_bEnableAnimation) animator->end();   // 关闭动画时直接跳终态
```

`IPropertyValuesHolder::Fraction2FrameIndex(fraction)` 把进度映射到关键帧索引；配合 `SetUserData` 记录上一次索引，只在跨帧时切换贴图/播放音效，避免每帧重复工作。

## 位置动画前置条件

`ofPosition` 读取的是 `SAnchorLayoutParam::GetRawData()` 里的 `AnchorPos`。目标控件必须是 AnchorLayout 子节点：

```cpp
ILayoutParam *pParam = (ILayoutParam*)pSprite->GetLayoutParam();
SASSERT(pParam->IsClass(SAnchorLayoutParam::GetClassName()));
SAnchorLayoutParamStruct *pStruct = (SAnchorLayoutParamStruct*)pParam->GetRawData();
AnchorPos fromPos = pStruct->pos;
```

`AnchorPos` 的 `type` 与 `fOffsetX` / `fOffsetY` 必须保留；games 里统一设 `type=10`、`fOffsetX=fOffsetY=-0.5f` 做居中锚点。

## 生成检查清单

- [ ] 属性名来自 `LayoutProperty` / `WindowProperty` 常量，不是自造字符串。
- [ ] `ofPosition` 的目标使用 AnchorLayout；`LAYOUTSIZE` 值显式带 `dp`。
- [ ] 多属性用 holder 合并，关键帧按距离设置了权重。
- [ ] 工厂返回的 holder / animator 都由 `SAutoRefPtr` 或成对 `Release()` 管理。
- [ ] `start()` 传入目标 `GetContainer()` 或宿主窗口，且有结束/销毁清理。
