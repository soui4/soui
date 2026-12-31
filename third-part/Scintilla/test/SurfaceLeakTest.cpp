// Standalone Win32 API host for exercising Scintilla's built-in SurfaceFactory
// under Visual Leak Detector. The built-in backend is selected at compile time
// with CMake option -DSCINTILLA_SURFACE_FACTORY_D2D=OFF (GDI, macro undefined)
// or =ON (Direct2D/DirectWrite, macro defined);
// run once for each configuration to cover both built-in backends.
//
// The test creates real Scintilla windows, sets technology through the public
// SCI_SETTECHNOLOGY message, paints/resizes/scrolls them for several rounds,
// destroys them, and finally calls Scintilla_ReleaseResources() before asking
// VLD for the leak count. Static builds require the host to call
// Platform_Initialise / Platform_Finalise explicitly; creating a Surface before
// initialisation must fail. It does not depend on SOUI or any other framework.
//
// #include <vld.h> must appear before any Windows or CRT headers.
#ifdef SCINTILLA_SURFACE_TEST_USE_VLD
#include <vld.h>
#endif

#include <windows.h>
#include <dbghelp.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib, "dbghelp.lib")

#include "Scintilla.h"
#include "SciLexer.h"
#include "ScintillaHeadless.h"
#include "SurfaceFactory.h"

namespace {

const wchar_t kHostClassName[] = L"ScintillaSurfaceLeakHost";
const int kRounds = 3;

struct HostData {
	HWND hwndSci;
	int technology;
};

LRESULT CALLBACK HostWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	HostData *data = reinterpret_cast<HostData *>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
	if (uMsg == WM_CREATE) {
		CREATESTRUCTW *cs = reinterpret_cast<CREATESTRUCTW *>(lParam);
		data = reinterpret_cast<HostData *>(cs->lpCreateParams);
		::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(data));
		data->hwndSci = ::CreateWindowExW(
			0, L"Scintilla", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
			0, 0, cs->cx, cs->cy, hwnd, NULL,
			reinterpret_cast<HINSTANCE>(::GetModuleHandle(NULL)), NULL);
		if (data->hwndSci) {
			::SendMessageW(data->hwndSci, SCI_SETTECHNOLOGY, data->technology, 0);
		}
		return 0;
	}
	switch (uMsg) {
	case WM_SIZE:
		if (data && data->hwndSci) {
			::SetWindowPos(data->hwndSci, NULL, 0, 0,
				LOWORD(lParam), HIWORD(lParam), SWP_NOZORDER);
		}
		return 0;
	case WM_DESTROY:
		::SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
		return 0;
	default:
		break;
	}
	return ::DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

bool RegisterHostClass(HINSTANCE hInst) {
	WNDCLASSEXW wc;
	memset(&wc, 0, sizeof(wc));
	wc.cbSize = sizeof(wc);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = HostWndProc;
	wc.hInstance = hInst;
	wc.hCursor = ::LoadCursorW(NULL, IDC_ARROW);
	wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
	wc.lpszClassName = kHostClassName;
	return ::RegisterClassExW(&wc) != 0;
}

