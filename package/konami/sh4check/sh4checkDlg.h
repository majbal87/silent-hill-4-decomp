#pragma once
#include <afxtempl.h>
#include "resource.h"

/* The program's window: on top a tree of what was found and what is needed, below it a text about the line that is chosen. */
class Csh4checkDlg : public CDialog {
public:
    Csh4checkDlg(CWnd *parent = NULL);
    enum { IDD = IDD_SH4CHECK_DIALOG };

protected:
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT command, LPARAM lparam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnSelchangedTree(NMHDR *header, LRESULT *result);
    DECLARE_MESSAGE_MAP()

    void check();

    HICON icon;                                                 /* 70 */
    CMap<HTREEITEM, HTREEITEM, CString, CString> texts;         /* 74 the text to each line of the tree */
    CTreeCtrl tree;                                             /* 90 */
    CImageList images;                                          /* e0 */
    CEdit text;                                                 /* e8 */
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
