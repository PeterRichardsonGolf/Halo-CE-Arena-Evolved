/*
AE_CUSTOM_HUD.C

CUSTOM HUD's glue (ae_custom_hud.h): the kind of each HUD tag, the decision per view, the log lines.
*/

#include <string.h>

#include "cseries/cseries.h"
#include "cseries/cseries_windows.h"
#include "game/game_globals.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_files.h"
#include "units/units.h"

#include "../src/ae_config_players.h"
#include "../src/ae_stock_hud_tags.h"
#include "ae_custom_hud.h"
#include "ae_hud_style.h"
#include "ae_weapon_pack.h"
#include "mcc_grenades.h"

const char *config_string(const char *name);
void platform_log(char const *format, ...);

enum { VIEWS = 4, KIND_SLOTS = 32, DECISION_MS = 250 };

/* a tag's kind, found once and kept (its place by tag index; the name's address tells one map's tag from another's) */
static struct { long tag_index; const char *name; int kind; int logged_mode; } kinds[KIND_SLOTS];

static struct
{
	int unit_yield, arms_yield;
	unsigned long unit_at, arms_at, weapon_at, grenade_at;
	int weapon_kind, grenade_kind, unit_kind, arms_kind;
	int logged_unit, logged_arms, logged_unit_kind, logged_arms_kind;
} views[VIEWS];

static short view_now(void)
{
	int view = ae_config_player_now();

	return (short)(view < 0 || view >= VIEWS ? 0 : view);
}

static int fresh(unsigned long at)
{
	return at && system_milliseconds() - at < DECISION_MS;
}

static const char *piece_name(int group, int grenade)
{
	return group == AE_CUSTOM_HUD_UNIT ? "unit" : grenade ? "grenade" : "weapon";
}

static int kind_of(long tag_index, short view, const char *piece, int mode)
{
	const char *name = tag_index == NONE ? NULL : tag_get_name(tag_index);
	int slot = (int)(tag_index & (KIND_SLOTS - 1));

	if (tag_index == NONE || !name)
		return AE_CUSTOM_HUD_KIND_AE_OWN;
	if (kinds[slot].tag_index != tag_index || kinds[slot].name != name)
	{
		kinds[slot].tag_index = tag_index;
		kinds[slot].name = name;
		kinds[slot].logged_mode = -1;
		kinds[slot].kind = ae_custom_hud_kind(ae_weapon_pack_tag_is_own(tag_index) ? 1 : 0,
			ae_custom_hud_listed(ae_stock_hud_tags, ae_stock_hud_tag_count, name));
	}
	if (mode != AE_CUSTOM_HUD_OFF && kinds[slot].logged_mode != mode)
	{
		int kind = kinds[slot].kind;

		kinds[slot].logged_mode = mode;
		platform_log("custom hud: player %d %s hud %s %s: %s", view + 1, piece, name, ae_custom_hud_kind_name(kind),
			ae_custom_hud_yields(mode, 1, kind, kind) ? "the map's own draws" : "AE's group draws");
	}
	return kinds[slot].kind;
}

boolean ae_custom_hud_group_shows(int group, long tag_index)
{
	short view = view_now();
	int mode = ae_custom_hud_mode(config_string("display.custom_hud"));
	int hud_ae = ae_hud_style_is_ae() ? 1 : 0;
	unsigned long now = system_milliseconds();
	int yields, kind;

	if (!hud_ae || mode == AE_CUSTOM_HUD_OFF)
	{
		if (group == AE_CUSTOM_HUD_UNIT)
			views[view].unit_at = 0;
		else
			views[view].arms_at = 0;
		return FALSE;
	}
	kind = kind_of(tag_index, view, piece_name(group, group == AE_CUSTOM_HUD_ARMS_GRENADE), mode);
	if (group == AE_CUSTOM_HUD_UNIT)
	{
		yields = ae_custom_hud_yields(mode, hud_ae, kind, kind);
		views[view].unit_yield = yields;
		views[view].unit_kind = kind;
		views[view].unit_at = now;
	}
	else
	{
		int other;

		if (group == AE_CUSTOM_HUD_ARMS_GRENADE)
		{
			views[view].grenade_kind = kind;
			views[view].grenade_at = now;
			other = fresh(views[view].weapon_at) ? views[view].weapon_kind : AE_CUSTOM_HUD_KIND_AE_OWN;
		}
		else
		{
			views[view].weapon_kind = kind;
			views[view].weapon_at = now;
			other = fresh(views[view].grenade_at) ? views[view].grenade_kind : AE_CUSTOM_HUD_KIND_AE_OWN;
		}
		yields = ae_custom_hud_yields(mode, hud_ae, kind, other);
		views[view].arms_yield = yields;
		/* (the group's kind is the pair's, not the last half's: a custom weapon HUD with the stock grenade's reads custom) */
		views[view].arms_kind = ae_custom_hud_arms_kind(kind, other);
		views[view].arms_at = now;
	}
	if ((views[view].logged_unit != views[view].unit_yield && fresh(views[view].unit_at)) ||
		(views[view].logged_arms != views[view].arms_yield && fresh(views[view].arms_at)))
	{
		views[view].logged_unit = views[view].unit_yield;
		views[view].logged_arms = views[view].arms_yield;
		platform_log("custom hud: player %d view %d unit %s arms %s -> %s", view + 1, view,
			fresh(views[view].unit_at) ? ae_custom_hud_kind_name(views[view].unit_kind) : "none",
			fresh(views[view].arms_at) ? ae_custom_hud_kind_name(views[view].arms_kind) : "none",
			views[view].unit_yield || views[view].arms_yield ? "the map's own HUD" : "AE's groups");
	}
	return (boolean)yields;
}

long ae_custom_hud_grenade_tag(long unit_index)
{
	short type;
	struct game_globals_grenade *grenade;

	if (unit_index == NONE || mcc_grenades_active())
		return NONE;
	type = unit_get_current_grenade_type(unit_index);
	if (type == NONE)
		return NONE;
	grenade = TAG_BLOCK_GET_ELEMENT(&scenario_get_game_globals()->grenades, type, struct game_globals_grenade);
	return grenade->hud_interface.index;
}

boolean ae_custom_hud_unit_yielded(short local_player_index)
{
	return (boolean)(local_player_index >= 0 && local_player_index < VIEWS && views[local_player_index].unit_yield &&
		fresh(views[local_player_index].unit_at));
}

boolean ae_custom_hud_arms_yielded(short local_player_index)
{
	return (boolean)(local_player_index >= 0 && local_player_index < VIEWS && views[local_player_index].arms_yield &&
		fresh(views[local_player_index].arms_at));
}

boolean ae_hud_tinted(void)
{
	short view = view_now();

	return (boolean)(ae_hud_hybrid() || ae_custom_hud_unit_yielded(view) || ae_custom_hud_arms_yielded(view));
}
