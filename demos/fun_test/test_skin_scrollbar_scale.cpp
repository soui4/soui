#include <souistd.h>
#include <core/SSkin.h>
#include <core/Svg.h>
#include <gtest/gtest.h>
#include "test_container.h"

using namespace SOUI;

namespace
{
    /**
     * Exposes the scrollbar skin's protected margin/source fields so the test
     * can check which coordinate space the margin lives in after Scale().
     */
    class CScrollbarScaleSkin : public SSkinScrollbar
    {
      public:
        void SetSvgForTest(ISvgObj *pSvg)
        {
            m_pSvg = pSvg;
        }
        void SetBitmapForTest(IBitmapS *pBmp)
        {
            m_pImg = pBmp;
        }
        void SetMarginForTest(int nMargin)
        {
            m_nMargin = nMargin;
        }
        int GetMarginForTest() const
        {
            return m_nMargin;
        }
        void ScaleTo(CScrollbarScaleSkin *pDst, int nScale)
        {
            _Scale(pDst, nScale);
        }
    };
} // namespace

#ifdef SOUI_ENABLE_SVG
TEST(soui_skin_scrollbar, svg_margin_stays_in_source_pixels_at_200_percent)
{
    funtest::HeadlessApp app;

    // 12px 一格的滚动条精灵，和 demos/demo 的 scrollbar_pill.svg 同尺寸约定。
    char szSvg[] = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"108\" height=\"48\">"
                   "<rect x=\"26\" y=\"0\" width=\"8\" height=\"12\" rx=\"4\"/>"
                   "</svg>";
    ISvgObjPtr pSvg = CreateSvgObj(szSvg);
    ASSERT_TRUE(pSvg != NULL);

    CScrollbarScaleSkin src;
    CScrollbarScaleSkin dst;
    src.SetMarginForTest(4);
    src.SetSvgForTest(pSvg);
    src.ScaleTo(&dst, 200);

    // SVG 源矩形仍以 12px 格为单位，DrawSVG9Patch 会再乘 200%，
    // margin 必须保持 4；若为 8 则上下圆角帽各 16px，在最小 18px 滑块上重叠成尖头。
    EXPECT_EQ(200, dst.GetScale());
    EXPECT_EQ(4, dst.GetMarginForTest());
}

// 返回该行左侧未绘制(白底)的像素数。滑块两端应该逐行向内收，形成圆角；
// 上下帽区重叠时第二行就会直接铺满，看起来像尖头。
static int LeadingEmptyPixels(IRenderTarget *pRT, int y, int nWidth)
{
    int n = 0;
    while (n < nWidth)
    {
        COLORREF cr = pRT->GetPixel(n, y);
        // 忽略抗锯齿的浅色边缘，只认实心填充像素。
        if (GetRValue(cr) < 200 || GetGValue(cr) < 200 || GetBValue(cr) < 200)
            break;
        n++;
    }
    return n;
}

TEST(soui_skin_scrollbar, scaled_thumb_keeps_rounded_corners_at_200_percent)
{
    funtest::HeadlessApp app;

    char szSvg[] = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"108\" height=\"48\">"
                   "<rect x=\"26\" y=\"0\" width=\"8\" height=\"12\" rx=\"4\"/>"
                   "</svg>";
    ISvgObjPtr pSvg = CreateSvgObj(szSvg);
    ASSERT_TRUE(pSvg != NULL);

    CScrollbarScaleSkin src;
    CScrollbarScaleSkin dst;
    src.SetMarginForTest(4); // 皮肤 margin 定义在 100% 坐标系里
    src.SetSvgForTest(pSvg);
    src.ScaleTo(&dst, 200);
    ASSERT_EQ(4, dst.GetMarginForTest());

    SAutoRefPtr<IRenderTarget> pRT;
    ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 24, 18));
    CRect rc(0, 0, 24, 18); // 200% 下的最小滑块(18px)与滚动条宽度(24px)
    pRT->BeginDraw();
    pRT->FillSolidRect(&rc, RGBA(255, 255, 255, 255));
    dst.DrawByState2(pRT, &rc, MAKESBSTATE(SB_THUMBTRACK, SBST_NORMAL, TRUE), 255);
    pRT->EndDraw();

    int nMid = LeadingEmptyPixels(pRT, 8, 24);
    int nTop0 = LeadingEmptyPixels(pRT, 0, 24);
    int nTop1 = LeadingEmptyPixels(pRT, 1, 24);
    int nTop2 = LeadingEmptyPixels(pRT, 2, 24);

    // 圆角帽逐行展开：第 0/1/2 行的左边界依次向中间收，直到中段才铺满。
    EXPECT_GT(nTop0, nTop1);
    EXPECT_GT(nTop1, nTop2);
    EXPECT_GT(nTop2, nMid);
}
#endif

