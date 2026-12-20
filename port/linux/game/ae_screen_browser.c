/*
AE_SCREEN_BROWSER.C

AE's SERVER BROWSER and LAN GAMES (ae_screen_browser.h; the mockup's board AEBrowser): one screen of two kinds. SERVER BROWSER lists the internet's games
(the game list, ../src/browser.h: browser_get_games, its public listings followed while the screen is open); LAN GAMES
lists the games this PC's network client hears on the LAN (ae_glue_lobby.h: ae_lobby_lan_search). The title and the
games' count top right; the filters between LT and RT (SERVER BROWSER: ALL, NOT FULL, HAS PLAYERS, NO PASSWORD); the
table (GAME, MAP, GAMETYPE, PLAYERS, PING), a game this build can't join dimmed; on the right the focused game's card:
its map, name, map . gametype . players, its state in plain words, its host, its players.

Input (anyone's): up / down move; A picks player 1's profile, then joins the focused game; Y refreshes (LAN: searches again); LB / RB step the gametype chips (ALL, SLAYER, CTF, KING, ODDBALL, CO-OP: 0.9.4, PUBLIC online games of a campaign level; LAN co-op is never listed), LT / RT page the list, RS (G on a keyboard) switches AE GAMES; EMPTY and FULL by a click, or Up from the first row onto the chips (left / right, A); the switches are kept in the profile; B back (the address and the invite: MULTIPLAYER's rows). While a
join goes on only B, which leaves it.
Joined: player 1 in, then the joiner's LOBBY (ae_screen_create_game.h); leaving it comes back here. A Halo PC map the
PC lacks: a downloadable one is joined (the download offer takes over once the host names it, browser_screen.c),
else the card says what is missing and A says it.

SERVER BROWSER opens with two folders above ALL GAMES (the pickers' folders: a chevron, a name, a count): SAVED, the
profile's servers (20 at most, oldest first, shown whether or not the server is listed now: a row not listed is dimmed with
a NOT LISTED tag and joins by the address it was saved with) and RECENT, the last servers this profile joined (5 shown, none
that SAVED holds). X (F on a keyboard) saves a game or removes a saved one (5 s of X UNDO after a remove); the chips filter
ALL GAMES only; a folder folds with left, opens with right or A (display.server_saved_folded, _recent_folded, _all_folded).
The lists are ae_server_bookmarks.h's, kept per profile (ae_glue_server_bookmarks.h). LAN GAMES has no folders.
`menu browser demo [empty|full]` (DEV MODE) opens the browser on made-up games and made-up lists that are never written.

Its log: "ae browser: open (server browser|lan games)", "filter <name>: N of M", "join '<game>'", "joined", "join
failed: <why>", "closed", "saved '<name>' (<id>)", "removed '<name>'", "undo '<name>'", "saved full", "recent add '<name>'",
"folder saved|recent|all open|closed", "saved not listed: N".
*/

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "cseries.h"
#include "cseries/cseries_windows.h"
#include "../src/ae_draw.h"
#include "ae_coop_rules.h"
#include "ae_glue_campaign.h"
#include "ae_glue_lobby.h"
#include "ae_header_lines.h"
#include "ae_hooks.h"
#include "ae_join_helper.h"
#include "ae_screen_browser.h"
#include "ae_screen_create_game.h"
#include "ae_screen_join_address.h"
#include "ae_screen_join_invite.h"
#include "ae_glue_server_bookmarks.h"
#include "ae_server_listing_rules.h"
#include "ae_screen_lobby_profile.h"
#include "ae_setup_flow.h"
#include "ae_sound.h"
#include "ae_strings.h"
#include "ae_ui.h"
#include "ae_widgets.h"
#include "game_modes.h"
#include "halo_map_families.h"
#include "halo_map_packs.h"
#include "halo_port_limits.h"
#include "halo_server_browser.h"
#include "halo_ui_map_list.h"
#ifdef HALO_GAME_BROWSER
#include "../src/ae_lan_hint.h"
#include "../src/browser.h"
#include "../src/p2p.h"
#endif

void platform_log(char const *format, ...);
int config_boolean(char const *name);
int config_write(char const *name, char const *value);
int config_text(char const *name, char *text, size_t size);

enum
{
	BROWSER_HIT = 0x7800,
	HIT_LIST = BROWSER_HIT + 1, HIT_CHIPS, HIT_PROMPTS, HIT_SWITCH_FIRST,
	/* (0.7.8: 128, was 64: the public masters' and the brokers' games filled 64 before the AE master's were read) */
	GAMES_MAXIMUM = 128,
	/* (the public listings read at most: the lobby's own table, p2p_lobby.c MAXIMUM_GAMES) */
	LISTINGS_MAXIMUM = 256,
	ROSTER_MAXIMUM = 16,
	/* (ms) the list read again this often; a lost LAN search started again after this long */
	READ_INTERVAL = 500,
	SEARCH_RETRY = 2000,
	/* (ms) with nothing heard on the LAN this long, the firewall's hint */
	LAN_HINT_AFTER = 8000,
	/* (SERVER BROWSER) the folders' rows, SAVED's and RECENT's entries (some not listed now), and the games */
	ROWS_MAXIMUM = 3 + AE_BM_SAVED_MAX + AE_BM_RECENT_SHOWN + GAMES_MAXIMUM,
	GHOSTS_MAXIMUM = AE_BM_SAVED_MAX + AE_BM_RECENT_SHOWN,
	/* (ms) a notice in the crumb; the bookmarks' last-seen values written at most this often */
	NOTICE_MS = 3000,
	BOOKMARK_WRITE_MS = 10000
};
/* the browser's three folders, top to bottom */
enum { SECTION_SAVED, SECTION_RECENT, SECTION_ALL, SECTIONS };
enum { ROW_FOLDER, ROW_GAME };
/* (0.7.5) LB / RB step the gametype chips; RS (G on a keyboard) switches AE GAMES, EMPTY and FULL a click or the chip row. Each is kept in the player's profile (display.server_*), as the game was left */
enum { FILTER_ALL, FILTER_SLAYER, FILTER_CTF, FILTER_KING, FILTER_ODDBALL, FILTER_COOP, FILTERS };
enum { SWITCH_EMPTY, SWITCH_FULL, SWITCH_AE, SWITCHES };

/* the frame's positions (fractions of 1920 x 1080 at 100 %) */
#define LIST_WIDTH 0.60f
#define PANEL_X (1250.0f / 1920.0f)
/* sizes, u */
#define GLYPH_GAP_U 16.0f
#define HEADER_ROW_U 30.0f
#define CARD_RATIO 0.42f
#define PANEL_GAP_U 16.0f
#define NAME_SCALE 1.4f
#define FOOTER_ROOM_U 40.0f
/* the table's columns after GAME's (fractions of the row's width, from its right) */
#define PING_COLUMN 0.10f
#define PLAYERS_COLUMN 0.12f
#define TYPE_COLUMN 0.20f
#define MAP_COLUMN 0.22f
/* the folders' rows: a game row is indented by the chevron's room; the chip row ends this far before the card */
#define INDENT_U 30.0f
#define CHEVRON_U 7.0f
#define CHIP_CARD_GAP_U 16.0f
#define TAG_END_GAP_U 24.0f
/* the table ends this far above the screen's bottom: 16 u above the footer band, which starts 95 u up */
#define TABLE_END_U 111.0f

static char const *const filter_names[FILTERS] = { "ALL", "SLAYER", "CTF", "KING", "ODDBALL", "CO-OP" };
/* (the engines each gametype chip keeps: type_name's order) */
static short const filter_engines[FILTERS] = { 0, 2, 1, 4, 3, -1 };
static char const *const filter_keys[FILTERS] = { "all", "slayer", "ctf", "king", "oddball", "coop" };
static char const *const switch_names[SWITCHES] = { "EMPTY", "FULL", "AE GAMES" };
static char const *const switch_keys[SWITCHES] = { "display.server_empty", "display.server_full", "display.server_ae_games" };

/* a game as the table and the card show it, from either list */
struct game
{
	char name[48], map[64], type[24], players[32], ping[16];
	char state[112];              /* the card's line: why it can't be joined, or what joining it does */
	char host[64];                /* the card's host line ("" none) */
	char roster[ROSTER_MAXIMUM][32];
	short roster_count, players_count, maximum_players;
	int blocked;                  /* A refuses it, with state as the reason */
	int locked;
	short engine;                 /* the gametype's engine (type_name's order), the chips' */
	int ae;                       /* an Arena Evolved host (AE GAMES) */
	int coop;                     /* (0.9.4) a co-op game: a campaign level, no gametype (its own CO-OP chip) */
	int cause;                    /* (0.7.5) the join helper's cause when blocked (ae_join_helper_rules.h), AE_JH_GENERIC: the state's words */
	char map_file[64];            /* the host's map name (a Workshop map's <name>@ws<item>) */
	char invite[80];              /* SERVER BROWSER's join */
	char join_word[16];           /* (0.7.7) WHO CAN JOIN NOW, the badge's word ("" not said) */
	int join_mixed;               /* (0.7.7) the playlist holds other kinds of game too */
	short bots;                   /* (0.7.7) the bots the server said it holds (below 0: not said); players_count are the people */
	char address[48];             /* (0.7.7) the AE master's address for it ("host:port"; "" none): joined straight to */
	short lan_index;              /* LAN GAMES' join */
	unsigned char lan_nonce[8];   /* LAN host identity: the discovery slot may be reused */
	char id[AE_BM_ID];            /* the bookmarks' identity of it (ae_bm_id_make; "" none: LAN, a listing with no address or invite) */
	int ghost;                    /* a saved or recent server that is not listed now: its row from the bookmark, joined by its address */
	long seen;                    /* ghost: when a listing last showed it (unix time) */
	short bookmark_players, bookmark_maximum;   /* ghost: the counts it had then */
};

/* a row of the list: a folder, or a game in one of them */
struct row
{
	char kind, section;
	short game;                   /* ROW_GAME: its place in games, -1 for a ghost */
	short ghost;                  /* ROW_GAME with game -1: its place in ghosts */
};

static struct
{
	struct ae_flow_screen flow;
	int kind, filter;
	int on[SWITCHES];             /* EMPTY and FULL games shown, only AE games shown */
	struct game games[GAMES_MAXIMUM];
	unsigned char listing_hash[GAMES_MAXIMUM][16];   /* (0.7.7) the public listing rows' key hashes */
	unsigned char listing_hash_valid[GAMES_MAXIMUM];
	short count;
	short shown[GAMES_MAXIMUM], shown_count;   /* the games the chips keep: ALL GAMES' */
	struct row rows[ROWS_MAXIMUM];
	short row_count;
	struct game ghosts[GHOSTS_MAXIMUM];
	short ghost_count, ghosts_unlisted;
	int demo;                     /* DEV MODE's made-up games and lists (never written): 0 none, 1 seeded, 2 empty, 3 full */
	struct ae_bm demo_bm;
	struct ae_bm *bm_cache;       /* the profile's lists (ae_bookmarks), asked again at each read */
	unsigned long notice_until;
	unsigned int notice_color;
	char notice[96];
	int bookmarks_dirty, bookmarks_touched;
	unsigned long bookmarks_written_at;
	struct ae_bm_entry pending_entry;   /* the game being joined, for RECENT when the join succeeds */
	int pending_entry_valid;
	struct ae_list_view list;
	short chip_focus;             /* (0.9.4) the switch chip the focus is on (Up from the first row); -1: the list */
	struct ae_chip chips[FILTERS + SWITCHES];
	char chip_labels[FILTERS][32];
	unsigned long read_at, search_at, opened_at;
	int list_status;              /* SERVER BROWSER: browser_list_status's */
	/* a join under way: its game's name and kind of join */
	int joining;
	char joining_name[48];
	short pending_lan_index;
	unsigned char pending_lan_nonce[8];
	char pending_invite[80];
	char pending_address[48];
	char focus_name[48];          /* the focused game's, kept across reads */
	char focus_key[300];          /* (0.7.8) the focused row's identity (its folder, then the game's name, invite, address, LAN nonce): kept across reads */
	char focus_section;           /* the focused row's folder (SECTION_*) */
} screen;

static struct ae_screen_class const browser_class;

static float u(float spec_units)
{
	return ae_flow_u(&screen.flow, spec_units);
}

static float cap_top(int font, float size, float center_y)
{
	return center_y - ae_draw_cap_height(font, size) * 0.5f;
}

/* ---------- the games */

short ui_widget_port_multiplayer_maps(char const *const **names, short *last_used);

