/* sh4check.exe: shows whether the computer is good enough for the game. This file only opens its one window (sh4checkDlg.cpp).
   The frame of the program is what the project wizard of Visual Studio .NET writes. */
#include "stdafx.h"
#include "sh4check.h"
#include "sh4checkDlg.h"

BEGIN_MESSAGE_MAP(Csh4checkApp, CWinApp)
    ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

// PC 0x00401010
Csh4checkApp::Csh4checkApp()
{
}

Csh4checkApp theApp;

/* Shows the window and ends the program when it is closed. */
// PC 0x004011f0
BOOL Csh4checkApp::InitInstance()
{
    InitCommonControls();
    CWinApp::InitInstance();
    AfxEnableControlContainer();
    SetRegistryKey(_T("Local AppWizard-Generated Applications"));

    Csh4checkDlg dlg;
    m_pMainWnd = &dlg;
    dlg.DoModal();
    return FALSE;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
