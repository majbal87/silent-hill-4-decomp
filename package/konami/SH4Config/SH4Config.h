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
