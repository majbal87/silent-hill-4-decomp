/* The three buttons. Each only tells the main window (MainFrm.cpp) that it was pressed. */
#include "stdafx.h"
#include "DlgOP.h"

IMPLEMENT_DYNAMIC(CDlgOP, CDialog)

// PC 0x00401120
CDlgOP::CDlgOP(CWnd *parent) : CDialog(CDlgOP::IDD, parent)
{
}

// PC 0x00401140
CDlgOP::~CDlgOP()
{
}

void CDlgOP::DoDataExchange(CDataExchange *exchange)
{
    CDialog::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CDlgOP, CDialog)
    ON_BN_CLICKED(IDC_CANCEL, OnCancelClicked)
    ON_BN_CLICKED(IDC_DEFAULT, OnDefaultClicked)
    ON_BN_CLICKED(IDC_OK, OnOkClicked)
END_MESSAGE_MAP()

// PC 0x004011a0
void CDlgOP::OnCancelClicked()
{
    GetParent()->PostMessage(WM_CONFIG_CANCEL);
}

// PC 0x004011d0
void CDlgOP::OnDefaultClicked()
{
    GetParent()->PostMessage(WM_CONFIG_DEFAULT);
}

// PC 0x00401200
void CDlgOP::OnOkClicked()
{
    GetParent()->PostMessage(WM_CONFIG_OK);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
