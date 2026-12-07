/**
* Copyright (C) 2014-2050
* All rights reserved.
*
* @file       MainDlg_PropAnimator.cpp
* @brief      布局属性动画页演示实现
*
* Describe    由独立 propanimator_demo 合并而来,现在是「动画」分区下「布局动画」
*             页的内嵌内容(uires/xml/page_ani_prop.xml),不再另开宿主窗口。
*
*             演示 SPropertyAnimator / SPropertyValuesHolder / SAnimatorSet:
*               - 锚点布局(SAnchorLayout)窗口的位置关键帧动画与关键帧权重;
*               - 线性布局容器的宽度/高度/权重/多属性关键帧动画;
*               - AnimatorSet 的并行、串行与复杂依赖编排,以及位置还原。
*
*             动画容器直接传 CMainDlg 自身:SHostWnd 经 SWndContainerImpl 实现了
*             ITimelineHandlersMgr,动画时间线挂在主窗口上,页面切换不影响运行。
*/

#include "stdafx.h"
#include "MainDlg.h"
#include <valueAnimator/SPropertyAnimator.h>
#include <valueAnimator/SAnimatorSet.h>
#include <layout/SAnchorLayout.h>

#define kLogTag "propanim"

/**
* @brief      取锚点布局窗口当前的锚点参数(供位置动画作为起始/结束关键帧)
*/
static BOOL GetWindowAnchorPos(IWindow *pWnd, AnchorPos *pAnchorPos)
{
	if(!pWnd || !pAnchorPos)
		return FALSE;
	ILayoutParam *pLayoutParam = pWnd->GetLayoutParam();
	if(!pLayoutParam->IsClass(SAnchorLayoutParam::GetClassName()))
		return FALSE;
	SAnchorLayoutParamStruct *pAnchorLayoutParam = (SAnchorLayoutParamStruct *)pLayoutParam->GetRawData();
	*pAnchorPos = pAnchorLayoutParam->pos;
	return TRUE;
}

/**
* @brief      懒查找动画目标窗口
*
* Describe    页面在主布局解析时已创建,这里延迟到第一次点击时查找即可;
*             缓存后不再重复查找。
*/
SWindow * CMainDlg::GetPropAnimTarget()
{
	if(!m_pPropAnimTarget)
		m_pPropAnimTarget = FindChildByName(L"animation_target");
	return m_pPropAnimTarget;
}

//////////////////////////////////////////////////////////////////////////
// 布局属性动画:宽度 / 高度 / 大小 / 权重 / 多属性关键帧

void CMainDlg::OnPropWidthAnim()
{
	SWindow *pTarget = GetPropAnimTarget();
	if(!pTarget) return;

	//宽度从 100dp 到 300dp
	SLayoutSize values[] = {
		SLayoutSize(100.0f, dp),
		SLayoutSize(300.0f, dp)
	};
	IValueAnimator *pAnimator = SPropertyAnimator::ofLayoutSize(pTarget, LayoutProperty::WIDTH, values, 2);
	if(pAnimator)
	{
		pAnimator->setDuration(1000);
		pAnimator->start(this);
		pAnimator->Release();
	}
}

void CMainDlg::OnPropHeightAnim()
{
	SWindow *pTarget = GetPropAnimTarget();
	if(!pTarget) return;

	//高度从 50dp 到 150dp
	SLayoutSize values[] = {
		SLayoutSize(50.0f, dp),
		SLayoutSize(150.0f, dp)
	};
	IValueAnimator *pAnimator = SPropertyAnimator::ofLayoutSize(pTarget, LayoutProperty::HEIGHT, values, 2);
	if(pAnimator)
	{
		pAnimator->setDuration(800);
		pAnimator->start(this);
		pAnimator->Release();
	}
}

