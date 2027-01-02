//SOUI组件配置
#ifndef _SOUI_COM_CFG_H_
#define _SOUI_COM_CFG_H_

#include <config.h>
#include <string/tstring.h>

#if defined(_WIN32) && !defined(__MINGW32__)
#define COM_IMGDECODER  _T("imgdecoder-stb")
#define COM_RENDER_GDI  _T("render-gdi")
#define COM_RENDER_SKIA _T("render-skia")
#define COM_RENDER_D2D _T("render-d2d")
#define COM_SCRIPT_LUA _T("scriptmodule-lua")
#define COM_TRANSLATOR _T("translator")
#define COM_ZIPRESPROVIDER _T("resprovider-zip")
#define COM_LOG4Z   _T("log4z")
#define COM_7ZIPRESPROVIDER _T("resprovider-7zip")
#define COM_TASKLOOP _T("taskloop")
#define COM_IPCOBJ _T("sipcobject")
#define COM_HTTPCLIENT _T("httpclient")
#else
#define COM_IMGDECODER  _T("libimgdecoder-stb")
#define COM_RENDER_GDI  _T("librender-gdi")
#define COM_RENDER_SKIA _T("librender-skia")
#define COM_SCRIPT_LUA _T("libscriptmodule-lua")
#define COM_TRANSLATOR _T("libtranslator")
#define COM_ZIPRESPROVIDER _T("libresprovider-zip")
#define COM_LOG4Z   _T("liblog4z")
#define COM_7ZIPRESPROVIDER _T("libresprovider-7zip")
#define COM_TASKLOOP _T("libtaskloop")
#define COM_IPCOBJ _T("libsipcobject")
#endif//_WIN32


#ifdef LIB_SOUI_COM

#if defined(SOUI_MINI)
/* mini 模式下只链接用户实际启用的组件：开关来自 config.h 的 SOUI_BUILD_*。
 * 组件全部为静态库，链接器仅抽取被引用的对象，未使用的组件不会增大 exe。 */
#pragma comment(lib,"Usp10")
#if SOUI_BUILD_IMGDECODER_STB
#pragma comment(lib,"aupng")
#pragma comment(lib,"imgdecoder-stb")
#endif
#if SOUI_BUILD_IMGDECODER_WIC
#pragma comment(lib,"imgdecoder-wic")
#endif
#if SOUI_BUILD_IMGDECODER_GDIP
#pragma comment(lib,"imgdecoder-gdip")
#endif
#if SOUI_BUILD_RENDER_GDI
#pragma comment(lib,"render-gdi")
#endif
#if SOUI_BUILD_RENDER_SKIA
#pragma comment(lib,"opengl32")
#pragma comment(lib,"skia")
#pragma comment(lib,"render-skia")
#endif
#if SOUI_BUILD_RENDER_D2D
#pragma comment(lib,"render-d2d")
#pragma comment(lib,"d2d1")
#pragma comment(lib,"dwrite")
#endif
#if SOUI_BUILD_RES_ZIP
#pragma comment(lib,"zlib")
#pragma comment(lib,"resprovider-zip")
#endif
#if SOUI_BUILD_RES_7ZIP
#pragma comment(lib,"7z")
#pragma comment(lib,"resprovider-7zip")
#endif
#if SOUI_BUILD_RES_IPC
#pragma comment(lib,"sipcobject")
#endif
#if SOUI_BUILD_SCRIPT_LUA
#pragma comment(lib,"scriptmodule-lua")
#endif
#if SOUI_BUILD_TRANSLATOR
#pragma comment(lib,"translator")
#endif
#if SOUI_BUILD_LOG4Z
#pragma comment(lib,"log4z")
#endif
#if SOUI_BUILD_TASKLOOP
#pragma comment(lib,"taskloop")
#endif
#if SOUI_BUILD_HTTPCLIENT
#pragma comment(lib,"httpclient")
#endif
#if SOUI_BUILD_NETWORK
#pragma comment(lib,"network")
#endif
#if SOUI_BUILD_WS
#pragma comment(lib,"ws")
#endif
#endif // SOUI_MINI

SNSBEGIN
	namespace IMGDECODOR_WIC
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace IMGDECODOR_STB
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace IMGDECODOR_GDIP
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace RENDER_D2D
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace RENDER_GDI
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace RENDER_SKIA
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace SCRIPT_LUA
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace TRANSLATOR
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace RESPROVIDER_ZIP
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace RESPROVIDER_7ZIP
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace LOG4Z
	{
		BOOL SCreateInstance(IObjRef **);
	}
	namespace TASKLOOP
	{
		BOOL SCreateInstance(IObjRef **);
	}

