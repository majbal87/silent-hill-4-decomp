#pragma once
#include "resource.h"

/* The second page: enter, action, cancel, skipping a scene, pause, fighting, running. */
class CPageButton2 : public CPropertyPage {
    DECLARE_DYNAMIC(CPageButton2)
public:
    CPageButton2();
    virtual ~CPageButton2();
    enum { IDD = IDD_PAGE2 };

    void findFields();
    HWND fields[20];                    /* 84 in the order of the codes (Input.h) */
protected:
    virtual void DoDataExchange(CDataExchange *exchange);
    DECLARE_MESSAGE_MAP()
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
