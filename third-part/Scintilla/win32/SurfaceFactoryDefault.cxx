// Scintilla source code edit control
/** @file SurfaceFactoryDefault.cxx
 ** Compile-time selection of the built-in fallback SurfaceFactory backend.
 ** Platform_Initialise calls Scintilla_CreateDefaultSurfaceFactory only when
 ** no external factory has been registered, so the platform layer never names
 ** a concrete GDI or D2D factory class.
 **/
#include "SurfaceFactory.h"
#include <windows.h>
#include "SurfaceFactoryGDI.h"

#if defined(_WIN32) && defined(SCINTILLA_SURFACE_FACTORY_D2D)
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#undef WINVER
#define WINVER 0x0500

#include "SurfaceFactoryD2D.h"

#endif

#ifdef SCI_NAMESPACE
namespace Scintilla {
#endif

SurfaceFactory *Scintilla_CreateDefaultSurfaceFactory() {
	// SCINTILLA_SURFACE_FACTORY_D2D is a presence flag (defined = D2D,
	// undefined = GDI); `-DSCINTILLA_SURFACE_FACTORY_D2D=0` still defines it.
#if defined(_WIN32) && defined(SCINTILLA_SURFACE_FACTORY_D2D)
	return Scintilla_CreateBuiltinD2DFactory();
#else
	return Scintilla_CreateBuiltinGDIFactory();
#  endif
}

#ifdef SCI_NAMESPACE
}
#endif