/* a Workshop map's title (<name>@ws<item>: the listing's 32 characters may have cut its name): the map of the same
Workshop item on this machine, by its row's name (its Workshop title); none when this machine does not have it */
static boolean workshop_caption(char const *map, wchar_t *wide, long count)
{
	char const *const *names = NULL;
	char const *item = map ? strstr(map, "@ws") : NULL;
	short index, maps;

	short only = NONE, same_item = 0;

	if (!item || !item[3])
		return FALSE;
	maps = ui_widget_port_multiplayer_maps(&names, NULL);
	for (index = 0; names && index < maps; index++)
	{
		char const *own = names[index] ? strstr(names[index], "@ws") : NULL;

		if (!own || _stricmp(own, item))
			continue;
		/* (0.7.9: the map of that name; an item holds many (a map pack): its first one's title named every map of
		it, Digsite's 72 showed as ALBATROSS) */
		if (own - names[index] == item - map && !_strnicmp(names[index], map, (size_t)(item - map)))
		{
			only = index;
			same_item = 1;
			break;
		}
		only = same_item++ ? NONE : index;
	}
	/* (no map of that name: the item's title only when it holds one map) */
	if (only == NONE || same_item != 1)
		return FALSE;
	wide[0] = 0;
	ui_map_list_caption(names[only], wide, count);
	return (boolean)(wide[0] != 0);
}

/* a game's map as players name it: a Workshop map's title when this machine has it, a Halo PC map's name from the map
list, else the stock maps' ("BLOOD GULCH"), else its file's in capitals */
static void map_name(char const *map, char *text, size_t size)
{
	wchar_t wide[64];
	short index;

	wide[0] = 0;
	if (!workshop_caption(map, wide, NUMBEROF(wide)) &&
		(server_browser_map_family(map, wide, (short)NUMBEROF(wide)) == _map_family_xbox || !wide[0]))
	{
		/* (0.7.9) a map pack's map ("pat_beavercreek@pro"): its name from the pack's list (BETTER CREEK PRO) when this
		machine has the pack, not its file's */
		char const *at = map ? strchr(map, '@') : NULL;
		char file[64], pack[16], title[64];

		if (at && at - map < (long)sizeof(file) && strlen(at + 1) < sizeof(pack) && _stricmp(at + 1, "mcc") &&
			_stricmp(at + 1, "ce") && _strnicmp(at + 1, "ws", 2))
		{
			snprintf(file, sizeof(file), "%.*s", (int)(at - map), map);
			snprintf(pack, sizeof(pack), "%s", at + 1);
			if (map_pack_names(pack, file, 0, title, sizeof(title), NULL, 0) != _map_pack_name_file)
			{
				snprintf(text, size, "%s", title);
				for (index = 0; text[index]; index++)
					if (text[index] >= 'a' && text[index] <= 'z')
						text[index] = (char)(text[index] - 'a' + 'A');
				return;
			}
		}
		ae_scoreboard_header_map_name(map, wide, NUMBEROF(wide));
	}
	ae_lobby_utf16_to_utf8(text, (int)size, (const unsigned short *)wide, NUMBEROF(wide));
	for (index = 0; text[index]; index++)
	{
		if (text[index] >= 'a' && text[index] <= 'z')
			text[index] = (char)(text[index] - 'a' + 'A');
	}
}

static void type_name(short engine, int teams, unsigned char kind, char *text, size_t size)
{
	static char const *const engines[] = { "", "CTF", "SLAYER", "ODDBALL", "KING", "RACE", "BOMB" };
	char const *name = engine >= 0 && engine < (short)NUMBEROF(engines) ? engines[engine] : "";
	/* (an OpenCE gametype's kind, as its advertisement or listing says it: its short name, "SWAT", "HC CTF") */
	wchar_t const *kind_name = kind ? game_modes_kind_name(engine, kind, TRUE) : NULL;

	if (kind_name)
	{
		size_t index;

		for (index = 0; index + 1 < size && kind_name[index]; index++)
			text[index] = kind_name[index] >= 0x20 && kind_name[index] < 0x7F ? (char)kind_name[index] : '?';
		text[index] = 0;
		return;
	}

	/* (CTF and Bomb are team games only: no TEAM before them) */
	snprintf(text, size, "%s%s", teams && engine != 1 && engine != 6 && name[0] ? "TEAM " : "", name[0] ? name : "-");
}

/* (0.9.4) a game of a campaign level is the engine's co-op game: its map is the level's name, its type CO-OP (and the
difficulty when the listing says one: 0-3, else below 0), and it takes the CO-OP chip, whatever gametype its host chose last */
static int coop_map(char const *map)
{
	return ae_campaign_level_of_map(map) >= 0;
}

static void coop_fill(struct game *game, char const *map, short difficulty)
{
	short level = ae_campaign_level_of_map(map);

	game->coop = 1;
	game->engine = -1;
	if (level >= 0)
		ae_campaign_level_name(level, game->map, sizeof(game->map));
	ae_coop_listing_type(difficulty, game->type, sizeof(game->type));
}

/* the map's part of a game's state: missing and not downloadable blocks it; downloadable says so */
static void map_state(struct game *game, char const *map)
{
	wchar_t message[112];

	if (!server_browser_map_blocked(map, message, (short)NUMBEROF(message)))
		return;
	ae_lobby_utf16_to_utf8(game->state, sizeof(game->state), (const unsigned short *)message, NUMBEROF(message));
	if (!server_browser_map_downloadable(map))
	{
		game->blocked = 1;
		game->cause = map && strstr(map, "@ws") ? AE_JH_WORKSHOP : AE_JH_MAP;
		snprintf(game->map_file, sizeof(game->map_file), "%s", map ? map : "");
	}
}

/* a host this build does not join: why, as the game lists word it */
static int version_state(struct game *game, int join_state, unsigned int version)
{
	char const *format = halo_port_join_reason_format(join_state, version);

	if (!format)
		return 0;
	snprintf(game->state, sizeof(game->state), format, version);
	game->blocked = 1;
	game->cause = version < (unsigned int)HALO_PORT_NETWORK_VERSION ? AE_JH_HOST_OLDER : AE_JH_UPDATE_VERSION;
	return 1;
}

static void players_text(struct game *game)
{
	ae_browser_players_text(game->players, sizeof(game->players), game->players_count, game->maximum_players, game->bots);
}

/* the default state: full, or ready */
static void ready_state(struct game *game, int open)
{
	if (game->state[0])
		return;
	if (!open)
	{
		snprintf(game->state, sizeof(game->state), "Not taking players right now.");
		game->blocked = 1;
		game->cause = AE_JH_CLOSED;
	}
	else if (ae_browser_seat_flags(game->players_count, game->maximum_players, game->bots) & 1)
	{
		snprintf(game->state, sizeof(game->state), "Full.");
		game->blocked = 1;
		game->cause = AE_JH_FULL;
	}
	else
		snprintf(game->state, sizeof(game->state), game->locked ? "Ready to join. It has a password." :
			"Ready to join.");
}

#ifdef HALO_GAME_BROWSER
/* (0.7.7) the public listings (master servers: AE's, OpenCE's; the brokers): a row each, as the PC menus' browser
has them, before the game list's own games; one key hash (the invite's first half) is one row */
static int invite_hex_matches(unsigned char const *key_hash, char const *invite)
{
	int index;

	for (index = 0; index < P2P_LISTING_KEY_HASH_SIZE; index++)
	{
		unsigned int byte;

		if (!invite[2 * index] || !invite[2 * index + 1] || sscanf(invite + 2 * index, "%2x", &byte) != 1 ||
			byte != key_hash[index])
			return 0;
	}
	return 1;
}

static struct game *listing_row_for_invite(char const *invite)
{
	short index;

	for (index = 0; index < screen.count; index++)
	{
		if (screen.listing_hash_valid[index] && invite_hex_matches(screen.listing_hash[index], invite))
			return &screen.games[index];
	}
	return NULL;
}

/* whether a public listing is an Arena Evolved game (the row's ae, below) */
static int listing_is_ae(struct p2p_listing const *source)
{
	return source->ae_build || source->ae_join_now[0] || !strncmp(source->gametype, "AE ", 3);
}

static void listings_read(void)
{
	static struct p2p_listing all[LISTINGS_MAXIMUM], listings[LISTINGS_MAXIMUM];
	int read = p2p_lobby_games(all, LISTINGS_MAXIMUM), count = 0, pass, index, player;

	/* (0.7.8) Arena Evolved's games first, then the others, each in the order heard: a full list never leaves out the
	AE master's games, read after the public master's) */
	for (pass = 0; pass < 2; pass++)
	{
		for (index = 0; index < read; index++)
		{
			if (listing_is_ae(&all[index]) == (pass == 0))
				listings[count++] = all[index];
		}
	}

	memset(screen.listing_hash_valid, 0, sizeof(screen.listing_hash_valid));
	for (index = 0; index < count && screen.count < GAMES_MAXIMUM; index++)
	{
		struct p2p_listing const *source = &listings[index];
		struct game *game = &screen.games[screen.count];
		int join_state = HALO_PORT_JOIN_OK;

		if (!source->name[0])
			continue;
		memset(game, 0, sizeof(*game));
		snprintf(game->name, sizeof(game->name), "%s", source->name);
		/* (0.7.8: the tag an AE-only game's name carries for other builds' browsers) */
		ae_listing_name_untag(game->name);
		map_name(source->map, game->map, sizeof(game->map));
		type_name(source->engine_type, source->has_teams, source->kind, game->type, sizeof(game->type));
		game->players_count = source->player_count;
		game->maximum_players = source->maximum_player_count;
		game->bots = source->ae_bots_known ? source->ae_bots : -1;
		game->engine = source->engine_type;
		if (coop_map(source->map))
			coop_fill(game, source->map, ae_coop_difficulty_from_gametype(source->gametype));
		game->ae = source->ae_build || source->ae_join_now[0] ? 1 : !strncmp(source->gametype, "AE ", 3);
		snprintf(game->join_word, sizeof(game->join_word), "%s", source->ae_join_now[0] ? ae_browser_badge_word(source->ae_join_now) : "");
		game->join_mixed = source->ae_join_mixed;
		players_text(game);
		if (source->ping < 0)
			snprintf(game->ping, sizeof(game->ping), "-");
		else
			snprintf(game->ping, sizeof(game->ping), "%d", source->ping);
		game->locked = source->locked;
		snprintf(game->invite, sizeof(game->invite), "%s", source->invite);
		snprintf(game->address, sizeof(game->address), "%s", source->ae_address);
		game->lan_index = -1;
		if (source->network_version)
			join_state = halo_port_advertised_join_state(source->network_version, HALO_PORT_ADVERTISED_DISTRIBUTED_FLAG,
				(unsigned int)delta_legacy_minimum(), (unsigned int)delta_legacy_maximum());
		if (!source->invite[0])
		{
			snprintf(game->state, sizeof(game->state), "It has a password: join it with its invite.");
			game->blocked = 1;
			game->cause = AE_JH_CLOSED;
		}
		else if (source->failed)
		{
			snprintf(game->state, sizeof(game->state), "Joining it did not work this time.");
			game->blocked = 1;
			game->cause = AE_JH_CLOSED;
		}
		else if (!version_state(game, join_state, source->network_version))
			map_state(game, source->map);
		ready_state(game, source->open);
		snprintf(game->host, sizeof(game->host), "%s%s%s", source->dedicated ? "Dedicated server" : "Hosted by a player",
			source->region[0] ? " \xE2\x80\xA2 " : "", source->region);
		(void)player;
		memcpy(screen.listing_hash[screen.count], source->key_hash, P2P_LISTING_KEY_HASH_SIZE);
		screen.listing_hash_valid[screen.count] = 1;
		screen.count++;
	}
}

static void internet_read(void)
{
	static struct browser_game listed[BROWSER_MAXIMUM_GAMES];
	int count = browser_get_games(listed, BROWSER_MAXIMUM_GAMES), index, player;

	screen.list_status = browser_list_status();
	screen.count = 0;
	listings_read();
	for (index = 0; index < count && screen.count < GAMES_MAXIMUM; index++)
	{
		struct browser_game const *source = &listed[index];
		struct game *game = &screen.games[screen.count];

		/* (0.7.7) a game the public listings (the masters, the brokers) already show is that row) */
		if (listing_row_for_invite(source->invite))
			continue;
		int join_state = halo_port_advertised_join_state(source->version, HALO_PORT_ADVERTISED_DISTRIBUTED_FLAG,
			(unsigned int)delta_legacy_minimum(), (unsigned int)delta_legacy_maximum());

		memset(game, 0, sizeof(*game));
		ae_lobby_utf16_to_utf8(game->name, sizeof(game->name), source->name, BROWSER_NAME_LENGTH);
		ae_listing_name_untag(game->name);
		map_name(source->map, game->map, sizeof(game->map));
		type_name(source->engine, source->teams, source->kind, game->type, sizeof(game->type));
		game->players_count = source->players;
		game->maximum_players = source->maximum_players;
		game->engine = source->engine;
		/* (0.9.4: a co-op game is listed, as CO-OP; its difficulty 1-4 when its listing says it) */
		if (coop_map(source->map))
			coop_fill(game, source->map, (short)(source->difficulty - 1));
		game->ae = source->ae;
		players_text(game);
		if (source->ping < 0)
			snprintf(game->ping, sizeof(game->ping), "-");
		else
			snprintf(game->ping, sizeof(game->ping), "%s%d", source->ping_estimated ? "~" : "", source->ping);
		game->locked = source->locked;
		snprintf(game->invite, sizeof(game->invite), "%s", source->invite);
		snprintf(game->address, sizeof(game->address), "%s", source->ae_address);
		game->lan_index = -1;
		if (!version_state(game, join_state, source->version))
			map_state(game, source->map);
		ready_state(game, source->open);
		snprintf(game->host, sizeof(game->host), "%s%s%s%s", source->hosting == BROWSER_HOSTING_DEDICATED ?
			"Dedicated server" : "Hosted by a player", source->region[0] ? " \xE2\x80\xA2 " : "", source->region,
			source->ping >= 0 && source->ping_estimated ? " \xE2\x80\xA2 ping estimated" : "");
		for (player = 0; player < source->roster_count && player < BROWSER_LISTED_ROSTER &&
			game->roster_count < ROSTER_MAXIMUM; player++)
		{
			ae_lobby_utf16_to_utf8(game->roster[game->roster_count++], sizeof(game->roster[0]),
				source->roster[player].name, BROWSER_PLAYER_NAME_LENGTH);
		}
		screen.count++;
	}
}
#endif

