#include <stdafx.h>
#include "WxEmoji.h"

// Emoji support.
//
// The macOS text layer in swinx draws emoji code points as tofu boxes (the
// CoreText run is created with an explicit font and no emoji fallback), so the
// demo never puts real emoji characters into text. Instead the composer stores
// readable bracket codes ("[微笑]") and the message adapter paints the matching
// frame of the SVG sprite in uires/svg/emoji.svg for emoji-only messages.


const wchar_t *WxEmojiCode(int index)
{
    static const wchar_t *kCodes[kWxEmojiCount] = {
        L"[微笑]", L"[大笑]", L"[开心]", L"[流泪]", L"[惊讶]", L"[害羞]",
        L"[酷]",   L"[困]",   L"[生气]", L"[难过]", L"[色]",   L"[思考]",
        L"[脸红]", L"[亲亲]", L"[吐舌]", L"[汗]",   L"[晕]",   L"[闭嘴]",
        L"[调皮]", L"[得意]", L"[爱心]", L"[星星]", L"[太阳]", L"[花朵]",
    };
    if (index < 0 || index >= kWxEmojiCount)
        return L"";
    return kCodes[index];
}

int WxEmojiIndexOf(const wchar_t *token, int len)
{
    for (int i = 0; i < kWxEmojiCount; ++i)
    {
        const wchar_t *code = WxEmojiCode(i);
        int codeLen = (int)wcslen(code);
        if (codeLen == len && wcsncmp(code, token, len) == 0)
            return i;
    }
    return -1;
}

// Returns the number of emoji codes when the text consists only of emoji codes
// (spaces allowed), 0 for mixed or plain text. Anything longer than maxCount is
// reported as 0 so the caller falls back to the text layout.
int WxParseEmojiOnly(const wchar_t *text, int len, int *indices, int maxCount)
{
    int count = 0;
    int i = 0;
    while (i < len)
    {
        if (text[i] == L' ' || text[i] == L'\t')
        {
            ++i;
            continue;
        }
        if (text[i] != L'[')
            return 0;
        int j = i + 1;
        while (j < len && text[j] != L']')
            ++j;
        if (j >= len)
            return 0;
        int idx = WxEmojiIndexOf(text + i, j - i + 1);
        if (idx < 0)
            return 0;
        if (count >= maxCount)
            return 0;
        indices[count++] = idx;
        i = j + 1;
    }
    return count;
}