void CMainDlg::OnPropSizeAnim()
{
	SWindow *pTarget = GetPropAnimTarget();
	if(!pTarget) return;

	//宽高同时变化:用两个 PropertyValuesHolder 组成一个动画
	SLayoutSize widthValues[] = {
		SLayoutSize(100.0f, dp),
		SLayoutSize(200.0f, dp)
	};
	SLayoutSize heightValues[] = {
		SLayoutSize(50.0f, dp),
		SLayoutSize(100.0f, dp)
	};
	IPropertyValuesHolder *pWidthHolder = SPropertyValuesHolder::ofLayoutSize(LayoutProperty::WIDTH, widthValues, 2);
	IPropertyValuesHolder *pHeightHolder = SPropertyValuesHolder::ofLayoutSize(LayoutProperty::HEIGHT, heightValues, 2);
	IPropertyValuesHolder *holders[] = { pWidthHolder, pHeightHolder };

	IValueAnimator *pAnimator = SPropertyAnimator::ofPropertyValuesHolder(pTarget, holders, 2);
	if(pAnimator)
	{
		pAnimator->setDuration(1200);
		pAnimator->start(this);
		pAnimator->Release();
	}
	pWidthHolder->Release();
	pHeightHolder->Release();
}

void CMainDlg::OnPropWeightAnim()
{
	SWindow *pTarget = GetPropAnimTarget();
	if(!pTarget) return;

	//权重从 0.5 到 2.0,线性布局里另外两个静态窗口的位置随之变化
	float values[] = { 0.5f, 2.0f };
	IValueAnimator *pAnimator = SPropertyAnimator::ofFloat(pTarget, LayoutProperty::WEIGHT, values, 2);
	if(pAnimator)
	{
		pAnimator->setDuration(1500);
		pAnimator->start(this);
		pAnimator->Release();
	}
}

void CMainDlg::OnPropMultiAnim()
{
	SWindow *pTarget = GetPropAnimTarget();
	if(!pTarget) return;

	//宽度、高度、权重三属性关键帧动画(各 3 个关键帧)
	SLayoutSize widthValues[] = {
		SLayoutSize(80.0f, dp),
		SLayoutSize(160.0f, dp),
		SLayoutSize(120.0f, dp)
	};
	SLayoutSize heightValues[] = {
		SLayoutSize(40.0f, dp),
		SLayoutSize(120.0f, dp),
		SLayoutSize(80.0f, dp)
	};
	float weightValues[] = { 1.0f, 3.0f, 1.5f };

	IPropertyValuesHolder *pWidthHolder = SPropertyValuesHolder::ofLayoutSize(LayoutProperty::WIDTH, widthValues, 3);
	IPropertyValuesHolder *pHeightHolder = SPropertyValuesHolder::ofLayoutSize(LayoutProperty::HEIGHT, heightValues, 3);
	IPropertyValuesHolder *pWeightHolder = SPropertyValuesHolder::ofFloat(LayoutProperty::WEIGHT, weightValues, 3);
	IPropertyValuesHolder *holders[] = { pWidthHolder, pHeightHolder, pWeightHolder };

	IValueAnimator *pAnimator = SPropertyAnimator::ofPropertyValuesHolder(pTarget, holders, 3);
	if(pAnimator)
	{
		pAnimator->setDuration(2000);
		pAnimator->start(this);
		pAnimator->Release();
	}
	pWidthHolder->Release();
	pHeightHolder->Release();
	pWeightHolder->Release();
}

//////////////////////////////////////////////////////////////////////////
// 锚点位置动画

