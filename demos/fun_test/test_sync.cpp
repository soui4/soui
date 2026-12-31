/**
 * swinx kernel sync object tests (events / mutex / semaphore / interlocked).
 *
 * 同一份源码在三个平台共用：Windows 上对着系统 API 跑（语义基准），Linux /
 * macOS 上对着 swinx 跑。用例里只用 Win32 公共 API，断言与平台无关；只有
 * "另一个进程持锁后消失"这种必须 fork 的场景按 _WIN32 分流编译，理由见用例
 * 上方的注释。实现侧的问题与取舍见 swinx/doc/swinx-内核对象语义与跨平台验证.md。
 */
#include <gtest/gtest.h>
#include <windows.h>
#include <string>
#include <vector>
#include <helper/SSemaphore.h>

// 跨进程遗弃用例需要 fork/waitpid；Windows 与 local 句柄表构建都不适用
// （local 下命名对象只在本进程可见），所以只在 shared 的 POSIX 构建里编译。
#if !defined(_WIN32) && !SWINX_LOCAL_HANDLE_TABLE
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>
#endif
#if !defined(_WIN32)
#include <sched.h>
#endif

static std::string uniqueName(const char *prefix)
{
    char buf[128];
    sprintf(buf, "%s_%u", prefix, GetCurrentProcessId());
    return buf;
}

struct EventCtx {
    HANDLE start; // signaled by the main thread after it samples ts0
    HANDLE done;
};

static DWORD WINAPI set_event_thread(LPVOID p)
{
    EventCtx *ctx = (EventCtx *)p;
    WaitForSingleObject(ctx->start, 3000);
    Sleep(100);
    SetEvent(ctx->done);
    return 0;
}

struct MutexCtx {
    HANDLE mutex;
    HANDLE acquired;
    HANDLE releaseNow; // 主线程置位后 worker 才释放互斥锁
};

static DWORD WINAPI hold_and_release_mutex(LPVOID p)
{
    MutexCtx *c = (MutexCtx *)p;
    // 一直持有，直到主线程用事件明确通知释放：这样"持有期间等待必然超时"就不依赖
    // 两侧 Sleep 的时间差（旧实现靠 worker 的 Sleep(300) 压过主线程 150ms 的探测窗口，
    // Sleep 被信号打断而提前返回时，主线程的探测就会拿到锁 → 用例随机失败）。
    if (WaitForSingleObject(c->mutex, 1000) == WAIT_OBJECT_0)
        SetEvent(c->acquired);
    WaitForSingleObject(c->releaseNow, 5000);
    ReleaseMutex(c->mutex);
    return 0;
}

// ------------------------------------------------------------------------
// Events
// ------------------------------------------------------------------------

TEST(swinx_sync, event_manual_reset)
{
    HANDLE h = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(h != NULL);

    EXPECT_EQ(WaitForSingleObject(h, 0), WAIT_TIMEOUT);

    EXPECT_TRUE(SetEvent(h));
    // manual-reset event stays signaled for multiple waits
    EXPECT_EQ(WaitForSingleObject(h, 0), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(h, 0), WAIT_OBJECT_0);

    EXPECT_TRUE(ResetEvent(h));
    EXPECT_EQ(WaitForSingleObject(h, 0), WAIT_TIMEOUT);

    CloseHandle(h);
}

TEST(swinx_sync, event_auto_reset)
{
    HANDLE h = CreateEventA(NULL, FALSE, FALSE, NULL);
    ASSERT_TRUE(h != NULL);

    SetEvent(h);
    EXPECT_EQ(WaitForSingleObject(h, 0), WAIT_OBJECT_0);
    // auto-reset event is consumed by a single successful wait
    EXPECT_EQ(WaitForSingleObject(h, 0), WAIT_TIMEOUT);

    CloseHandle(h);
}

TEST(swinx_sync, event_initial_state)
{
    HANDLE h = CreateEventA(NULL, TRUE, TRUE, NULL);
    ASSERT_TRUE(h != NULL);
    EXPECT_EQ(WaitForSingleObject(h, 0), WAIT_OBJECT_0);
    CloseHandle(h);
}

TEST(swinx_sync, event_named_open)
{
    std::string name = uniqueName("swinx_evt_test");

    HANDLE h1 = CreateEventA(NULL, TRUE, FALSE, name.c_str());
    ASSERT_TRUE(h1 != NULL);

    HANDLE h2 = OpenEventA(EVENT_MODIFY_STATE | SYNCHRONIZE, FALSE, name.c_str());
    ASSERT_TRUE(h2 != NULL);

    // signaling through the second handle wakes a waiter on the first
    SetEvent(h2);
    EXPECT_EQ(WaitForSingleObject(h1, 0), WAIT_OBJECT_0);

    CloseHandle(h2);
    CloseHandle(h1);
}

