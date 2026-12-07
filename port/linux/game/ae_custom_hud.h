/*
AE_CUSTOM_HUD.H

CUSTOM HUD (display.custom_hud, ae_custom_hud_rules.h): the multiplayer HUD of a map's own tags in place of Arena
Evolved's two panel groups. The unit's, weapon's and grenade's HUD draws (hud_unit.c, hud_weapon.c) ask here whether the
group yields to the map's own HUD; the answer is kept for the view, and the AE panels (ae_panels_draw) leave a yielded
group undrawn.
*/

#ifndef __AE_CUSTOM_HUD_H
#define __AE_CUSTOM_HUD_H

#include "ae_pure_types.h"
#include "ae_custom_hud_rules.h"

/* a group's two halves as the weapon HUD asks: ARMS' weapon HUD tag, and ARMS' grenade HUD tag (the group yields when
either tag does) */
enum { AE_CUSTOM_HUD_ARMS_GRENADE = 2 };

/* (hud_unit.c, hud_weapon.c) whether the map's own HUD draws in place of the group, asked with the HUD tag about to be
drawn; the view is the one the game works for now. FALSE with HUD STYLE CLASSIC, in a campaign game and with CUSTOM HUD
off */
boolean ae_custom_hud_group_shows(int group, long tag_index);
/* (hud_weapon.c) the grenade HUD tag of a unit's current grenade (NONE: none, or MCC's grenades, which have their own) */
long ae_custom_hud_grenade_tag(long unit_index);
/* (ae_panels.c) whether the view's group was given to the map's own HUD this frame */
boolean ae_custom_hud_unit_yielded(short local_player_index);
/* whether AE's score strip and timers take the colour of the map's own HUD text now (hud_get_text_color, RGB, no glow): under HYBRID,
and whenever this view's map HUD draws a group in place of AE's (CUSTOM ONLY on a map that has its own) */
boolean ae_hud_tinted(void);
boolean ae_custom_hud_arms_yielded(short local_player_index);

#endif