TEST(soui_skin_scrollbar, bitmap_margin_scales_with_bitmap)
{
    funtest::HeadlessApp app;

    SAutoRefPtr<IBitmapS> pBmp;
    ASSERT_TRUE(app.renderFactory->CreateBitmap(&pBmp));
    ASSERT_TRUE(SUCCEEDED(pBmp->Init(108, 48, NULL)));

    CScrollbarScaleSkin src;
    CScrollbarScaleSkin dst;
    src.SetMarginForTest(4);
    src.SetBitmapForTest(pBmp);
    src.ScaleTo(&dst, 200);

    // 位图在 SSkinImgList::_Scale 中已放大，margin 必须同步放大。
    EXPECT_EQ(8, dst.GetMarginForTest());
}

TEST(soui_skin_scrollbar, hover_fade_keeps_resting_frame_opaque)
{
    funtest::HeadlessApp app;

    SAutoRefPtr<IBitmapS> pBmp;
    ASSERT_TRUE(app.renderFactory->CreateBitmap(&pBmp));
    ASSERT_TRUE(SUCCEEDED(pBmp->Init(144, 48, NULL)));

    // 9 列 x 3 状态(16px 一格)：第 3 列为垂直滑块，状态 0 普通、状态 1 悬停。
    LPBYTE pBits = (LPBYTE)pBmp->LockPixelBits();
    for (int y = 0; y < 48; y++)
    {
        for (int x = 0; x < 144; x++)
        {
            BYTE cr = 240, cg = 240, cb = 240;
            if (x >= 32 && x < 48 && y < 32)
            {
                // 普通态灰色，悬停态蓝色，便于区分两者与背景。
                cr = y < 16 ? 128 : 76;
                cg = y < 16 ? 128 : 153;
                cb = y < 16 ? 128 : 234;
            }
            LPBYTE p = pBits + (y * 144 + x) * 4;
            // 32bpp 位图内存首字节为 R，与 COLORREF 通道顺序一致。
            p[0] = cr;
            p[1] = cg;
            p[2] = cb;
            p[3] = 255;
        }
    }
    pBmp->UnlockPixelBits(pBits);

    CScrollbarScaleSkin skin;
    skin.SetBitmapForTest(pBmp);

    SAutoRefPtr<IRenderTarget> pRT;
    ASSERT_TRUE(app.renderFactory->CreateRenderTarget(&pRT, 16, 40));
    CRect rc(0, 0, 16, 40);
    pRT->BeginDraw();
    pRT->FillSolidRect(&rc, RGBA(255, 255, 255, 255));
    // 悬停动画进行到一半：普通态底图必须保持不透明，否则背景会透出来。
    skin.DrawByStateAnimated(pRT, &rc, MAKESBSTATE(SB_THUMBTRACK, SBST_HOVER, TRUE), 255, 0.5f);
    pRT->EndDraw();

    // 展开裁剪区以外仍是完整的普通态颜色，不能与白色背景混合变浅。
    COLORREF crLeft = pRT->GetPixel(2, 20);
    EXPECT_EQ(128, (int)GetRValue(crLeft));
    EXPECT_EQ(128, (int)GetGValue(crLeft));
    EXPECT_EQ(128, (int)GetBValue(crLeft));

    // 裁剪区以内已混入悬停态蓝色。
    COLORREF crRight = pRT->GetPixel(12, 20);
    EXPECT_GT((int)GetBValue(crRight), (int)GetRValue(crRight));
}
