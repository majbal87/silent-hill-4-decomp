/* The page "Button 3": scrap book, map, items, camera. */
#include "stdafx.h"
#include "PageButton3.h"

IMPLEMENT_DYNAMIC(CPageButton3, CPropertyPage)

// PC 0x00403530
CPageButton3::CPageButton3() : CPropertyPage(CPageButton3::IDD)
{
    memset(fields, 0, sizeof fields);
}

// PC 0x00403560
CPageButton3::~CPageButton3()
{
}

void CPageButton3::DoDataExchange(CDataExchange *exchange)
{
    CPropertyPage::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CPageButton3, CPropertyPage)
END_MESSAGE_MAP()

/* Looks up the windows of the fields, once the page is there. */
// PC 0x004035a0
void CPageButton3::findFields()
{
    int ids[16] = {
        IDC_FIELD1, IDC_FIELD2, IDC_FIELD3, IDC_FIELD4, IDC_FIELD5, IDC_FIELD6, IDC_FIELD7, IDC_FIELD8,
        IDC_FIELD9, IDC_FIELD10, IDC_FIELD11, IDC_FIELD12, IDC_FIELD13, IDC_FIELD14, IDC_FIELD15, IDC_FIELD16
    };

    for (int i = 0; i < 16; i++) {
        if (ids[i]) fields[i] = GetDlgItem(ids[i])->GetSafeHwnd();
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
