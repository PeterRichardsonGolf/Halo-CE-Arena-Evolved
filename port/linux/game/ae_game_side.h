/*
AE_GAME_SIDE.H

The side of the game being played (ae_game_side_rules.h): PVE (campaign, co-op, Firefight: Content Evolved's HUD, score,
medals and records) or MP (every other gametype: Arena Evolved's HUD, medals, career XP and records). Read at draw and
tick time, never cached.
*/

#ifndef __AE_GAME_SIDE_H
#define __AE_GAME_SIDE_H

#include "ae_game_side_rules.h"

/* the side now: NONE with no game running */
enum ae_game_side ae_game_side(void);
/* the side while a level loads: the game is not yet "in progress", the rules for the rest apply */
enum ae_game_side ae_game_side_loading(void);
int ae_game_is_pve(void);
int ae_game_is_mp(void);
/* a campaign level or its co-op (split screen or network): the PVE side but not Firefight */
int ae_game_is_campaign(void);

#endif /* __AE_GAME_SIDE_H */