static void lan_read(void)
{
	static struct ae_lan_game heard[AE_LAN_GAMES];
	short count = ae_lobby_lan_games(heard, AE_LAN_GAMES), index;

	screen.count = 0;
	for (index = 0; index < count && screen.count < GAMES_MAXIMUM; index++)
	{
		struct ae_lan_game const *source = &heard[index];
		int cooperative = coop_map(source->map);
		struct game *game;

		/* OpenCE's rule: a LAN co-op game is never listed. Invite and address
		joins do not use this list. */
		if (!ae_coop_listing_kept(cooperative, FALSE, TRUE))
			continue;
		game = &screen.games[screen.count++];

		memset(game, 0, sizeof(*game));
		snprintf(game->name, sizeof(game->name), "%s", source->name);
		map_name(source->map, game->map, sizeof(game->map));
		type_name(source->engine, source->teams, source->kind, game->type, sizeof(game->type));
		game->players_count = source->players;
		game->maximum_players = source->maximum_players;
		game->engine = source->engine;
		if (cooperative)
			coop_fill(game, source->map, -1);
		game->ae = source->ae;
		players_text(game);
		snprintf(game->ping, sizeof(game->ping), "LAN");
		game->lan_index = source->index;
		memcpy(game->lan_nonce, source->nonce, sizeof(game->lan_nonce));
		if (!version_state(game, source->join_state, source->version))
			map_state(game, source->map);
		ready_state(game, 1);
		snprintf(game->host, sizeof(game->host), "%s", source->in_progress ? "On your network \xE2\x80\xA2 playing now" :
			"On your network \xE2\x80\xA2 in its lobby");
	}
}

/* whether a game passes the switches (EMPTY, FULL, AE GAMES) */
static int switches_keep(struct game const *game)
{
	int flags = ae_browser_seat_flags(game->players_count, game->maximum_players, game->bots);

	if (!screen.on[SWITCH_EMPTY] && (flags & 2))
		return 0;
	if (!screen.on[SWITCH_FULL] && (flags & 1))
		return 0;
	if (screen.on[SWITCH_AE] && !game->ae)
		return 0;
	return 1;
}

/* whether a game is of a gametype chip */
static int filter_keeps(struct game const *game, int filter)
{
	return filter == FILTER_ALL || (filter == FILTER_COOP ? game->coop : !game->coop && game->engine == filter_engines[filter]);
}

/* a chip's count: the games the switches keep that are of it */
static short filter_count(int filter)
{
	short count = 0, index;

	for (index = 0; index < screen.count; index++)
		count += (short)(switches_keep(&screen.games[index]) && filter_keeps(&screen.games[index], filter));
	return count;
}

/* (0.7.8) a game's identity across reads: its name, invite, address and LAN nonce */
static void game_key(struct game const *game, char *key, size_t size)
{
	snprintf(key, size, "%s\x1f%s\x1f%s\x1f%02x%02x%02x%02x%02x%02x%02x%02x", game->name, game->invite, game->address,
		game->lan_nonce[0], game->lan_nonce[1], game->lan_nonce[2], game->lan_nonce[3], game->lan_nonce[4],
		game->lan_nonce[5], game->lan_nonce[6], game->lan_nonce[7]);
}

/* (0.7.8) whether one game of those read has this name */
static int name_unique(char const *name)
{
	short index, found = 0;

	for (index = 0; index < screen.count && found < 2; index++)
		found += !strcmp(screen.games[index].name, name);
	return found == 1;
}

/* ---------- SAVED and RECENT */

static int internet_kind(void)
{
	return screen.kind == AE_BROWSER_INTERNET;
}

/* the lists of this screen: the profile's, or the demo's made-up ones */
static struct ae_bm *bookmarks(void)
{
	return screen.demo ? &screen.demo_bm : screen.bm_cache ? screen.bm_cache : (screen.bm_cache = ae_bookmarks());
}

static void bookmarks_write(void)
{
	screen.bookmarks_dirty = 0;
	screen.bookmarks_touched = 0;
	screen.bookmarks_written_at = system_milliseconds();
	if (!screen.demo)
		ae_bookmarks_save();
}

/* a game as the bookmarks keep it */
static void entry_of_game(struct game const *game, struct ae_bm_entry *entry)
{
	memset(entry, 0, sizeof(*entry));
	snprintf(entry->id, sizeof(entry->id), "%s", game->id);
	snprintf(entry->name, sizeof(entry->name), "%s", game->name);
	snprintf(entry->map, sizeof(entry->map), "%s", game->map);
	snprintf(entry->type, sizeof(entry->type), "%s", game->type);
	entry->players = game->ghost ? game->bookmark_players : game->players_count;
	entry->maximum = game->ghost ? game->bookmark_maximum : game->maximum_players;
	entry->when = (long)time(NULL);
	entry->seen = game->ghost ? game->seen : entry->when;
}

/* a saved or recent server that is not listed now, as a row: its words as last seen, players and ping a dash; joined by
the address it was saved with (an invite-only server has none: it needs the list) */
static void ghost_make(struct game *game, struct ae_bm_entry const *entry)
{
	memset(game, 0, sizeof(*game));
	snprintf(game->name, sizeof(game->name), "%s", entry->name);
	snprintf(game->map, sizeof(game->map), "%s", entry->map);
	snprintf(game->type, sizeof(game->type), "%s", entry->type);
	snprintf(game->players, sizeof(game->players), "\xE2\x80\x94");
	snprintf(game->ping, sizeof(game->ping), "\xE2\x80\x94");
	snprintf(game->id, sizeof(game->id), "%s", entry->id);
	if (strncmp(entry->id, "key:", 4))
		snprintf(game->address, sizeof(game->address), "%s", entry->id);
	snprintf(game->join_word, sizeof(game->join_word), "NOT LISTED");
	game->ghost = 1;
	game->engine = -1;
	game->lan_index = -1;
	game->bots = -1;
	game->seen = entry->seen;
	game->bookmark_players = entry->players;
	game->bookmark_maximum = entry->maximum;
}

/* the game list's id of each game, and what the listing shows of a saved or recent server copied into its entry (the
"last seen" words); written now and then, and when the screen is left */
static void bookmarks_seen(void)
{
	struct ae_bm *bm = bookmarks();
	long now = (long)time(NULL);
	short index;

	for (index = 0; index < screen.count; index++)
	{
		struct game *game = &screen.games[index];
		struct ae_bm_entry entry;

		if (!screen.demo)
			ae_bm_id_make(game->address, game->invite, game->id, sizeof(game->id));
		if (!game->id[0] || game->ghost)
			continue;
		entry_of_game(game, &entry);
		entry.seen = now;
		if (ae_bm_refresh(bm, &entry))
			screen.bookmarks_dirty = 1;
		if (ae_bm_saved_find(bm, game->id) >= 0 || ae_bm_recent_find(bm, game->id) >= 0)
			screen.bookmarks_touched = 1;
	}
	if ((screen.bookmarks_dirty || screen.bookmarks_touched) &&
		system_milliseconds() - screen.bookmarks_written_at >= BOOKMARK_WRITE_MS)
		bookmarks_write();
}

/* a bookmark's game among those listed (the place in games), -1 none */
static short listed_game(char const *id)
{
	short index;

	for (index = 0; index < screen.count; index++)
	{
		if (screen.games[index].id[0] && !strcmp(screen.games[index].id, id))
			return index;
	}
	return -1;
}

static int folder_folded(int section)
{
	static char const *const keys[SECTIONS] = { "display.server_saved_folded", "display.server_recent_folded",
		"display.server_all_folded" };

	return config_boolean(keys[section]) != 0;
}

static struct game const *row_game(struct row const *row)
{
	return row->kind != ROW_GAME ? NULL : row->game >= 0 ? &screen.games[row->game] : &screen.ghosts[row->ghost];
}

static void row_add(int kind, int section, short game, short ghost)
{
	struct row *row;

	if (screen.row_count >= ROWS_MAXIMUM)
		return;
	row = &screen.rows[screen.row_count++];
	row->kind = (char)kind;
	row->section = (char)section;
	row->game = game;
	row->ghost = ghost;
}

/* a SAVED or RECENT entry's row: the listed game's, else a ghost's */
static void entry_row(int section, struct ae_bm_entry const *entry)
{
	short game = listed_game(entry->id);

	if (game >= 0)
	{
		row_add(ROW_GAME, section, game, -1);
		return;
	}
	if (screen.ghost_count >= GHOSTS_MAXIMUM)
		return;
	ghost_make(&screen.ghosts[screen.ghost_count], entry);
	row_add(ROW_GAME, section, -1, screen.ghost_count++);
	if (section == SECTION_SAVED)
		screen.ghosts_unlisted++;
}

/* the rows: SERVER BROWSER's three folders (SAVED, RECENT, ALL GAMES: the chips' games) with their games, LAN's games alone */
static void rows_build(void)
{
	short index;

	screen.row_count = 0;
	screen.ghost_count = 0;
	screen.ghosts_unlisted = 0;
	if (!internet_kind())
	{
		for (index = 0; index < screen.shown_count; index++)
			row_add(ROW_GAME, SECTION_ALL, screen.shown[index], -1);
		return;
	}
	{
		struct ae_bm *bm = bookmarks();
		short recent[AE_BM_RECENT_SHOWN], recent_count = ae_bm_recent_shown(bm, recent);

		row_add(ROW_FOLDER, SECTION_SAVED, -1, -1);
		for (index = 0; !folder_folded(SECTION_SAVED) && index < bm->saved_count; index++)
			entry_row(SECTION_SAVED, &bm->saved[index]);
		row_add(ROW_FOLDER, SECTION_RECENT, -1, -1);
		for (index = 0; !folder_folded(SECTION_RECENT) && index < recent_count; index++)
			entry_row(SECTION_RECENT, &bm->recent[recent[index]]);
		row_add(ROW_FOLDER, SECTION_ALL, -1, -1);
		for (index = 0; !folder_folded(SECTION_ALL) && index < screen.shown_count; index++)
			row_add(ROW_GAME, SECTION_ALL, screen.shown[index], -1);
	}
}

/* a folder's games' count: SAVED's entries, RECENT's shown, ALL GAMES' the chips keep */
static short folder_count(int section)
{
	short recent[AE_BM_RECENT_SHOWN];

	if (section == SECTION_SAVED)
		return bookmarks()->saved_count;
	if (section == SECTION_RECENT)
		return ae_bm_recent_shown(bookmarks(), recent);
	return screen.shown_count;
}

/* a row's identity across reads: its folder, and its game's */
static void row_key(struct row const *row, char *key, size_t size)
{
	struct game const *game = row_game(row);
	char game_text[256];

	if (!game)
	{
		snprintf(key, size, "%c", '0' + row->section);
		return;
	}
	game_key(game, game_text, sizeof(game_text));
	snprintf(key, size, "%c\x1e%s", '0' + row->section, game_text);
}

/* the games read again, filtered; the rows made again, the focus kept on the same row where it still is */
static void demo_read(void);