void CMainDlg::OnAnchorAnimation()
{
	SWindow *pLeftTop = FindChildByName(L"win_left_top");
	SWindow *pRightTop = FindChildByName(L"win_right_top");
	SWindow *pLeftBottom = FindChildByName(L"win_left_bottom");
	SWindow *pRightBottom = FindChildByName(L"win_right_bottom");
	SWindow *pCenter = FindChildByName(L"win_center");
	if(!pLeftTop || !pRightTop || !pLeftBottom || !pRightBottom || !pCenter)
		return;

	AnchorPos anchorPos[5];
	GetWindowAnchorPos(pLeftTop, anchorPos + 0);
	GetWindowAnchorPos(pRightTop, anchorPos + 1);
	GetWindowAnchorPos(pLeftBottom, anchorPos + 2);
	GetWindowAnchorPos(pRightBottom, anchorPos + 3);
	GetWindowAnchorPos(pCenter, anchorPos + 4);

	//左上 -> 中心 -> 左下:三关键帧,并给第一段设置更高的权重
	{
		AnchorPos pos[] = {
			anchorPos[0],
			anchorPos[4],
			anchorPos[2]
		};
		if(m_propAnimator1)
			m_propAnimator1->end();
		IPropertyAnimator *pAnimator = SPropertyAnimator::ofPosition(pLeftTop, LayoutProperty::POSITION,
			pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator)
		{
			float weights[] = { 1.0f, 5.0f };
			pAnimator->GetPropertyValuesHolderByIndex(0)->SetKeyFrameWeights(weights, ARRAYSIZE(weights));
			m_propAnimator1 = pAnimator;    //成员持有引用
			pAnimator->Release();
			m_propAnimator1->setDuration(2000);
			m_propAnimator1->start(this);
		}
	}

	//左下 -> 中心 -> 左上:方向相反的对称动画
	{
		AnchorPos pos[] = {
			anchorPos[2],
			anchorPos[4],
			anchorPos[0]
		};
		if(m_propAnimator2)
			m_propAnimator2->end();
		m_propAnimator2.Attach(SPropertyAnimator::ofPosition(pLeftBottom, LayoutProperty::POSITION,
			pos, ARRAYSIZE(pos), sizeof(AnchorPos)));
		if(m_propAnimator2)
		{
			m_propAnimator2->setDuration(2000);
			m_propAnimator2->start(this);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
// AnimatorSet:并行 / 串行 / 复杂依赖 / 还原

void CMainDlg::OnPropSetParallel()
{
	SWindow *pLeftTop = FindChildByName(L"set_left_top");
	SWindow *pRightTop = FindChildByName(L"set_right_top");
	SWindow *pLeftBottom = FindChildByName(L"set_left_bottom");
	SWindow *pRightBottom = FindChildByName(L"set_right_bottom");
	if(!pLeftTop || !pRightTop || !pLeftBottom || !pRightBottom)
		return;

	if(m_propAnimatorSet)
		m_propAnimatorSet->end();

	//PARALLEL:四个角上的窗口同时对向移动
	m_propAnimatorSet.Attach(new SAnimatorSet());
	m_propAnimatorSet->SetPlayMode(PARALLEL);

	AnchorPos anchorPos[4];
	GetWindowAnchorPos(pLeftTop, anchorPos + 0);
	GetWindowAnchorPos(pRightTop, anchorPos + 1);
	GetWindowAnchorPos(pLeftBottom, anchorPos + 2);
	GetWindowAnchorPos(pRightBottom, anchorPos + 3);

	{
		AnchorPos pos[] = { anchorPos[0], anchorPos[3] };
		IPropertyAnimator *pAnimator = SPropertyAnimator::ofPosition(pLeftTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator)
		{
			m_propAnimatorSet->AddAnimator(pAnimator);
			pAnimator->Release();
		}
	}
	{
		AnchorPos pos[] = { anchorPos[1], anchorPos[2] };
		IPropertyAnimator *pAnimator = SPropertyAnimator::ofPosition(pRightTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator)
		{
			m_propAnimatorSet->AddAnimator(pAnimator);
			pAnimator->Release();
		}
	}
	{
		AnchorPos pos[] = { anchorPos[2], anchorPos[1] };
		IPropertyAnimator *pAnimator = SPropertyAnimator::ofPosition(pLeftBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator)
		{
			m_propAnimatorSet->AddAnimator(pAnimator);
			pAnimator->Release();
		}
	}
	{
		AnchorPos pos[] = { anchorPos[3], anchorPos[0] };
		IPropertyAnimator *pAnimator = SPropertyAnimator::ofPosition(pRightBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator)
		{
			m_propAnimatorSet->AddAnimator(pAnimator);
			pAnimator->Release();
		}
	}

	m_propAnimatorSet->start(this);
}

void CMainDlg::OnPropSetSequential()
{
	SWindow *pLeftTop = FindChildByName(L"set_left_top");
	SWindow *pRightTop = FindChildByName(L"set_right_top");
	SWindow *pLeftBottom = FindChildByName(L"set_left_bottom");
	SWindow *pRightBottom = FindChildByName(L"set_right_bottom");
	if(!pLeftTop || !pRightTop || !pLeftBottom || !pRightBottom)
		return;

	if(m_propAnimatorSet)
		m_propAnimatorSet->end();

	//SEQUENCE:四个窗口依次向中心移动
	m_propAnimatorSet.Attach(new SAnimatorSet());
	m_propAnimatorSet->SetPlayMode(SEQUENCE);

	AnchorPos anchorPos[4];
	GetWindowAnchorPos(pLeftTop, anchorPos + 0);
	GetWindowAnchorPos(pRightTop, anchorPos + 1);
	GetWindowAnchorPos(pLeftBottom, anchorPos + 2);
	GetWindowAnchorPos(pRightBottom, anchorPos + 3);

	SAutoRefPtr<IPropertyAnimator> pAnimator1 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator2 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator3 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator4 = NULL;
	AnchorPos centerPos = { 4, 0, 0, -0.5f, -0.5f };

	{
		AnchorPos pos[] = { anchorPos[0], centerPos };
		pAnimator1 = SPropertyAnimator::ofPosition(pLeftTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator1)
		{
			pAnimator1->setDuration(500);
			m_propAnimatorSet->AddAnimator(pAnimator1);
		}
	}
	{
		AnchorPos pos[] = { anchorPos[1], centerPos };
		pAnimator2 = SPropertyAnimator::ofPosition(pRightTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator2)
		{
			pAnimator2->setDuration(500);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator2, pAnimator1);
		}
	}
	{
		AnchorPos pos[] = { anchorPos[2], centerPos };
		pAnimator3 = SPropertyAnimator::ofPosition(pLeftBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator3)
		{
			pAnimator3->setDuration(500);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator3, pAnimator2);
		}
	}
	{
		AnchorPos pos[] = { anchorPos[3], centerPos };
		pAnimator4 = SPropertyAnimator::ofPosition(pRightBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator4)
		{
			pAnimator4->setDuration(500);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator4, pAnimator3);
		}
	}

	m_propAnimatorSet->start(this);
}

