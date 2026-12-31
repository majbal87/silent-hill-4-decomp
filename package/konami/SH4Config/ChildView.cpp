/* CChildView, from the project wizard of Visual Studio .NET. Nothing opens this window. */
#include "stdafx.h"
#include "ChildView.h"

// PC 0x00401000
CChildView::CChildView()
{
}

// PC 0x00401020
CChildView::~CChildView()
{
}

BEGIN_MESSAGE_MAP(CChildView, CWnd)
    ON_WM_PAINT()
END_MESSAGE_MAP()

// PC 0x00401040
BOOL CChildView::PreCreateWindow(CREATESTRUCT &cs)
{
    if (!CWnd::PreCreateWindow(cs)) return FALSE;
    cs.dwExStyle |= WS_EX_CLIENTEDGE;
    cs.style &= ~WS_BORDER;
    cs.lpszClass = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS, ::LoadCursor(NULL, IDC_ARROW), reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1), NULL);
    return TRUE;
}

// PC 0x00401090
void CChildView::OnPaint()
{
    CPaintDC dc(this);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
