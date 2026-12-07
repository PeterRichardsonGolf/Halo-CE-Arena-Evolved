/*
AE_HUD_STYLE.H

HUD STYLE (display.hud_style, Settings > HUD's first row): "ae" draws the
score strip and Arena Evolved's look for everything AE draws on the HUD;
"classic" draws the HUD exactly as before. AE is the default for new and
upgraded installs: anything but "classic" reads as AE. The AE HUD draws in a
multiplayer game only (ae_game_side.h): in a campaign, co-op or Firefight game
the answer is always "classic". Display only, this machine's: nothing is sent.
*/

#ifndef __AE_HUD_STYLE_H
#define __AE_HUD_STYLE_H

#include "ae_pure_types.h"

/* TRUE unless display.hud_style is "classic", the game is a PVE game, or CUSTOM HUD is on HYBRID (which draws the game's own
HUD: every gate that asks this acts as CLASSIC) */
boolean ae_hud_style_is_ae(void);
/* TRUE where the AE score strip and the timers list draw: HUD STYLE AE in a multiplayer game, HYBRID included */
boolean ae_hud_style_strip(void);
/* HUD STYLE AE with CUSTOM HUD on HYBRID in a multiplayer game: the game's HUD with AE's strip and timers in its colour */
boolean ae_hud_hybrid(void);
/* a multiplayer game with the game's own HUD (HUD STYLE CLASSIC or HYBRID): Content Evolved's own medals and the game's own kill
lines show, AE's medals and kill feed do not. Logs once a game */
boolean ae_hud_classic_medals(void);
/* "ae", "hybrid" or "classic", for logs */
const char *ae_hud_style_name(void);

#endif /* __AE_HUD_STYLE_H */
