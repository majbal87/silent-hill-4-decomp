#pragma once
#include "ChildView.h"
#include "PageButton1.h"
#include "PageButton2.h"
#include "PageButton3.h"
#include "DlgOP.h"

/* The main window: the three pages as a sheet with tabs, below them the buttons. */
class CMainFrame : public CFrameWnd {
    DECLARE_DYNAMIC(CMainFrame)
public:
    CMainFrame();
    virtual ~CMainFrame();
    virtual BOOL PreCreateWindow(CREATESTRUCT &cs);
    virtual BOOL OnCmdMsg(UINT id, int code, void *extra, AFX_CMDHANDLERINFO *info);

    CChildView view;                    /* d0 not used */
    CPropertySheet *sheet;              /* 120 */
    CPageButton1 page1;                       /* 124 */
    CPageButton2 page2;                       /* 1f8 */
    CPageButton3 page3;                       /* 2cc */
    CDlgOP buttons;                /* 3a0 */
protected:
    afx_msg int OnCreate(LPCREATESTRUCT create);
    afx_msg void OnDestroy();
    afx_msg void OnSetFocus(CWnd *before);
    afx_msg void OnTimer(UINT id);
    afx_msg void OnConfigOk();
    afx_msg void OnConfigCancel();
    afx_msg void OnConfigDefault();
    DECLARE_MESSAGE_MAP()
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
