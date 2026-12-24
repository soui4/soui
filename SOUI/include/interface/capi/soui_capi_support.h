#ifndef SOUI_CAPI_SUPPORT_H
#define SOUI_CAPI_SUPPORT_H

#include "soui_capi_prelude.h"
#include <interface/capi/soui-capi.h>

#include <vector>
#include <string>
#include <string.h>

using namespace SNS;

namespace soui_capi {

/* UTF-8 <-> native string conversions. */
SStringW to_w(const char *utf8);
SStringT to_t(const char *utf8);
BSTR make_bstr(const char *utf8);
void free_bstr(BSTR b);
const char *ret_w(const wchar_t *wide);
const char *ret_tstr(const TCHAR *tstr);
void copy_out_w(const wchar_t *src, char *dst, uint32_t cap);
void copy_out_t(const TCHAR *src, char *dst, uint32_t cap);

/* Value struct conversions. */
inline POINT to_point(soui_point v)
{
    POINT r;
    r.x = (LONG)v.x;
    r.y = (LONG)v.y;
    return r;
}

inline soui_point from_point(const POINT &v)
{
    soui_point r;
    r.x = (soui_int32)v.x;
    r.y = (soui_int32)v.y;
    return r;
}

inline RECT to_rect(soui_rect v)
{
    RECT r;
    r.left = (LONG)v.left;
    r.top = (LONG)v.top;
    r.right = (LONG)v.right;
    r.bottom = (LONG)v.bottom;
    return r;
}

inline soui_rect from_rect(const RECT &v)
{
    soui_rect r;
    r.left = (soui_int32)v.left;
    r.top = (soui_int32)v.top;
    r.right = (soui_int32)v.right;
    r.bottom = (soui_int32)v.bottom;
    return r;
}

inline SIZE to_size(soui_size v)
{
    SIZE r;
    r.cx = (LONG)v.cx;
    r.cy = (LONG)v.cy;
    return r;
}

inline soui_size from_size(const SIZE &v)
{
    soui_size r;
    r.cx = (soui_int32)v.cx;
    r.cy = (soui_int32)v.cy;
    return r;
}

inline fPoint to_fpoint(soui_fpoint v)
{
    fPoint r;
    r.fX = v.x;
    r.fY = v.y;
    return r;
}

inline soui_fpoint from_fpoint(const fPoint &v)
{
    soui_fpoint r;
    r.x = v.fX;
    r.y = v.fY;
    return r;
}

inline MSG to_msg(soui_msg v)
{
    MSG r;
    r.hwnd = (HWND)v.hwnd;
    r.message = (UINT)v.message;
    r.wParam = (WPARAM)v.wParam;
    r.lParam = (LPARAM)v.lParam;
    r.time = (DWORD)v.time;
    r.pt.x = (LONG)v.pt_x;
    r.pt.y = (LONG)v.pt_y;
    return r;
}

inline soui_msg from_msg(const MSG &v)
{
    soui_msg r;
    r.hwnd = (soui_hwnd)v.hwnd;
    r.message = (soui_uint32)v.message;
    r.wParam = (soui_uintptr)v.wParam;
    r.lParam = (soui_intptr)v.lParam;
    r.time = (soui_uint32)v.time;
    r.pt_x = (soui_int32)v.pt.x;
    r.pt_y = (soui_int32)v.pt.y;
    return r;
}

inline GUID to_guid_val(soui_guid v)
{
    GUID r;
    r.Data1 = (unsigned long)v.Data1;
    r.Data2 = v.Data2;
    r.Data3 = v.Data3;
    for (int i = 0; i < 8; ++i)
        r.Data4[i] = v.Data4[i];
    return r;
}

inline GUID to_guid(const soui_guid *p)
{
    GUID r;
    memset(&r, 0, sizeof(r));
    if (p)
    {
        r.Data1 = (unsigned long)p->Data1;
        r.Data2 = p->Data2;
        r.Data3 = p->Data3;
        for (int i = 0; i < 8; ++i)
            r.Data4[i] = p->Data4[i];
    }
    return r;
}

inline soui_guid from_guid(const GUID &v)
{
    soui_guid r;
    r.Data1 = (soui_uint32)v.Data1;
    r.Data2 = (soui_uint16)v.Data2;
    r.Data3 = (soui_uint16)v.Data3;
    for (int i = 0; i < 8; ++i)
        r.Data4[i] = (soui_uint8)v.Data4[i];
    return r;
}

inline SCROLLINFO to_scrollinfo(soui_scrollinfo v)
{
    SCROLLINFO r;
    r.cbSize = (UINT)v.cbSize;
    r.fMask = (UINT)v.fMask;
    r.nMin = (int)v.nMin;
    r.nMax = (int)v.nMax;
    r.nPage = (UINT)v.nPage;
    r.nPos = (int)v.nPos;
    r.nTrackPos = (int)v.nTrackPos;
    return r;
}

inline soui_scrollinfo from_scrollinfo(const SCROLLINFO &v)
{
    soui_scrollinfo r;
    r.cbSize = (soui_uint32)v.cbSize;
    r.fMask = (soui_uint32)v.fMask;
    r.nMin = (soui_int32)v.nMin;
    r.nMax = (soui_int32)v.nMax;
    r.nPage = (soui_uint32)v.nPage;
    r.nPos = (soui_int32)v.nPos;
    r.nTrackPos = (soui_int32)v.nTrackPos;
    return r;
}

inline SvrOption to_svr_option(soui_svr_option v)
{
    SvrOption r;
    r.bSecure = (BOOL)v.bSecure;
    r.cert_u8 = v.cert_u8;
    r.priv_key_u8 = v.priv_key_u8;
    return r;
}

inline soui_svr_option from_svr_option(const SvrOption &v)
{
    soui_svr_option r;
    r.bSecure = (soui_bool)v.bSecure;
    r.cert_u8 = v.cert_u8;
    r.priv_key_u8 = v.priv_key_u8;
    return r;
}

inline SvrPingCfg to_svr_ping_cfg(soui_svr_ping_cfg v)
{
    SvrPingCfg r;
    r.pingIntervalSeconds = (uint32_t)v.pingIntervalSeconds;
    r.nHeartbeatSeconds = (uint32_t)v.nHeartbeatSeconds;
    r.nPingTimeoutCount = (uint32_t)v.nPingTimeoutCount;
    return r;
}

inline soui_svr_ping_cfg from_svr_ping_cfg(const SvrPingCfg &v)
{
    soui_svr_ping_cfg r;
    r.pingIntervalSeconds = (soui_uint32)v.pingIntervalSeconds;
    r.nHeartbeatSeconds = (soui_uint32)v.nHeartbeatSeconds;
    r.nPingTimeoutCount = (soui_uint32)v.nPingTimeoutCount;
    return r;
}

inline ClientOption to_client_option(soui_client_option v)
{
    ClientOption r;
    r.bSecure = (BOOL)v.bSecure;
    r.ca_u8 = v.ca_u8;
    r.allowSelfSigned = (BOOL)v.allowSelfSigned;
    r.skipServerCertHostnameCheck = (BOOL)v.skipServerCertHostnameCheck;
    r.allowExpired = (BOOL)v.allowExpired;
    return r;
}

inline soui_client_option from_client_option(const ClientOption &v)
{
    soui_client_option r;
    r.bSecure = (soui_bool)v.bSecure;
    r.ca_u8 = v.ca_u8;
    r.allowSelfSigned = (soui_bool)v.allowSelfSigned;
    r.skipServerCertHostnameCheck = (soui_bool)v.skipServerCertHostnameCheck;
    r.allowExpired = (soui_bool)v.allowExpired;
    return r;
}

} /* namespace soui_capi */

#endif /* SOUI_CAPI_SUPPORT_H */