TEST(swinx_sync, event_cross_thread)
{
    HANDLE h = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(h != NULL);
    HANDLE start = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(start != NULL);
    EventCtx ctx = { start, h };

    // The worker only starts its 100ms sleep after the main thread has sampled
    // ts0. Without this handshake a busy scheduler can preempt the main thread
    // between CreateThread() and GetTickCount(), making the elapsed-time
    // assertion below fail even though the event itself works correctly.
    HANDLE th = CreateThread(NULL, 0, set_event_thread, &ctx, 0, NULL);
    ASSERT_TRUE(th != NULL);

    DWORD ts0 = GetTickCount();
    SetEvent(start);
    EXPECT_EQ(WaitForSingleObject(h, 3000), WAIT_OBJECT_0);
    EXPECT_GE(GetTickCount() - ts0, 50u);

    EXPECT_EQ(WaitForSingleObject(th, 3000), WAIT_OBJECT_0);
    CloseHandle(th);
    CloseHandle(start);
    CloseHandle(h);
}

TEST(swinx_sync, event_wait_timeout)
{
    HANDLE h = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(h != NULL);
    DWORD ts0 = GetTickCount();
    EXPECT_EQ(WaitForSingleObject(h, 120), WAIT_TIMEOUT);
    EXPECT_GE(GetTickCount() - ts0, 100u);
    CloseHandle(h);
}

// ------------------------------------------------------------------------
// WaitForMultipleObjects
// ------------------------------------------------------------------------

TEST(swinx_sync, wait_multiple_all)
{
    HANDLE evts[2] = {
        CreateEventA(NULL, TRUE, FALSE, NULL),
        CreateEventA(NULL, TRUE, FALSE, NULL),
    };
    ASSERT_TRUE(evts[0] != NULL && evts[1] != NULL);

    // wait-all times out until both are signaled
    SetEvent(evts[0]);
    EXPECT_EQ(WaitForMultipleObjects(2, evts, TRUE, 100), WAIT_TIMEOUT);
    SetEvent(evts[1]);
    EXPECT_EQ(WaitForMultipleObjects(2, evts, TRUE, 100), WAIT_OBJECT_0);

    CloseHandle(evts[0]);
    CloseHandle(evts[1]);
}

TEST(swinx_sync, wait_multiple_any)
{
    HANDLE evts[2] = {
        CreateEventA(NULL, TRUE, FALSE, NULL),
        CreateEventA(NULL, TRUE, FALSE, NULL),
    };
    ASSERT_TRUE(evts[0] != NULL && evts[1] != NULL);

    SetEvent(evts[1]);
    // returns the index of the first signaled object
    EXPECT_EQ(WaitForMultipleObjects(2, evts, FALSE, 100), WAIT_OBJECT_0 + 1);

    CloseHandle(evts[0]);
    CloseHandle(evts[1]);
}

TEST(swinx_sync, wait_multiple_any_preserves_other_signaled_objects)
{
    HANDLE semaphore = CreateSemaphoreA(NULL, 1, 1, NULL);
    HANDLE event = CreateEventA(NULL, FALSE, TRUE, NULL);
    ASSERT_TRUE(semaphore != NULL && event != NULL);

    HANDLE waits[2] = { semaphore, event };
    EXPECT_EQ(WaitForMultipleObjects(2, waits, FALSE, 100), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(event, 0), WAIT_OBJECT_0);

    CloseHandle(event);
    CloseHandle(semaphore);
}

// ------------------------------------------------------------------------
// Mutex
// ------------------------------------------------------------------------

TEST(swinx_sync, mutex_ownership)
{
    HANDLE m = CreateMutexA(NULL, FALSE, NULL);
    ASSERT_TRUE(m != NULL);

    EXPECT_EQ(WaitForSingleObject(m, 100), WAIT_OBJECT_0);
    EXPECT_TRUE(ReleaseMutex(m));
    // released: re-acquirable
    EXPECT_EQ(WaitForSingleObject(m, 100), WAIT_OBJECT_0);
    // Win32 语义：互斥量归线程所有，同线程再次等待会成功并递增递归计数，
    // 需要同样次数的 ReleaseMutex 才真正释放（见 swinx_flock.mutex_recursion_*）
    EXPECT_EQ(WaitForSingleObject(m, 100), WAIT_OBJECT_0);
    EXPECT_TRUE(ReleaseMutex(m));
    EXPECT_TRUE(ReleaseMutex(m));
    // 计数清零后再释放返回失败
    EXPECT_FALSE(ReleaseMutex(m));

    CloseHandle(m);
}