void ForcePaint(HWND hwndHost, HWND hwndSci) {
	::RedrawWindow(hwndHost, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
	::RedrawWindow(hwndSci, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
	::UpdateWindow(hwndSci);
}

void PumpPendingMessages() {
	MSG msg;
	while (::PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
		::TranslateMessage(&msg);
		::DispatchMessageW(&msg);
	}
}

struct TechnologyCase {
	int technology;
	const char *name;
};

// The single built-in backend is selected at compile time by whether
// SCINTILLA_SURFACE_FACTORY_D2D is defined.
const TechnologyCase kCases[] = {
	{ SC_TECHNOLOGY_DEFAULT, "built-in (SC_TECHNOLOGY_DEFAULT)" },
#if defined(SCINTILLA_SURFACE_FACTORY_D2D)
	{ SC_TECHNOLOGY_DIRECTWRITE, "built-in (Direct2D/DirectWrite)" }
#endif
};

const char kSampleCode[] =
	"// Scintilla SurfaceFactory leak test\r\n"
	"#include <stdio.h>\r\n"
	"int main(int argc, char *argv[]) {\r\n"
	"    /* unicode: \xe4\xb8\xad\xe6\x96\x87\xe6\xb5\x8b\xe8\xaf\x95 */\r\n"
	"    const char *text = \"hello world\";\r\n"
	"    for (int i = 0; i < argc; ++i) printf(\"%s\\n\", text);\r\n"
	"    return 0;\r\n"
	"}\r\n";

void Trace(const char *step, int round) {
	printf("  round %d: %s\n", round, step);
	fflush(stdout);
}

bool RunOneRound(HINSTANCE hInst, const TechnologyCase &testCase, int round) {
	HostData data;
	data.hwndSci = NULL;
	data.technology = testCase.technology;

	Trace("CreateWindowExW", round);
	HWND hwndHost = ::CreateWindowExW(
		0, kHostClassName, L"Scintilla Surface Leak Test",
		WS_OVERLAPPEDWINDOW | WS_VISIBLE,
		CW_USEDEFAULT, CW_USEDEFAULT, 640, 400,
		NULL, NULL, hInst, &data);
	if (!hwndHost || !data.hwndSci) {
		printf("  [FAIL] round %d: failed to create Scintilla window\n", round);
		if (hwndHost)
			::DestroyWindow(hwndHost);
		return false;
	}

	HWND hwndSci = data.hwndSci;
	Trace("GetTechnology", round);
	long actual = static_cast<long>(::SendMessageW(hwndSci, SCI_GETTECHNOLOGY, 0, 0));
	if (actual != testCase.technology) {
		printf("  [FAIL] round %d: SCI_SETTECHNOLOGY(%d) gave %ld\n",
			round, testCase.technology, actual);
		::DestroyWindow(hwndHost);
		return false;
	}

	Trace("styles", round);
	::SendMessageW(hwndSci, SCI_SETCODEPAGE, SC_CP_UTF8, 0);
	::SendMessageW(hwndSci, SCI_SETLEXER, SCLEX_CPP, 0);
	::SendMessageW(hwndSci, SCI_STYLESETFONT, STYLE_DEFAULT, (LPARAM)"Consolas");
	::SendMessageW(hwndSci, SCI_STYLESETSIZE, STYLE_DEFAULT, 11);
	::SendMessageW(hwndSci, SCI_STYLESETFORE, SCE_C_COMMENT, (LPARAM)0x008000);
	::SendMessageW(hwndSci, SCI_STYLESETFORE, SCE_C_STRING, (LPARAM)0xA31515);
	::SendMessageW(hwndSci, SCI_STYLESETFORE, SCE_C_NUMBER, (LPARAM)0x098658);
	::SendMessageW(hwndSci, SCI_STYLESETFORE, SCE_C_WORD, (LPARAM)0x0000FF);
	Trace("SetText", round);
	::SendMessageW(hwndSci, SCI_SETTEXT, 0, (LPARAM)kSampleCode);

	Trace("paint initial", round);
	ForcePaint(hwndHost, hwndSci);

	Trace("resize + paint", round);
	::SetWindowPos(hwndHost, NULL, 0, 0, 720, 440, SWP_NOMOVE | SWP_NOZORDER);
	ForcePaint(hwndHost, hwndSci);

	Trace("scroll + paint", round);
	::SendMessageW(hwndSci, SCI_SETFIRSTVISIBLELINE, 2, 0);
	ForcePaint(hwndHost, hwndSci);
	Trace("colourise + paint", round);
	::SendMessageW(hwndSci, SCI_SETFIRSTVISIBLELINE, 0, 0);
	LRESULT docLength = ::SendMessageW(hwndSci, SCI_GETLENGTH, 0, 0);
	::SendMessageW(hwndSci, SCI_COLOURISE, 0, docLength);
	ForcePaint(hwndHost, hwndSci);

	Trace("DestroyWindow", round);
	::DestroyWindow(hwndHost);
	PumpPendingMessages();
	Trace("done", round);
	return true;
}

LONG WINAPI CrashFilter(EXCEPTION_POINTERS *pInfo) {
	HANDLE hProcess = ::GetCurrentProcess();
	::SymInitialize(hProcess, NULL, TRUE);
	CONTEXT *ctx = pInfo->ContextRecord;
	printf("[CRASH] exception 0x%08X\n",
		static_cast<unsigned int>(pInfo->ExceptionRecord->ExceptionCode));
	STACKFRAME64 frame;
	memset(&frame, 0, sizeof(frame));
	DWORD machine = IMAGE_FILE_MACHINE_AMD64;
#ifdef _WIN64
	frame.AddrPC.Offset = ctx->Rip;
	frame.AddrFrame.Offset = ctx->Rbp;
	frame.AddrStack.Offset = ctx->Rsp;
#else
	machine = IMAGE_FILE_MACHINE_I386;
	frame.AddrPC.Offset = ctx->Eip;
	frame.AddrFrame.Offset = ctx->Ebp;
	frame.AddrStack.Offset = ctx->Esp;
#endif
	frame.AddrPC.Mode = AddrModeFlat;
	frame.AddrFrame.Mode = AddrModeFlat;
	frame.AddrStack.Mode = AddrModeFlat;
	for (int i = 0; i < 32 && ::StackWalk64(machine, hProcess, ::GetCurrentThread(),
		&frame, ctx, NULL, ::SymFunctionTableAccess64, ::SymGetModuleBase64, NULL); ++i) {
		char buf[sizeof(SYMBOL_INFO) + MAX_SYM_NAME];
		SYMBOL_INFO *sym = reinterpret_cast<SYMBOL_INFO *>(buf);
		memset(sym, 0, sizeof(buf));
		sym->SizeOfStruct = sizeof(SYMBOL_INFO);
		sym->MaxNameLen = MAX_SYM_NAME;
		DWORD64 displacement = 0;
		const char *name = "(unknown)";
		if (::SymFromAddr(hProcess, frame.AddrPC.Offset, &displacement, sym))
			name = sym->Name;
		IMAGEHLP_LINE64 line;
		memset(&line, 0, sizeof(line));
		line.SizeOfStruct = sizeof(line);
		DWORD lineDisp = 0;
		const char *file = "";
		DWORD lineNo = 0;
		if (::SymGetLineFromAddr64(hProcess, frame.AddrPC.Offset, &lineDisp, &line)) {
			file = line.FileName;
			lineNo = line.LineNumber;
		}
		printf("  #%02d 0x%p %s+0x%I64x (%s:%lu)\n", i,
			reinterpret_cast<void *>(static_cast<size_t>(frame.AddrPC.Offset)),
			name, displacement, file, static_cast<unsigned long>(lineNo));
		fflush(stdout);
	}
	::SymCleanup(hProcess);
	return EXCEPTION_EXECUTE_HANDLER;
}

} // namespace

int main() {
	::SetUnhandledExceptionFilter(CrashFilter);
	// Static-build contract: before the host calls Platform_Initialise (here via
	// Scintilla_RegisterClasses), no factory exists and creation must fail.
	if (Scintilla_GetSurfaceFactory() != NULL || Surface::Allocate() != NULL ||
		Scintilla_CreateHeadlessSurface(NULL) != NULL) {
		printf("[FAIL] creation succeeded before Platform_Initialise\n");
		return 1;
	}
	printf("[INFO] creation before Platform_Initialise failed as expected\n");
	HINSTANCE hInst = ::GetModuleHandleW(NULL);
	if (!Scintilla_RegisterClasses(hInst)) {
		printf("[FAIL] Scintilla_RegisterClasses failed\n");
		return 1;
	}
	if (!RegisterHostClass(hInst)) {
		printf("[FAIL] RegisterHostClass failed\n");
		Scintilla_ReleaseResources();
		return 1;
	}

	int tested = 0;
	int failed = 0;
	for (int i = 0; i < static_cast<int>(sizeof(kCases) / sizeof(kCases[0])); ++i) {
		const TechnologyCase &testCase = kCases[i];
		SurfaceFactory *pFac = Scintilla_GetSurfaceFactory();
		if (!pFac || pFac->GetTechnology() != testCase.technology) {
			printf("[SKIP] %s (technology %d unavailable)\n", testCase.name, testCase.technology);
			continue;
		}
		++tested;
		printf("[TEST] %s (technology %d), %d rounds\n",
			testCase.name, testCase.technology, kRounds);
		for (int round = 0; round < kRounds; ++round) {
			if (!RunOneRound(hInst, testCase, round)) {
				++failed;
				break;
			}
		}
	}

	::UnregisterClassW(kHostClassName, hInst);
	Scintilla_ReleaseResources();
	PumpPendingMessages();

	printf("[SUMMARY] tested=%d failed=%d\n", tested, failed);

#ifdef SCINTILLA_SURFACE_TEST_USE_VLD
	// VLD performs the final leak report at process exit.
#endif

	if (tested == 0)
		++failed;
	printf("[RESULT] %s\n", failed == 0 ? "PASS" : "FAIL");
	return failed == 0 ? 0 : 1;
}
