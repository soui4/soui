#include "soui_capi_support.h"

#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

using namespace SNS;

namespace {

struct ComEntry
{
    const char *name;
#ifdef _WIN32
    HMODULE mod;
#else
    void *mod;
#endif
};

#ifdef _WIN32
const char *const kComNames[] = {
    "imgdecoder-gdip.dll",
    "imgdecoder-wic.dll",
    "imgdecoder-stb.dll",
    "render-gdi.dll",
    "render-skia.dll",
    "render-d2d.dll",
    "log4z.dll",
    "resprovider-7zip.dll",
    "resprovider-zip.dll",
    "scriptmodule-lua.dll",
    "taskloop.dll",
    "translator.dll",
};
#elif defined(__APPLE__)
const char *const kComNames[] = {
    "libimgdecoder-gdip.dylib",
    "libimgdecoder-wic.dylib",
    "libimgdecoder-stb.dylib",
    "librender-gdi.dylib",
    "librender-skia.dylib",
    "librender-d2d.dylib",
    "liblog4z.dylib",
    "libresprovider-7zip.dylib",
    "libresprovider-zip.dylib",
    "libscriptmodule-lua.dylib",
    "libtaskloop.dylib",
    "libtranslator.dylib",
};
#else
const char *const kComNames[] = {
    "libimgdecoder-gdip.so",
    "libimgdecoder-wic.so",
    "libimgdecoder-stb.so",
    "librender-gdi.so",
    "librender-skia.so",
    "librender-d2d.so",
    "liblog4z.so",
    "libresprovider-7zip.so",
    "libresprovider-zip.so",
    "libscriptmodule-lua.so",
    "libtaskloop.so",
    "libtranslator.so",
};
#endif

typedef BOOL (*FunCreateInstance)(IObjRef **ppObj);

void *load_lib(const char *name)
{
#ifdef _WIN32
    return (void *)::LoadLibraryA(name);
#else
    return ::dlopen(name, RTLD_NOW | RTLD_LOCAL);
#endif
}

void *get_proc(void *mod, const char *name)
{
#ifdef _WIN32
    return (void *)::GetProcAddress((HMODULE)mod, name);
#else
    return ::dlsym(mod, name);
#endif
}

} /* namespace */

extern "C" {

SOUI_CAPI soui_uint32 SOUI_CAPI_CALL soui_capi_version(void)
{
    return 1;
}

SOUI_CAPI const char *SOUI_CAPI_CALL soui_capi_version_string(void)
{
    return "soui4_c ABI v1";
}

SOUI_CAPI soui_result SOUI_CAPI_CALL soui_component_load(soui_component_id id, soui_IObjRef **ppObj)
{
    if (!ppObj)
        return SOUI_ERROR_INVALID_ARG;
    *ppObj = NULL;
    if ((int)id < 0 || (int)id >= (int)(sizeof(kComNames) / sizeof(kComNames[0])))
        return SOUI_ERROR_INVALID_ARG;

    static void *s_mods[sizeof(kComNames) / sizeof(kComNames[0])] = {0};
    void *mod = s_mods[(int)id];
    if (!mod)
    {
        mod = load_lib(kComNames[(int)id]);
        if (!mod)
            return SOUI_ERROR_COMPONENT_LOAD;
        s_mods[(int)id] = mod;
    }
    FunCreateInstance fn = (FunCreateInstance)get_proc(mod, "SCreateInstance");
    if (!fn)
        return SOUI_ERROR_COMPONENT_LOAD;
    IObjRef *obj = NULL;
    if (!fn(&obj) || !obj)
        return SOUI_ERROR_COMPONENT_LOAD;
    *ppObj = (soui_IObjRef *)obj;
    return SOUI_OK;
}

SOUI_CAPI soui_ISouiFactory *SOUI_CAPI_CALL soui_CreateSouiFactory(void)
{
    return (soui_ISouiFactory *)CreateSouiFactory();
}

SOUI_CAPI soui_intptr SOUI_CAPI_CALL soui_SMessageBox(soui_hwnd hWnd, const char *text, const char *caption, soui_uint32 uType)
{
    SStringT strText = soui_capi::to_t(text);
    SStringT strCaption = soui_capi::to_t(caption);
    return (soui_intptr)SMessageBox((HWND)hWnd, strText.c_str(), strCaption.c_str(), (UINT)uType);
}

SOUI_CAPI void SOUI_CAPI_CALL soui_EndMenuEx(soui_int32 nCmdId)
{
    EndMenuEx((int)nCmdId);
}

SOUI_CAPI const char *SOUI_CAPI_CALL soui_GetAttrAlias(const char *attr, soui_IObject *pObject)
{
    SStringW strAttr = soui_capi::to_w(attr);
    LPCWSTR pszAlias = GetAttrAlias(strAttr.c_str(), (IObject *)pObject);
    return soui_capi::ret_w((const wchar_t *)pszAlias);
}

SOUI_CAPI void SOUI_CAPI_CALL soui_ObjInfo_New(void *pInfo, const char *name, soui_int32 type, const char *alias)
{
    if (!pInfo)
        return;
    SObjectInfo info;
    SStringW wName = soui_capi::to_w(name);
    SStringW wAlias = soui_capi::to_w(alias);
    ObjInfo_New(&info, wName.c_str(), (int)type, wAlias.c_str());
    memcpy(pInfo, &info, sizeof(info));
}

SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ObjInfo_IsValid(const void *pInfo)
{
    if (!pInfo)
        return 0;
    return (soui_bool)ObjInfo_IsValid((const SObjectInfo *)pInfo);
}

} /* extern "C" */