TEST(swinx_sync, mutex_cross_thread)
{
    HANDLE m = CreateMutexA(NULL, FALSE, NULL);
    ASSERT_TRUE(m != NULL);

    HANDLE acquired = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(acquired != NULL);
    HANDLE releaseNow = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(releaseNow != NULL);

    MutexCtx ctx = { m, acquired, releaseNow };

    HANDLE th = CreateThread(NULL, 0, hold_and_release_mutex, &ctx, 0, NULL);
    ASSERT_TRUE(th != NULL);

    // wait until the worker holds the mutex
    EXPECT_EQ(WaitForSingleObject(acquired, 3000), WAIT_OBJECT_0);

    // the mutex is held by the worker thread (it is blocked on releaseNow,
    // so it cannot release behind our back): wait times out
    EXPECT_EQ(WaitForSingleObject(m, 150), WAIT_TIMEOUT);

    // after the worker releases, we can acquire it
    SetEvent(releaseNow);
    EXPECT_EQ(WaitForSingleObject(m, 3000), WAIT_OBJECT_0);
    ReleaseMutex(m);

    EXPECT_EQ(WaitForSingleObject(th, 3000), WAIT_OBJECT_0);
    CloseHandle(th);
    CloseHandle(releaseNow);
    CloseHandle(acquired);
    CloseHandle(m);
}

TEST(swinx_sync, mutex_named_open)
{
    std::string name = uniqueName("swinx_mtx_test");

    HANDLE m1 = CreateMutexA(NULL, FALSE, name.c_str());
    ASSERT_TRUE(m1 != NULL);

    HANDLE m2 = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, name.c_str());
    ASSERT_TRUE(m2 != NULL);

    // acquire through one handle, release through the other (same thread)
    EXPECT_EQ(WaitForSingleObject(m1, 100), WAIT_OBJECT_0);
    EXPECT_TRUE(ReleaseMutex(m2));
    EXPECT_EQ(WaitForSingleObject(m2, 100), WAIT_OBJECT_0);
    ReleaseMutex(m1);

    CloseHandle(m2);
    CloseHandle(m1);
}

// ------------------------------------------------------------------------
// Semaphore
// ------------------------------------------------------------------------

TEST(swinx_sync, semaphore_counting)
{
    HANDLE s = CreateSemaphoreA(NULL, 0, 2, NULL);
    ASSERT_TRUE(s != NULL);

    EXPECT_EQ(WaitForSingleObject(s, 0), WAIT_TIMEOUT);

    LONG prev = -1;
    EXPECT_TRUE(ReleaseSemaphore(s, 2, &prev));
    EXPECT_EQ(prev, 0);

    EXPECT_EQ(WaitForSingleObject(s, 0), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(s, 0), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(s, 0), WAIT_TIMEOUT);

    CloseHandle(s);
}

TEST(swinx_sync, semaphore_initial_count)
{
    HANDLE s = CreateSemaphoreA(NULL, 2, 2, NULL);
    ASSERT_TRUE(s != NULL);
    EXPECT_EQ(WaitForSingleObject(s, 0), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(s, 0), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(s, 0), WAIT_TIMEOUT);
    CloseHandle(s);
}

TEST(swinx_sync, semaphore_named_open)
{
    std::string name = uniqueName("swinx_sem_test");

    HANDLE s1 = CreateSemaphoreA(NULL, 0, 2, name.c_str());
    ASSERT_TRUE(s1 != NULL);

    HANDLE s2 = OpenSemaphoreA(SEMAPHORE_MODIFY_STATE | SYNCHRONIZE, FALSE, name.c_str());
    ASSERT_TRUE(s2 != NULL);

    // signaling through the opened handle is visible on the original
    LONG prev = -1;
    EXPECT_TRUE(ReleaseSemaphore(s2, 1, &prev));
    EXPECT_EQ(prev, 0);
    EXPECT_EQ(WaitForSingleObject(s1, 0), WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(s1, 0), WAIT_TIMEOUT);

    CloseHandle(s2);
    CloseHandle(s1);
}

// ------------------------------------------------------------------------
// Interlocked operations
// ------------------------------------------------------------------------

TEST(swinx_sync, interlocked)
{
    LONG v = 41;
    EXPECT_EQ(InterlockedIncrement(&v), 42);
    EXPECT_EQ(v, 42);

    LONGLONG v64 = 0x7ffffffffffffffeLL;
    EXPECT_EQ(InterlockedIncrement64(&v64), 0x7fffffffffffffffLL);
    EXPECT_EQ(v64, 0x7fffffffffffffffLL);
}

// 迁自 test.cpp（原 soui.semaphore）：SOUI 封装的 SSemaphore 助手类基本可用性
TEST(swinx_sync, soui_semaphore_notify)
{
    SOUI::SSemaphore semaphore;
    semaphore.notify();
}

// ------------------------------------------------------------------------
// Mutex 的遗弃语义（WAIT_ABANDONED）
//
// Windows 语义：持有互斥量的线程结束却没有 ReleaseMutex 时，下一个等待者
// 得到 WAIT_ABANDONED，并直接成为新持有者（递归计数为 1）。swinx 的互斥量是
// 管道信号，持有者消失不会投任何字节，所以只能靠探活发现 —— 这两条用例分别
// 覆盖"等待前持有者已经没了"和"等待中持有者才消失"。
// ------------------------------------------------------------------------

static DWORD WINAPI acquire_mutex_then_exit(LPVOID p)
{
    HANDLE m = (HANDLE)p;
    WaitForSingleObject(m, 3000);
    return 0; // 故意不 ReleaseMutex
}

