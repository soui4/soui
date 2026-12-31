// Scintilla source code edit control
/** @file PlatWin.h
 ** Implementation of platform facilities on Windows.
 **/
// Copyright 1998-2011 by Neil Hodgson <neilh@scintilla.org>
// The License.txt file describes the conditions under which this software may be distributed.

#ifndef PLATWIN_H
#define PLATWIN_H

#ifdef SCI_NAMESPACE
namespace Scintilla {
#endif

/* Platform_Initialise / Platform_Finalise are public C API declared in Scintilla.h. */
extern "C" int Platform_IsInitialised(void);

#ifdef SCI_NAMESPACE
}
#endif

#endif
