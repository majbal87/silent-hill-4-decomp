#pragma once
#include "resource.h"

class Csh4checkApp : public CWinApp {
public:
    Csh4checkApp();
    virtual BOOL InitInstance();
    DECLARE_MESSAGE_MAP()
};
extern Csh4checkApp theApp;
