/* SH4Config.exe: the window in which the player sets the keys of the game, outside of it. The result is input.ini, which the game reads through drc.dll.
   This file opens the main window (MainFrm.cpp) and has the program's message loop. The frame is what the project wizard of Visual Studio .NET writes. */
#include "stdafx.h"
#include <afxpriv.h>
#include "SH4Config.h"
#include "MainFrm.h"

BEGIN_MESSAGE_MAP(CSH4ConfigApp, CWinApp)
    ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
END_MESSAGE_MAP()

// PC 0x00403670
CSH4ConfigApp::CSH4ConfigApp()
{
}

CSH4ConfigApp theApp;

// PC 0x00403820
BOOL CSH4ConfigApp::InitInstance()
{
    InitCommonControls();
    CWinApp::InitInstance();
    if (!AfxOleInit()) {
        AfxMessageBox(IDP_OLE_INIT_FAILED);
        return FALSE;
    }
    AfxEnableControlContainer();
    SetRegistryKey(_T("Local AppWizard-Generated Applications"));

    CMainFrame *frame = new CMainFrame;
    if (!frame) return FALSE;
    m_pMainWnd = frame;
    RECT rect = { 0, 0, 320, 240 };         /* CMainFrame::OnCreate gives the window its real size */
    frame->Create(NULL, "", WS_OVERLAPPEDWINDOW, rect);
    frame->ShowWindow(SW_SHOW);
    frame->UpdateWindow();
    return TRUE;
}

/* Takes one message and handles it, except that a key going down is thrown away: the keys are read by DirectInput (Input.cpp), and Windows should not also
   act on them. Apart from WM_KEYDOWN it is MFC's own AfxInternalPumpMessage. Returns FALSE at the end of the program. */
static BOOL pumpMessage()
{
    _AFX_THREAD_STATE *state = AfxGetThreadState();

    if (!::GetMessage(&state->m_msgCur, NULL, NULL, NULL)) return FALSE;
    if (state->m_msgCur.message != WM_KEYDOWN && state->m_msgCur.message != WM_KICKIDLE && !AfxPreTranslateMessage(&state->m_msgCur)) {
        ::TranslateMessage(&state->m_msgCur);
        ::DispatchMessage(&state->m_msgCur);
    }
    return TRUE;
}

/* The program's message loop: MFC's CWinThread::Run with pumpMessage in it. */
// PC 0x004036a0
int CSH4ConfigApp::Run()
{
    _AFX_THREAD_STATE *state = AfxGetThreadState();
    BOOL idle = TRUE;
    LONG count = 0;

    for (;;) {
        while (idle && !::PeekMessage(&state->m_msgCur, NULL, NULL, NULL, PM_NOREMOVE)) {
            if (!OnIdle(count++)) idle = FALSE;
        }
        do {
            if (!pumpMessage()) return ExitInstance();
            if (IsIdleMessage(&state->m_msgCur)) {
                idle = TRUE;
                count = 0;
            }
        } while (::PeekMessage(&state->m_msgCur, NULL, NULL, NULL, PM_NOREMOVE));
    }
}

class CAboutDlg : public CDialog {
public:
    CAboutDlg();
    enum { IDD = IDD_ABOUTBOX };
protected:
    virtual void DoDataExchange(CDataExchange *exchange);
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange *exchange)
{
    CDialog::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()

/* Nothing in the program sends this command: the window has no menu. */
// PC 0x004037a0
void CSH4ConfigApp::OnAppAbout()
{
    CAboutDlg about;
    about.DoModal();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
