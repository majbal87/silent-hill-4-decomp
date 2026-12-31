/* The headers every file of this project begins with: Microsoft's small classes for COM libraries (ATL) and for windows. The library has no window; that
   atlwin.h was here shows in the order of the functions. */
#pragma once
#define STRICT
#define WINVER 0x0400
#define _WIN32_WINNT 0x0400
#define _WIN32_WINDOWS 0x0410
#define _WIN32_IE 0x0400
#define _ATL_APARTMENT_THREADED
#define _ATL_NO_AUTOMATIC_NAMESPACE
#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS
#define _ATL_ATTRIBUTES                 /* see drc.cpp, "the frame of the library" */
#include <windows.h>
#include <atlbase.h>
#include <atlcom.h>
#include <atlwin.h>
using namespace ATL;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