struct AbandonCtx {
    HANDLE mutex;
    HANDLE acquired;
};

static DWORD WINAPI hold_briefly_then_exit(LPVOID p)
{
    AbandonCtx *ctx = (AbandonCtx *)p;
    if (WaitForSingleObject(ctx->mutex, 3000) != WAIT_OBJECT_0)
        return 1;
    SetEvent(ctx->acquired);
    // 留出一段时间让主线程先进入阻塞等待，再带着锁退出
    Sleep(200);
    return 0;
}

TEST(swinx_sync, mutex_abandoned_by_exited_owner)
{
    HANDLE m = CreateMutexA(NULL, FALSE, NULL);
    ASSERT_TRUE(m != NULL);

    HANDLE th = CreateThread(NULL, 0, acquire_mutex_then_exit, m, 0, NULL);
    ASSERT_TRUE(th != NULL);
    EXPECT_EQ(WaitForSingleObject(th, 3000), WAIT_OBJECT_0);
    CloseHandle(th); // 线程已退出，且没有释放互斥量

    EXPECT_EQ(WaitForSingleObject(m, 3000), (DWORD)WAIT_ABANDONED)
        << "持有者线程已消失，等待者应得到 WAIT_ABANDONED";
    // 接管之后所有权归自己，可以正常释放
    EXPECT_TRUE(ReleaseMutex(m));
    EXPECT_EQ(WaitForSingleObject(m, 100), WAIT_OBJECT_0);
    EXPECT_TRUE(ReleaseMutex(m));

    CloseHandle(m);
}

TEST(swinx_sync, mutex_abandoned_wakes_blocked_waiter)
{
    HANDLE m = CreateMutexA(NULL, FALSE, NULL);
    ASSERT_TRUE(m != NULL);
    HANDLE acquired = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(acquired != NULL);

    AbandonCtx ctx = { m, acquired };
    HANDLE th = CreateThread(NULL, 0, hold_briefly_then_exit, &ctx, 0, NULL);
    ASSERT_TRUE(th != NULL);
    EXPECT_EQ(WaitForSingleObject(acquired, 3000), WAIT_OBJECT_0);

    ULONGLONG ts0 = GetTickCount64();
    DWORD rc = WaitForSingleObject(m, 5000);
    ULONGLONG elapsed = GetTickCount64() - ts0;
    EXPECT_EQ(rc, (DWORD)WAIT_ABANDONED) << "持有者在线程退出后应唤醒等待者并标记遗弃";
    // 不是靠超时兜出来的：Windows 近似即时，swinx 最迟一个轮询切片（50ms）+ 200ms
    EXPECT_LT(elapsed, (ULONGLONG)2000);

    EXPECT_EQ(WaitForSingleObject(th, 3000), WAIT_OBJECT_0);
    CloseHandle(th);

    EXPECT_TRUE(ReleaseMutex(m)); // 遗弃后所有权已经转到本线程
    CloseHandle(acquired);
    CloseHandle(m);
}

TEST(swinx_sync, mutex_abandoned_in_wait_multiple)
{
    HANDLE m = CreateMutexA(NULL, FALSE, NULL);
    ASSERT_TRUE(m != NULL);
    HANDLE never = CreateEventA(NULL, TRUE, FALSE, NULL); // 一直未置位
    ASSERT_TRUE(never != NULL);

    HANDLE th = CreateThread(NULL, 0, acquire_mutex_then_exit, m, 0, NULL);
    ASSERT_TRUE(th != NULL);
    EXPECT_EQ(WaitForSingleObject(th, 3000), WAIT_OBJECT_0);
    CloseHandle(th);

    // wait-any：返回 WAIT_ABANDONED_0 + 索引，不能是"另一个对象满足了"
    HANDLE any[2] = { m, never };
    EXPECT_EQ(WaitForMultipleObjects(2, any, FALSE, 2000), (DWORD)(WAIT_ABANDONED_0 + 0));
    ReleaseMutex(m);

    // wait-all 的遗弃码是 WAIT_ABANDONED_0 本身
    HANDLE th2 = CreateThread(NULL, 0, acquire_mutex_then_exit, m, 0, NULL);
    ASSERT_TRUE(th2 != NULL);
    EXPECT_EQ(WaitForSingleObject(th2, 3000), WAIT_OBJECT_0);
    CloseHandle(th2);
    EXPECT_EQ(WaitForMultipleObjects(1, any, TRUE, 2000), (DWORD)WAIT_ABANDONED_0);
    ReleaseMutex(m);

    CloseHandle(never);
    CloseHandle(m);
}

