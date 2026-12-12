/*
AE_PVE_XP_CARD_RULES.H

What an input does to his XP card under AE's menus, as his own menus have it (menu_functions.c): A and START finish the
count, then close; BACK (B, Esc) closes. Pure, with port/linux/tests/ae_pve_xp_card_rules_test.c.
*/

#ifndef AE_PVE_XP_CARD_RULES_H
#define AE_PVE_XP_CARD_RULES_H

#include "ae_ui.h"

enum { AE_PVE_XP_CARD_NONE, AE_PVE_XP_CARD_FINISH_THEN_CLOSE, AE_PVE_XP_CARD_CLOSE };

/* an ae_action's effect on the card */
int ae_pve_xp_card_action(int action);

#endif
