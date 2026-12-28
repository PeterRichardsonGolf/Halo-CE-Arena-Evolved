/*
AE_HEADHUNTER_HUD.H

Headhunter on AE's HUD: what the score strip says of it (the skulls carried, a delivery, the hills' moves), and the host's chat
lines that the HUD says instead, left out of the chat for the views where it does. The rules are ae_headhunter_rules.h's.
*/

#ifndef __AE_HEADHUNTER_HUD_H
#define __AE_HEADHUNTER_HUD_H

#include "ae_strip_model.h"

/* each frame (ae_strip_engine_debug_log): what happens to every local player, dead ones too */
void ae_headhunter_hud_step(void);
/* the strip's snapshot of a Headhunter game: other_index the other side's player in a free for all (NONE for none) */
void ae_headhunter_hud_snapshot(long me_index, long other_index, struct ae_strip_snapshot *out);
/* network_chat.c's: a notice about to be shown to the local players of hearers (a bit each). The views whose HUD says it
instead are taken out, and a delivery joins the kill feed; TRUE when no one is left to read it */
boolean ae_headhunter_notice(char const *text, short *hearers);

#endif /* __AE_HEADHUNTER_HUD_H */