// ------------------------------------------------------------------------
// 设计目标回归：同一个命名对象无论从哪个 handle、哪个线程访问，都要有 Windows
// 的语义 —— 状态是对象级的（跨 handle 共享），读-改-写是原子互斥的；互斥量的
// 所有权属于线程，并且带递归计数。
//
// 这两条用例只用 Win32 公共 API（线程一律 CreateThread），不引用 C++11 的
// <thread> / <atomic> / <mutex>，保证在 C++03 / VS2008 下也能编译 —— 同一份源码
// Windows 上直接对着系统 API 跑（语义基准），Linux / macOS 上对着 swinx 跑，
// 三边断言完全相同，结果不一致就说明实现偏离了 Windows。两种句柄表后端都
// 覆盖：shared（fcntl 记录锁 + FlockGateState 进程内 gate）与 local（槽位
// std::recursive_mutex）。
// ------------------------------------------------------------------------

struct WaitCtx {
    HANDLE h;
    DWORD ms;
    DWORD ret;
    BOOL released; // acquire_in_thread 用：拿到后在同一个线程里释放
};

static DWORD WINAPI wait_once_thread(LPVOID p)
{
    WaitCtx *c = (WaitCtx *)p;
    c->ret = WaitForSingleObject(c->h, c->ms);
    if (c->released && c->ret == WAIT_OBJECT_0)
        ReleaseMutex(c->h); // 互斥量不能留下"已死线程持有"的状态
    return 0;
}

// 起一个线程跑一次等待并等它结束。互斥量的所有权属于线程，所以"是否被占用"
// 必须换线程验证，同线程再等会递归成功。
static DWORD wait_in_thread(HANDLE h, DWORD dwMilliseconds)
{
    WaitCtx c;
    c.h = h;
    c.ms = dwMilliseconds;
    c.ret = WAIT_FAILED;
    c.released = FALSE;
    HANDLE th = CreateThread(NULL, 0, wait_once_thread, &c, 0, NULL);
    if (!th)
        return WAIT_FAILED;
    WaitForSingleObject(th, INFINITE);
    CloseHandle(th);
    return c.ret;
}

// 同上，但拿到了就在该线程里释放
static bool acquire_in_thread(HANDLE h, DWORD dwMilliseconds)
{
    WaitCtx c;
    c.h = h;
    c.ms = dwMilliseconds;
    c.ret = WAIT_FAILED;
    c.released = TRUE;
    HANDLE th = CreateThread(NULL, 0, wait_once_thread, &c, 0, NULL);
    if (!th)
        return false;
    WaitForSingleObject(th, INFINITE);
    CloseHandle(th);
    return c.ret == WAIT_OBJECT_0;
}

// 在非所有者线程里尝试 ReleaseMutex，用于验证"只允许所有者释放"
struct ReleaseCtx {
    HANDLE h;
    BOOL ok;
};

static DWORD WINAPI release_mutex_thread(LPVOID p)
{
    ReleaseCtx *c = (ReleaseCtx *)p;
    c->ok = ReleaseMutex(c->h);
    return 0;
}

static bool release_mutex_in_thread(HANDLE h)
{
    ReleaseCtx c;
    c.h = h;
    c.ok = FALSE;
    HANDLE th = CreateThread(NULL, 0, release_mutex_thread, &c, 0, NULL);
    if (!th)
        return true; // 起不了线程就当作"释放成功"，让断言以失败的形式暴露问题
    WaitForSingleObject(th, INFINITE);
    CloseHandle(th);
    return c.ok != FALSE;
}

// 并发 ReleaseSemaphore 的工作线程：同一命名信号量的一半线程共用 seed handle，
// 另一半各自 Open 一个 handle，lpPreviousCount 必须恰好覆盖 0..total-1 各一次。
struct SemRaceCtx {
    HANDLE h;
    int iters;
    int total;
    LONG *seen;               // 下标即"上一次计数"，长度 total
    CRITICAL_SECTION *cs;     // 保护 seen 与计数器（C++03 没有 std::mutex）
    LONG errs;
    LONG dups;
};

static DWORD WINAPI sem_race_thread(LPVOID p)
{
    SemRaceCtx *c = (SemRaceCtx *)p;
    for (int i = 0; i < c->iters; i++)
    {
        LONG prev = -1;
        if (!ReleaseSemaphore(c->h, 1, &prev))
        {
            InterlockedIncrement(&c->errs);
            continue;
        }
        EnterCriticalSection(c->cs);
        if (prev < 0 || prev >= c->total || c->seen[prev])
            InterlockedIncrement(&c->dups);
        else
            c->seen[prev] = 1;
        LeaveCriticalSection(c->cs);
    }
    return 0;
}

