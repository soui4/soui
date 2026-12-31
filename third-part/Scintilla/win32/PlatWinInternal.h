// Scintilla source code edit control
/** @file PlatWinInternal.h
 ** Internal Win32 helpers shared by the platform implementation and the
 ** built-in Surface factories. Not a public header.
 **/
#ifndef PLATWININTERNAL_H
#define PLATWININTERNAL_H

#include <stddef.h>
#include <string.h>
#include <windows.h>

#include "Platform.h"
#include "FontQuality.h"
#include "UniConversion.h"

#ifdef SCI_NAMESPACE
namespace Scintilla {
#endif

extern UINT CodePageFromCharSet(DWORD characterSet, UINT documentCodePage);

inline RECT RectFromPRectangle(PRectangle prc) {
	RECT rc = {static_cast<LONG>(prc.left), static_cast<LONG>(prc.top),
		static_cast<LONG>(prc.right), static_cast<LONG>(prc.bottom)};
	return rc;
}

// Buffer to hold strings and string position arrays without always allocating on heap.
// May sometimes have string too long to allocate on stack. So use a fixed stack-allocated buffer
// when less than safe size otherwise allocate on heap and free automatically.
template<typename T, int lengthStandard>
class VarBuffer {
	T bufferStandard[lengthStandard];
	// Private so VarBuffer objects can not be copied
	VarBuffer(const VarBuffer &);
	VarBuffer &operator=(const VarBuffer &);
public:
	T *buffer;
	explicit VarBuffer(size_t length) : buffer(0) {
		if (length > lengthStandard) {
			buffer = new T[length];
		} else {
			buffer = bufferStandard;
		}
	}
	~VarBuffer() {
		if (buffer != bufferStandard) {
			delete []buffer;
			buffer = 0;
		}
	}
};

const int stackBufferLength = 1000;
class TextWide : public VarBuffer<wchar_t, stackBufferLength> {
public:
	int tlen;
	TextWide(const char *s, int len, bool unicodeMode, int codePage=0) :
		VarBuffer<wchar_t, stackBufferLength>(len) {
		if (unicodeMode) {
			tlen = static_cast<int>(WideCharFromUTF8(s, len, buffer, len));
		} else {
			// Support Asian string display in 9x English
			tlen = ::MultiByteToWideChar(codePage, 0, s, len, buffer, len);
		}
	}
};
typedef VarBuffer<XYPOSITION, stackBufferLength> TextPositions;

/**
 * FontID payload shared by the built-in Win32 Surface factories.
 * Backend-specific format data is kept opaque here so that PlatWin.cxx never
 * needs to include d2d1.h or dwrite.h; the owning factory supplies callbacks
 * to release it and to reconstruct a LOGFONTW from it.
 */
struct FormatAndMetrics {
	int technology;
	HFONT hfont;
	LOGFONTW lf;
	void *pBackendData;
	void (*pfnReleaseBackend)(void *);
	void (*pfnFillLogFont)(void *, LOGFONTW *);
	int extraFontFlag;
	int characterSet;
	FLOAT yAscent;
	FLOAT yDescent;
	FLOAT yInternalLeading;

	FormatAndMetrics(HFONT hfont_, int extraFontFlag_, int characterSet_);
	FormatAndMetrics(void *pBackendData_,
		void (*pfnReleaseBackend_)(void *),
		void (*pfnFillLogFont_)(void *, LOGFONTW *),
		int extraFontFlag_, int characterSet_,
		FLOAT yAscent_, FLOAT yDescent_, FLOAT yInternalLeading_);
	~FormatAndMetrics();
	HFONT HFont();
	void FillLogFont(LOGFONTW &lfOut) const;
};

#ifdef SCI_NAMESPACE
}
#endif

#endif
