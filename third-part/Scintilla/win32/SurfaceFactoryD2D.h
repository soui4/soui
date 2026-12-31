// Scintilla source code edit control
/** @file SurfaceFactoryD2D.h
 ** Creation entry point of the built-in Direct2D / DirectWrite SurfaceFactory
 ** backend. Declared on the D2D side so neither the platform layer nor the
 ** default backend selector owns D2D-specific interfaces or teardown.
 **/
#ifndef SURFACEFACTORYD2D_H
#define SURFACEFACTORYD2D_H

#include "SurfaceFactory.h"

#ifdef SCI_NAMESPACE
namespace Scintilla {
#endif

/// Create the built-in D2D/DirectWrite SurfaceFactory. Caller takes ownership.
SurfaceFactory *Scintilla_CreateBuiltinD2DFactory();

#ifdef SCI_NAMESPACE
}
#endif

#endif