static void games_read(void)
{
	short index, focus = -1, named = -1;
	static short unlisted_logged = -1;

	/* (player 1's profile may have changed: its lists read) */
	if (internet_kind() && !screen.demo)
		screen.bm_cache = ae_bookmarks();
	if (screen.demo)
		demo_read();
	else
#ifdef HALO_GAME_BROWSER
	if (screen.kind == AE_BROWSER_INTERNET)
		internet_read();
	else
#endif
	if (screen.kind == AE_BROWSER_LAN)
		lan_read();
	screen.shown_count = 0;
	for (index = 0; index < screen.count; index++)
	{
		if (!switches_keep(&screen.games[index]) || !filter_keeps(&screen.games[index], screen.filter))
			continue;
		screen.shown[screen.shown_count++] = index;
	}
	if (internet_kind())
		bookmarks_seen();
	rows_build();
	for (index = 0; index < screen.row_count; index++)
	{
		char key[300];
		struct game const *game = row_game(&screen.rows[index]);

		row_key(&screen.rows[index], key, sizeof(key));
		if (screen.focus_key[0] && !strcmp(key, screen.focus_key))
			focus = index;
		/* (0.7.8: by the game's identity; by its name only when one game has it: games of the same name pulled a
		pad's focus back up to the first of them at every read) */
		else if (named < 0 && game && screen.rows[index].section == screen.focus_section && screen.focus_name[0] &&
			!strcmp(game->name, screen.focus_name))
			named = name_unique(screen.focus_name) ? index : (short)-1;
	}
	if (focus < 0)
		focus = named;
	ae_list_set_count(&screen.list.list, screen.row_count);
	if (focus >= 0 && focus != screen.list.list.focus)
		ae_list_set_focus(&screen.list.list, focus);
	if (internet_kind() && screen.ghosts_unlisted != unlisted_logged)
	{
		unlisted_logged = screen.ghosts_unlisted;
		platform_log("ae browser: saved not listed: %d", screen.ghosts_unlisted);
	}
	screen.read_at = system_milliseconds();
}

static struct row const *focused_row(void)
{
	short focus = screen.list.list.focus;

	return focus >= 0 && focus < screen.row_count ? &screen.rows[focus] : NULL;
}

/* the focused game (NULL on a folder's row) */
static struct game const *focused_game(void)
{
	struct row const *row = focused_row();

	return row ? row_game(row) : NULL;
}

static void focus_taken(void)
{
	struct row const *row = focused_row();
	struct game const *game = focused_game();

	snprintf(screen.focus_name, sizeof(screen.focus_name), "%s", game ? game->name : "");
	screen.focus_section = row ? row->section : 0;
	if (row)
		row_key(row, screen.focus_key, sizeof(screen.focus_key));
	else
		screen.focus_key[0] = 0;
}

/* the first game's row (the focus a screen opens on; a filter's change puts it on ALL GAMES' first game, else its folder's row) */
static short first_game_row(int from_section)
{
	short index;

	for (index = 0; index < screen.row_count; index++)
	{
		if (screen.rows[index].kind == ROW_GAME && screen.rows[index].section >= from_section)
			return index;
	}
	for (index = 0; index < screen.row_count; index++)
	{
		if (screen.rows[index].section >= from_section)
			return index;
	}
	return 0;
}

static void filters_saved(void)
{
	int index;

	config_write("display.server_filter", filter_keys[screen.filter]);
	for (index = 0; index < SWITCHES; index++)
		config_write(switch_keys[index], screen.on[index] ? "true" : "false");
}

static void filter_set(int filter)
{
	screen.filter = (filter + FILTERS) % FILTERS;
	screen.focus_name[0] = 0;
	screen.focus_key[0] = 0;
	games_read();
	ae_list_set_focus(&screen.list.list, first_game_row(SECTION_ALL));
	focus_taken();
	filters_saved();
	platform_log("ae browser: filter %s: %d of %d", filter_names[screen.filter], screen.shown_count, screen.count);
}

/* a switch turned over (the games read again, the focus kept on its game where it still is) */
static void switch_set(int which, int on)
{
	screen.on[which] = on != 0;
	games_read();
	filters_saved();
	platform_log("ae browser: %s %s: %d of %d", switch_names[which], screen.on[which] ? "on" : "off", screen.shown_count,
		screen.count);
}

/* the filters as the profile kept them */
static void filters_loaded(void)
{
	char text[24];
	int index;

	screen.filter = FILTER_ALL;
	if (config_text("display.server_filter", text, sizeof(text)))
	{
		for (index = 0; index < FILTERS; index++)
		{
			if (!strcmp(text, filter_keys[index]))
				screen.filter = index;
		}
	}
	for (index = 0; index < SWITCHES; index++)
		screen.on[index] = config_boolean(switch_keys[index]) != 0;
}

/* ---------- joining */

static void lan_search(void)
{
	struct ae_result result = ae_lobby_lan_search();

	screen.search_at = system_milliseconds();
	if (!result.ok)
		platform_log("ae browser: lan search failed: %s", result.reason);
}

static void join_profile_done(short player, int picked, void *context);

/* JOIN AGAIN / RETRY: the same game, the same way (player 1's profile is already picked) */
static void join_again(void *context)
{
	(void)context;
	join_profile_done(0, 1, NULL);
}

/* (0.7.5) a join that did not happen says why in the join helper's dialog (ae_join_helper.h) */
static void join_failed(const char *why)
{
	screen.joining = 0;
	platform_log("ae browser: join failed: %s", why);
	if (!ae_join_helper_failed(ae_lobby_join_failure_reason(), why, &screen.flow.density, join_again, NULL))
		ae_flow_error(&screen.flow, "Can't join", why);
	if (screen.kind == AE_BROWSER_LAN)
		lan_search();
}

static void join_started(const char *name)
{
	screen.joining = 1;
	if (name != screen.joining_name)
		snprintf(screen.joining_name, sizeof(screen.joining_name), "%s", name);
	platform_log("ae browser: join '%s'", name);
	ae_sound_request(AE_SOUND_FORWARD, 0);
}

static void join_profile_done(short player, int picked, void *context)
{
	struct ae_result result;

	(void)player;
	(void)context;
	if (!picked)
		return;
	if (screen.kind == AE_BROWSER_LAN)
		result = ae_lobby_lan_join(screen.pending_lan_index, screen.pending_lan_nonce);
	else if (ae_browser_joins_direct(screen.pending_address))
	{
		/* (an address the AE master served: JOIN BY ADDRESS's way, no brokers) */
		char host[48];
		unsigned short port = 0;

		ae_listing_address_split(screen.pending_address, host, sizeof(host), &port);
		platform_log("ae browser: joining %s directly", screen.pending_address);
		result = ae_lobby_join_host(host, port);
	}
	else
		result = ae_lobby_join_address(screen.pending_invite);
	if (!result.ok)
	{
		join_failed(result.reason);
		return;
	}
	join_started(screen.joining_name);
}

static void join_focused(void);

/* the helper's JOIN AGAIN on a game that was blocked: the list read again now (a map Steam has since downloaded), then
the focused game joined as A joins it */
static void join_focused_again(void *context)
{
	(void)context;
	games_read();
	join_focused();
}

static void join_focused(void)
{
	struct game const *game = focused_game();

	if (!game)
	{
		ae_sound_request(AE_SOUND_FAILURE, 0);
		return;
	}
	if (screen.demo)
	{
		ae_flow_error(&screen.flow, "Can't join", "These are made-up games (menu browser demo): there is nothing to join.");
		return;
	}
	if (game->ghost && !game->address[0])
	{
		ae_flow_error(&screen.flow, "Can't join", "This server was saved without an address: it can only be joined while it is listed.");
		return;
	}
	if (game->blocked)
	{
		struct ae_join_helper_request request;

		memset(&request, 0, sizeof(request));
		request.cause = game->cause;
		request.detail = game->state;
		request.map = game->map_file;
		request.item_title = game->map;
		request.density = screen.flow.density;
		/* (a Workshop map JOIN AGAIN looks for it again: the list is read again at once) */
		request.again = game->cause == AE_JH_WORKSHOP || game->cause == AE_JH_FULL || game->cause == AE_JH_CLOSED ?
			join_focused_again : NULL;
		if (!ae_join_helper_show(&request))
			ae_flow_error(&screen.flow, "Can't join", game->state);
		return;
	}
	if (screen.kind != AE_BROWSER_LAN && !config_boolean("network.online"))
	{
		ae_flow_error(&screen.flow, "Internet play is off", "Turn on internet play (network.online) to join.");
		return;
	}
	screen.pending_lan_index = game->lan_index;
	memcpy(screen.pending_lan_nonce, game->lan_nonce, sizeof(screen.pending_lan_nonce));
	snprintf(screen.pending_invite, sizeof(screen.pending_invite), "%s", game->invite);
	snprintf(screen.pending_address, sizeof(screen.pending_address), "%s", screen.kind == AE_BROWSER_LAN ? "" : game->address);
	snprintf(screen.joining_name, sizeof(screen.joining_name), "%s", game->name);
	/* (RECENT's entry, written when the join succeeds) */
	screen.pending_entry_valid = internet_kind() && game->id[0];
	if (screen.pending_entry_valid)
		entry_of_game(game, &screen.pending_entry);
	if (!ae_screen_lobby_profile_open(0, &screen.flow, join_profile_done, NULL))
	{
		ae_sound_request(AE_SOUND_FAILURE, 0);
		return;
	}
}

/* the join under way: joined, player 1 in, the joiner's LOBBY; else why not */
static void join_update(void)
{
	static struct ae_lobby_roster roster;
	struct ae_result failure;
	int state = ae_lobby_join_state(&failure);

	if (state == 0)
		return;
	if (state < 0)
	{
		join_failed(failure.reason[0] ? failure.reason : "The join was left.");
		return;
	}
	/* (this PC's client in the pregame first: its players are taken from then) */
	if (!ae_lobby_roster(&roster).ok || !roster.joined)
		return;
	screen.joining = 0;
	if (!ae_lobby_add_local_player(0).ok)
	{
		ae_lobby_leave();
		join_failed("The game is full, or no longer takes players.");
		return;
	}
	platform_log("ae browser: joined");
	if (screen.pending_entry_valid)
	{
		/* (the server joined: first in RECENT) */
		screen.pending_entry_valid = 0;
		if (ae_bm_recent_add(bookmarks(), &screen.pending_entry) == AE_BM_DONE)
		{
			platform_log("ae browser: recent add '%s'", screen.pending_entry.name);
			bookmarks_write();
		}
	}
	ae_screen_create_game_lobby_joined(screen.kind == AE_BROWSER_LAN ? "JOINED ON YOUR NETWORK" :
		"JOINED FROM THE BROWSER");
}

static void join_cancel(void)
{
	ae_lobby_leave();
	screen.joining = 0;
	platform_log("ae browser: join left");
	ae_sound_request(AE_SOUND_BACK, 0);
	if (screen.kind == AE_BROWSER_LAN)
		lan_search();
}

static void refresh(void)
{
	if (screen.kind == AE_BROWSER_LAN)
	{
		lan_search();
		screen.opened_at = system_milliseconds();
	}
#ifdef HALO_GAME_BROWSER
	else
	{
		/* (followed again: the list asked again) */
		browser_follow_listings(0);
		browser_follow_listings(1);
	}
#endif
	games_read();
	platform_log("ae browser: refresh");
	ae_sound_request(AE_SOUND_CURSOR, 0);
}

/* ---------- SAVED, RECENT: the keys */

static char const *const folder_words[SECTIONS] = { "saved", "recent", "all" };

/* a notice in the crumb for ms: ACCENT says it worked, MUTED says it did not */
static void notice_set(unsigned int color, unsigned long ms, char const *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(screen.notice, sizeof(screen.notice), format, arguments);
	va_end(arguments);
	screen.notice_color = color;
	screen.notice_until = system_milliseconds() + ms;
}

/* a name in capitals as the crumb says it, cut to fit */
static void name_upper(char const *name, char *out, size_t size)
{
	size_t index;

	for (index = 0; name[index] && index + 1 < size && index < 36; index++)
		out[index] = name[index] >= 'a' && name[index] <= 'z' ? (char)(name[index] - 32) : name[index];
	out[index] = 0;
}

/* the rows made again where a list changed; the focus stays on the row pressed */
static void bookmarks_changed(void)
{
	bookmarks_write();
	focus_taken();
	games_read();
}

