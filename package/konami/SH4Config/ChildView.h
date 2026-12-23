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
