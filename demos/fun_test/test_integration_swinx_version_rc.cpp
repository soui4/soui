/*
 * Integration test: version data read from the rc blob linked into the image.
 *
 * On POSIX the executable is an ELF/Mach-O file, so the version resource is not
 * in a PE resource directory. __cmake/windres.cmake compiles .rc into COFF and
 * links it into the image as a data blob; swinx exposes it through the resource
 * system, and GetFileVersionInfo* must find RT_VERSION there when handed the
 * path of the running executable.
 *
 * test_version_info.rc provides the resource. CMake compiles and links it only
 * when the windres toolchain is available; without it the test skips instead of
 * failing, since there is nothing to assert.
 */
#include <gtest/gtest.h>
#include <windows.h>
#include <winver.h>
#include <vector>
#ifndef _WIN32
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#endif

#ifndef _WIN32

TEST(swinx_version_rc, reads_version_from_linked_rc_data)
{
#ifdef SOUI_FUN_TEST_HAS_RC_VERSION
    wchar_t path[MAX_PATH];
    ASSERT_TRUE(GetModuleFileNameW(NULL, path, MAX_PATH) > 0);

    DWORD handle = 0;
    DWORD size = GetFileVersionInfoSizeW(path, &handle);
    ASSERT_TRUE(size > 0);

    std::vector<unsigned char> block(size);
    ASSERT_TRUE(GetFileVersionInfoW(path, handle, size, &block[0]) != FALSE);

    VS_FIXEDFILEINFO *ffi = NULL;
    UINT len = 0;
    ASSERT_TRUE(VerQueryValueW(&block[0], L"\\", (void **)&ffi, &len) != FALSE);
    ASSERT_TRUE(ffi != NULL);
    EXPECT_EQ(ffi->dwSignature, (DWORD)VS_FFI_SIGNATURE);
    EXPECT_EQ(HIWORD(ffi->dwFileVersionMS), (WORD)1);
    EXPECT_EQ(LOWORD(ffi->dwFileVersionMS), (WORD)2);
    EXPECT_EQ(HIWORD(ffi->dwFileVersionLS), (WORD)3);
    EXPECT_EQ(LOWORD(ffi->dwFileVersionLS), (WORD)4);

    void *value = NULL;
    len = 0;
    ASSERT_TRUE(VerQueryValueW(&block[0], L"\\StringFileInfo\\040904b0\\ProductName",
                               &value, &len) != FALSE);
    ASSERT_TRUE(value != NULL);
    EXPECT_EQ(wcscmp((const wchar_t *)value, L"SOUI4 Version Test"), 0);
#endif
}

#endif // _WIN32

TEST(swinx_version_rc, reads_version_from_external_elf_copy)
{
#if defined(SOUI_FUN_TEST_HAS_RC_VERSION)
    char path[MAX_PATH] = { 0 };
    ASSERT_TRUE(GetModuleFileNameA(NULL, path, MAX_PATH) > 0);

    DWORD handle = 0;
    DWORD size = GetFileVersionInfoSizeA(path, &handle);
    ASSERT_TRUE(size > 0);

    std::vector<unsigned char> block(size);
    ASSERT_TRUE(GetFileVersionInfoA(path, handle, size, &block[0]) != FALSE);

    VS_FIXEDFILEINFO *ffi = NULL;
    UINT len = 0;
    ASSERT_TRUE(VerQueryValueW(&block[0], L"\\", (void **)&ffi, &len) != FALSE);
    ASSERT_TRUE(ffi != NULL);
    EXPECT_EQ(HIWORD(ffi->dwFileVersionMS), (WORD)1);
    EXPECT_EQ(LOWORD(ffi->dwFileVersionMS), (WORD)2);
    EXPECT_EQ(HIWORD(ffi->dwFileVersionLS), (WORD)3);
    EXPECT_EQ(LOWORD(ffi->dwFileVersionLS), (WORD)4);
#endif
}
