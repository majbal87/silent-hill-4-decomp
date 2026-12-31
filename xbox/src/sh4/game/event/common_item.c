/* sh4/game/event/common_item.c: one event line for each kind of item that lies about in many places: it asks whether to take it. Nothing in the
   program uses them: an item without an event of its own gets evdrv_def_getitem (event_obj.c). The prototype has no such file; its name and the
   lines' names are ours, its place in the program is between afobj_entry.c and demo_mode.c. */
#include "game_event.h"

_EventDriver ev_cmn_get_bullet_s = EV_ITEM(0, MsgCommon_QustionGetBulletS);
_EventDriver ev_cmn_get_bullet_l = EV_ITEM(0, MsgCommon_QustionGetBulletL);
_EventDriver ev_cmn_get_silver_bullet = EV_ITEM(0, MsgCommon_QustionGetSilverBullet);
_EventDriver ev_cmn_get_red_chrism = EV_ITEM(0, MsgCommon_QustionGetRedChrism);
_EventDriver ev_cmn_get_candle = EV_ITEM(0, MsgCommon_QustionGetCandle);
_EventDriver ev_cmn_get_loads_prayer = EV_ITEM(0, MsgCommon_QustionGetLoadsPrayer);
_EventDriver ev_cmn_get_medallion = EV_ITEM(0, MsgCommon_QustionGetMedallion);
_EventDriver ev_cmn_get_health_drink = EV_ITEM(0, MsgCommon_QustionGetHealthDrink);
_EventDriver ev_cmn_get_first_aid = EV_ITEM(0, MsgCommon_QustionGetFirstAid);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
