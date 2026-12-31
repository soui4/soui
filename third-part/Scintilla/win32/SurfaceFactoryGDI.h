// Scintilla source code edit control
/** @file SurfaceFactoryGDI.h
 ** Creation entry point of the built-in GDI SurfaceFactory backend.
 ** Declared on the GDI side so the compile-time default backend selector does
 ** not depend on GDI implementation details.
 **/
#ifndef SURFACEFACTORYGDI_H
#define SURFACEFACTORYGDI_H

#include "SurfaceFactory.h"

#ifdef SCI_NAMESPACE
namespace Scintilla {
#endif

/// Create the built-in GDI SurfaceFactory. Caller takes ownership.
SurfaceFactory *Scintilla_CreateBuiltinGDIFactory();

#ifdef SCI_NAMESPACE
}
#endif

#endif