TEST(swinx_sync, named_handles_share_state_like_win32)
{
    std::string name;

    // 1) 同一命名信号量：一半线程共用 seed handle，另一半各自 Open 一个 handle，
    //    并发 ReleaseSemaphore 必须不丢更新。
    name = uniqueName("swinx_sem_semantics");
    HANDLE seed = CreateSemaphoreA(NULL, 0, 100000, name.c_str());
    ASSERT_TRUE(seed != NULL);
    HANDLE opened = OpenSemaphoreA(SEMAPHORE_MODIFY_STATE | SYNCHRONIZE, FALSE, name.c_str());
    ASSERT_TRUE(opened != NULL);

    const int kThreads = 4, kIters = 250;
    const int total = kThreads * kIters;
    std::vector<LONG> seen(total, 0);
    CRITICAL_SECTION cs;
    InitializeCriticalSection(&cs);

    SemRaceCtx ctx[kThreads];
    HANDLE workers[kThreads];
    int started = 0;
    for (int t = 0; t < kThreads; t++)
    {
        ctx[t].h = (t % 2 == 0) ? seed : opened;
        ctx[t].iters = kIters;
        ctx[t].total = total;
        ctx[t].seen = &seen[0];
        ctx[t].cs = &cs;
        ctx[t].errs = 0;
        ctx[t].dups = 0;
        workers[t] = CreateThread(NULL, 0, sem_race_thread, &ctx[t], 0, NULL);
        if (!workers[t])
            break; // 不在循环里用 ASSERT：提前返回会留下还在跑、指栈上 ctx 的线程
        started++;
    }
    for (int t = 0; t < started; t++)
    {
        WaitForSingleObject(workers[t], INFINITE);
        CloseHandle(workers[t]);
    }
    // 线程没起全就没法判断计数守恒，直接判失败
    ASSERT_EQ(started, kThreads) << "CreateThread 失败";

    LONG errs = 0, dups = 0, covered = 0;
    for (int i = 0; i < kThreads; i++)
    {
        errs += ctx[i].errs;
        dups += ctx[i].dups;
    }
    for (int i = 0; i < total; i++)
        covered += seen[i] ? 1 : 0;
    DeleteCriticalSection(&cs);

    EXPECT_EQ(errs, 0) << "ReleaseSemaphore 失败";
    EXPECT_EQ(dups, 0)
        << "同一命名信号量的多个 handle 并发 Release 出现重复的上一次计数：读-改-写未互斥";
    EXPECT_EQ(covered, total) << "lpPreviousCount 未覆盖 0..N-1";
    int drained = 0;
    while (WaitForSingleObject(seed, 0) == WAIT_OBJECT_0)
        drained++;
    EXPECT_EQ(drained, total) << "信号量计数与 Release 次数不符（信号丢失或多发）";
    EXPECT_EQ(WaitForSingleObject(seed, 0), (DWORD)WAIT_TIMEOUT);

    // 2) 命名互斥量：状态跨 handle 共享，且只允许所有者释放
    name = uniqueName("swinx_mtx_semantics");
    HANDLE mtxA = CreateMutexA(NULL, FALSE, name.c_str());
    ASSERT_TRUE(mtxA != NULL);
    HANDLE mtxB = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, name.c_str());
    ASSERT_TRUE(mtxB != NULL);
    EXPECT_EQ(WaitForSingleObject(mtxA, 0), (DWORD)WAIT_OBJECT_0);
    // Windows 的互斥量归线程所有：同一线程换一个 handle 再等，成功并递归 +1
    EXPECT_EQ(WaitForSingleObject(mtxB, 0), (DWORD)WAIT_OBJECT_0)
        << "同线程换 handle 应递归成功（所有权属于线程，不属于 handle）";
    EXPECT_EQ(wait_in_thread(mtxB, 0), (DWORD)WAIT_TIMEOUT)
        << "本线程持有时别的线程必须拿不到（状态跨 handle 共享）";
    EXPECT_FALSE(release_mutex_in_thread(mtxB)) << "非所有者线程 ReleaseMutex 必须失败";
    // 递归两层，各 Release 一次；第一层释放后别的线程仍拿不到
    EXPECT_TRUE(ReleaseMutex(mtxA));
    EXPECT_EQ(wait_in_thread(mtxB, 0), (DWORD)WAIT_TIMEOUT);
    EXPECT_TRUE(ReleaseMutex(mtxB));
    EXPECT_EQ(WaitForSingleObject(mtxB, 0), (DWORD)WAIT_OBJECT_0);
    EXPECT_TRUE(ReleaseMutex(mtxB));

    // 3) 命名事件：A 置位后 B 能等到，且自动复位事件只放行一个等待者
    name = uniqueName("swinx_evt_semantics");
    HANDLE evtA = CreateEventA(NULL, FALSE, FALSE, name.c_str());
    ASSERT_TRUE(evtA != NULL);
    HANDLE evtB = OpenEventA(EVENT_MODIFY_STATE | SYNCHRONIZE, FALSE, name.c_str());
    ASSERT_TRUE(evtB != NULL);
    EXPECT_EQ(WaitForSingleObject(evtB, 0), (DWORD)WAIT_TIMEOUT);
    EXPECT_TRUE(SetEvent(evtA));
    EXPECT_EQ(WaitForSingleObject(evtB, 0), (DWORD)WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(evtB, 0), (DWORD)WAIT_TIMEOUT)
        << "自动复位事件置位一次只应放行一个等待者";

    CloseHandle(evtB);
    CloseHandle(evtA);
    CloseHandle(mtxB);
    CloseHandle(mtxA);
    CloseHandle(opened);
    CloseHandle(seed);
}

