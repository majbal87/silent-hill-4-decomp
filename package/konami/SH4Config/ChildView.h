#pragma once

/* An empty window. The project wizard makes it; the main window has one, but never shows it. */
class CChildView : public CWnd {
public:
    CChildView();
    virtual ~CChildView();
protected:
    virtual BOOL PreCreateWindow(CREATESTRUCT &cs);
    afx_msg void OnPaint();
    DECLARE_MESSAGE_MAP()
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
