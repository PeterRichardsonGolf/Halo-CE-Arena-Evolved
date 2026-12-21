/*
AE_PVE_XP_CARD.H

Content Evolved's post-Firefight XP / rank card (firefight_hud.c) under AE's menus. His menus take its input (A and START
finish the count, then close; B and BACK close; a click is A), and they do not run under AE's, so the card could never be
closed, and AE's drawing (composed over the whole picture at Present) covered it. Here AE's screens stay hidden while the card
is up, and the card takes the input before any AE screen does. Classic menus are not touched.
*/

#ifndef AE_PVE_XP_CARD_H
#define AE_PVE_XP_CARD_H

#include "ae_ui.h"

/* the grab hooks (ae_ui_set_grab) for the events and the pointer: nonzero while his card is up and took the input */
int ae_pve_xp_card_event(struct ae_event const *event);
int ae_pve_xp_card_pointer(struct ae_pointer const *pointer);
/* whether his card is up: AE's screens then draw nothing (AE's drawing is composed over the whole picture at Present, over
the card the game draws itself) and take no input, as with the virtual keyboard; logs when it first shows */
int ae_pve_xp_card_up(void);

/* the DEV `menu pve_xp [rankup|same]`: a made-up post-Firefight summary (Match complete 500, Sets cleared 4000) handed to his
card; rank_up starts just under a rank's end, else well inside one. Returns whether the summary promotes */
int ae_pve_xp_card_stage(int rank_up);

#endif