// ------------------------------------------------------------------------
// Windows 的 Mutex 是"线程所有 + 递归"的：同线程对自己已持有的互斥量再次
// WaitForSingleObject 立即成功并把递归计数 +1，需要同样次数的 ReleaseMutex
// 才真正释放；所有权只对本线程生效，别的线程仍被挡住。这条用例钉住这一点
// （命名对象与匿名对象、bInitialOwner、WaitForMultipleObjects 都覆盖）。
// ------------------------------------------------------------------------
TEST(swinx_sync, mutex_recursion_matches_win32)
{
    std::string name;

    // 1) 命名互斥量：同线程递归三次（含换 handle），逐次 Release
    name = uniqueName("swinx_mtx_recur");
    HANDLE mtxA = CreateMutexA(NULL, FALSE, name.c_str());
    ASSERT_TRUE(mtxA != NULL);
    HANDLE mtxB = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, name.c_str());
    ASSERT_TRUE(mtxB != NULL);
    EXPECT_EQ(WaitForSingleObject(mtxA, 0), (DWORD)WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(mtxA, 0), (DWORD)WAIT_OBJECT_0)
        << "同线程第 2 次等待应成功（递归计数 +1）";
    EXPECT_EQ(WaitForSingleObject(mtxB, 0), (DWORD)WAIT_OBJECT_0)
        << "同线程换 handle 也应递归成功（所有权属于线程）";
    EXPECT_FALSE(acquire_in_thread(mtxB, 0)) << "递归只对本线程有效，别的线程仍被挡";
    EXPECT_TRUE(ReleaseMutex(mtxA));
    EXPECT_FALSE(acquire_in_thread(mtxB, 0)) << "还剩 1 层，别的线程仍被挡";
    EXPECT_TRUE(ReleaseMutex(mtxA));
    EXPECT_TRUE(ReleaseMutex(mtxA));
    EXPECT_TRUE(acquire_in_thread(mtxB, 0)) << "递归清零后别的线程才能拿到";
    EXPECT_FALSE(ReleaseMutex(mtxA)) << "计数清零后再 Release 必须失败";
    CloseHandle(mtxB);
    CloseHandle(mtxA);

    // 2) 匿名互斥量同样递归
    HANDLE anon = CreateMutexA(NULL, FALSE, NULL);
    ASSERT_TRUE(anon != NULL);
    EXPECT_EQ(WaitForSingleObject(anon, 0), (DWORD)WAIT_OBJECT_0);
    EXPECT_EQ(WaitForSingleObject(anon, 0), (DWORD)WAIT_OBJECT_0);
    EXPECT_TRUE(ReleaseMutex(anon));
    EXPECT_EQ(WaitForSingleObject(anon, 0), (DWORD)WAIT_OBJECT_0)
        << "还剩一层时同线程仍可获取";
    EXPECT_TRUE(ReleaseMutex(anon));
    EXPECT_TRUE(ReleaseMutex(anon));
    EXPECT_FALSE(ReleaseMutex(anon));
    CloseHandle(anon);

    // 3) bInitialOwner：创建即归当前线程所有且递归为 1
    name = uniqueName("swinx_mtx_owner");
    HANDLE own = CreateMutexA(NULL, TRUE, name.c_str());
    ASSERT_TRUE(own != NULL);
    EXPECT_FALSE(acquire_in_thread(own, 0)) << "bInitialOwner 创建后已归当前线程";
    EXPECT_EQ(WaitForSingleObject(own, 0), (DWORD)WAIT_OBJECT_0) << "同线程可递归获取";
    EXPECT_TRUE(ReleaseMutex(own));
    EXPECT_FALSE(acquire_in_thread(own, 0)) << "递归两层，只释放一层时仍被持有";
    EXPECT_TRUE(ReleaseMutex(own));
    EXPECT_TRUE(acquire_in_thread(own, 0));
    CloseHandle(own);

    // 4) WaitForMultipleObjects：已持有的互斥量视为满足，并且再 +1 层
    name = uniqueName("swinx_mtx_wmfo");
    HANDLE m2 = CreateMutexA(NULL, FALSE, name.c_str());
    ASSERT_TRUE(m2 != NULL);
    HANDLE ev = CreateEventA(NULL, TRUE, FALSE, NULL);
    ASSERT_TRUE(ev != NULL);
    EXPECT_EQ(WaitForSingleObject(m2, 0), (DWORD)WAIT_OBJECT_0);
    HANDLE set[2] = { m2, ev };
    EXPECT_EQ(WaitForMultipleObjects(2, set, FALSE, 0), (DWORD)WAIT_OBJECT_0)
        << "已持有的互斥量应作为最低索引被选中";
    EXPECT_TRUE(ReleaseMutex(m2));
    EXPECT_FALSE(acquire_in_thread(m2, 0)) << "WMFO 拿到时应递归 +1";
    EXPECT_TRUE(ReleaseMutex(m2));
    EXPECT_TRUE(acquire_in_thread(m2, 0));

    EXPECT_EQ(WaitForSingleObject(m2, 0), (DWORD)WAIT_OBJECT_0);
    HANDLE only[1] = { m2 };
    EXPECT_EQ(WaitForMultipleObjects(1, only, TRUE, 0), (DWORD)WAIT_OBJECT_0)
        << "wait-all 里的已持有互斥量应立即满足";
    EXPECT_TRUE(ReleaseMutex(m2));
    EXPECT_FALSE(acquire_in_thread(m2, 0)) << "wait-all 也应递归 +1";
    EXPECT_TRUE(ReleaseMutex(m2));
    EXPECT_TRUE(acquire_in_thread(m2, 0));
    CloseHandle(ev);
    CloseHandle(m2);
}

