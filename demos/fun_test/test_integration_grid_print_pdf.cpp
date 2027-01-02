#include <gtest/gtest.h>

#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include <souistd.h>
#include <core/SWnd.h>

#include "common.h"
#include "gridctrl/SGridCtrl.h"
#include "gridctrl/SGridPrint.h"

using namespace SOUI;

namespace
{
    bool loadFileBytes(const std::string &path, std::string *pOut)
    {
        FILE *fp = std::fopen(path.c_str(), "rb");
        if (!fp)
            return false;
        pOut->clear();
        char buf[4096];
        size_t n = 0;
        while ((n = std::fread(buf, 1, sizeof(buf), fp)) > 0)
            pOut->append(buf, n);
        std::fclose(fp);
        return true;
    }
}

TEST(grid_print_integration, render_grid_to_pdf)
{
    SComMgr2 comMgr;
    SAutoRefPtr<IRenderFactory> renderFactory;
    ASSERT_TRUE(comMgr.CreateRender_GDI((IObjRef **)&renderFactory));
    ASSERT_TRUE(renderFactory);

    SApplication app(renderFactory, NULL);
    SouiFactory factory;
    SAutoRefPtr<IResProvider> provider(factory.CreateResProvider(RES_FILE), FALSE);
    ASSERT_TRUE(provider);
    const SStringT resourceDir = getSourceDir() + _T("/e2e-res");
    ASSERT_TRUE(provider->Init((LPARAM)resourceDir.c_str(), 0));
    app.AddResProvider(provider, NULL);
    app.RegisterWindowClass<SGridCtrl>();

    SXmlDoc doc;
    ASSERT_TRUE(doc.LoadString(
        L"<root><gridctrl name='g' rowCount='4' colCount='4' "
        L"fixedRows='1' fixedCols='1' defRowHeight='25' defColWidth='80' "
        L"gridLines='3'/></root>", 0));
    SWindow root;
    ASSERT_TRUE(root.InitFromXml(doc.Root()));
    SGridCtrl *pGrid = root.FindChildByName2<SGridCtrl>(L"g");
    ASSERT_TRUE(pGrid != NULL);

    pGrid->SetItemText(0, 1, L"Name");
    pGrid->SetItemText(0, 2, L"Value");
    pGrid->SetItemText(1, 1, L"Alpha");
    pGrid->SetItemText(1, 2, L"100");
    pGrid->SetItemText(2, 1, L"Beta");
    pGrid->SetItemText(2, 2, L"200");
    pGrid->SetItemText(3, 1, L"Gamma");
    pGrid->SetItemText(3, 2, L"300");

    SGridPrintSettings settings = gridPrintSettingsDefaults();
    settings.documentTitle = L"Test Grid";
    SGridPrintTemplateContext ctx;
    ctx.title = settings.documentTitle;
    gridPrintFillDateTime(&ctx, time(NULL));

    SGridPrintLayout layout;
    ASSERT_TRUE(gridPrintBuildLayoutFromCtrl(pGrid, settings, ctx, 96, &layout));
    ASSERT_EQ(1u, layout.pages.size());
    EXPECT_EQ(L"Test Grid", layout.pages[0].headerLeft);

    std::vector<unsigned char> bgra;
    int width = 0, height = 0;
    ASSERT_TRUE(SGridPrintRenderer::RenderPageBGRA(pGrid, layout, 0, 96,
                                                   &bgra, &width, &height));
    ASSERT_GT(width, 0);
    ASSERT_GT(height, 0);
    ASSERT_EQ((size_t)width * (size_t)height * 4, bgra.size());
    bool hasInk = false;
    for (size_t i = 0; i < bgra.size(); i += 4)
    {
        if (bgra[i] < 200 || bgra[i + 1] < 200 || bgra[i + 2] < 200)
        {
            hasInk = true;
            break;
        }
    }
    EXPECT_TRUE(hasInk); // grid lines / cell text must be drawn

    const std::string path = "grid_print_integration_out.pdf";
    SGridPrintJobResult result;
    ASSERT_TRUE(gridPrintExecuteToPdf(pGrid, settings, ctx, 96, path, &result));
    EXPECT_TRUE(result.ok);
    EXPECT_EQ(1, result.totalPages);
    EXPECT_EQ(1, result.printedPages);
    std::string pdf;
    ASSERT_TRUE(loadFileBytes(path, &pdf));
    std::remove(path.c_str());
    EXPECT_EQ(0u, pdf.find("%PDF-1.4"));
    EXPECT_NE(std::string::npos, pdf.find("/Count 1"));
    EXPECT_NE(std::string::npos, pdf.find("/Filter /RunLengthDecode"));
    EXPECT_NE(std::string::npos, pdf.find("%%EOF"));
    EXPECT_GT(pdf.size(), 1000u);

    root.DestroyAllChildren();
}

TEST(grid_print_integration, render_grid_to_pdf_skia)
{
    SComMgr2 comMgr;
    SAutoRefPtr<IRenderFactory> renderFactory;
    if (!comMgr.CreateRender_Skia((IObjRef **)&renderFactory) || !renderFactory)
        return; // Skia component disabled in this build

    SApplication app(renderFactory, NULL);
    SouiFactory factory;
    SAutoRefPtr<IResProvider> provider(factory.CreateResProvider(RES_FILE), FALSE);
    ASSERT_TRUE(provider);
    const SStringT resourceDir = getSourceDir() + _T("/e2e-res");
    ASSERT_TRUE(provider->Init((LPARAM)resourceDir.c_str(), 0));
    app.AddResProvider(provider, NULL);
    app.RegisterWindowClass<SGridCtrl>();

    SXmlDoc doc;
    ASSERT_TRUE(doc.LoadString(
        L"<root><gridctrl name='g' rowCount='3' colCount='3' "
        L"defRowHeight='25' defColWidth='80' gridLines='3'/></root>", 0));
    SWindow root;
    ASSERT_TRUE(root.InitFromXml(doc.Root()));
    SGridCtrl *pGrid = root.FindChildByName2<SGridCtrl>(L"g");
    ASSERT_TRUE(pGrid != NULL);
    pGrid->SetItemText(0, 0, L"Header");
    pGrid->SetItemText(1, 0, L"Skia row");

    SGridPrintSettings settings = gridPrintSettingsDefaults();
    settings.documentTitle = L"Skia Grid";
    SGridPrintTemplateContext ctx;
    ctx.title = settings.documentTitle;
    gridPrintFillDateTime(&ctx, time(NULL));

    const std::string path = "grid_print_integration_skia_out.pdf";
    SGridPrintJobResult result;
    ASSERT_TRUE(gridPrintExecuteToPdf(pGrid, settings, ctx, 96, path, &result));
    EXPECT_TRUE(result.ok);
    EXPECT_EQ(1, result.printedPages);
    std::string pdf;
    ASSERT_TRUE(loadFileBytes(path, &pdf));
    std::remove(path.c_str());
    EXPECT_EQ(0u, pdf.find("%PDF-1.4"));
    EXPECT_NE(std::string::npos, pdf.find("%%EOF"));
    EXPECT_GT(pdf.size(), 1000u);

    root.DestroyAllChildren();
}
