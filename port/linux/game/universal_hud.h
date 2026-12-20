/* universal_hud.h

The universal weapon HUD: a Tag Injector weapon's ammunition, battery and
heat drawn as words where the base game's weapon HUD has them (the top left),
in place of its own HUD's meters, numbers and backgrounds, which a Custom
Edition map's HUD often places wrong, breaks, or stretches badly. Its own
crosshairs are still drawn. The default of a profile's weapons ("hud" setting
"universal", or unset with its HUD never moved: tag_injector_weapon_hud_setting) */

#ifndef __UNIVERSAL_HUD_H
#define __UNIVERSAL_HUD_H

#include "cseries/cseries.h"

/* what the HUD shows of a weapon (hud_weapon.c's weapon_interface_state's) */
struct universal_hud_magazine
{
	boolean reloading;
	short rounds_loaded;
	short rounds_loaded_maximum;
	short rounds_remaining;
	short rounds_remaining_maximum;
};

struct universal_hud_weapon
{
	real heat;
	real age;
	boolean overheated;
	/* whether it heats at all (a plasma weapon's, a flamethrower's), and
	whether its firing wears its battery (a plasma weapon's charge) */
	boolean heats;
	boolean has_battery;
	short magazine_count;
	struct universal_hud_magazine magazines[2];
};

struct weapon_definition;

/* whether a weapon is an energy one (no magazine of rounds: a plasma
weapon's battery): the plasma rifle's battery and heat are borrowed for it,
else the assault rifle's ammunition box and count */
boolean universal_hud_weapon_energy(
	struct weapon_definition const *weapon);

/* the stock weapon HUD whose parts the universal HUD borrows for such a
weapon, NONE when the level has not got it (the Tag Injector reads it in as
the level loads) */
long universal_hud_stock(
	boolean energy);

/* which of a stock HUD's parts are drawn for the universal HUD
(hud_weapon.c's render_weapon_hud): all of them, an energy weapon's; or a
magazine's, its box and count alone, never its bullets' row or outline */
enum
{
	_universal_hud_parts_all,
	_universal_hud_parts_box,
};
extern short universal_hud_parts;
/* where a box was drawn for a local player, in the viewport's pixels (NULL:
none): the borrowed ammunition box (this frame's: noted NULL before its HUD
is drawn) and the grenades' (the last frame's); the clip's count goes
under them, centered between them */
enum
{
	_universal_hud_box_ammo,
	_universal_hud_box_grenades,
	NUMBER_OF_UNIVERSAL_HUD_BOXES
};
void universal_hud_box_note(
	short local_player_index,
	short box,
	real_rectangle2d const *rectangle);
/* the ammunition box's top left as hud_draw_bitmap_internal drew it
(its vertices', hud_draw_last_left/top): the count's placement is checked
against it */
void universal_hud_box_drawn(
	short local_player_index,
	short left,
	short top);
/* whether a static element of a stock HUD drawn with its box alone is left
out: any not of its total ammunition's state (its state_type 0: the box, its
outline and the bullet icon, ui\hud\master rounds'), so the bullets' row,
the loaded rounds' (the assault rifle's own hud_ammo_alphas), is not */
boolean universal_hud_static_left_out(
	short state_type);

/* whether the weapon of the definition is drawn with the universal HUD */
boolean universal_hud_weapon_uses(
	long weapon_definition_index);

/* the universal HUD's words of a local player's weapon, drawn: with a stock
HUD's parts borrowed (`borrowed`), its clip's count alone under them (an
energy weapon's: nothing); else every line */
/* the clip count universal_hud_draw left for after the weapon's HUD
(hud.c's, with the score's text) */
void universal_hud_draw_pending(
	short local_player_index);

void universal_hud_draw(
	short local_player_index,
	struct universal_hud_weapon const *weapon,
	boolean borrowed);

#endif
