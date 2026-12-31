/* The player's keys: what stands in input.ini, what is shown in the fields, and the keyboard and game pad that are asked for a new key (Input.cpp).

   There are 27 actions. Each has two codes: one for a key (DirectInput's number, DIK_...) and one for a part of the game pad. So the codes stand in
   pairs, and an even place is a key, an odd one a pad code. A page of the window shows some of them; PAGE1_FIELDS and so on say how many. */
#pragma once

#define N_ACTIONS 27
#define N_CODES (N_ACTIONS * 2)
#define PAGE1_FIELDS 20
#define PAGE2_FIELDS 18
#define PAGE3_FIELDS 16

void inputStart(HWND window);
void inputEnd();
void inputForgetKeys();
void inputKey(int place, HWND field);
void inputPad(int place, HWND field);
void inputShow(int page, HWND *fields);
void inputLoad(HWND *page1, HWND *page2, HWND *page3);
HRESULT inputSave();
void inputDefault(int page, HWND *fields);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
