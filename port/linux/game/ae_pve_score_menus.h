/*
AE_PVE_SCORE_MENUS.H

What AE's menus read of the campaign score (campaign_score.c holds the numbers; ae_pve_score_menus.inc, included at its end,
answers): the score's multipliers for a set of skulls and a level's par time as the menus show them before a game. Include
after cseries.h and halo_skulls.h.
*/

#ifndef __AE_PVE_SCORE_MENUS_H
#define __AE_PVE_SCORE_MENUS_H

/* the score's multiplier of these skulls (each one's, multiplied together, or the highest as the values say) */
float ae_pve_score_skulls_multiplier(struct skull_set set);
/* a level's par time in seconds at a difficulty (0 easy to 3 legendary), by its map's last name (a10); -1 for none */
long ae_pve_score_par_seconds(char const *level_name, short difficulty);

#endif
