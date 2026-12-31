/* The main window of SH4Config.exe. OnCreate builds everything; from then on a timer asks ten times a second whether a key was pressed for the field that has
   the focus (OnTimer). The buttons send WM_CONFIG_... */
#include "stdafx.h"
#include "SH4Config.h"
#include "MainFrm.h"
#include "Input.h"

#define TIMER_INPUT 1

/* an entry of the message map for a message of our own */
#define ON_CONFIG(message, function) { message, 0, 0, 0, AfxSig_vw, (AFX_PMSG)(AFX_PMSGW)&ThisClass::function },

IMPLEMENT_DYNAMIC(CMainFrame, CFrameWnd)

/* BUG (original): the entries of our own messages say that the function takes a number (AfxSig_vw), but OnConfigOk, OnConfigCancel and OnConfigDefault take
   nothing. So the number is still on the stack when MFC's CWnd::OnWndMsg ends, and it gives its caller the registers edi, esi and ebx with wrong
   contents. Whether that ever does harm was not looked into. */
#define ThisClass CMainFrame
BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_SETFOCUS()
    ON_WM_TIMER()
    ON_CONFIG(WM_CONFIG_OK, OnConfigOk)
    ON_CONFIG(WM_CONFIG_CANCEL, OnConfigCancel)
    ON_CONFIG(WM_CONFIG_DEFAULT, OnConfigDefault)
END_MESSAGE_MAP()

// PC 0x00402c00
CMainFrame::CMainFrame()
{
}

// PC 0x00402c90
CMainFrame::~CMainFrame()
{
    if (sheet) {
        sheet->DestroyWindow();
        delete sheet;
    }
}

// PC 0x00402e30
int CMainFrame::OnCreate(LPCREATESTRUCT create)
{
    if (CFrameWnd::OnCreate(create) == -1) return -1;
    SetClassLong(GetSafeHwnd(), GCL_HICON, (LONG)LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_MAINFRAME)));

    sheet = new CPropertySheet("Silent Hill 4 Configuration");
    sheet->AddPage(&page1);
    sheet->AddPage(&page2);
    sheet->AddPage(&page3);
    sheet->Create(this, WS_CHILD | WS_VISIBLE, 0);
    for (int i = sheet->GetPageCount() - 1; i >= 0; i--) sheet->SetActivePage(i);      /* a page and its fields are made when it is shown first */
    page1.findFields();
    page2.findFields();
    page3.findFields();
    buttons.Create(CDlgOP::IDD, this);
    SetWindowText("SH4Config");

    /* the window gets the size of the sheet and the buttons below it */
    CRect sheet_rect, buttons_rect, rect;
    sheet->GetWindowRect(&sheet_rect);
    buttons.GetWindowRect(&buttons_rect);
    rect = sheet_rect;
    AdjustWindowRectEx(&rect, GetStyle(), !(GetStyle() & WS_CHILD) && GetMenu(), GetExStyle());
    SetWindowPos(NULL, 0, 0, rect.Width(), rect.Height() + buttons_rect.Height(), SWP_NOMOVE | SWP_NOZORDER);
    sheet->SetWindowPos(NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    sheet->ShowWindow(SW_SHOW);
    buttons.SetWindowPos(NULL, 0, sheet_rect.Height(), sheet_rect.Width(), buttons_rect.Height(), SWP_NOZORDER);
    buttons.ShowWindow(SW_SHOW);

    inputStart(GetSafeHwnd());
    inputLoad(page1.fields, page2.fields, page3.fields);
    SetTimer(TIMER_INPUT, 100, NULL);
    return 0;
}

// PC 0x00402d50
void CMainFrame::OnDestroy()
{
    inputEnd();
    CFrameWnd::OnDestroy();
}

// PC 0x00402d60
BOOL CMainFrame::PreCreateWindow(CREATESTRUCT &cs)
{
    if (!CFrameWnd::PreCreateWindow(cs)) return FALSE;
    cs.style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | FWS_ADDTOTITLE;
    cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
    cs.lpszClass = AfxRegisterWndClass(0);
    return TRUE;
}

// PC 0x00402da0
void CMainFrame::OnSetFocus(CWnd *before)
{
}

// PC 0x00402db0
BOOL CMainFrame::OnCmdMsg(UINT id, int code, void *extra, AFX_CMDHANDLERINFO *info)
{
    return CFrameWnd::OnCmdMsg(id, code, extra, info);
}

// PC 0x00402dc0
void CMainFrame::OnConfigDefault()
{
    if (sheet) {
        inputDefault(0, page1.fields);
        inputDefault(1, page2.fields);
        inputDefault(2, page3.fields);
    }
}

/* Asks for a new key for the field with the focus. While no field of a key has it, what is typed is thrown away, so that it does not count later. */
// PC 0x004030e0
void CMainFrame::OnTimer(UINT id)
{
    CWnd *focus = GetFocus();
    if (!focus) return;
    HWND field = focus->m_hWnd;
    if (!field || id != TIMER_INPUT) return;

    BOOL asked = FALSE;
    int i;
    for (i = 0; i < PAGE1_FIELDS; i++) {
        if (field == page1.fields[i]) {
            if (i % 2) {
                inputPad(i, page1.fields[i]);
            } else {
                inputKey(i, page1.fields[i]);
                asked = TRUE;
            }
            break;
        }
    }
    for (i = 0; i < PAGE2_FIELDS; i++) {
        if (field == page2.fields[i]) {
            if (i % 2) {
                inputPad(i + PAGE1_FIELDS, page2.fields[i]);
            } else {
                inputKey(i + PAGE1_FIELDS, page2.fields[i]);
                asked = TRUE;
            }
            break;
        }
    }
    for (i = 0; i < PAGE3_FIELDS; i++) {
        if (field == page3.fields[i]) {
            if (i % 2) {
                inputPad(i + PAGE1_FIELDS + PAGE2_FIELDS, page3.fields[i]);
            } else {
                inputKey(i + PAGE1_FIELDS + PAGE2_FIELDS, page3.fields[i]);
                asked = TRUE;
            }
            break;
        }
    }
    if (!asked) inputForgetKeys();
}

// PC 0x00403230
void CMainFrame::OnConfigOk()
{
    inputSave();
    PostMessage(WM_CLOSE);
}

// PC 0x00403250
void CMainFrame::OnConfigCancel()
{
    PostMessage(WM_CLOSE);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
