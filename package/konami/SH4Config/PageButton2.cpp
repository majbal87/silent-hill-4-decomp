/* The page "Button 2": enter, action, cancel, skipping a scene, pause, fighting, looking back, running. */
#include "stdafx.h"
#include "PageButton2.h"

IMPLEMENT_DYNAMIC(CPageButton2, CPropertyPage)

// PC 0x004033f0
CPageButton2::CPageButton2() : CPropertyPage(CPageButton2::IDD)
{
    memset(fields, 0, sizeof fields);
}

// PC 0x00403420
CPageButton2::~CPageButton2()
{
}

void CPageButton2::DoDataExchange(CDataExchange *exchange)
{
    CPropertyPage::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CPageButton2, CPropertyPage)
END_MESSAGE_MAP()

/* Looks up the windows of the fields, once the page is there.

   BUG (original): the loop runs to 20, the list has 18. The last two rounds take what lies behind it on the stack for numbers of fields. The page has no such
   fields, so nothing is found, and nobody looks at the last two places (CMainFrame::OnTimer asks for 18). */
// PC 0x00403450
void CPageButton2::findFields()
{
    int ids[18] = {
        IDC_FIELD1, IDC_FIELD2, IDC_FIELD3, IDC_FIELD4, IDC_FIELD5, IDC_FIELD6, IDC_FIELD7, IDC_FIELD8,
        IDC_FIELD9, IDC_FIELD10, IDC_FIELD11, IDC_FIELD12, IDC_FIELD13, IDC_FIELD14, IDC_FIELD15, IDC_FIELD16,
        IDC_FIELD17, IDC_FIELD18
    };

    for (int i = 0; i < 20; i++) {
        if (ids[i]) fields[i] = GetDlgItem(ids[i])->GetSafeHwnd();
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
