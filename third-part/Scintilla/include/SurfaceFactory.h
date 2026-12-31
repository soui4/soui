// Scintilla source code edit control
/** @file SurfaceFactory.h
 ** Technology-independent rendering backend interface.
 ** Platform_Initialise creates the built-in backend selected by the
 ** SCINTILLA_SURFACE_FACTORY_D2D compile-time macro (defined = Direct2D,
 ** undefined = GDI on Windows and swinx builds) when no external factory has
 ** been registered. The macro is a presence flag, not a numeric 0/1 option.
 ** A host may register its own backend (for example one backed by SOUI's IRenderTarget) without
 ** touching Scintilla's editor, view or platform consumer code.
 **
 ** SurfaceFactory derives from IUnknown so a host can instantiate it with any
 ** COM-style reference-counting implementation and let Scintilla hold and
 ** release its own reference.
 **/
#ifndef SURFACEFACTORY_H
#define SURFACEFACTORY_H

#include "Platform.h"

#include <windows.h>
#include <unknwn.h>
#include <winerror.h>

#ifdef SCI_NAMESPACE
namespace Scintilla {
#endif

/// IID of the SurfaceFactory interface (for QueryInterface).
static const GUID IID_SurfaceFactory = {
	0x7B1E4C32, 0x9A64, 0x4D51,
	{ 0xB8, 0x2F, 0x31, 0x0E, 0x6C, 0x5A, 0x9D, 0x44 }
};

/**
 * A SurfaceFactory owns the state and behaviour of one rendering backend.
 * Editor code only talks to Surface and this interface; backend-specific types
 * (HDC, ID2D1RenderTarget, IRenderTarget, ...) stay inside each implementation.
 */
class SurfaceFactory : public IUnknown {
public:
	virtual ~SurfaceFactory() {}

	/// SC_TECHNOLOGY_* value served by this factory.
	/// SC_TECHNOLOGY_HOST identifies a host-provided SurfaceID backend that
	/// only supports headless editors.
	virtual int GetTechnology() const = 0;

	/// Allocate a Surface instance; the caller owns the returned pointer.
	/// Returns 0 when this backend cannot be used in the current environment.
	virtual Surface *AllocateSurface() = 0;

	/// Create a FontID for fp; return 0 if this backend cannot realise it.
	virtual FontID CreateFont(const FontParameters &fp) = 0;

	/// Copy the LOGFONTW associated with a FontID created by this factory into
	/// pLogFontW (a LOGFONTW-sized buffer). Returns false on invalid FontID.
	virtual bool GetFontLogFont(FontID fid, void *pLogFontW) const = 0;

	/// Begin a paint pass: may create/bind backend render targets, and returns
	/// the SurfaceID to pass to Surface::Init. Returning 0 aborts the pass.
	/// sid is the caller's HDC or host SurfaceID (0 when none is available).
	/// The factory detects size changes itself and drops cached render targets.
	virtual SurfaceID BeginPaint(WindowID wid, SurfaceID sid, const PRectangle &rcPaint) = 0;

	/// Finish a paint pass. Return false when the render target was lost and
	/// the paint must be abandoned/retried.
	virtual bool EndPaint(WindowID wid, SurfaceID sid, SurfaceID paintContext) = 0;
};

/**
 * Convenience IUnknown implementation for SurfaceFactory subclasses. Starts
 * with reference count 1 and destroys the object when Release drops it to 0.
 */
class SurfaceFactoryBase : public SurfaceFactory {
	volatile LONG m_refs;
protected:
	SurfaceFactoryBase() : m_refs(1) {}
	virtual ~SurfaceFactoryBase() {}
public:
	virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObject) {
		if (!ppvObject)
			return E_POINTER;
		*ppvObject = 0;
		if (riid == IID_IUnknown || riid == IID_SurfaceFactory) {
			*ppvObject = static_cast<IUnknown *>(this);
			AddRef();
			return S_OK;
		}
		return E_NOINTERFACE;
	}
	virtual ULONG STDMETHODCALLTYPE AddRef() {
		return static_cast<ULONG>(::InterlockedIncrement(&m_refs));
	}
	virtual ULONG STDMETHODCALLTYPE Release() {
		LONG refs = ::InterlockedDecrement(&m_refs);
		if (refs == 0)
			delete this;
		return static_cast<ULONG>(refs);
	}
};

/// Replace the current SurfaceFactory with a host-owned factory. Scintilla
/// calls AddRef on pFactory and Release on the previous factory. The host may
/// keep or release its own reference at any time. If a factory is already
/// registered before platform initialisation, no built-in backend is created.
void Scintilla_RegisterSurfaceFactory(SurfaceFactory *pFactory);

/// Create the built-in backend selected by SCINTILLA_SURFACE_FACTORY_D2D
/// (defined on Windows = Direct2D; undefined = GDI on all platforms).
/// Caller owns the initial reference; Scintilla releases it during
/// finalisation/replacement.
SurfaceFactory *Scintilla_CreateDefaultSurfaceFactory();

/// Create the built-in GDI SurfaceFactory on Windows. Caller owns the initial
/// reference. Used by a host that paints through a plain HDC (master-style
/// Scintilla_PaintHeadless + AlphaBackup/Restore) and therefore needs GDI
/// fonts/Surface even when SCINTILLA_SURFACE_FACTORY_D2D is defined (which
/// selects D2D as the compile-time built-in backend).
#ifdef _WIN32
SurfaceFactory *Scintilla_CreateBuiltinGDIFactory();
#endif

/// Return the currently registered factory, or NULL if none.
SurfaceFactory *Scintilla_GetSurfaceFactory();

/// Allocate a Surface through the current factory.
Surface *Surface_Allocate();

/// Win32 font helpers for external factories that want Scintilla's font cache
/// to own their FontID. pLogFontW points to a LOGFONTW-sized buffer.
void Scintilla_BuildLogFont(const FontParameters &fp, void *pLogFontW);
FontID Scintilla_CreateFontFromLogFont(const void *pLogFontW, int extraFontFlag, int characterSet);
bool Scintilla_GetFontLogFont(FontID fid, void *pLogFontW);

#ifdef SCI_NAMESPACE
}
#endif

#endif
