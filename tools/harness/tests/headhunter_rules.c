/* The objective in the gametype list. */
#include "harness.h"
#include <wchar.h>

#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define PIN(x, a, b) ((x) < (a) ? (a) : (x) > (b) ? (b) : (x))
#define usnprintf swprintf
#define GAME_MODES_KIND_HARDCORE 0x80
typedef unsigned int pixel32;
typedef struct { short x0, y0, x1, y1; } rectangle2d;
struct game_variant
{
	long game_engine_index;
	struct { long score_to_win; boolean teams; } universal_variant;
};
struct game_variant_options { short mode, mode_variant, hardcore, time_limit; };
static struct network_game { struct game_variant variant; struct game_variant_options variant_options; } game;
struct lobby_view
{
	struct network_game *game;
	boolean mcc, voting, preview;
	short count, elapsed;
	struct { short count[2]; } pages;
};

static boolean playlist_profile_get(long index, struct game_variant *variant) { *variant = game.variant; return TRUE; }
static boolean playlist_profile_get_options(long index, struct game_variant_options *options)
{
	*options = game.variant_options;
	return TRUE;
}
#define game_variant_options_default(variant, options) ((void)0)
#define gametype_description_text(variant, text, size) FALSE
static wchar_t const *const engine_names[] = { L"", L"CTF", L"Slayer", L"Oddball", L"King", L"Race" };
#define LOBBY_BLUE 0
#define LOBBY_RED_TEAM 0
#define LOBBY_BLUE_TEAM 0
#define menu_panel_fade(color, elapsed, duration) (color)
#define menu_panel_width(text, bold, scale) 0
#include "under_test.inc"

static void check_rules(short mode, boolean teams, long target, wchar_t const *description)
{
	wchar_t text[192];

	game.variant.game_engine_index = game_engine_king;
	game.variant.universal_variant.teams = teams;
	game.variant.universal_variant.score_to_win = target;
	game.variant_options.mode = mode;
	game.variant_options.time_limit = 10;
	gametype_rules_text(0, text, NUMBEROF(text));
	CHECK(wcsstr(text, description), "gametype list: %ls", text);
}

int main(void)
{
	check_rules(_game_mode_headhunter, FALSE, 25, L"Skulls to win: 25");
	check_rules(_game_mode_headhunter, TRUE, 50, L"Skulls to win: 50");
	check_rules(_game_mode_headhunter, FALSE, 1, L"Skulls to win: 1");
	check_rules(_game_mode_headhunter, TRUE, 0, L"No skull limit");
	check_rules(_game_mode_none, FALSE, 5, L"Score to win: 5");
	return 0;
}
