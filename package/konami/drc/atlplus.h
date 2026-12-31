/* A stand-in for Microsoft's file of this name; atlbase.h includes it when _ATL_ATTRIBUTES is set. Microsoft's begins with a statement that only the compiler's
   helper for attributes (atlprov.dll) understands, and that helper needs parts of Windows that are not here. Only what it includes matters for drc.dll: it puts
   CString in front of the rest of atlbase.h, and with that the functions come out in the original's order. */
#pragma once
#include <atlstr.h>
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
