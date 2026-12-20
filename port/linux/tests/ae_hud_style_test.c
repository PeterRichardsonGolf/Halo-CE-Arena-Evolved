/* HUD STYLE (display.hud_style): AE unless the setting reads "classic" (port/linux/game/ae_hud_style.c), with a
fake config_string in place of the port's */
#include <stdio.h>
#include <string.h>

#include "ae_game_side.h"
#include "ae_hud_style.h"

static int failures;
#define AE_CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)
#define AE_CHECK_STR(a, b) AE_CHECK(strcmp((a), (b)) == 0)

/* the fake config: one string setting; "" as the port's config_string gives for a missing value; set_style counts a
change as the port's config_changes does */
static const char *hud_style_value = "";
static const char *custom_hud_value = "";
static const char *campaign_hud_value = "";
static unsigned long changes;

const char *config_string(const char *name)
{
	if (strcmp(name, "display.custom_hud") == 0)
		return custom_hud_value;
	if (strcmp(name, "display.campaign_hud") == 0)
		return campaign_hud_value;
	return strcmp(name, "display.hud_style") == 0 ? hud_style_value : "";
}

unsigned long config_changes(void)
{
	return changes;
}

/* (the per-player readers' count: one player here) */
unsigned long ae_config_player_changes(void);
unsigned long ae_config_player_changes(void)
{
	return changes;
}

void platform_log(char const *format, ...);
void platform_log(char const *format, ...)
{
	(void)format;
}

/* the side of the game now (ae_game_side.c reads the engine: a stub here) */
static enum ae_game_side current_side = AE_SIDE_MP;
static int current_firefight;

enum ae_game_side ae_game_side(void)
{
	return current_side;
}

int ae_game_is_campaign(void)
{
	return current_side == AE_SIDE_PVE && !current_firefight;
}

static void set_style(const char *value)
{
	hud_style_value = value;
	changes++;
}

static void test_default_is_ae(void)
{
	set_style("");
	AE_CHECK(ae_hud_style_is_ae());
	AE_CHECK_STR(ae_hud_style_name(), "ae");
	set_style("ae");
	AE_CHECK(ae_hud_style_is_ae());
}

static void test_classic(void)
{
	set_style("classic");
	AE_CHECK(!ae_hud_style_is_ae());
	AE_CHECK_STR(ae_hud_style_name(), "classic");
}

static void test_unknown_value_is_ae(void)
{
	set_style("fancy");
	AE_CHECK(ae_hud_style_is_ae());
	set_style("CLASSIC");
	AE_CHECK(ae_hud_style_is_ae());
}

/* the setting is read once a change: a value swapped behind the counter's back is not seen until the next change */
static void test_read_once_a_change(void)
{
	set_style("classic");
	AE_CHECK(!ae_hud_style_is_ae());
	hud_style_value = "ae";
	AE_CHECK(!ae_hud_style_is_ae());
	changes++;
	AE_CHECK(ae_hud_style_is_ae());
}

/* the setting is the player's choice; the game draws it only in a multiplayer game (a campaign, co-op or Firefight game draws
the game's own HUD) */
static void test_pve_game_is_classic(void)
{
	set_style("ae");
	current_side = AE_SIDE_PVE;
	AE_CHECK(!ae_hud_style_is_ae());
	AE_CHECK_STR(ae_hud_style_name(), "classic");
	current_side = AE_SIDE_NONE;
	AE_CHECK(ae_hud_style_is_ae());
	current_side = AE_SIDE_MP;
	AE_CHECK(ae_hud_style_is_ae());
	set_style("classic");
	current_side = AE_SIDE_PVE;
	AE_CHECK(!ae_hud_style_is_ae());
	current_side = AE_SIDE_MP;
}

/* HYBRID (display.custom_hud "always" with HUD STYLE AE in a multiplayer game): the strip and the list draw, every other
gate acts as CLASSIC; the truth table of style x side x custom_hud */
static void test_hybrid(void)
{
	static const char *const styles[] = { "ae", "classic" };
	static const char *const customs[] = { "off", "custom", "always" };
	static const enum ae_game_side sides[] = { AE_SIDE_MP, AE_SIDE_PVE, AE_SIDE_NONE };
	int style, custom, side;

	for (style = 0; style < 2; style++)
		for (custom = 0; custom < 3; custom++)
			for (side = 0; side < 3; side++)
			{
				int ae = style == 0, always = custom == 2, mp = sides[side] == AE_SIDE_MP, pve = sides[side] == AE_SIDE_PVE;

				set_style(styles[style]);
				custom_hud_value = customs[custom];
				changes++;
				current_side = sides[side];
				AE_CHECK(ae_hud_style_strip() == (ae && !pve));
				AE_CHECK(ae_hud_hybrid() == (ae && !pve && always && mp));
				AE_CHECK(ae_hud_style_is_ae() == (ae && !pve && !(always && mp)));
			}
	set_style("ae");
	custom_hud_value = "always";
	changes++;
	current_side = AE_SIDE_MP;
	AE_CHECK_STR(ae_hud_style_name(), "hybrid");
	custom_hud_value = "";
	changes++;
}

/* CAMPAIGN HUD (display.campaign_hud): the AE HUD draws in a campaign or co-op game only with the setting on "ae", HUD STYLE AE
and CUSTOM HUD not on HYBRID; never in Firefight; the score strip never draws there; the multiplayer look is unchanged. The
truth table of campaign_hud x style x custom_hud x (campaign, firefight, multiplayer) */
static void test_campaign_hud(void)
{
	static const char *const campaigns[] = { "game", "ae", "" };
	static const char *const styles[] = { "ae", "classic" };
	static const char *const customs[] = { "off", "always" };
	int campaign, style, custom, game;

	for (campaign = 0; campaign < 3; campaign++)
		for (style = 0; style < 2; style++)
			for (custom = 0; custom < 2; custom++)
				for (game = 0; game < 3; game++)
				{
					int on = campaign == 1, ae = style == 0, always = custom == 1;
					int is_campaign = game == 0, is_firefight = game == 1, is_mp = game == 2;

					campaign_hud_value = campaigns[campaign];
					set_style(styles[style]);
					custom_hud_value = customs[custom];
					changes++;
					current_side = is_mp ? AE_SIDE_MP : AE_SIDE_PVE;
					current_firefight = is_firefight;
					AE_CHECK(ae_hud_style_campaign_ae() == (on && ae && !always && is_campaign));
					AE_CHECK(ae_hud_style_strip() == (ae && is_mp));
					AE_CHECK(ae_hud_style_mp_look() == (ae && is_mp && !always));
					AE_CHECK(ae_hud_style_is_ae() == ((ae && is_mp && !always) || (on && ae && !always && is_campaign)));
				}
	/* the setting alone, with no game: nothing is a campaign */
	campaign_hud_value = "ae";
	set_style("ae");
	custom_hud_value = "off";
	changes++;
	current_side = AE_SIDE_NONE;
	current_firefight = 0;
	AE_CHECK(!ae_hud_style_campaign_ae());
	campaign_hud_value = "";
	custom_hud_value = "";
	changes++;
	current_side = AE_SIDE_MP;
}

int main(void)
{
	test_campaign_hud();
	test_hybrid();
	test_pve_game_is_classic();
	test_default_is_ae();
	test_classic();
	test_unknown_value_is_ae();
	test_read_once_a_change();
	printf("%s\n", failures ? "FAILED" : "ok");
	return failures != 0;
}
