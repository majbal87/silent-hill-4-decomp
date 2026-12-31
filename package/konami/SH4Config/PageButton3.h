#pragma once
#include "resource.h"

/* The third page: scrap book, map, items, camera. */
class CPageButton3 : public CPropertyPage {
    DECLARE_DYNAMIC(CPageButton3)
public:
    CPageButton3();
    virtual ~CPageButton3();
    enum { IDD = IDD_PAGE3 };

    void findFields();
    HWND fields[20];                    /* 84 in the order of the codes (Input.h); the last 4 stay empty */
protected:
    virtual void DoDataExchange(CDataExchange *exchange);
    DECLARE_MESSAGE_MAP()
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