#if defined(SOUI_MINI)
	class SComMgr
	{
	public:
		SComMgr(LPCTSTR pszImgDecoder = NULL)
		{
			if (pszImgDecoder) m_strImgDecoder = pszImgDecoder;
			else m_strImgDecoder = COM_IMGDECODER;
		}

		void SetDllPath(const SStringT & strDllPath) {}

		BOOL CreateImgDecoder(IObjRef ** ppObj)
		{
			if (m_strImgDecoder == _T("imgdecoder-stb") || m_strImgDecoder == _T("libimgdecoder-stb"))
			{
#if SOUI_BUILD_IMGDECODER_STB
				return IMGDECODOR_STB::SCreateInstance(ppObj);
#else
				return FALSE;
#endif
			}
#if SOUI_BUILD_IMGDECODER_WIC
			if (m_strImgDecoder == _T("imgdecoder-wic") || m_strImgDecoder == _T("libimgdecoder-wic"))
				return IMGDECODOR_WIC::SCreateInstance(ppObj);
#endif
#if SOUI_BUILD_IMGDECODER_GDIP
			if (m_strImgDecoder == _T("imgdecoder-gdip") || m_strImgDecoder == _T("libimgdecoder-gdip"))
				return IMGDECODOR_GDIP::SCreateInstance(ppObj);
#endif
			SASSERT(0);
			return FALSE;
		}

		BOOL CreateRender_GDI(IObjRef **ppObj)
		{
#if SOUI_BUILD_RENDER_GDI
			return RENDER_GDI::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateRender_Skia(IObjRef **ppObj)
		{
#if SOUI_BUILD_RENDER_SKIA
			return RENDER_SKIA::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateRender_D2D(IObjRef **ppObj)
		{
#if SOUI_BUILD_RENDER_D2D
			return RENDER_D2D::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateScrpit_Lua(IObjRef **ppObj)
		{
#if SOUI_BUILD_SCRIPT_LUA
			return SCRIPT_LUA::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateTranslator(IObjRef **ppObj)
		{
#if SOUI_BUILD_TRANSLATOR
			return TRANSLATOR::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateResProvider_ZIP(IObjRef **ppObj)
		{
#if SOUI_BUILD_RES_ZIP
			return RESPROVIDER_ZIP::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateResProvider_7ZIP(IObjRef **ppObj)
		{
#if SOUI_BUILD_RES_7ZIP
			return RESPROVIDER_7ZIP::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateLog4z(IObjRef **ppObj)
		{
#if SOUI_BUILD_LOG4Z
			return LOG4Z::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		BOOL CreateTaskLoop(IObjRef **ppObj)
		{
#if SOUI_BUILD_TASKLOOP
			return TASKLOOP::SCreateInstance(ppObj);
#else
			return FALSE;
#endif
		}

		HMODULE GetRenderModule() {
			return NULL;
		}

		SStringT    m_strImgDecoder;
	};
#else
	class SComMgr
	{
	public:
		SComMgr(LPCTSTR pszImgDecoder = NULL)
		{
			if (pszImgDecoder) m_strImgDecoder = pszImgDecoder;
			else m_strImgDecoder = COM_IMGDECODER;
		}

		void SetDllPath(const SStringT & strDllPath) {}

		BOOL CreateImgDecoder(IObjRef ** ppObj)
		{
#ifndef SOUI_MINI
#ifdef _WIN32
			if (m_strImgDecoder == _T("imgdecoder-wic") || m_strImgDecoder == _T("libimgdecoder-wic"))
				return IMGDECODOR_WIC::SCreateInstance(ppObj);
			else
#endif
#endif//SOUI_MINI
			if (m_strImgDecoder == _T("imgdecoder-stb") || m_strImgDecoder == _T("libimgdecoder-stb"))
				return IMGDECODOR_STB::SCreateInstance(ppObj);
#if defined(_WIN32)  && !defined(__MINGW32__) && !defined(SOUI_MINI)
			else if (m_strImgDecoder == _T("imgdecoder-gdip") || m_strImgDecoder == _T("libimgdecoder-gdip"))
				return IMGDECODOR_GDIP::SCreateInstance(ppObj);
#endif//_WIN32
			else
			{
				SASSERT(0);
				return FALSE;
			}
		}

		BOOL CreateRender_GDI(IObjRef **ppObj)
		{
			return RENDER_GDI::SCreateInstance(ppObj);
		}

#ifndef SOUI_MINI
		BOOL CreateRender_Skia(IObjRef **ppObj)
		{
			return RENDER_SKIA::SCreateInstance(ppObj);
		}
#if defined(_WIN32)  && !defined(__MINGW32__)
		BOOL CreateRender_D2D(IObjRef **ppObj)
		{
			return RENDER_D2D::SCreateInstance(ppObj);
		}
#endif//_WIN32

		BOOL CreateScrpit_Lua(IObjRef **ppObj)
		{
			return SCRIPT_LUA::SCreateInstance(ppObj);
		}

		BOOL CreateTranslator(IObjRef **ppObj)
		{
			return TRANSLATOR::SCreateInstance(ppObj);
		}
#endif//SOUI_MINI
		BOOL CreateResProvider_ZIP(IObjRef **ppObj)
		{
			return RESPROVIDER_ZIP::SCreateInstance(ppObj);
		}

#ifndef SOUI_MINI
		BOOL CreateResProvider_7ZIP(IObjRef **ppObj)
		{
			return RESPROVIDER_7ZIP::SCreateInstance(ppObj);
		}

		BOOL CreateLog4z(IObjRef **ppObj)
		{
			return LOG4Z::SCreateInstance(ppObj);
		}

		BOOL CreateTaskLoop(IObjRef **ppObj)
		{
			return TASKLOOP::SCreateInstance(ppObj);
		}
#endif//SOUI_MINI

		HMODULE GetRenderModule() {
			return NULL;
		}

		SStringT    m_strImgDecoder;
	};
#endif // SOUI_MINI

SNSEND

#else

#include <com-loader.hpp>

SNSBEGIN
	class SComMgr
	{
	public:
		SComMgr(LPCTSTR pszImgDecoder = NULL)
		{
			if (pszImgDecoder) m_strImgDecoder = pszImgDecoder;
			else m_strImgDecoder = COM_IMGDECODER;
		}

		void SetDllPath(const SStringT & strDllPath)
		{
			m_strDllPath = strDllPath;
			if (!m_strDllPath.IsEmpty())
			{
				if (m_strDllPath.Right(1) != _T("\\"))
				{
					m_strDllPath += _T("\\");
				}
			}
		}

		BOOL CreateImgDecoder(IObjRef ** ppObj)
		{
			return imgDecLoader.CreateInstance(m_strDllPath + m_strImgDecoder, ppObj);
		}

		BOOL CreateRender_GDI(IObjRef **ppObj)
		{
			return renderLoader.CreateInstance(m_strDllPath + COM_RENDER_GDI, ppObj);
		}

		BOOL CreateRender_Skia(IObjRef **ppObj)
		{
			return renderLoader.CreateInstance(m_strDllPath + COM_RENDER_SKIA, ppObj);
		}
#if defined(_WIN32) && !defined(__MINGW32__)
		BOOL CreateRender_D2D(IObjRef **ppObj)
		{
			return renderLoader.CreateInstance(m_strDllPath + COM_RENDER_D2D, ppObj);
		}
#endif//_WIN32
		BOOL CreateScrpit_Lua(IObjRef **ppObj)
		{
			return scriptLoader.CreateInstance(m_strDllPath + COM_SCRIPT_LUA, ppObj);
		}

		BOOL CreateTranslator(IObjRef **ppObj)
		{
			return transLoader.CreateInstance(m_strDllPath + COM_TRANSLATOR, ppObj);
		}
		BOOL CreateResProvider_ZIP(IObjRef **ppObj)
		{
			return zipResLoader.CreateInstance(m_strDllPath + COM_ZIPRESPROVIDER, ppObj);
		}

		BOOL CreateResProvider_7ZIP(IObjRef **ppObj)
		{
			return zip7ResLoader.CreateInstance(m_strDllPath + COM_7ZIPRESPROVIDER, ppObj);
		}

		BOOL CreateLog4z(IObjRef **ppObj)
		{
			return log4zLoader.CreateInstance(m_strDllPath + COM_LOG4Z, ppObj);
		}

		BOOL CreateTaskLoop(IObjRef **ppObj)
		{
			return taskLoopLoader.CreateInstance(m_strDllPath + COM_TASKLOOP, ppObj);
		}

		HMODULE GetRenderModule() {
			return renderLoader.GetModule();
		}
	protected:
		//SComLoader实现从DLL的指定函数创建符号SOUI要求的类COM组件。
		SComLoader imgDecLoader;
		SComLoader renderLoader;
		SComLoader transLoader;
		SComLoader scriptLoader;
		SComLoader zipResLoader;
		SComLoader log4zLoader;
		SComLoader zip7ResLoader;
		SComLoader taskLoopLoader;

		SStringT m_strImgDecoder;
		SStringT m_strDllPath;
	};

SNSEND
#endif

#endif//_SOUI_COM_CFG_H_