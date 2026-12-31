/**
 * Scintilla 文本排版宽度映射的回归用例。
 *
 * Scintilla 文档以 UTF-8 保存，SurfaceGDI::MeasureWidths 通过 TextWide 转成
 * 宽字符后向 GDI 取每个字符的累进宽度，再把宽度映射回 UTF-8 字节位置。
 * Windows 上宽字符是 UTF-16，非 BMP 字符占两个 code unit；Linux/macOS 上
 * wchar_t 是 32 位（WCHAR_SIZE=4），TextWide 产出 UTF-32，一个 wchar_t 就是
 * 一个完整码点。若映射仍按 UTF-16 跳过一格，emoji 之后的每个位置都会整体
 * 错位，并在行尾处的槽位读到缓冲区之外 —— 用户可见的结果是选中 emoji 行时
 * 选中背景只覆盖前半行（复制内容却是完整的）。
 *
 * 断言只依赖“每个字符都有独立 advance”这一排版不变量，因此不依赖具体字体
 * 是否含有 emoji 字形。
 */

#include <gtest/gtest.h>

#include <windows.h>

#include "Scintilla.h"
#include "ScintillaHeadless.h"

namespace
{

class MeasurementListener : public ScintillaHeadlessListener
{
public:
    virtual PRectangle GetClientRectangle() const
    {
        return PRectangle(0, 0, 400, 120);
    }

    virtual void GetIMEWindowOffset(int *px, int *py) const
    {
        if (px)
            *px = 0;
        if (py)
            *py = 0;
    }
};

// 无窗口 Scintilla：位置查询会触发排版，SurfaceGDI::Init(WindowID) 自建
// CreateCompatibleDC 来度量文本，和 SScintillaView 在 Linux 上的绘制路径一致。
class HeadlessEditor
{
public:
    HeadlessEditor()
        : m_sci(NULL)
        , m_host(NULL)
    {
        // 静态库要求外部主动初始化 Scintilla 平台。
        Platform_Initialise(::GetModuleHandle(NULL));
        m_host = new ScintillaHeadlessHost((HWND)1, 0, &m_listener);
        m_sci = Scintilla_CreateHeadless(m_host);
        if (m_sci)
        {
            Send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
            Send(SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)"Arial");
            Send(SCI_STYLESETSIZE, STYLE_DEFAULT, 20);
            Send(SCI_STYLECLEARALL, 0, 0);
        }
    }

    ~HeadlessEditor()
    {
        if (m_sci)
            Scintilla_DestroyHeadless(m_sci);
        delete m_host;
        Platform_Finalise();
    }

    bool ok() const
    {
        return m_sci != NULL;
    }

    sptr_t Send(unsigned int msg, uptr_t wParam = 0, sptr_t lParam = 0)
    {
        return Scintilla_DirectFunction(m_sci, msg, wParam, lParam);
    }

private:
    MeasurementListener m_listener;
    void *m_sci;
    ScintillaHeadlessHost *m_host;
};

} // namespace

TEST(scintilla_measure, non_bmp_char_keeps_its_own_advance)
{
    HeadlessEditor editor;
    ASSERT_TRUE(editor.ok());

    // "x😀y"：x 占 1 字节，emoji（U+1F600）占 4 字节，y 占 1 字节。
    const char *text = "x\xF0\x9F\x98\x80y";
    const char *emoji = "\xF0\x9F\x98\x80";
    const char *tail = "y";
    editor.Send(SCI_SETTEXT, 0, (sptr_t)text);
    ASSERT_EQ(6, static_cast<int>(editor.Send(SCI_GETLENGTH, 0, 0)));

    const int xEmojiStart = static_cast<int>(editor.Send(SCI_POINTXFROMPOSITION, 0, 1));
    const int xEmojiEnd = static_cast<int>(editor.Send(SCI_POINTXFROMPOSITION, 0, 5));
    const int xTailEnd = static_cast<int>(editor.Send(SCI_POINTXFROMPOSITION, 0, 6));
    const int emojiWidth = static_cast<int>(editor.Send(SCI_TEXTWIDTH, 0, (sptr_t)emoji));
    const int tailWidth = static_cast<int>(editor.Send(SCI_TEXTWIDTH, 0, (sptr_t)tail));

    // emoji 在排版里必须占 SCI_TEXTWIDTH 量出的完整宽度；修复前这里拿到的是
    // “emoji + y”的宽度（错位把后续字符的累进宽度提前用掉了）。
    EXPECT_NEAR(static_cast<double>(emojiWidth),
                static_cast<double>(xEmojiEnd - xEmojiStart), 1.0);
    // 尾随的 y 也必须有独立宽度；修复前它的两个端点重合（宽度为 0）。
    EXPECT_NEAR(static_cast<double>(tailWidth),
                static_cast<double>(xTailEnd - xEmojiEnd), 1.0);
}
