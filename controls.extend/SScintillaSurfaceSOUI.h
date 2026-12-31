#ifndef __SSCINTILLASURFACESOUI_H__
#define __SSCINTILLASURFACESOUI_H__

#include <sdef.h>

SNSBEGIN

/// Internal helper: register the SOUI IRenderTarget-backed Scintilla
/// SurfaceFactory for SC_TECHNOLOGY_HOST and explicitly initialise the
/// Scintilla platform. Business code must use SScintillaView::Init() and
/// SScintillaView::Finalise() instead.
void SScintillaSurfaceSOUI_RegisterFactory();

SNSEND

#endif // __SSCINTILLASURFACESOUI_H__
