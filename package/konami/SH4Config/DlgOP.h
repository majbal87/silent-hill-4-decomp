#pragma once
#include "resource.h"

/* what the three buttons send to the main window */
#define WM_CONFIG_OK (WM_APP + 11)
#define WM_CONFIG_CANCEL (WM_APP + 12)
#define WM_CONFIG_DEFAULT (WM_APP + 13)

/* The strip below the pages with the buttons Default, OK and Cancel. */
class CDlgOP : public CDialog {
    DECLARE_DYNAMIC(CDlgOP)
public:
    CDlgOP(CWnd *parent = NULL);
    virtual ~CDlgOP();
    enum { IDD = IDD_BUTTONS };
protected:
    virtual void DoDataExchange(CDataExchange *exchange);
    afx_msg void OnCancelClicked();
    afx_msg void OnDefaultClicked();
    afx_msg void OnOkClicked();
    DECLARE_MESSAGE_MAP()
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