/* X (F): a game saved, a saved one removed; within 5 s of a remove, that remove undone */
static void bookmark_x(void)
{
	struct ae_bm *bm = bookmarks();
	unsigned long now = system_milliseconds();
	struct game const *game = focused_game();
	struct ae_bm_entry entry;
	char upper[48];

	if (!internet_kind())
		return;
	if (ae_bm_can_undo(bm, now))
	{
		int result = ae_bm_undo(bm, now, &entry);

		if (result == AE_BM_DONE)
		{
			name_upper(entry.name, upper, sizeof(upper));
			notice_set(AE_COLOR_ACCENT, NOTICE_MS, "SAVED: %s", upper);
			platform_log("ae browser: undo '%s'", entry.name);
			ae_sound_request(AE_SOUND_FORWARD, 0);
			bookmarks_changed();
			return;
		}
		if (result == AE_BM_FULL)
		{
			notice_set(AE_COLOR_MUTED, NOTICE_MS, "SAVED IS FULL (%d): REMOVE ONE FIRST", AE_BM_SAVED_MAX);
			platform_log("ae browser: saved full");
			ae_sound_request(AE_SOUND_FAILURE, 0);
			return;
		}
	}
	if (!game)
		return;
	if (!game->id[0])
	{
		notice_set(AE_COLOR_MUTED, NOTICE_MS, "THIS GAME HAS NO ADDRESS TO SAVE");
		ae_sound_request(AE_SOUND_FAILURE, 0);
		return;
	}
	name_upper(game->name, upper, sizeof(upper));
	if (ae_bm_saved_find(bm, game->id) >= 0)
	{
		ae_bm_remove(bm, game->id, now);
		notice_set(AE_COLOR_ACCENT, AE_BM_UNDO_MS, "REMOVED: %s \xE2\x80\xA2 {X} UNDO", upper);
		platform_log("ae browser: removed '%s'", game->name);
		ae_sound_request(AE_SOUND_BACK, 0);
		bookmarks_changed();
		return;
	}
	entry_of_game(game, &entry);
	switch (ae_bm_save(bm, &entry))
	{
	case AE_BM_DONE:
		notice_set(AE_COLOR_ACCENT, NOTICE_MS, "SAVED: %s", upper);
		platform_log("ae browser: saved '%s' (%s)", entry.name, entry.id);
		ae_sound_request(AE_SOUND_FORWARD, 0);
		bookmarks_changed();
		break;
	case AE_BM_FULL:
		notice_set(AE_COLOR_MUTED, NOTICE_MS, "SAVED IS FULL (%d): REMOVE ONE FIRST", AE_BM_SAVED_MAX);
		platform_log("ae browser: saved full");
		ae_sound_request(AE_SOUND_FAILURE, 0);
		break;
	default:
		ae_sound_request(AE_SOUND_FAILURE, 0);
		break;
	}
}

/* a folder opened or folded (kept in the profile); the focus stays on its row */
static void folder_set(int section, int open)
{
	static char const *const keys[SECTIONS] = { "display.server_saved_folded", "display.server_recent_folded",
		"display.server_all_folded" };

	if (folder_folded(section) == !open)
		return;
	config_write(keys[section], open ? "false" : "true");
	platform_log("ae browser: folder %s %s", folder_words[section], open ? "open" : "closed");
	focus_taken();
	games_read();
}

/* the row of a folder (-1 none) */
static short folder_row_index(int section)
{
	short index;

	for (index = 0; index < screen.row_count; index++)
	{
		if (screen.rows[index].kind == ROW_FOLDER && screen.rows[index].section == section)
			return index;
	}
	return -1;
}

/* LT / RT from SAVED or RECENT go to the next folder's row; from ALL GAMES RT pages, and LT pages, never up past its folder's row
(then to RECENT's); 1 when the focus moved here */
static int page_jump(int forward)
{
	struct row const *row = focused_row();
	short focus = screen.list.list.focus, index;

	if (!row)
		return 0;
	if (forward)
	{
		if (row->section == SECTION_ALL)
			return 0;
		for (index = (short)(focus + 1); index < screen.row_count; index++)
		{
			if (screen.rows[index].kind == ROW_FOLDER)
			{
				ae_list_set_focus(&screen.list.list, index);
				return 1;
			}
		}
		return 1;
	}
	if (row->section == SECTION_ALL && row->kind == ROW_GAME)
		return 0;
	for (index = (short)(focus - 1); index >= 0; index--)
	{
		if (screen.rows[index].kind == ROW_FOLDER && index != focus)
		{
			ae_list_set_focus(&screen.list.list, index);
			return 1;
		}
	}
	return 1;
}

/* ---------- drawing */

struct item_context { struct ae_density const *density; float name_width; };

/* a folder's chevron: open points down, folded points right */
static void chevron(float x, float center_y, int open, unsigned int color)
{
	float c = u(CHEVRON_U), thickness = u(3.0f);

	if (open)
	{
		ae_draw_line(x - c, center_y - c * 0.5f, x, center_y + c * 0.5f, thickness, color);
		ae_draw_line(x, center_y + c * 0.5f, x + c, center_y - c * 0.5f, thickness, color);
	}
	else
	{
		ae_draw_line(x - c * 0.5f, center_y - c, x + c * 0.5f, center_y, thickness, color);
		ae_draw_line(x + c * 0.5f, center_y, x - c * 0.5f, center_y + c, thickness, color);
	}
}

/* a folder's row (the pickers' look): the chevron, the name, its count 14 u after it, and in an empty SAVED or RECENT the
hint that teaches the key */
static void folder_row(struct item_context const *list, short item, struct row const *folder, float x, float y, float width,
	unsigned int flags)
{
	static char const *const names[SECTIONS] = { "SAVED", "RECENT", "ALL GAMES" };
	struct ae_density const *d = list->density;
	struct ae_row row;
	float pad = u(d->metrics->pad), text = ae_size_text(d), center = y + ae_size_row(d) * 0.5f, pen;
	int on_bar = (flags & AE_ROW_ON_BAR) != 0;
	unsigned int title = on_bar ? AE_COLOR_SELECTION_TEXT : AE_COLOR_TITLE, muted = on_bar ? AE_COLOR_SELECTION_TEXT : AE_COLOR_MUTED;
	short count = folder_count(folder->section);
	char number[16];

	memset(&row, 0, sizeof(row));
	row.flags = flags;
	row.label = "";
	ae_widget_row(d, x, y, width, &row, HIT_LIST, item);
	chevron(x + pad + u(CHEVRON_U), center, !folder_folded(folder->section), on_bar ? AE_COLOR_SELECTION_TEXT : AE_COLOR_ACCENT);
	pen = x + pad + u(INDENT_U);
	pen += ae_draw_text_tracked(AE_FONT_ROW, text, 0.04f, pen, cap_top(AE_FONT_ROW, text, center), AE_ALIGN_LEFT, title,
		names[folder->section]);
	pen += u(14.0f);
	snprintf(number, sizeof(number), "%d", count);
	pen += ae_draw_text(AE_FONT_ROW, text * 0.9f, pen, cap_top(AE_FONT_ROW, text * 0.9f, center), AE_ALIGN_LEFT, muted, number);
	if (!count && folder->section != SECTION_ALL)
	{
		float body = ae_size_minor(d) * 0.95f;
		char hint[64];

		ae_draw_text(AE_FONT_BODY, body, pen + u(18.0f), cap_top(AE_FONT_BODY, body, center), AE_ALIGN_LEFT, muted,
			folder->section == SECTION_SAVED ? ae_help_expand("{X} on a game saves it here.", hint, sizeof(hint)) :
				"The games you join show here.");
	}
}

static void list_item(void *context, short item, float x, float y, float width, float height, unsigned int flags)
{
	struct item_context const *list = context;
	struct row const *line = &screen.rows[item];
	struct game const *game;
	struct ae_row row;
	char name[64];
	float pad = u(list->density->metrics->pad), text = ae_size_text(list->density) * 0.9f, center = y + height * 0.5f;
	float right = x + width - pad, column;
	float map_left = right - width * (PING_COLUMN + PLAYERS_COLUMN + TYPE_COLUMN + MAP_COLUMN);
	float indent = internet_kind() ? u(INDENT_U) : 0.0f, name_x = x + pad + indent, tag_left = map_left - u(TAG_END_GAP_U);
	int on_bar = (flags & AE_ROW_ON_BAR) != 0;
	unsigned int ink, label_ink;

	if (line->kind == ROW_FOLDER)
	{
		folder_row(list, item, line, x, y, width, flags);
		return;
	}
	game = row_game(line);
	/* (a saved server not listed now: its words in MUTED, the bar's dark ink on the bar) */
	ink = game->ghost ? (on_bar ? AE_COLOR_SELECTION_TEXT : AE_COLOR_MUTED) :
		game->blocked ? AE_COLOR_DISABLED_TEXT : on_bar ? AE_COLOR_SELECTION_TEXT : AE_COLOR_TEXT;
	label_ink = game->ghost ? ink : game->blocked ? (on_bar ? AE_COLOR_DISABLED_LABEL_ON_BAR : AE_COLOR_DISABLED_LABEL) :
		on_bar ? AE_COLOR_SELECTION_TEXT : AE_COLOR_TEXT;
	memset(&row, 0, sizeof(row));
	/* (0.7.9) a game with a tag (WHO CAN JOIN, NOT LISTED): the tag ends 24 u before the MAP column, its name is cut before it */
	{
		float minor = ae_size_minor(list->density) * 0.75f, name_room = map_left - u(TAG_END_GAP_U) - name_x;

		if (game->join_word[0])
			name_room = tag_left - (ae_draw_text_tracked_width(AE_FONT_BODY, minor, 0.1f, game->join_word) + u(16.0f)) -
				u(8.0f) - name_x;
		if (name_room < u(40.0f))
			name_room = u(40.0f);
		ae_fit_text(AE_FONT_ROW, ae_size_text(list->density), game->name, name_room, name, sizeof(name));
	}
	row.flags = flags | (game->blocked ? AE_ROW_DISABLED : 0);
	if (indent > 0.0f)
	{
		/* (in a folder: the row's background the full width, the name drawn at the folder's name) */
		row.label = "";
		ae_widget_row(list->density, x, y, width, &row, HIT_LIST, item);
		ae_draw_text(AE_FONT_ROW, ae_size_text(list->density), name_x, cap_top(AE_FONT_ROW, ae_size_text(list->density), center),
			AE_ALIGN_LEFT, label_ink, name);
	}
	else
	{
		row.label = name;
		ae_widget_row(list->density, x, y, width, &row, HIT_LIST, item);
	}
	/* (WHO CAN JOIN NOW: a small outlined tag at the name column's end, the words ANYONE / AE / AE+MCC; NOT LISTED: the same, muted) */
	if (game->join_word[0])
	{
		float minor = ae_size_minor(list->density) * 0.75f, tag_width = ae_draw_text_tracked_width(AE_FONT_BODY, minor, 0.1f, game->join_word) + u(16.0f);
		unsigned int tag_ink = on_bar ? AE_COLOR_SELECTION_TEXT : game->ghost ? AE_COLOR_MUTED : AE_COLOR_ACCENT;

		ae_draw_outline(tag_left - tag_width, center - u(13.0f), tag_width, u(26.0f), u(2.0f), u(1.0f), tag_ink);
		ae_draw_text_tracked(AE_FONT_BODY, minor, 0.1f, tag_left - tag_width * 0.5f, cap_top(AE_FONT_BODY, minor, center),
			AE_ALIGN_CENTER, tag_ink, game->join_word);
	}
	column = right - width * PING_COLUMN;
	ae_draw_text(AE_FONT_BODY, text, right, cap_top(AE_FONT_BODY, text, center), AE_ALIGN_RIGHT, ink, game->ping);
	ae_draw_text(AE_FONT_BODY, text, column, cap_top(AE_FONT_BODY, text, center), AE_ALIGN_RIGHT, ink, game->players);
	column -= width * PLAYERS_COLUMN;
	{
		char fitted[64];

		ae_fit_text(AE_FONT_BODY, text, game->type, width * TYPE_COLUMN - u(12.0f), fitted, sizeof(fitted));
		ae_draw_text(AE_FONT_BODY, text, column - width * TYPE_COLUMN, cap_top(AE_FONT_BODY, text, center),
			AE_ALIGN_LEFT, ink, fitted);
		column -= width * TYPE_COLUMN;
		ae_fit_text(AE_FONT_BODY, text, game->map, width * MAP_COLUMN - u(12.0f), fitted, sizeof(fitted));
		ae_draw_text(AE_FONT_BODY, text, column - width * MAP_COLUMN, cap_top(AE_FONT_BODY, text, center),
			AE_ALIGN_LEFT, ink, fitted);
	}
}

/* the columns' names over the table */
static void draw_columns(float x, float y, float width)
{
	float minor = ae_size_minor(&screen.flow.density) * 0.85f, pad = u(screen.flow.density.metrics->pad);
	float right = x + width - pad, column = right - width * PING_COLUMN;

	ae_draw_text_tracked(AE_FONT_BODY, minor, 0.12f, x + pad, y, AE_ALIGN_LEFT, AE_COLOR_MUTED, "GAME");
	ae_draw_text_tracked(AE_FONT_BODY, minor, 0.12f, right, y, AE_ALIGN_RIGHT, AE_COLOR_MUTED,
		screen.kind == AE_BROWSER_LAN ? "" : "PING");
	ae_draw_text_tracked(AE_FONT_BODY, minor, 0.12f, column, y, AE_ALIGN_RIGHT, AE_COLOR_MUTED, "PLAYERS");
	column -= width * PLAYERS_COLUMN;
	ae_draw_text_tracked(AE_FONT_BODY, minor, 0.12f, column - width * TYPE_COLUMN, y, AE_ALIGN_LEFT, AE_COLOR_MUTED,
		"GAMETYPE");
	column -= width * TYPE_COLUMN;
	ae_draw_text_tracked(AE_FONT_BODY, minor, 0.12f, column - width * MAP_COLUMN, y, AE_ALIGN_LEFT, AE_COLOR_MUTED,
		"MAP");
}

