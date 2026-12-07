#pragma once


// Emoji support.
//
// The macOS text layer in swinx draws emoji code points as tofu boxes (the
// CoreText run is created with an explicit font and no emoji fallback), so the
// demo never puts real emoji characters into text. Instead the composer stores
// readable bracket codes ("[微笑]") and the message adapter paints the matching
// frame of the SVG sprite in uires/svg/emoji.svg for emoji-only messages.

static const int kWxEmojiCount = 24;

const wchar_t *WxEmojiCode(int index);

int WxEmojiIndexOf(const wchar_t *token, int len);

// Returns the number of emoji codes when the text consists only of emoji codes
// (spaces allowed), 0 for mixed or plain text. Anything longer than maxCount is
// reported as 0 so the caller falls back to the text layout.
int WxParseEmojiOnly(const wchar_t *text, int len, int *indices, int maxCount);
