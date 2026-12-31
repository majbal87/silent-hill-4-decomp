/* The page "Button 1": walking, turning, and the four directions of the menus. PageButton2.cpp and PageButton3.cpp are built alike. */
#include "stdafx.h"
#include "PageButton1.h"

IMPLEMENT_DYNAMIC(CPageButton1, CPropertyPage)

// PC 0x00403280
CPageButton1::CPageButton1() : CPropertyPage(CPageButton1::IDD)
{
    memset(fields, 0, sizeof fields);
}

// PC 0x004032b0
CPageButton1::~CPageButton1()
{
}

void CPageButton1::DoDataExchange(CDataExchange *exchange)
{
    CPropertyPage::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CPageButton1, CPropertyPage)
    ON_WM_GETDLGCODE()                  /* there is no function for it here: MFC's own is entered */
END_MESSAGE_MAP()

/* Looks up the windows of the fields, once the page is there. */
// PC 0x00403300
void CPageButton1::findFields()
{
    int ids[20] = {
        IDC_FIELD1, IDC_FIELD2, IDC_FIELD3, IDC_FIELD4, IDC_FIELD5, IDC_FIELD6, IDC_FIELD7, IDC_FIELD8,
        IDC_FIELD9, IDC_FIELD10, IDC_FIELD11, IDC_FIELD12, IDC_FIELD13, IDC_FIELD14, IDC_FIELD15, IDC_FIELD16,
        IDC_FIELD17, IDC_FIELD18, IDC_FIELD19, IDC_FIELD20
    };

    for (int i = 0; i < 20; i++) {
        if (ids[i]) fields[i] = GetDlgItem(ids[i])->GetSafeHwnd();
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
