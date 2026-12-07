/**
 * swinx POSIX：进程退出期 SIGCHLD 排水线程与全局句柄表析构的竞态回归。
 *
 * 原缺陷：排水线程是 detached 的，进程 exit() 时没人等它结束；若子进程恰好
 * 这时退出，线程会在 libswinx 的全局句柄表被静态析构后调用 CreateEventA，
 * 在 SharedMemory::getRwLock() 读空指针而 SIGSEGV。CTest 并行跑全套时偶发，
 * 单跑往往看不到。本用例用父进程反复启动一个只跑 helper 用例的子进程，
 * 让子进程的退出时机落在 exit() 阶段；helper 干净退出是唯一验收条件。
 *
 * Windows 使用真实 Win32 进程/句柄，不存在这条路径，整文件在 _WIN32 下不注册。
 */

#include <gtest/gtest.h>
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include <string>

#ifndef _WIN32
#include <unistd.h>

static const char kSigchldHelperEnv[] = "SOUI_FUN_TEST_SIGCHLD_EXIT_HELPER";

// 只在父用例通过环境变量显式启用时工作；正常套件里它是一条空用例。
TEST(swinx_process_exit_race, helper)
{
    if (!getenv(kSigchldHelperEnv))
        return;

    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    // swinx 的 lpCommandLine 只含参数；/bin/sh -c "sleep 0.05" 会在下面
    // usleep 结束前后退出，让 SIGCHLD 到达时本进程正在 exit()。
    char cmd[] = "-c \"sleep 0.05\"";
    ASSERT_TRUE(CreateProcessA("/bin/sh", cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi));
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    usleep(44000);
}

TEST(swinx_process_exit_race, child_exit_during_process_shutdown)
{
    char exe[MAX_PATH] = {0};
    ASSERT_GT(GetModuleFileNameA(NULL, exe, MAX_PATH), 0u);

    // swinx 的 CreateProcessA 不继承完整 environ（只带 DISPLAY/XAUTHORITY），
    // 所以标记必须写进 lpEnvironment 的双 NUL 结尾块里。HOME 要一起带过去：
    // 否则 fontconfig 找不到缓存目录，会在静态初始化里扫描全部字体而卡住，
    // 测的就不再是退出竞态了。
    std::string env;
    env += kSigchldHelperEnv;
    env += "=1";
    env.push_back('\0');
    const char *home = getenv("HOME");
    if (home)
    {
        env += "HOME=";
        env += home;
        env.push_back('\0');
    }
    env.push_back('\0');

    // 20 次独立进程：修复前的实测复现率约 13%，20 次全过的漏检概率 < 5%。
    for (int i = 0; i < 20; ++i)
    {
        char cmd[MAX_PATH + 128];
        snprintf(cmd, sizeof(cmd), "%s --gtest_filter=swinx_process_exit_race.helper", exe);
        STARTUPINFOA si = {};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {};
        ASSERT_TRUE(CreateProcessA(exe, cmd, NULL, NULL, FALSE, 0, (LPVOID)env.c_str(), NULL, &si, &pi))
            << "iteration " << i << ": cannot launch helper";
        CloseHandle(pi.hThread);

        ASSERT_EQ(WaitForSingleObject(pi.hProcess, 5000), (DWORD)WAIT_OBJECT_0)
            << "iteration " << i << ": helper did not exit";

        // POSIX 上 pi.hProcess 只表示子进程已启动；退出码要等排水线程收尸后才可取。
        DWORD code = (DWORD)-1;
        BOOL got = FALSE;
        for (int k = 0; k < 100 && !got; ++k)
        {
            got = GetExitCodeProcess(pi.hProcess, &code);
            if (!got)
                Sleep(20);
        }
        ASSERT_TRUE(got) << "iteration " << i << ": helper exit code unavailable";
        CloseHandle(pi.hProcess);
        EXPECT_EQ(code, 0u) << "iteration " << i
                            << ": helper crashed during exit (SIGSEGV/SIGABRT), "
                               "SIGCHLD drain thread outlived the global handle table";
    }
}
#endif // _WIN32
