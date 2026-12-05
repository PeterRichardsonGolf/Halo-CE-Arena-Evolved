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

/* the AE HUD draws in a multiplayer game only: a campaign, co-op or Firefight game draws the game's own HUD whatever the
setting says. The log line is said once a game that has the setting on AE */
boolean ae_hud_style_is_ae(void)
{
	static boolean said, said_mp;
	boolean setting = setting_is_ae();
	enum ae_game_side side = ae_game_side();

	if (side != AE_SIDE_PVE)
	{
		said = FALSE;
		if (side == AE_SIDE_MP && setting && !said_mp)
		{
			said_mp = TRUE;
			platform_log("hud style: ae chosen, a multiplayer game: AE's HUD");
		}
		else if (side != AE_SIDE_MP)
			said_mp = FALSE;
		return setting;
	}
	said_mp = FALSE;
	if (setting && !said)
	{
		said = TRUE;
		platform_log("hud style: ae chosen, a PVE game: the game's HUD");
	}
	return FALSE;
}

const char *ae_hud_style_name(void)
{
	return ae_hud_style_is_ae() ? "ae" : "classic";
}
