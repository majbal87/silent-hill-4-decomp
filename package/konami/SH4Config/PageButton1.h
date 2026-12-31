#pragma once
#include "resource.h"

/* The first page: walking and turning, and the four directions of the menus. */
class CPageButton1 : public CPropertyPage {
    DECLARE_DYNAMIC(CPageButton1)
public:
    CPageButton1();
    virtual ~CPageButton1();
    enum { IDD = IDD_PAGE1 };

    void findFields();
    HWND fields[20];                    /* 84 in the order of the codes (Input.h) */
protected:
    virtual void DoDataExchange(CDataExchange *exchange);
    DECLARE_MESSAGE_MAP()
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
