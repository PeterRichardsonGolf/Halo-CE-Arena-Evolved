/*
AE_HUD_STYLE.C

HUD STYLE (display.hud_style): AE's restyled HUD (the score strip and the AE
look of everything Arena Evolved draws) or CLASSIC (the HUD exactly as
before). See ae_hud_style.h.
*/

#include <string.h>

#include "ae_hud_style.h"
#include "ae_game_side.h"

const char *config_string(const char *name);
unsigned long config_changes(void);
unsigned long ae_config_player_changes(void);
void platform_log(char const *format, ...);

/* (the setting is read again only when it changed: asked many times a view a frame) */
static boolean setting_is_ae(void)
{
	static unsigned long read_at = (unsigned long)-1;
	static boolean ae = TRUE;

	if (read_at != ae_config_player_changes())
	{
		const char *value = config_string("display.hud_style");

		read_at = ae_config_player_changes();
		ae = (boolean)!(value && strcmp(value, "classic") == 0);
	}
	return ae;
}

/* (display.custom_hud "always", the HYBRID value, read again only when it changed) */
static boolean setting_is_hybrid(void)
{
	static unsigned long read_at = (unsigned long)-1;
	static boolean hybrid;

	if (read_at != ae_config_player_changes())
	{
		const char *value = config_string("display.custom_hud");

		read_at = ae_config_player_changes();
		hybrid = (boolean)(value && strcmp(value, "always") == 0);
	}
	return hybrid;
}

/* (display.campaign_hud "ae", read again only when it changed) */
static boolean setting_is_campaign_ae(void)
{
	static unsigned long read_at = (unsigned long)-1;
	static boolean ae;

	if (read_at != ae_config_player_changes())
	{
		const char *value = config_string("display.campaign_hud");

		read_at = ae_config_player_changes();
		ae = (boolean)(value && strcmp(value, "ae") == 0);
	}
	return ae;
}

/* CAMPAIGN HUD AE: a campaign or co-op game (not Firefight) with CAMPAIGN HUD on AE, HUD STYLE AE and CUSTOM HUD not on
HYBRID (HYBRID draws the game's own HUD): AE's HUD draws there, without the score panel, medal popups and score strip */
boolean ae_hud_style_campaign_ae(void)
{
	return (boolean)(setting_is_campaign_ae() && setting_is_ae() && !setting_is_hybrid() && ae_game_is_campaign());
}

/* the AE score strip and timers list draw in a multiplayer game only (ae_game_side.h) with the setting on AE: a campaign,
co-op or Firefight game draws the game's own HUD whatever the setting says. The log line is said once a game that has the
setting on AE */
boolean ae_hud_style_strip(void)
{
	static boolean said_mp;
	static int said; /* (0 not yet, 1 the game's HUD, 2 the campaign's AE HUD: the line is said again when that changes) */
	boolean setting = setting_is_ae();
	enum ae_game_side side = ae_game_side();

	if (side != AE_SIDE_PVE)
	{
		said = 0;
		if (side == AE_SIDE_MP && setting && !said_mp)
		{
			said_mp = TRUE;
			if (setting_is_hybrid())
				platform_log("hud style: hybrid, a multiplayer game: the game's HUD + AE's score strip and timers");
			else
				platform_log("hud style: ae chosen, a multiplayer game: AE's HUD");
		}
		else if (side != AE_SIDE_MP)
			said_mp = FALSE;
		return setting;
	}
	said_mp = FALSE;
	if (setting)
	{
		int now = ae_hud_style_campaign_ae() ? 2 : 1;

		if (said != now)
		{
			said = now;
			if (now == 2)
				platform_log("hud style: ae chosen, a campaign game: AE's HUD, no scoring HUD");
			else
				platform_log("hud style: ae chosen, a PVE game: the game's HUD");
		}
	}
	return FALSE;
}

/* HYBRID: HUD STYLE AE with CUSTOM HUD on HYBRID, in a multiplayer game: the game's own HUD, and of AE's only the score strip
and the timers list, tinted to match it */
boolean ae_hud_hybrid(void)
{
	return (boolean)(ae_hud_style_strip() && setting_is_hybrid() && ae_game_side() == AE_SIDE_MP);
}

/* the AE HUD of a multiplayer game: HUD STYLE AE and not HYBRID (which acts as CLASSIC everywhere but the strip and the
list). What a score or medal piece asks: the campaign's AE HUD has none */
boolean ae_hud_style_mp_look(void)
{
	return (boolean)(ae_hud_style_strip() && !ae_hud_hybrid());
}

/* the whole AE HUD: HUD STYLE AE in a multiplayer game and not HYBRID, or CAMPAIGN HUD AE in a campaign or co-op game */
boolean ae_hud_style_is_ae(void)
{
	return (boolean)(ae_hud_style_mp_look() || ae_hud_style_campaign_ae());
}

/* a multiplayer game under HUD STYLE CLASSIC or HYBRID: the game's own HUD, so Content Evolved's own medals show (his scoring's
medal history, for everyone: no MCC branch) and the game's own kill lines; AE's medals and kill feed draw under HUD STYLE AE
only. Said once a game */
boolean ae_hud_classic_medals(void)
{
	static boolean said;
	boolean classic = (boolean)(ae_game_side() == AE_SIDE_MP && !ae_hud_style_is_ae());

	if (classic && !said)
	{
		said = TRUE;
		platform_log("hud style: %s, medals: content evolved, kill feed: game", ae_hud_hybrid() ? "hybrid" : "classic");
	}
	else if (!classic)
		said = FALSE;
	return classic;
}

const char *ae_hud_style_name(void)
{
	return ae_hud_style_is_ae() ? "ae" : ae_hud_hybrid() ? "hybrid" : "classic";
}
