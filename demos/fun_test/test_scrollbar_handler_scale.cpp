#include <souistd.h>
#include <core/SScrollBarHandler.h>
#include <core/SSkin.h>
#include <gtest/gtest.h>
#include "test_container.h"

using namespace SOUI;

namespace
{
    class ScaledContainer : public funtest::TestContainer
    {
      public:
        explicit ScaledContainer(int nScale)
            : m_nScale(nScale)
        {
        }

        STDMETHOD_(int, GetScale)(CTHIS) SCONST OVERRIDE
        {
            return m_nScale;
        }

      private:
        int m_nScale;
    };

    class MockScrollBarHost : public IScrollBarHost
    {
      public:
        MockScrollBarHost(ISwndContainer *pContainer, int nArrowSize)
            : m_pContainer(pContainer)
            , m_nArrowSize(nArrowSize)
            , m_nLastTrackPos(-1)
        {
            memset(&m_si, 0, sizeof(m_si));
            m_si.nMin = 0;
            m_si.nMax = 9999;
            m_si.nPage = 1;
            m_si.nPos = 0;
            m_si.nTrackPos = -1;
        }

        STDMETHOD_(CRect, GetScrollBarRect)(CTHIS_ BOOL bVert) SCONST OVERRIDE
        {
            return CRect(0, 0, 24, 400);
        }
        STDMETHOD_(ISkinObj *, GetScrollBarSkin)(CTHIS_ BOOL bVert) SCONST OVERRIDE
        {
            return const_cast<SSkinScrollbar *>(&m_skin);
        }
        STDMETHOD_(const SCROLLINFO *, GetScrollBarInfo)(CTHIS_ BOOL bVert) SCONST OVERRIDE
        {
            return &m_si;
        }
        STDMETHOD_(int, GetScrollBarArrowSize)(CTHIS_ BOOL bVert) SCONST OVERRIDE
        {
            return m_nArrowSize;
        }
        STDMETHOD_(void, OnScrollUpdatePart)(THIS_ BOOL bVert, int iPart) OVERRIDE
        {
        }
        STDMETHOD_(void, OnScrollUpdateThumbTrack)(THIS_ BOOL bVert, int nPos) OVERRIDE
        {
            m_nLastTrackPos = nPos;
        }
        STDMETHOD_(ISwndContainer *, GetScrollBarContainer)(THIS) OVERRIDE
        {
            return m_pContainer;
        }
        STDMETHOD_(BOOL, IsScrollBarEnable)(THIS_ BOOL bVertical) SCONST OVERRIDE
        {
            return TRUE;
        }
        STDMETHOD_(void, OnScrollCommand)(THIS_ BOOL bVert, int iCmd, int nPos) OVERRIDE
        {
        }
        STDMETHOD_(void, OnScrollSetTimer)(THIS_ BOOL bVert, char id, UINT uElapse) OVERRIDE
        {
        }
        STDMETHOD_(void, OnScrollKillTimer)(THIS_ BOOL bVert, char id) OVERRIDE
        {
        }
        STDMETHOD_(const IInterpolator *, GetScrollInterpolator)(CTHIS) SCONST OVERRIDE
        {
            return NULL;
        }
        STDMETHOD_(int, GetScrollFadeFrames)(CTHIS) SCONST OVERRIDE
        {
            return 0;
        }
        STDMETHOD_(BYTE, GetScrollThumbTrackMinAlpha)(CTHIS) SCONST OVERRIDE
        {
            return 0;
        }

        SCROLLINFO m_si;
        int m_nLastTrackPos;

      private:
        SSkinScrollbar m_skin;
        ISwndContainer *m_pContainer;
        int m_nArrowSize;
    };

    class InspectableScrollBarHandler : public SScrollBarHandler
    {
      public:
        InspectableScrollBarHandler(IScrollBarHost *pH, bool bVert)
            : SScrollBarHandler(pH, bVert)
        {
        }

        DWORD PartState(int iPart) const
        {
            return GetPartState(iPart);
        }
    };
} // namespace

TEST(soui_scrollbar_handler, thumb_min_size_uses_default_layout_unit)
{
    ScaledContainer container100(100);
    MockScrollBarHost host100(&container100, 12);
    SScrollBarHandler scaled100(&host100, true);

    ScaledContainer container200(200);
    MockScrollBarHost host200(&container200, 12);
    SScrollBarHandler scaled200(&host200, true);

    // 轨道可用高度 376px，只有 1 页 / 10000 行，需要启用最小长度。
    // fun_test 的 SLayoutSize::defUnit 是 px，18.f 换算后仍是 18px；
    // demos/demo 的 uidef/init.xml 配了 dp，那里 200% 才会得到 36px。
    EXPECT_EQ(18, scaled100.GetPartRect(SB_THUMBTRACK).Height());
    EXPECT_EQ(18, scaled200.GetPartRect(SB_THUMBTRACK).Height());
}

TEST(soui_scrollbar_handler, thumb_disappears_when_rail_smaller_than_min)
{
    ScaledContainer container(200);
    MockScrollBarHost host(&container, 192); // 轨道只剩 16px，小于最小滑块 18px
    SScrollBarHandler handler(&host, true);

    EXPECT_EQ(0, handler.GetPartRect(SB_THUMBTRACK).Height());
}

TEST(soui_scrollbar_handler, drag_mapping_uses_min_size)
{
    ScaledContainer container(200);
    MockScrollBarHost host(&container, 12);
    host.m_si.nMax = 999;
    SScrollBarHandler handler(&host, true);

    // px 默认单位下最小滑块 18px，可用拖动距离 376-18=358px。
    ASSERT_TRUE(handler.OnMouseDown(CPoint(12, 20)));
    handler.OnMouseMove(CPoint(12, 30));
    EXPECT_EQ(27, host.m_nLastTrackPos); // 10 * 999 / 358
}

TEST(soui_scrollbar_handler, arrow_buttons_follow_scrollbar_hover_state)
{
    ScaledContainer container(100);
    MockScrollBarHost host(&container, 12);
    InspectableScrollBarHandler handler(&host, true);

    EXPECT_EQ(SBST_NORMAL, handler.PartState(SB_LINEUP));
    EXPECT_EQ(SBST_NORMAL, handler.PartState(SB_LINEDOWN));

    // Hovering the thumb exposes both arrow buttons as part of the hovered scrollbar.
    handler.OnMouseHover(CPoint(12, 20));
    EXPECT_EQ(SBST_HOVER, handler.PartState(SB_LINEUP));
    EXPECT_EQ(SBST_HOVER, handler.PartState(SB_LINEDOWN));
    EXPECT_EQ(SBST_HOVER, handler.PartState(SB_THUMBTRACK));

    handler.OnMouseLeave();
    EXPECT_EQ(SBST_NORMAL, handler.PartState(SB_LINEUP));
    EXPECT_EQ(SBST_NORMAL, handler.PartState(SB_LINEDOWN));

    handler.OnMouseHover(CPoint(12, 4));
    ASSERT_TRUE(handler.OnMouseDown(CPoint(12, 4)));
    EXPECT_EQ(SBST_PUSHDOWN, handler.PartState(SB_LINEUP));
    EXPECT_EQ(SBST_HOVER, handler.PartState(SB_LINEDOWN));
    handler.OnMouseUp(CPoint(12, 4));
}