/* one step of the chip row: a chip (a gametype's or a switch), with a button mark before it or after it */
struct chip_unit
{
	struct ae_chip chip;
	int mark_before, mark_after;      /* AE_BUTTON_* / AE_MARK_*; -1 none */
	short hit;
	int group_start;                  /* the switches' first: more space before it */
};

/* the chip row (both lists): LB, the gametype chips, RB; then the switches EMPTY, FULL and RS AE GAMES (LT / RT page the list). A chip
never parts from its mark across a line end; returns the y under the row */
static float draw_filters(float y)
{
	/* (0.9.4 button canon: EMPTY and FULL have no button: a click, or Up onto this row and A; AE GAMES keeps RS / G) */
	static int const switch_marks[SWITCHES] = { -1, -1, AE_MARK_RIGHT_STICK };
	struct ae_density const *density = &screen.flow.density;
	float glyph = ae_size_glyph(density), x0 = ae_flow_left_x(&screen.flow);
	/* (the row ends a gap before the card, which starts at the top of the content on the right) */
	float room = screen.flow.frame.rect.x + screen.flow.frame.rect.width * PANEL_X - u(CHIP_CARD_GAP_U) - x0;
	float group_width = 0.0f;
	float gap = u(13.0f), mark_gap = u(GLYPH_GAP_U), group_gap = u(32.0f), x = 0.0f, line = y, height = 0.0f;
	struct chip_unit units[FILTERS + SWITCHES];
	int count = 0, index;

	for (index = 0; index < FILTERS; index++)
	{
		struct chip_unit *unit = &units[count++];

		snprintf(screen.chip_labels[index], sizeof(screen.chip_labels[index]), "%s", filter_names[index]);
		unit->chip.label = screen.chip_labels[index];
		unit->chip.count = filter_count(index);
		unit->chip.flags = index == screen.filter ? AE_CHIP_ON : 0;
		unit->mark_before = index == 0 ? AE_BUTTON_LEFT_SHOULDER : -1;
		unit->mark_after = index == FILTERS - 1 ? AE_BUTTON_RIGHT_SHOULDER : -1;
		unit->hit = (short)(HIT_SWITCH_FIRST + index);
		unit->group_start = 0;
	}
	for (index = 0; index < SWITCHES; index++)
	{
		struct chip_unit *unit = &units[count++];

		unit->chip.label = switch_names[index];
		unit->chip.count = -1;
		unit->chip.flags = AE_CHIP_CHECK | (screen.on[index] ? AE_CHIP_ON : 0) |
			(index == screen.chip_focus ? AE_CHIP_FOCUSED : 0);
		unit->mark_before = switch_marks[index];
		unit->mark_after = -1;
		unit->hit = (short)(HIT_SWITCH_FIRST + FILTERS + index);
		unit->group_start = index == 0;
	}
	/* (the switches' width as a whole: when they do not fit after the gametype chips they go to the next line together) */
	for (index = FILTERS; index < count; index++)
	{
		struct chip_unit const *unit = &units[index];
		struct ae_rect rect;
		float before = unit->mark_before >= 0 ?
			ae_widget_button_mark(density, unit->mark_before, 0.0f, 0.0f, glyph, 0, 0) + mark_gap : 0.0f;

		ae_chips_layout(density, 100000.0f, &unit->chip, 1, &rect);
		group_width += before + rect.width + gap;
	}
	group_width -= gap;
	for (index = 0; index < count; index++)
	{
		struct chip_unit const *unit = &units[index];
		struct ae_rect rect;
		float before = unit->mark_before >= 0 ?
			ae_widget_button_mark(density, unit->mark_before, 0.0f, 0.0f, glyph, 0, 0) + mark_gap : 0.0f;
		float after = unit->mark_after >= 0 ?
			ae_widget_button_mark(density, unit->mark_after, 0.0f, 0.0f, glyph, 0, 0) + mark_gap : 0.0f;
		float width;

		ae_chips_layout(density, 100000.0f, &unit->chip, 1, &rect);
		width = before + rect.width + after;
		if (!index)
			height = rect.height;
		if (x > 0.0f && (unit->group_start ? x + group_gap - gap + group_width > room : x + width > room))
		{
			x = 0.0f;
			line += height + gap;
		}
		else if (unit->group_start)
			x += group_gap - gap;
		if (unit->mark_before >= 0)
			ae_widget_button_mark(density, unit->mark_before, x0 + x, line + height * 0.5f, glyph, 0, 1);
		ae_widget_chips(density, x0 + x + before, line, rect.width + 1.0f, &unit->chip, 1, unit->hit);
		if (unit->mark_after >= 0)
			ae_widget_button_mark(density, unit->mark_after, x0 + x + before + rect.width + mark_gap,
				line + height * 0.5f, glyph, 0, 1);
		x += width + gap;
	}
	return line + height + u(18.0f);
}

/* the empty list's words */
static char const *empty_text(void)
{
	if (screen.kind == AE_BROWSER_LAN)
	{
		/* (this computer's firewall, read once a search (ae_lan_hint.h: ufw or firewalld on Linux): a guest's
		firewall drops the hosts' answers to the search, UDP 5151, and hides every game) */
		static unsigned long looked_for;
		static int firewall;
		static char what[32], words[200];

		if (system_milliseconds() - screen.opened_at >= LAN_HINT_AFTER)
		{
			if (looked_for != screen.opened_at)
			{
				looked_for = screen.opened_at;
				firewall = ae_lan_firewall(what, sizeof(what));
			}
			if (firewall)
			{
				snprintf(words, sizeof(words), "Nothing found yet. This computer's firewall (%s) may be hiding games: "
					"let UDP 5150-5151 and 5160 in (README > Playing over LAN).", what);
				return words;
			}
			return "Nothing found on your network yet. A host's firewall may need to let Arena Evolved through.";
		}
		return "Searching your network... Games hosted on it show here.";
	}
	if (screen.count && !screen.shown_count)
		return "No games match the chips. {LB} / {RB} pick a gametype; click EMPTY, FULL or AE GAMES (or press {RS}) to show more.";
	if (!config_boolean("network.online"))
		return "Internet play is off (network.online): turn it on to find and join the internet's games.";
#ifdef HALO_GAME_BROWSER
	if (screen.list_status == BROWSER_LIST_WAITING)
		return "Asking the game list...";
	if (screen.list_status == BROWSER_LIST_FAILED)
		return "The game list did not answer. {Y} asks again.";
	if (screen.list_status == BROWSER_LIST_NONE)
		return "No game list is set (network.browser_url).";
#endif
	return "No games listed right now. Host one from CREATE GAME, or join a friend's with an invite (MULTIPLAYER).";
}

static void draw_empty(float x, float y, float width)
{
	char lines[3][160];
	float body = ae_size_minor(&screen.flow.density) * 1.1f, line = u(30.0f);
	char expanded[240];
	int count = ae_wrap_text(AE_FONT_BODY, body, ae_help_expand(empty_text(), expanded, sizeof(expanded)), width - u(40.0f), lines, 3),
		index;

	for (index = 0; index < count; index++)
		ae_draw_text(AE_FONT_BODY, body, x + u(20.0f), y + u(24.0f) + line * (float)index, AE_ALIGN_LEFT,
			AE_COLOR_MUTED, lines[index]);
	/* (a host's address known: its own screen) */
	if (screen.kind == AE_BROWSER_LAN)
		ae_draw_text(AE_FONT_BODY, body, x + u(20.0f), y + u(24.0f) + line * (float)count, AE_ALIGN_LEFT, AE_COLOR_MUTED,
			ae_help_expand("Know the host's address? JOIN BY ADDRESS in MULTIPLAYER joins it.", expanded, sizeof(expanded)));
}

static void draw_card(float x, float y, float width, float bottom)
{
	struct game const *game = focused_game();
	float text = ae_size_text(&screen.flow.density), minor = ae_size_minor(&screen.flow.density);
	float card_height = width * CARD_RATIO, line = u(28.0f), name_width;
	char lines[4][160], facts[128];
	int count, index;
	short saved = -1, recent = -1;

	if (screen.joining)
	{
		char joining[96], leave[64];

		snprintf(joining, sizeof(joining), "JOINING %s...", screen.joining_name);
		ae_draw_text(AE_FONT_ROW, text, x, y, AE_ALIGN_LEFT, AE_COLOR_ACCENT, joining);
		ae_draw_text(AE_FONT_BODY, minor, x, y + u(44.0f), AE_ALIGN_LEFT, AE_COLOR_MUTED,
			ae_help_expand("{B} leaves the join.", leave, sizeof(leave)));
		return;
	}
	if (!game)
		return;
	/* (the map's card: its name where a picture will be) */
	ae_draw_rect(x, y, width, card_height, u(2.0f), AE_COLOR_WELL);
	ae_draw_outline(x, y, width, card_height, u(2.0f), u(1.0f), AE_COLOR_RULE);
	ae_draw_text_tracked(AE_FONT_ROW, text * 1.2f, 0.06f, x + width * 0.5f, cap_top(AE_FONT_ROW, text * 1.2f,
		y + card_height * 0.5f), AE_ALIGN_CENTER, AE_COLOR_MUTED, game->map);
	y += card_height + u(PANEL_GAP_U);
	/* (a saved server: a SAVED tag after the name, the name cut to leave it room) */
	if (internet_kind() && game->id[0])
	{
		saved = ae_bm_saved_find(bookmarks(), game->id);
		recent = saved < 0 ? ae_bm_recent_find(bookmarks(), game->id) : (short)-1;
	}
	{
		float tag_size = minor * 0.85f, tag_width = ae_draw_text_tracked_width(AE_FONT_BODY, tag_size, 0.1f, "SAVED") + u(16.0f);
		float name_size = text * NAME_SCALE, cap = ae_draw_cap_height(AE_FONT_ROW, name_size), center = y + cap * 0.5f;
		char fitted[64];

		ae_fit_text(AE_FONT_ROW, name_size, game->name, saved >= 0 ? width - tag_width - u(16.0f) : width, fitted, sizeof(fitted));
		name_width = ae_draw_text(AE_FONT_ROW, name_size, x, y, AE_ALIGN_LEFT, AE_COLOR_TITLE, fitted);
		if (saved >= 0)
		{
			ae_draw_outline(x + name_width + u(16.0f), center - u(14.0f), tag_width, u(28.0f), u(2.0f), u(1.0f), AE_COLOR_ACCENT);
			ae_draw_text_tracked(AE_FONT_BODY, tag_size, 0.1f, x + name_width + u(16.0f) + tag_width * 0.5f,
				cap_top(AE_FONT_BODY, tag_size, center), AE_ALIGN_CENTER, AE_COLOR_ACCENT, "SAVED");
		}
		y += cap + u(PANEL_GAP_U);
	}
	if (game->ghost)
	{
		/* (a server not listed now: what was last seen of it, and how A joins it; no players, no raw address) */
		char age[32], seen[160], last[200];
		float tracked = minor * 0.95f;

		ae_bm_age_text((long)time(NULL), game->seen, age, sizeof(age));
		ae_draw_text_tracked(AE_FONT_BODY, minor, 0.08f, x, y, AE_ALIGN_LEFT, AE_COLOR_MUTED, "NOT LISTED NOW");
		y += u(32.0f);
		if (game->bookmark_maximum > 0)
			snprintf(seen, sizeof(seen), "%d / %d", game->bookmark_players, game->bookmark_maximum);
		else
			seen[0] = 0;
		snprintf(last, sizeof(last), "Last seen %s: %s on %s%s%s.", age, strcmp(game->type, "-") ? game->type : "a game", game->map,
			seen[0] ? ", " : "", seen);
		count = ae_wrap_text(AE_FONT_BODY, tracked, last, width, lines, 3);
		for (index = 0; index < count; index++, y += u(28.0f))
			ae_draw_text(AE_FONT_BODY, tracked, x, y, AE_ALIGN_LEFT, AE_COLOR_TEXT, lines[index]);
		ae_draw_text(AE_FONT_BODY, minor * 0.8f, x, y + u(4.0f), AE_ALIGN_LEFT, AE_COLOR_MUTED, game->address[0] ?
			"Join tries the address it was saved with." : "Saved without an address: it joins only while it is listed.");
		return;
	}
	/* (a gametype the host has not set yet: left out) */
	if (strcmp(game->type, "-"))
		snprintf(facts, sizeof(facts), "%s \xE2\x80\xA2 %s \xE2\x80\xA2 %s", game->map, game->type, game->players);
	else
		snprintf(facts, sizeof(facts), "%s \xE2\x80\xA2 %s", game->map, game->players);
	ae_draw_text(AE_FONT_BODY, minor * 1.05f, x, y, AE_ALIGN_LEFT, AE_COLOR_ACCENT, facts);
	y += u(34.0f);
	if (game->join_word[0])
	{
		/* (WHO CAN JOIN NOW, one tag; a playlist of other kinds too: a muted "mixed") */
		float tag_minor = minor * 0.9f, tag_width = ae_draw_text_tracked_width(AE_FONT_BODY, tag_minor, 0.1f, game->join_word) + u(16.0f);

		ae_draw_text_tracked(AE_FONT_BODY, tag_minor, 0.12f, x, y, AE_ALIGN_LEFT, AE_COLOR_MUTED, "WHO CAN JOIN NOW");
		y += u(30.0f);
		ae_draw_outline(x, y - u(4.0f), tag_width, u(28.0f), u(2.0f), u(1.0f), AE_COLOR_ACCENT);
		ae_draw_text_tracked(AE_FONT_BODY, tag_minor, 0.1f, x + tag_width * 0.5f, cap_top(AE_FONT_BODY, tag_minor, y + u(10.0f)),
			AE_ALIGN_CENTER, AE_COLOR_ACCENT, game->join_word);
		if (game->join_mixed)
			ae_draw_text(AE_FONT_BODY, tag_minor, x + tag_width + u(14.0f), cap_top(AE_FONT_BODY, tag_minor, y + u(10.0f)),
				AE_ALIGN_LEFT, AE_COLOR_MUTED, "mixed playlist");
		y += u(40.0f);
	}
	count = ae_wrap_text(AE_FONT_BODY, minor, game->state, width, lines, 3);
	for (index = 0; index < count; index++, y += line)
		ae_draw_text(AE_FONT_BODY, minor, x, y, AE_ALIGN_LEFT, game->blocked ? AE_COLOR_WARNING : AE_COLOR_TEXT,
			lines[index]);
	if (game->host[0])
	{
		char host[160], age[32];

		/* (a saved server: when it was saved; one joined from RECENT: when it was joined) */
		if (saved >= 0 || recent >= 0)
		{
			ae_bm_age_text((long)time(NULL), saved >= 0 ? bookmarks()->saved[saved].when : bookmarks()->recent[recent].when, age,
				sizeof(age));
			snprintf(host, sizeof(host), "%s \xE2\x80\xA2 %s %s", game->host, saved >= 0 ? "saved" : "joined", age);
		}
		else
			snprintf(host, sizeof(host), "%s", game->host);
		ae_draw_text(AE_FONT_BODY, minor * 0.9f, x, y, AE_ALIGN_LEFT, AE_COLOR_MUTED, host);
		y += line;
	}
	y += u(8.0f);
	if (y + u(60.0f) > bottom)
		return;
	y += ae_widget_group(&screen.flow.density, x, y, width, "PLAYERS");
	if (!game->roster_count)
	{
		ae_draw_text(AE_FONT_BODY, minor, x, y + u(6.0f), AE_ALIGN_LEFT, AE_COLOR_MUTED, game->players_count ?
			"Their names show once you join." : "Nobody yet.");
		return;
	}
	{
		char names[ROSTER_MAXIMUM * 34];
		int length = 0;

		names[0] = 0;
		for (index = 0; index < game->roster_count; index++)
			length += snprintf(names + length, sizeof(names) - (size_t)length, "%s%s", index ? " \xE2\x80\xA2 " : "",
				game->roster[index]);
		count = ae_wrap_text(AE_FONT_BODY, minor, names, width, lines, 4);
		for (index = 0; index < count && y + u(6.0f) + line * (float)index < bottom; index++)
			ae_draw_text(AE_FONT_BODY, minor, x, y + u(6.0f) + line * (float)index, AE_ALIGN_LEFT, AE_COLOR_TEXT,
				lines[index]);
	}
}