void CMainDlg::OnPropSetComplex()
{
	SWindow *pLeftTop = FindChildByName(L"set_left_top");
	SWindow *pRightTop = FindChildByName(L"set_right_top");
	SWindow *pLeftBottom = FindChildByName(L"set_left_bottom");
	SWindow *pRightBottom = FindChildByName(L"set_right_bottom");
	if(!pLeftTop || !pRightTop || !pLeftBottom || !pRightBottom)
		return;

	if(m_propAnimatorSet)
		m_propAnimatorSet->end();

	//混合编排:动画1 先跑;2、3 在 1 之后并行;4 在 2 之后
	m_propAnimatorSet.Attach(new SAnimatorSet());

	AnchorPos anchorPos[4];
	GetWindowAnchorPos(pLeftTop, anchorPos + 0);
	GetWindowAnchorPos(pRightTop, anchorPos + 1);
	GetWindowAnchorPos(pLeftBottom, anchorPos + 2);
	GetWindowAnchorPos(pRightBottom, anchorPos + 3);

	SAutoRefPtr<IPropertyAnimator> pAnimator1 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator2 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator3 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator4 = NULL;

	{
		AnchorPos toPos = { 2, 300, anchorPos[0].y, -1, -1 };   //向右移动
		AnchorPos pos[] = { anchorPos[0], toPos };
		pAnimator1 = SPropertyAnimator::ofPosition(pLeftTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator1)
		{
			pAnimator1->setDuration(600);
			m_propAnimatorSet->AddAnimator(pAnimator1);
		}
	}
	{
		AnchorPos toPos = { 8, anchorPos[1].x, 300, -1, -1 };   //向下移动
		AnchorPos pos[] = { anchorPos[1], toPos };
		pAnimator2 = SPropertyAnimator::ofPosition(pRightTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator2)
		{
			pAnimator2->setDuration(600);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator2, pAnimator1);
		}
	}
	{
		AnchorPos toPos = { 0, anchorPos[2].x, 100, -1, -1 };   //向上移动
		AnchorPos pos[] = { anchorPos[2], toPos };
		pAnimator3 = SPropertyAnimator::ofPosition(pLeftBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator3)
		{
			pAnimator3->setDuration(600);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator3, pAnimator1);
		}
	}
	{
		AnchorPos toPos = { 6, 100, anchorPos[3].y, -1, -1 };   //向左移动
		AnchorPos pos[] = { anchorPos[3], toPos };
		pAnimator4 = SPropertyAnimator::ofPosition(pRightBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator4)
		{
			pAnimator4->setDuration(600);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator4, pAnimator2);
		}
	}

	m_propAnimatorSet->start(this);
}

