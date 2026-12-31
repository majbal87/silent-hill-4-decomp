#pragma once
#include "resource.h"

class CSH4ConfigApp : public CWinApp {
public:
    CSH4ConfigApp();
    virtual BOOL InitInstance();
    virtual int Run();
    afx_msg void OnAppAbout();
    DECLARE_MESSAGE_MAP()
};
extern CSH4ConfigApp theApp;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
