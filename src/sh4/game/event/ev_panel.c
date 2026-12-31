/* sh4/game/event/ev_panel.c: a panel of buttons that the player presses with a cursor: the locks with numbers in the water prison and in the
   building, and the telephone in room 302. What was pressed is kept until it is as long as an answer. This file only knows where the buttons are
   and which were pressed; the level's file draws the panel, plays the sounds and has the answer. Mouse, buttons and stick move the cursor. */
#include "game_event.h"

/* buf: EvPanel.result_stack */
static __inline void result_clear(char *buf)
{
    int i;

    for (i = 0; i < 16; i++) buf[i] = -1;
}

/* button: where each button lies on the screen; its place in the list is its number. Returns 0 if there is no pnl. */
// PC 0x004ce460
int ev_panel_init(EvPanel *pnl, EvPanelButton *button, int button_num, int max_figure)
{
    int rtv = 0;
    _sfMenuObjRect rect;
    EvPanelButton *b;
    int i;

    if (pnl) {
        b = button;
        memset(pnl, 0, sizeof(EvPanel));
        sfMenuConstruct(&pnl->menu);
        sfMenuSetType(&pnl->menu, SF_MENU_CURSOR_POS);

        for (i = 0; i < button_num; i++, b++) {
            rect.x = (int)b->x;
            rect.y = (int)b->y;
            rect.w = (int)b->w;
            rect.h = (int)b->h;
            sfMenuAdd(&pnl->menu, rect);
        }
        sfMenuSetCursorXY(&pnl->menu, 256.0f, 224.0f);              /* the middle of the screen */

        pnl->max_figure = max_figure;
        pnl->number_disp_ok = 1;
        result_clear(pnl->result_stack);
        rtv = 1;
    }
    return rtv;
}

/* One frame: a button is pressed, or the player breaks off, or the cursor moves. Returns PANEL_FULL when as many buttons have been pressed as an
   answer has, PANEL_QUIT when the player breaks off, otherwise PANEL_GOES_ON. Whether the answer is right: ev_panel_check_answer. */
// PC 0x004ce540
int ev_panel_exec(EvPanel *pnl)
{
    int rtv = PANEL_GOES_ON;
    float x;
    float y;
    short id;
    unsigned int pad;
    float x_max;
    float y_max;
    float add_x;
    float add_y;
    int mouse;

    mouseFree();
    if (pnl) {
        float cursor_x;
        float cursor_y;
        add_x = 0.0f;
        add_y = 0.0f;
        pad = sfPadGet(0);
        if (mouseLeftPressed() || GamePadChkTrg(0, PC_KEY_ENTER)) {
            id = sfMenuGetId(&pnl->menu);
            if (id != -1) {                     /* the cursor is on a button */
                pnl->result_stack[pnl->cur_figure] = id;
                pnl->cur_figure++;
                if (pnl->cur_figure >= pnl->max_figure) rtv = PANEL_FULL;
            }
        } else if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
            result_clear(pnl->result_stack);
            rtv = PANEL_QUIT;
        } else {
            /* the cursor stays 16 pixels away from the edge */
            x_max = (float)sfSysEnvDrawBufferWidth() - 16.0f;
            y_max = (float)sfSysEnvDrawBufferHeight() - 16.0f;

            /* the mouse goes before the direction buttons, these before the stick; both move the cursor by up to 3 pixels in a frame */
            mouse = 0;
            if (mouseMoved()) {
                mouse = 1;
            } else if (pad & (SF_PAD_UP | SF_PAD_DOWN | SF_PAD_LEFT | SF_PAD_RIGHT)) {
                if (pad & SF_PAD_UP) add_y = -3.0f;
                else if (pad & SF_PAD_DOWN) add_y = 3.0f;
                if (pad & SF_PAD_LEFT) add_x = -3.0f;
                else if (pad & SF_PAD_RIGHT) add_x = 3.0f;
            } else {
                x = GamePadGetAnalogLX(0);
                y = GamePadGetAnalogLY(0);
                if (!sgMathIsNearZeroF(x) || !sgMathIsNearZeroF(y)) {
                    add_x = x * 3.0f;
                    add_y = y * 3.0f;
                }
            }

            /* if the mouse did not move, it is put where the cursor goes, so that it goes on from there */
            sfMenuGetCursorXY(&pnl->menu, &cursor_x, &cursor_y);
            cursor_x += add_x;
            cursor_y += add_y;
            if (mouse) {
                mouseGetPlace(&cursor_x, &cursor_y);
            } else {
                mouseSetPlace(cursor_x, cursor_y);
                mouseGetPlace(&cursor_x, &cursor_y);
            }

            if (cursor_x < 16.0f) cursor_x = 16.0f;
            if (cursor_x > x_max) cursor_x = x_max;
            if (cursor_y < 16.0f) cursor_y = 16.0f;
            if (cursor_y > y_max) cursor_y = y_max;
            sfMenuSetCursorXY(&pnl->menu, cursor_x, cursor_y);
        }
    }
    return rtv;
}

/* Writes what was pressed to dst, as many places as an answer has; -1 for what is still missing. */
// PC 0x004ce7c0
void ev_panel_get_result(EvPanel *pnl, char *dst)
{
    int i;

    if (!pnl) return;
    for (i = 0; i < pnl->max_figure; i++) {
        if (i < pnl->cur_figure) *dst = pnl->result_stack[i];
        else *dst = -1;
        dst++;
    }
}

// PC 0x004ce800
int ev_panel_get_id(EvPanel *pnl)
{
    int rtv = -1;
    if (pnl) rtv = sfMenuGetId(&pnl->menu);
    return rtv;
}

/* Returns 1 if what was pressed is ans, and also if there is no pnl. */
// PC 0x004ce820
int ev_panel_check_answer(EvPanel *pnl, char *ans)
{
    int i;

    if (pnl) {
        for (i = 0; i < pnl->max_figure; i++) {
            if (*ans++ != pnl->result_stack[i]) return 0;
        }
    }
    return 1;
}

// PC 0x004ce860
void ev_panel_set_cursor_pos(EvPanel *pnl, float x, float y)
{
    if (pnl) sfMenuSetCursorXY(&pnl->menu, x, y);
}

// PC 0x004ce880
void ev_panel_get_cursor_pos(EvPanel *pnl, float *x, float *y)
{
    if (pnl) sfMenuGetCursorXY(&pnl->menu, x, y);
}

// PC 0x004ce8a0
void ev_panel_end(EvPanel *pnl)
{
    if (pnl) sfMenuDestruct(&pnl->menu);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