/* (0.8.2) the AE servers of the chosen gametype that EMPTY / FULL hide, as the count line's reason: AE's dedicated
servers often sit empty (bots only), and a stray the EMPTY chip turning EMPTY off hid them all with no word why */
static int hidden_ae_reason(char *out, int size)
{
	int by_empty = 0, by_full = 0, flags;
	short index;

	for (index = 0; index < screen.count; index++)
	{
		struct game const *game = &screen.games[index];

		if (!game->ae || !filter_keeps(game, screen.filter) || switches_keep(game))
			continue;
		flags = ae_browser_seat_flags(game->players_count, game->maximum_players, game->bots);
		if (!screen.on[SWITCH_EMPTY] && (flags & 2))
			by_empty++;
		else if (!screen.on[SWITCH_FULL] && (flags & 1))
			by_full++;
	}
	return ae_browser_hidden_reason(out, size, by_empty, by_full);
}

static void browser_draw(struct ae_screen *instance)
{
	struct ae_flow_screen *flow = &screen.flow;
	struct item_context context;
	char crumb[96], reason[48];
	float top, bottom, list_width, panel_x;
	unsigned int crumb_color = AE_COLOR_TEXT;
	int saved_full = 0;

	(void)instance;
	ae_flow_full_density(flow);
	if (screen.notice[0] && system_milliseconds() < screen.notice_until)
	{
		/* (X's answer: SAVED, REMOVED with X UNDO, or why not) */
		/* (the key named is the footer's: F on a keyboard) */
		ae_help_expand(screen.notice, crumb, sizeof(crumb));
		crumb_color = screen.notice_color;
	}
	else if (screen.kind == AE_BROWSER_INTERNET && !config_boolean("network.online") && !screen.demo)
		snprintf(crumb, sizeof(crumb), "INTERNET PLAY IS OFF");
	else if (screen.shown_count != screen.count && hidden_ae_reason(reason, sizeof(reason)))
		snprintf(crumb, sizeof(crumb), "%d OF %d GAMES \xE2\x80\xA2 %s", screen.shown_count, screen.count, reason);
	else if (screen.shown_count != screen.count)
		snprintf(crumb, sizeof(crumb), "%d OF %d GAMES", screen.shown_count, screen.count);
	else
		snprintf(crumb, sizeof(crumb), "%d GAME%s%s", screen.count, screen.count == 1 ? "" : "S",
			screen.kind == AE_BROWSER_LAN ? " ON YOUR NETWORK" : " \xE2\x80\xA2 REFRESHED IN PLACE");
	ae_flow_title_colored(flow, screen.kind == AE_BROWSER_LAN ? "JOIN LAN GAMES" : "SERVER BROWSER", crumb, crumb_color);
	top = ae_frame_y(&flow->frame, AE_FLOW_CONTENT_Y);
	top = draw_filters(top);
	bottom = ae_flow_content_bottom(flow) - u(FOOTER_ROOM_U) * 0.5f;
	list_width = flow->frame.rect.width * LIST_WIDTH;
	panel_x = flow->frame.rect.x + flow->frame.rect.width * PANEL_X;
	draw_columns(ae_flow_left_x(flow), top, list_width);
	top += u(HEADER_ROW_U);
	context.density = &flow->density;
	context.name_width = list_width * (1.0f - PING_COLUMN - PLAYERS_COLUMN - TYPE_COLUMN - MAP_COLUMN) - u(24.0f) - u(110.0f);
	{
		/* (the rows end 16 u above the footer's band; the "N more" cue sits under the last row, in that room) */
		float pitch = ae_size_row(&flow->density) + u(flow->density.metrics->gap);
		float table_end = flow->frame.rect.height - u(TABLE_END_U);
		short fit = (short)((table_end - top + u(flow->density.metrics->gap)) / pitch);

		if (fit < 3)
			fit = 3;
		screen.list.edge_fade = 0.4f;
		ae_widget_list(&flow->density, &screen.list, ae_flow_left_x(flow), top, list_width,
			(float)fit * pitch - u(flow->density.metrics->gap) + ae_widget_more_line(&flow->density), list_item, &context,
			HIT_LIST);
	}
	if (!screen.shown_count)
	{
		/* (SERVER BROWSER: the words under the folders' rows, where ALL GAMES' games would be) */
		float pitch = ae_size_row(&flow->density) + u(flow->density.metrics->gap), used = internet_kind() ? pitch * (float)screen.row_count : 0.0f;
		float indent = internet_kind() ? u(INDENT_U) : 0.0f;

		if (top + used + u(120.0f) < bottom || !internet_kind())
			draw_empty(ae_flow_left_x(flow) + indent, top + used, list_width - indent);
	}
	draw_card(panel_x, ae_frame_y(&flow->frame, AE_FLOW_CONTENT_Y), ae_flow_right_x(flow) - panel_x, bottom);
	flow->prompt_count = 0;
	if (screen.joining)
		flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_B, "Leave", AE_ACTION_BACK);
	else
	{
		struct row const *focus = focused_row();
		struct game const *game = focused_game();

		/* (a folder's row: A opens or folds it, no X; else A joins, and X saves, removes, or within 5 s of a remove undoes it) */
		if (focus && focus->kind == ROW_FOLDER)
			flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_A, folder_folded(focus->section) ? "Open" : "Fold",
				AE_ACTION_ACCEPT);
		else
			flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_A, "Join", AE_ACTION_ACCEPT);
		if (internet_kind() && (game || ae_bm_can_undo(bookmarks(), system_milliseconds())))
		{
			int undo = ae_bm_can_undo(bookmarks(), system_milliseconds());
			int saved = game && ae_bm_saved_find(bookmarks(), game->id) >= 0;

			flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_X, undo ? "Undo" : saved ? "Remove" : "Save", AE_ACTION_X);
			/* (SAVED full: Save is there but will not work: its label muted) */
			saved_full = !undo && !saved && bookmarks()->saved_count >= AE_BM_SAVED_MAX;
		}
		/* (0.9.4 button canon: Y the screen's action; the address and the invite are MULTIPLAYER's rows) */
		flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_Y, screen.kind == AE_BROWSER_LAN ?
			"Search again" : "Refresh", AE_ACTION_Y);
		flow->prompts[flow->prompt_count] = ae_flow_prompt(AE_BUTTON_LEFT_SHOULDER, "Filter", AE_ACTION_TAB_PREVIOUS);
		flow->prompts[flow->prompt_count++].pair = 1;
		flow->prompts[flow->prompt_count] = ae_flow_prompt(AE_BUTTON_LEFT_TRIGGER, "Page", AE_ACTION_PAGE_UP);
		flow->prompts[flow->prompt_count++].pair = 1;
		flow->prompts[flow->prompt_count] = ae_flow_prompt(AE_MARK_RIGHT_STICK, "AE games", AE_ACTION_THUMB);
		flow->prompts[flow->prompt_count++].key = "G";
		flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_B, ae_string(AE_STR_BACK), AE_ACTION_BACK);
	}
	ae_prompts_mute_action(saved_full ? AE_ACTION_X : -1);
	ae_flow_draw_prompts(flow);
	ae_prompts_mute_action(-1);
}

/* ---------- input */

static void browser_update(struct ae_screen *instance)
{
	unsigned long now = system_milliseconds();

	(void)instance;
	if (screen.joining)
	{
		join_update();
		return;
	}
	/* (LAN: the search lost, by a join left or a lobby left: started again) */
	if (screen.kind == AE_BROWSER_LAN && !ae_lobby_lan_searching() && ae_lobby_join_state(NULL) != 0 &&
		now - screen.search_at >= SEARCH_RETRY)
	{
		lan_search();
	}
	if (now - screen.read_at >= READ_INTERVAL)
		games_read();
}

