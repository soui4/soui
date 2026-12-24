#include <interface/capi/soui-capi.h>
#include <stdio.h>

int main(void)
{
    soui_ISouiFactory *factory;

    if (soui_capi_version() != 1u)
    {
        fprintf(stderr, "unexpected soui_capi_version\n");
        return 2;
    }
    if (!soui_capi_version_string() || !soui_capi_version_string()[0])
    {
        fprintf(stderr, "missing soui_capi_version_string\n");
        return 3;
    }

    factory = soui_CreateSouiFactory();
    if (!factory)
    {
        fprintf(stderr, "soui_CreateSouiFactory failed\n");
        return 1;
    }
    soui_ISouiFactory_Release(factory);
    return 0;
}