// 跨进程遗弃：命名互斥量由另一个进程持有，那个进程退出后本进程的等待者必须
// 拿到 WAIT_ABANDONED。同进程那条路径查"线程存活表"，跨进程只能查"进程还在吗"
// （见 sysobjs.cpp 的 mutexOwnerAlive），所以单独有一条用例。
#if !defined(_WIN32) && !SWINX_LOCAL_HANDLE_TABLE
TEST(swinx_sync, mutex_abandoned_by_exited_process)
{
    std::string name = uniqueName("swinx_abandon_xproc");
    HANDLE m = CreateMutexA(NULL, FALSE, name.c_str());
    ASSERT_TRUE(m != NULL);

    pid_t pid = fork();
    ASSERT_GE(pid, 0);
    if (pid == 0)
    {
        HANDLE c = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, name.c_str());
        if (!c)
            _exit(2);
        if (WaitForSingleObject(c, 3000) != WAIT_OBJECT_0)
            _exit(3);
        _exit(0); // 带着锁退出，不 ReleaseMutex
    }

    int st = 0;
    pid_t r = waitpid(pid, &st, 0);
    // 容错：若进程内其它代码安装了 SIGCHLD 处理器并 waitpid(-1) 全局收尸，
    // ECHILD 同样表示子进程已退出并被 reap，不应当作失败。swinx 自身的
    // SIGCHLD 排水线程只收 CreateProcessA 登记过的子进程，不抢收这里 fork 的。
    if (r != -1 && r != pid)
    {
        FAIL() << "waitpid returned " << r << ", errno=" << errno;
    }
    if (r == pid)
    {
        ASSERT_TRUE(WIFEXITED(st) && WEXITSTATUS(st) == 0)
            << "子进程未能持锁退出（OpenMutexA/WaitForSingleObject 失败？）";
    }

    ULONGLONG ts0 = GetTickCount64();
    DWORD rc = WaitForSingleObject(m, 5000);
    ULONGLONG elapsed = GetTickCount64() - ts0;
    EXPECT_EQ(rc, (DWORD)WAIT_ABANDONED) << "持有者进程已退出，等待者应得到 WAIT_ABANDONED";
    EXPECT_LT(elapsed, (ULONGLONG)2000) << "不应靠超时兜出来";

    EXPECT_TRUE(ReleaseMutex(m)); // 接管之后所有权归本线程
    CloseHandle(m);
}
#endif

// swinx 的 SIGCHLD 排水线程只应回收 CreateProcessA 登记过的子进程，不得
// waitpid(-1) 抢收应用/测试自行 fork 的子进程。先触发一次 CreateProcessA
// 确保排水线程已安装，再反复 fork + 让出调度，验证调用方自己的 waitpid
// 稳定拿到子进程（回归：旧实现 waitpid(-1) 会偶发导致这里 ECHILD）。
#if !defined(_WIN32)
TEST(swinx_sync, sigchld_drain_does_not_reap_foreign_children)
{
    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    char cmd[] = "-c \"exit 0\"";
    ASSERT_TRUE(CreateProcessA("/bin/sh", cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi));
    EXPECT_EQ(WaitForSingleObject(pi.hProcess, 5000), (DWORD)WAIT_OBJECT_0);
    DWORD code = 0;
    for (int t = 0; t < 150 && !GetExitCodeProcess(pi.hProcess, &code); t++)
    {
        Sleep(20);
    }
    EXPECT_TRUE(GetExitCodeProcess(pi.hProcess, &code)) << "SIGCHLD 排水线程未回收 CreateProcessA 子进程";
    CloseHandle(pi.hProcess);

    for (int i = 0; i < 20; i++)
    {
        pid_t pid = fork();
        ASSERT_GE(pid, 0);
        if (pid == 0)
            _exit(0);
        // 给排水线程留出充分运行窗口：若它仍在 waitpid(-1)，这里会高概率 ECHILD
        for (int k = 0; k < 2000; k++)
            sched_yield();
        int st = 0;
        ASSERT_EQ(waitpid(pid, &st, 0), pid)
            << "SIGCHLD 排水线程抢收了未登记的子进程（第 " << i << " 次）";
        EXPECT_TRUE(WIFEXITED(st) && WEXITSTATUS(st) == 0);
    }
}
#endif