static int browser_handle(struct ae_screen *instance, struct ae_event const *event)
{
	(void)instance;
	if (screen.joining)
	{
		if (event->action == AE_ACTION_BACK)
			join_cancel();
		return 1;
	}
	if (screen.chip_focus >= 0 && event->action != AE_ACTION_BACK && event->action != AE_ACTION_Y &&
		event->action != AE_ACTION_THUMB && event->action != AE_ACTION_TAB_PREVIOUS &&
		event->action != AE_ACTION_TAB_NEXT)
	{
		/* (the chip row has the focus: left / right move along EMPTY, FULL, AE GAMES; A turns the chip over; down,
		up or a page goes back to the list) */
		switch (event->action)
		{
		case AE_ACTION_LEFT:
		case AE_ACTION_RIGHT:
			screen.chip_focus = (short)(screen.chip_focus + (event->action == AE_ACTION_RIGHT ? 1 : -1));
			if (screen.chip_focus < 0)
				screen.chip_focus = 0;
			if (screen.chip_focus >= SWITCHES)
				screen.chip_focus = SWITCHES - 1;
			ae_sound_request(AE_SOUND_CURSOR, event->repeat);
			return 1;
		case AE_ACTION_ACCEPT:
			switch_set(screen.chip_focus, !screen.on[screen.chip_focus]);
			ae_sound_request(AE_SOUND_CURSOR, 0);
			return 1;
		default:
			screen.chip_focus = -1;
			ae_sound_request(AE_SOUND_CURSOR, 0);
			return 1;
		}
	}
	switch (event->action)
	{
	case AE_ACTION_BACK:
		return 0;
	case AE_ACTION_ACCEPT:
		/* (a folder's row: A opens it or folds it) */
		if (focused_row() && focused_row()->kind == ROW_FOLDER)
		{
			folder_set(focused_row()->section, folder_folded(focused_row()->section));
			ae_sound_request(AE_SOUND_CURSOR, 0);
			return 1;
		}
		join_focused();
		return 1;
	case AE_ACTION_X:
		bookmark_x();
		return 1;
	case AE_ACTION_LEFT:
	case AE_ACTION_RIGHT:
		/* (on a folder's row: left folds it, right opens it) */
		if (focused_row() && focused_row()->kind == ROW_FOLDER)
		{
			folder_set(focused_row()->section, event->action == AE_ACTION_RIGHT);
			ae_sound_request(AE_SOUND_CURSOR, event->repeat);
		}
		return 1;
	case AE_ACTION_PAGE_UP:
	case AE_ACTION_PAGE_DOWN:
		/* (LT / RT: SAVED's and RECENT's rows go to the next folder; ALL GAMES pages, never above its own folder's row) */
		if (internet_kind() && page_jump(event->action == AE_ACTION_PAGE_DOWN))
		{
			focus_taken();
			ae_sound_request(AE_SOUND_CURSOR, event->repeat);
			return 1;
		}
		if (ae_list_view_event(&screen.list, event) && internet_kind() && event->action == AE_ACTION_PAGE_UP &&
			screen.list.list.focus < folder_row_index(SECTION_ALL))
			ae_list_set_focus(&screen.list.list, folder_row_index(SECTION_ALL));
		focus_taken();
		return 1;
	case AE_ACTION_Y:
		refresh();
		return 1;
	case AE_ACTION_TAB_PREVIOUS:
	case AE_ACTION_TAB_NEXT:
		/* (LB / RB: the gametype chips; JOIN WITH INVITE is in JOIN BY ADDRESS) */
		filter_set(screen.filter + (event->action == AE_ACTION_TAB_NEXT ? 1 : -1));
		ae_sound_request(AE_SOUND_CURSOR, event->repeat);
		return 1;
	case AE_ACTION_THUMB:
		/* (RS / G: AE GAMES; EMPTY and FULL: a click, or the chip row below) */
		switch_set(SWITCH_AE, !screen.on[SWITCH_AE]);
		ae_sound_request(AE_SOUND_CURSOR, event->repeat);
		return 1;
	case AE_ACTION_UP:
		/* (0.9.4 button canon: up from the first row: onto the switch chips) */
		if (screen.chip_focus < 0 && screen.list.list.focus <= 0 && !event->repeat)
		{
			screen.chip_focus = SWITCH_EMPTY;
			ae_sound_request(AE_SOUND_CURSOR, 0);
			return 1;
		}
		break;
	default:
		break;
	}
	if (ae_list_view_event(&screen.list, event))
		focus_taken();
	return 1;
}

static void browser_pointer(struct ae_screen *instance, struct ae_pointer const *pointer)
{
	struct ae_event event;
	struct ae_hit hit;
	short item;

	if (ae_prompts_pointer(screen.flow.prompts, screen.flow.prompt_count, pointer, HIT_PROMPTS, &event))
	{
		if (event.action == AE_ACTION_BACK && !screen.joining)
		{
			ae_sound_request(AE_SOUND_BACK, 0);
			ae_ui_pop();
		}
		else
			browser_handle(instance, &event);
		return;
	}
	if (screen.joining)
		return;
	if (pointer->left_clicks && ae_hit_at(pointer->x, pointer->y, 0, &hit) && hit.id >= HIT_SWITCH_FIRST &&
		hit.id < HIT_SWITCH_FIRST + FILTERS + SWITCHES)
	{
		int chip = hit.id - HIT_SWITCH_FIRST;

		if (chip < FILTERS)
			filter_set(chip);
		else
			switch_set(chip - FILTERS, !screen.on[chip - FILTERS]);
		ae_sound_request(AE_SOUND_CURSOR, 0);
		return;
	}
	item = ae_list_view_pointer(&screen.list, pointer, HIT_LIST);
	focus_taken();
	/* (0.9.4: one click joins the row, as every list opens its row: the hover has focused it, the click is the accept) */
	if (item >= 0 && item < screen.row_count && pointer->left_clicks)
	{
		ae_list_set_focus(&screen.list.list, item);
		focus_taken();
		/* (a folder's row: a click opens or folds it) */
		if (screen.rows[item].kind == ROW_FOLDER)
		{
			folder_set(screen.rows[item].section, folder_folded(screen.rows[item].section));
			ae_sound_request(AE_SOUND_CURSOR, 0);
			return;
		}
		join_focused();
	}
}

static void browser_leave(struct ae_screen *instance)
{
	(void)instance;
#ifdef HALO_GAME_BROWSER
	if (screen.kind == AE_BROWSER_INTERNET)
		browser_follow_listings(0);
#endif
	/* (the LAN's search ended; a join that went through keeps its client) */
	if (screen.kind == AE_BROWSER_LAN && ae_lobby_lan_searching())
		ae_lobby_leave();
	/* (the servers' last-seen words and times seen since the last write) */
	if (screen.bookmarks_dirty || screen.bookmarks_touched)
		bookmarks_write();
	platform_log("ae browser: closed");
}

static struct ae_screen_class const browser_class =
{
	.name = "browser", .leave = browser_leave, .handle = browser_handle, .draw = browser_draw,
	.pointer = browser_pointer, .update = browser_update,
};

int ae_screen_browser_available(int kind)
{
#ifdef HALO_GAME_BROWSER
	return kind == AE_BROWSER_INTERNET || kind == AE_BROWSER_LAN;
#else
	return kind == AE_BROWSER_LAN;
#endif
}

int ae_screen_browser_open(int kind)
{
	if (!ae_screen_browser_available(kind))
		return 0;
	memset(&screen, 0, sizeof(screen));
	screen.kind = kind;
	screen.chip_focus = -1;
	screen.flow.hit_prompts = HIT_PROMPTS;
	screen.opened_at = system_milliseconds();
	filters_loaded();
	ae_list_view_init(&screen.list, 0, 10);
	if (kind == AE_BROWSER_LAN)
		lan_search();
#ifdef HALO_GAME_BROWSER
	else
		browser_follow_listings(1);
#endif
	if (!ae_ui_push(&browser_class, AE_OWNER_ANY, &screen))
	{
		if (kind == AE_BROWSER_LAN && ae_lobby_lan_searching())
			ae_lobby_leave();
		return 0;
	}
	games_read();
	/* (the focus opens on the first game, as every list's does) */
	ae_list_set_focus(&screen.list.list, first_game_row(SECTION_SAVED));
	focus_taken();
	platform_log("ae browser: open (%s)", kind == AE_BROWSER_LAN ? "lan games" : "server browser");
	return 1;
}

/* ---------- DEV MODE's demo: made-up games and lists (menu browser demo [empty|full]), never written */

static void demo_game(struct game *game, char const *name, char const *map, char const *type, int players, int maximum,
	int bots, int ping, int join_kind, int number)
{
	memset(game, 0, sizeof(*game));
	snprintf(game->name, sizeof(game->name), "%s", name);
	snprintf(game->map, sizeof(game->map), "%s", map);
	snprintf(game->type, sizeof(game->type), "%s", type);
	game->players_count = (short)players;
	game->maximum_players = (short)maximum;
	game->bots = (short)bots;
	game->engine = 2;
	game->ae = join_kind != 0;
	ae_browser_players_text(game->players, sizeof(game->players), game->players_count, game->maximum_players, game->bots);
	snprintf(game->ping, sizeof(game->ping), "%d", ping);
	snprintf(game->join_word, sizeof(game->join_word), "%s", join_kind == 2 ? "AE+MCC" : join_kind == 1 ? "AE" : "");
	snprintf(game->host, sizeof(game->host), "Dedicated server \xE2\x80\xA2 AE master");
	snprintf(game->state, sizeof(game->state), "Ready to join.");
	snprintf(game->address, sizeof(game->address), "203.0.113.%d:5160", number);
	snprintf(game->id, sizeof(game->id), "%s", game->address);
	game->lan_index = -1;
}

static void demo_read(void)
{
	screen.count = 5;
	screen.list_status = 0;
	demo_game(&screen.games[0], "AE #1 Casual", "GRIDIRON", "BOMB", 0, 8, 8, 48, 1, 1);
	demo_game(&screen.games[1], "AE #2 BTB", "TIMBERLAND", "TEAM SLAYER", 6, 32, 16, 61, 2, 2);
	demo_game(&screen.games[2], "AE #3 Comp", "LONGSHOT", "TEAM SLAYER", 0, 8, 8, 52, 1, 3);
	demo_game(&screen.games[3], "AE #5 NHE 2v2", "WELD", "TEAM SLAYER", 0, 4, 4, 55, 1, 5);
	demo_game(&screen.games[4], "mcc.haloae.com", "26", "TEAM SLAYER", 0, 8, 8, 70, 2, 6);
	snprintf(screen.games[1].roster[0], sizeof(screen.games[1].roster[0]), "Rook");
	snprintf(screen.games[1].roster[1], sizeof(screen.games[1].roster[1]), "Kilo-23");
	screen.games[1].roster_count = 2;
}

/* the made-up lists: 1 SAVED holds AE #2 BTB and Friday Night CTF (not listed), RECENT AE #3 Comp and mcc.haloae.com; 2 both empty;
3 SAVED holds 20 servers (X on a game says SAVED is full) */
static void demo_seed(int mode)
{
	struct ae_bm *bm = &screen.demo_bm;
	struct ae_bm_entry entry;
	long now = (long)time(NULL);
	int index;

	ae_bm_init(bm);
	if (mode == 2)
		return;
	memset(&entry, 0, sizeof(entry));
	if (mode == 3)
	{
		for (index = 0; index < AE_BM_SAVED_MAX; index++)
		{
			snprintf(entry.id, sizeof(entry.id), "198.51.100.%d:5160", index + 1);
			snprintf(entry.name, sizeof(entry.name), "Saved server %d", index + 1);
			snprintf(entry.map, sizeof(entry.map), "BLOOD GULCH");
			snprintf(entry.type, sizeof(entry.type), "CTF");
			entry.players = 4;
			entry.maximum = 16;
			entry.when = now - 86400;
			entry.seen = now - 7200;
			ae_bm_save(bm, &entry);
		}
		return;
	}
	snprintf(entry.id, sizeof(entry.id), "203.0.113.2:5160");
	snprintf(entry.name, sizeof(entry.name), "AE #2 BTB");
	snprintf(entry.map, sizeof(entry.map), "TIMBERLAND");
	snprintf(entry.type, sizeof(entry.type), "TEAM SLAYER");
	entry.players = 6;
	entry.maximum = 32;
	entry.when = now - 3 * 86400;
	entry.seen = now;
	ae_bm_save(bm, &entry);
	snprintf(entry.id, sizeof(entry.id), "192.0.2.77:5160");
	snprintf(entry.name, sizeof(entry.name), "Friday Night CTF");
	snprintf(entry.map, sizeof(entry.map), "BLOOD GULCH");
	snprintf(entry.type, sizeof(entry.type), "CTF");
	entry.players = 9;
	entry.maximum = 16;
	entry.when = now - 5 * 86400;
	entry.seen = now - 2 * 86400;
	ae_bm_save(bm, &entry);
	snprintf(entry.id, sizeof(entry.id), "203.0.113.6:5160");
	snprintf(entry.name, sizeof(entry.name), "mcc.haloae.com");
	snprintf(entry.map, sizeof(entry.map), "26");
	snprintf(entry.type, sizeof(entry.type), "TEAM SLAYER");
	entry.players = 0;
	entry.maximum = 8;
	entry.when = now - 7200;
	entry.seen = now;
	ae_bm_recent_add(bm, &entry);
	snprintf(entry.id, sizeof(entry.id), "203.0.113.3:5160");
	snprintf(entry.name, sizeof(entry.name), "AE #3 Comp");
	snprintf(entry.map, sizeof(entry.map), "LONGSHOT");
	entry.maximum = 8;
	ae_bm_recent_add(bm, &entry);
}

int ae_screen_browser_open_demo(int mode)
{
	if (!ae_screen_browser_available(AE_BROWSER_INTERNET))
		return 0;
	memset(&screen, 0, sizeof(screen));
	screen.kind = AE_BROWSER_INTERNET;
	screen.demo = mode < 1 || mode > 3 ? 1 : mode;
	screen.chip_focus = -1;
	screen.flow.hit_prompts = HIT_PROMPTS;
	screen.opened_at = system_milliseconds();
	filters_loaded();
	/* (the demo shows every game and starts with the folders open whatever the profile left) */
	screen.on[SWITCH_EMPTY] = screen.on[SWITCH_FULL] = 1;
	screen.on[SWITCH_AE] = 0;
	screen.filter = FILTER_ALL;
	demo_seed(screen.demo);
	ae_list_view_init(&screen.list, 0, 10);
	if (!ae_ui_push(&browser_class, AE_OWNER_ANY, &screen))
		return 0;
	games_read();
	ae_list_set_focus(&screen.list.list, first_game_row(SECTION_SAVED));
	focus_taken();
	platform_log("ae browser: open (server browser, demo %d)", screen.demo);
	return 1;
}

void ae_screen_browser_close(void)
{
	(void)ae_ui_remove(&screen);
}
