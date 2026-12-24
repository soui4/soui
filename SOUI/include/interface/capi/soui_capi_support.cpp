#include "soui_capi_support.h"

#include <vector>
#include <string.h>

#if defined(_MSC_VER)
#define SOUI_CAPI_TLS __declspec(thread)
#elif defined(__GNUC__) || defined(__clang__)
#define SOUI_CAPI_TLS __thread
#else
#define SOUI_CAPI_TLS
#endif

namespace soui_capi {

enum
{
    kTlsSlots = 8,
    kTlsSize = 4096,
};

static SOUI_CAPI_TLS char g_tlsBuf[kTlsSlots][kTlsSize];
static SOUI_CAPI_TLS unsigned int g_tlsSlot = 0;

SStringW to_w(const char *utf8)
{
    if (!utf8)
        return SStringW();
    return SStrCpCvt::CvtA2W(SStringA(utf8), CP_UTF8);
}

SStringT to_t(const char *utf8)
{
#ifdef _UNICODE
    return SStrCpCvt::CvtA2W(SStringA(utf8 ? utf8 : ""), CP_UTF8);
#else
    return SStringA(utf8 ? utf8 : "");
#endif
}

BSTR make_bstr(const char *utf8)
{
    SStringW w = to_w(utf8);
#ifdef _WIN32
    return ::SysAllocString(w.c_str());
#else
    return (BSTR)w.c_str();
#endif
}

void free_bstr(BSTR b)
{
#ifdef _WIN32
    if (b)
        ::SysFreeString(b);
#else
    (void)b;
#endif
}

static const char *tls_store(const char *data, size_t len)
{
    if (!data)
        return NULL;
    if (len >= kTlsSize)
        len = kTlsSize - 1;
    g_tlsSlot = (g_tlsSlot + 1) % kTlsSlots;
    char *slot = g_tlsBuf[g_tlsSlot];
    if (len)
        memcpy(slot, data, len);
    slot[len] = 0;
    return slot;
}

const char *ret_w(const wchar_t *wide)
{
    if (!wide)
        return NULL;
    SStringA a = SStrCpCvt::CvtW2A(SStringW(wide), CP_UTF8);
    return tls_store(a.c_str(), (size_t)a.GetLength());
}

const char *ret_tstr(const TCHAR *tstr)
{
    if (!tstr)
        return NULL;
#ifdef _UNICODE
    return ret_w(tstr);
#else
    return tstr;
#endif
}

void copy_out_w(const wchar_t *src, char *dst, uint32_t cap)
{
    if (!dst || cap == 0)
        return;
    SStringA a;
    if (src)
        a = SStrCpCvt::CvtW2A(SStringW(src), CP_UTF8);
    size_t len = (size_t)a.GetLength();
    if (len > (size_t)cap - 1)
        len = (size_t)cap - 1;
    if (len)
        memcpy(dst, a.c_str(), len);
    dst[len] = 0;
}

void copy_out_t(const TCHAR *src, char *dst, uint32_t cap)
{
    if (!dst || cap == 0)
        return;
#ifdef _UNICODE
    copy_out_w(src, dst, cap);
#else
    if (!src)
    {
        dst[0] = 0;
        return;
    }
    size_t len = strlen(src);
    if (len > (size_t)cap - 1)
        len = (size_t)cap - 1;
    memcpy(dst, src, len);
    dst[len] = 0;
#endif
}

} /* namespace soui_capi */