void CMainDlg::OnPropSetRestore()
{
	SWindow *pLeftTop = FindChildByName(L"set_left_top");
	SWindow *pRightTop = FindChildByName(L"set_right_top");
	SWindow *pLeftBottom = FindChildByName(L"set_left_bottom");
	SWindow *pRightBottom = FindChildByName(L"set_right_bottom");
	if(!pLeftTop || !pRightTop || !pLeftBottom || !pRightBottom)
		return;

	if(m_propAnimatorSet)
		m_propAnimatorSet->end();

	//把四个窗口依次送回四个角
	m_propAnimatorSet.Attach(new SAnimatorSet());

	AnchorPos anchorPos[4];
	GetWindowAnchorPos(pLeftTop, anchorPos + 0);
	GetWindowAnchorPos(pRightTop, anchorPos + 1);
	GetWindowAnchorPos(pLeftBottom, anchorPos + 2);
	GetWindowAnchorPos(pRightBottom, anchorPos + 3);

	SAutoRefPtr<IPropertyAnimator> pAnimator1 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator2 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator3 = NULL;
	SAutoRefPtr<IPropertyAnimator> pAnimator4 = NULL;

	{
		AnchorPos toPos = { 0, 0, 0, 0, 0 };
		AnchorPos pos[] = { anchorPos[0], toPos };
		pAnimator1 = SPropertyAnimator::ofPosition(pLeftTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator1)
		{
			pAnimator1->setDuration(500);
			m_propAnimatorSet->AddAnimator(pAnimator1);
		}
	}
	{
		AnchorPos toPos = { 2, 0, 0, -1, 0 };
		AnchorPos pos[] = { anchorPos[1], toPos };
		pAnimator2 = SPropertyAnimator::ofPosition(pRightTop, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator2)
		{
			pAnimator2->setDuration(500);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator2, pAnimator1);
		}
	}
	{
		AnchorPos toPos = { 6, 0, 0, 0, -1 };
		AnchorPos pos[] = { anchorPos[2], toPos };
		pAnimator3 = SPropertyAnimator::ofPosition(pLeftBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator3)
		{
			pAnimator3->setDuration(500);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator3, pAnimator2);
		}
	}
	{
		AnchorPos toPos = { 8, 0, 0, -1, -1 };
		AnchorPos pos[] = { anchorPos[3], toPos };
		pAnimator4 = SPropertyAnimator::ofPosition(pRightBottom, LayoutProperty::POSITION, pos, ARRAYSIZE(pos), sizeof(AnchorPos));
		if(pAnimator4)
		{
			pAnimator4->setDuration(500);
			m_propAnimatorSet->AddAnimatorAfter(pAnimator4, pAnimator3);
		}
	}

	m_propAnimatorSet->start(this);
}
