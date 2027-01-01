/*
AE_DEV_CMD.C

DEV MODE's commands in the game (ae_dev_cmd.h; the grammar and the host-only gate: ae_dev_cmd_rules.h).

Commands that only read or answer run when the line comes; the ones that make, move or kill wait for the game tick
(game_engine_update), where the game makes its own objects. "me" is the first local player. A tag is found by its
last name (sniper_rifle, "sniper rifle" or SNIPER RIFLE alike), else by a part of its path when only one has it.
*/

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cseries.h"
#include "errors.h"
#include "cache/cache_files.h"
#include "saved games/game_state.h"
#include "game/game.h"
#include "physics/collisions.h"
#include "game/game_engine.h"
#include "game/game_engine_slayer.h"
#include "game/players.h"
#include "items/equipment_definitions.h"
#include "items/projectile_definitions.h"
#include "effects/effects.h"
#include "game/game_globals.h"
#include "objects/damage.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "main/console.h"
#include "main/main.h"
#include "networking/network_game_globals.h"
#include "ai/actor_definitions.h"
#include "ai/actors.h"
#include "ai/ai_debug.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_files.h"
#include "units/units.h"
#include "units/bipeds.h"
#include "units/unit_definitions.h"
#include "units/vehicle_definitions.h"
#include "../src/capture.h"
#include "../src/port_config.h"
#include "../src/ae_secret_settings.h"
#include "../src/ae_config_players.h"
#include "ae_glue_player_settings.h"

#include "ae_net_extensions.h"
#include "ae_mods_list.h"
#include "randomizer.h"
#include "ae_companion.h"
#include "ae_hint.h"
#include "devices/devices.h"
#include "devices/device_definitions.h"
#include "ae_mark_rules.h"
#include "ae_horn.h"
#include "ae_mark_calls.h"
#include "ae_wheel_rules.h"
#include "ae_objective_log.h"
#include "ae_campaign_weapons.h"
#include "ae_skip_training.h"
#include "ae_campaign_rows_rules.h"
#include "ae_pad_notice.h"
#include "../src/ae_ds5.h"
#include "../src/ae_ds5_rules.h"
#include "ae_screen_keys.h"
#include "../src/ae_steam_pad.h"
#include "ae_script_notice.h"
#include "ae_glue_campaign.h"
#include "ae_grenade_catalogue.h"
#include "ae_grenades.h"
#include "ae_glue_split_join.h"
#include "ae_glue_lobby.h"
#include "ae_split_join_card.h"
#include "ae_bomb_assault.h"
#include "ae_round.h"
#include "ae_zone_world.h"
#include "ae_glue_setup_options.h"
#include "ae_variant_ext.h"
#include "ae_test_run_agent.h"
unsigned long system_milliseconds(void);
#include "infection.h"
#include "ae_dev_cmd.h"
#include "ae_round_card.h"
#include "ae_pause.h"
#include "ae_dev_cmd_rules.h"
#include "halo_firefight.h"
#include "halo_skulls.h"
void network_test_restart(void);
void main_goto_main_menu(void);
#include "ae_tag_inject.h"
#include "firing_range.h"
#include "ae_dev_camera.h"
#include "ae_screen_game_options.h"
#include "ae_screen_main_menu.h"
#include "ae_screen_motd.h"
#include "ae_glue_social.h"
#include "ae_glue_party_online.h"
#include "ae_screen_party.h"
#include "ae_glue_ce_archive.h"
#include "ae_forge_dev.h"
#include "ae_glue_bot_records.h"
#include "ae_glue_profile_move.h"
#include "ae_playlists_store.h"
#include "ae_screen_change_map.h"
#include "ae_screen_create_game.h"
#include "ae_screen_bot_record.h"
#include "ae_screen_bot_records.h"
#include "ae_screen_record_window.h"
#include "ae_screen_records.h"
#include "ae_screen_browser.h"
#include "ae_classic_screen.h"
#include "ae_pve_xp_card.h"
#include "ae_screen_pve_career.h"
#include "ae_screen_xp_page.h"
#include "ae_xp_page.h"
#include "ae_screen_music.h"
#include "ae_mcc_music.h"
#include "ae_screen_change_gametype.h"
#include "ae_screen_campaign.h"
#include "ae_screen_maps_hub.h"
#include "ae_screen_coop_lobby.h"
#include "ae_screen_career.h"
#include "ae_screen_challenges.h"
#include "ae_screen_coop_options.h"
#include "ae_screen_daily.h"
#include "ae_screen_leaderboard.h"
#include "ae_screen_saved_games.h"
#include "ae_screen_theater.h"
#include "ae_screen_forge.h"
#include "ae_screen_scoring.h"
#include "ae_screen_randomizer.h"
#include "ae_firefight_dev.h"
#include "ae_screen_skull_rules.h"
#include "ae_screen_skulls.h"
#include "ae_screen_profiles.h"
#include "menu_chief.h"
#include "ae_screen_credits.h"
#include "ae_screen_network_status.h"
#include "ae_screen_tab_menu.h"
#include "ae_screen_matchmaking.h"
#include "ae_dev_cmd_state.h"
#include "game/item_timers.h"
#include "ae_dev_events.h"
#include "ae_weapon_pack.h"
#include "ae_dev_mode.h"
#include "ae_view_model.h"
#include "ae_dev_ttk.h"
#include "ae_view_bots.h"
#include "ae_weapon_tune.h"
#include "networking/network_server_manager_internal.h"
#include "ae_dev_dummy.h"
#include "ae_ragdoll_rules.h"
#include "biped_ragdoll.h"
#include "ae_bots_seat.h"
#include "ae_bots_seat_rules.h"
#include "ae_bots_style_rules.h"
#include "ae_dev_reach.h"
#include "ae_bots_objective.h"
#include "ae_hud_offsets.h"
#include "ae_hud_style.h"
#include "ae_fireteam.h"
#include "ae_weapon_ids.h"
#include "ae_weapon_selection_game.h"
#include "bots.h"
#include "vehicle_riding.h"
#include "ae_server_playlist.h"
#include "ae_screen_pgcr.h"
#include "ae_screen_record.h"
#include "ae_screen_settings.h"
#include "ae_screen_steam.h"
#include "ae_screen_steam_first.h"
#include "ae_mcc_offer.h"
#include "ae_steam_rules.h"
#include "ae_glue_lobby.h"
#include "ae_hooks.h"
#include "ae_bot_nav.h"
#include "ae_map_library.h"
#include "ae_campaign_glue.h"
#include "network_replay.h"
#include "ae_replay_theater.h"
#include "ae_replay_budget.h"
#include "../src/posix.h"

/* (source/interface/ui_widget.c) */
boolean main_menu_is_active(void);
/* (the Xbox kernel's, port/include/xdk/xdk_pdb.h) */
void __stdcall Sleep(unsigned long);

/* hitch ... after: when (system_milliseconds; 0 for none) and how long */
static unsigned long hitch_due, hitch_ms;

static void hitch_now(unsigned long milliseconds)
{
	error(_error_silent, "dev hitch: the game stops %lu ms", milliseconds);
	Sleep(milliseconds);
}
#include "ae_spawners.h"
#include "ae_medals_glue.h"
#include "ae_join_helper.h"
#include "ae_setup_flow.h"

const char *build_identity_version(void);

extern struct game_variant game_variant_global;

void platform_log(char const *format, ...);
/* (network_chat.c) the host's notice in every player's chat, and here */
void ae_chat_host_notice(char const *text);
/* (each game engine's file) a score slot set as it is: a team's (team) or a player's own (its absolute index) */
void ae_dev_slayer_score_set(long slot, boolean team, long score);
void ae_dev_oddball_score_set(long slot, boolean team, long score);
void ae_dev_ctf_score_set(long slot, boolean team, long score);
void ae_dev_king_score_set(long slot, boolean team, long score);
/* headhunter.c's: the skulls a player carries, set; FALSE for no such player */
boolean headhunter_enabled(void);
boolean headhunter_dev_carry(long player_index, long skulls);
void ae_dev_bomb_score_set(long slot, boolean team, long score);
/* (game_engine_oddball.c) a point of Oddball's score in its own units: a second of ball time in ticks, or 1 */
long ae_dev_oddball_score_units(void);
/* (game_engine_ctf.c, game_engine_oddball.c) the engine's own return: each flag not held that was handled back on its
stand, however near it lies; the ball (a weapon) back at a ball spawn when it was picked up and is not held, falling
or not. The count sent home, or TRUE */
long ae_dev_ctf_flags_home(void);
/* (game_engine_ctf.c) a team's flag marked dropped and handled (a carrier died there), or sent home; FALSE when the game has
no such flag */
boolean ae_dev_ctf_flag_set(long team_index, boolean dropped);
boolean ae_dev_oddball_ball_home(long weapon_index);
/* (hs.c) hs_compile_and_evaluate */
boolean hs_compile_and_evaluate(char const *expression);

#define QUEUE 16
#define LINE 256
#define MATCHES 6
/* how far ahead of the player a vehicle is made (world units), and the ring of give all's weapons */
#define SPAWN_AHEAD 3.0f
#define DOOR_DISTANCE 1.6f
#define GIVE_ALL_RING 1.5f
#define GIVE_ALL_MOST 64
/* how long a respawn waits for its player's death (ticks) */
#define RESPAWN_WAIT (10 * TICKS_PER_SECOND)
/* the objects dev commands made, which reset deletes */
#define MADE 128
/* reset's wait between the players' deaths and the clean-up (their held weapons dropped by then), and how much longer
it waits for a flag or ball a dead body still holds */
#define RESET_WAIT (TICKS_PER_SECOND / 2)
#define RESET_WAIT_MORE (2 * TICKS_PER_SECOND)

static char const *const source_names[AE_DEV_CMD_SOURCES] = { "console", "telnet", "test run", "script" };

static struct
{
	char line[LINE];
	int source;
} queue[QUEUE];
static int queued;
static boolean making;
static boolean announced;
/* the game time of the last tick: a new game starts it again, and its DEV MODE line is said again */
static long announced_time;
/* players killed by respawn, waiting to be put back at once: the ticks left to wait, 0 for none, and the player's
whole datum index (a slot another player takes later is not theirs) */
static long respawn_wait[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
static long respawn_player[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
/* (the unit each waiting player had when put back: a different living unit is their next life, whoever spawned it) */
static long respawn_unit[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
/* (a player put back spawns some ticks later (a reset's bots took 25): the ticks left, at most, before its living unit
shows. A setup line run on the tick the wait ended found the reset's bots not yet up: NEED A RIDE had no bot to call, owner
run 11-07 and the bot scorecard's ride-2) */
static long respawn_due[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
#define RESPAWN_DUE (2 * TICKS_PER_SECOND)
/* the players a reset killed (whole datum index; NONE for none), whose deaths leave no trace */
static long quiet_death[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
static boolean quiet_deaths_ready;
static long made[MADE];
static short made_count;
/* ticks to reset's clean-up, 0 for none; the source and line that asked */
static long reset_wait;
static int reset_source;
static char reset_line[LINE];
/* the settings the reset put back (at its start); the ticks it waited past RESET_WAIT */
static short reset_settings;
/* (the reset's first half) the fireteams' standing orders and the bots' calls it ended */
static long reset_orders, reset_calls;
static long reset_waited;
/* the ticks time commands added to this game's time limit */
static long time_extra;
/* which game a pending reset and the kept rules belong to (ae_dev_cmd_state.h); the game's rules before this game's
first option command, which reset puts back */
static struct ae_dev_game_state game_state;
static struct game_variant saved_variant;
static struct game_variant_options saved_options;
static struct ae_variant_ext saved_ext;
/* the settings bots and config changed, each with its value before the first change, which reset (and a TEST RUN's
next load, its end, and DEV MODE turned off) puts back */
static struct ae_dev_settings settings_saved;
/* (game_engine_initialize_for_new_map) a new game's set-up came, for the tick to see */
static boolean new_game_set_up;
/* (hs.c's way in) the source of the line being evaluated: the console unless a caller said otherwise
(ae_dev_cmd_evaluate_from) */
static int evaluating_source = AE_DEV_CMD_FROM_CONSOLE;
/* whether the last answer said ok */
static boolean answered_ok;
/* (DEV MODE off) something of a game is kept that the off tick clears; FALSE once cleared, so an off tick costs a test */
static boolean state_kept = TRUE;

/* ---------- answers */

/* the last answers given to a TEST RUN's lines (its setup lines, its reset): each with its number in the order they were
given (1 up), so the runner finds the answer to the line it sent and sends the next one only then */
#define TEST_RUN_ANSWERS 8
static struct { long serial; boolean ok; boolean not_yet; boolean being_made; char line[LINE]; char text[160]; } test_run_answers[TEST_RUN_ANSWERS];
/* (answer_not_yet) the answer being given refuses its line for now */
static boolean answering_not_yet;
/* (answer_being_made) the answer being given refuses its line while what it needs is written */
static boolean answering_being_made;
/* (config of a secret setting, ae_secret_settings.h) the line as the log and the event stream show it: without its value */
static char const *answering_shown;
static long test_run_answer_serial;

long ae_dev_cmd_test_run_answers(void)
{
	return test_run_answer_serial;
}

int ae_dev_cmd_test_run_answer(const char *line, long after, int *ok, char *text, int size)
{
	int index, found = -1;

	/* (the first answer to that line given after `after`) */
	for (index = 0; index < TEST_RUN_ANSWERS; index++)
	{
		if (test_run_answers[index].serial > after && !strcmp(test_run_answers[index].line, line) &&
			(found < 0 || test_run_answers[index].serial < test_run_answers[found].serial))
		{
			found = index;
		}
	}
	if (found < 0)
		return 0;
	*ok = test_run_answers[found].being_made ? -2 : test_run_answers[found].not_yet ? -1 : test_run_answers[found].ok != FALSE;
	if (text && size > 0)
		snprintf(text, (size_t)size, "%s", test_run_answers[found].text);
	return 1;
}

static void answer(int source, char const *line, boolean ok, char const *format, ...)
{
	char text[240];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(text, sizeof text, format, arguments);
	va_end(arguments);
	answered_ok = ok;
	if (source == AE_DEV_CMD_FROM_TEST_RUN)
	{
		int slot = (int)(test_run_answer_serial % TEST_RUN_ANSWERS);

		test_run_answers[slot].serial = ++test_run_answer_serial;
		test_run_answers[slot].ok = ok;
		test_run_answers[slot].not_yet = !ok && answering_not_yet;
		test_run_answers[slot].being_made = !ok && answering_being_made;
		snprintf(test_run_answers[slot].line, sizeof test_run_answers[slot].line, "%s", line);
		snprintf(test_run_answers[slot].text, sizeof test_run_answers[slot].text, "%s", text);
	}
	platform_log("dev cmd %s: %s -> %s %s", source >= 0 && source < AE_DEV_CMD_SOURCES ? source_names[source] : "?",
		answering_shown ? answering_shown : line, ok ? "ok" : "error", text);
	/* (a plain line either way: a warning shows only while a typed command runs, and the queued ones run later, in
	the tick) */
	console_printf(FALSE, ok ? "%s" : "error: %s", text);
	if (ae_dev_events_on())
	{
		char line_text[LINE + 64], answer_text[256];

		ae_dev_event_text(line_text, sizeof line_text, answering_shown ? answering_shown : line);
		ae_dev_event_text(answer_text, sizeof answer_text, text);
		ae_dev_event("cmd", "\"source\":\"%s\",\"line\":\"%s\",\"ok\":%s,\"text\":\"%s\"",
			source >= 0 && source < AE_DEV_CMD_SOURCES ? source_names[source] : "?", line_text, ok ? "true" : "false",
			answer_text);
	}
}

/* a line refused for now: what it acts on is on its way (a replay loading, or playing to a seek's second), so a TEST RUN
sends it again for longer than a refused one (ae_test_run_lines.h) */
static void answer_not_yet(int source, char const *line, char const *text)
{
	answering_not_yet = TRUE;
	answer(source, line, FALSE, "%s", text);
	answering_not_yet = FALSE;
}

/* a line refused while what it needs is written (a tag pack built from the game's maps on its first use): a TEST RUN
sends it again once a second, for minutes (ae_test_run_lines.h) */
static void answer_being_made(int source, char const *line, char const *text)
{
	answering_being_made = TRUE;
	answer(source, line, FALSE, "%s", text);
	answering_being_made = FALSE;
}

static boolean is_bot(struct player_datum const *player);
static void quiet_deaths_clear(void);
static short settings_back(void);

/* this machine hosts a game another person plays in: a player who is neither this machine's nor a bot (a local or
offline game, a TEST RUN's included, has none, and nobody needs telling) */
static boolean hosting(void)
{
	struct data_iterator iterator;
	struct player_datum *player;

	if (game_connection() == _game_connection_local || !global_network_game_server_get())
		return FALSE;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->local_player_index == NONE && !is_bot(player))
			return TRUE;
	}
	return FALSE;
}

/* a change of the game, said in every player's chat when this machine hosts a network game (DEV MODE is seen by
all) */
static void tell_players(char const *format, ...)
{
	char text[160];
	va_list arguments;

	if (!hosting())
		return;
	va_start(arguments, format);
	vsnprintf(text, sizeof text, format, arguments);
	va_end(arguments);
	ae_chat_host_notice(text);
}

/* ---------- names */

/* a tag's last name, from its last backslash */
static char const *last_name(char const *name)
{
	char const *last = name ? strrchr(name, '\\') : NULL;

	return last ? last + 1 : name ? name : "";
}

/* a typed name and a tag's name the same, ignoring case, '_' and ' ' alike */
static boolean same_word(char const *typed, char const *name)
{
	for (; *typed && *name; typed++, name++)
	{
		char a = *typed == '_' ? ' ' : (char)tolower((unsigned char)*typed);
		char b = *name == '_' ? ' ' : (char)tolower((unsigned char)*name);

		if (a != b)
			return FALSE;
	}
	return *typed == *name;
}

static boolean has_part(char const *name, char const *typed)
{
	size_t length = strlen(typed), at;

	for (at = 0; name[at]; at++)
	{
		size_t i;

		for (i = 0; i < length && name[at + i]; i++)
		{
			char a = typed[i] == '_' ? ' ' : (char)tolower((unsigned char)typed[i]);
			char b = name[at + i] == '_' ? ' ' : (char)tolower((unsigned char)name[at + i]);

			if (a != b)
				break;
		}
		if (i == length)
			return TRUE;
	}
	return FALSE;
}

static boolean objective(char const *name)
{
	char const *last = last_name(name);

	return !strcmp(last, "flag") || !strcmp(last, "ball") || strstr(last, "oddball") != NULL;
}

/* the tag of group named typed: NONE, with why in error, when none or several are */
static long find_tag(long group, char const *typed, char const *kind, char *error, int size)
{
	struct tag_iterator iterator;
	long tag_index, exact[MATCHES], part[MATCHES];
	short exacts = 0, parts = 0;

	/* (a cache weapon by its registry key or layout word: "dmr", "evo", "pdw": its weapon, whatever the map's tags are called) */
	if (group == WEAPON_DEFINITION_TAG)
	{
		unsigned int id = ae_weapon_registry_id_of_word(typed);
		long definition_index = id ? ae_weapon_id_definition(id) : NONE;

		if (definition_index != NONE)
			return definition_index;
	}
	tag_iterator_new(&iterator, group);
	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		char const *name = tag_get_name(tag_index);

		if (!name || (group == WEAPON_DEFINITION_TAG && (objective(name) || !ae_weapon_ids_is_listed(tag_index))))
			continue;
		if (same_word(typed, last_name(name)))
		{
			if (exacts < MATCHES)
				exact[exacts] = tag_index;
			exacts++;
		}
		else if (has_part(name, typed))
		{
			if (parts < MATCHES)
				part[parts] = tag_index;
			parts++;
		}
	}
	if (exacts == 1)
		return exact[0];
	/* (several of one name, as a pack's weapon named after the stock one it was made from: the one whose pack is
	named so, "...\packs\dmr\...") */
	if (exacts > 1)
	{
		char folder[96];
		short index, found = -1, count = 0;

		snprintf(folder, sizeof folder, "packs\\%s\\", typed);
		for (index = 0; index < exacts && index < MATCHES; index++)
		{
			char const *name = tag_get_name(exact[index]);

			if (name && has_part(name, folder))
			{
				found = index;
				count++;
			}
		}
		if (count == 1)
			return exact[found];
	}
	if (exacts == 0 && parts == 1)
		return part[0];
	if (exacts == 0 && parts == 0)
	{
		snprintf(error, size, "no %s named %s on this map (dev list %ss)", kind, typed, kind);
		return NONE;
	}
	{
		long *list = exacts ? exact : part;
		short count = exacts ? exacts : parts, i;
		int used = snprintf(error, size, "%d %ss match %s:", (int)count, kind, typed);

		for (i = 0; i < count && i < MATCHES && used > 0 && used < size; i++)
			used += snprintf(error + used, size - used, " %s", tag_get_name(list[i]));
	}
	return NONE;
}

/* ---------- players */

static long me(void)
{
	return local_player_get_player_index(0);
}

static long living_unit(long player_index)
{
	struct player_datum *player;
	struct unit_datum *unit;

	if (player_index == NONE)
		return NONE;
	player = player_get(player_index);
	if (player->unit_index == NONE)
		return NONE;
	unit = unit_get(player->unit_index);
	return TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ? NONE : player->unit_index;
}

static boolean is_bot(struct player_datum const *player)
{
	return player->local_player_index == NONE && bots_machine_is_bot(player->network_player_data.machine_index);
}

/* the point ahead of the player's unit, level, and that direction */
static boolean ahead_of(long unit_index, real distance, real_point3d *point, real_vector3d *forward)
{
	real_vector3d aim;
	real length;

	object_get_origin(unit_index, point);
	unit_get_aiming_vector(unit_index, &aim);
	/* (the host's own unit: the way their view faces, which a goto sets at once; the unit's aim follows it a tick
	later, and in a game's first second it stayed on the spawn's for a tick after a goto: the item went to the side) */
	if (me() != NONE && living_unit(me()) == unit_index && player_get(me())->local_player_index != NONE)
		player_control_get_facing_direction(player_get(me())->local_player_index, &aim);
	aim.k = 0.0f;
	length = (real)sqrt(aim.i * aim.i + aim.j * aim.j);
	if (length < 0.01f)
	{
		aim.i = 1.0f;
		aim.j = 0.0f;
		length = 1.0f;
	}
	forward->i = aim.i / length;
	forward->j = aim.j / length;
	forward->k = 0.0f;
	point->x += forward->i * distance;
	point->y += forward->j * distance;
	point->z += 0.5f;
	return TRUE;
}

/* a spot of the map by name: a cutscene flag (the Test Box's named spots), its position and (yaw) the way it faces */
static boolean find_spot_facing(char const *typed, real_point3d *point, real *yaw)
{
	struct scenario *scenario = global_scenario_get();
	long index;

	if (!scenario)
		return FALSE;
	for (index = 0; index < scenario->cutscene_flags.count; index++)
	{
		struct scenario_cutscene_flag *flag =
			TAG_BLOCK_GET_ELEMENT(&scenario->cutscene_flags, index, struct scenario_cutscene_flag);

		if (same_word(typed, flag->name))
		{
			*point = flag->position;
			*yaw = flag->facing.yaw;
			return TRUE;
		}
	}
	/* (a capture the flag game's stands: flag_ours is the host team's, flag_theirs the other's) */
	if (game_engine && game_engine->type == game_engine_ctf && me() != NONE && player_try_and_get(me()) &&
		(same_word(typed, "flag_ours") || same_word(typed, "flag_theirs")))
	{
		long weapon_index, team = player_get(me())->team_index;
		boolean handled;

		if (same_word(typed, "flag_theirs"))
			team = (team + 1) % 2;
		if (ae_bots_ctf_flag(team, &weapon_index, point, &handled))
		{
			point->z += 0.5f;
			*yaw = 0.0f;
			return TRUE;
		}
	}
	return FALSE;
}

/* a spot's position alone */
static boolean find_spot(char const *typed, real_point3d *point)
{
	real yaw;

	return find_spot_facing(typed, point, &yaw);
}

/* ---------- making objects */

int ae_dev_cmd_making(void)
{
	return making;
}

static long make_object(long definition_index, real_point3d const *position, real_vector3d const *forward)
{
	struct object_placement_data placement_data;
	long object_index;

	object_placement_data_new(&placement_data, definition_index, NONE);
	placement_data.position = *position;
	if (forward)
	{
		placement_data.forward = *forward;
		placement_data.up.i = 0.0f;
		placement_data.up.j = 0.0f;
		placement_data.up.k = 1.0f;
	}
	making = TRUE;
	object_index = object_new(&placement_data);
	making = FALSE;
	if (object_index != NONE)
	{
		/* (the oldest forgotten when full: reset then leaves it) */
		if (made_count == MADE)
		{
			memmove(made, made + 1, sizeof(made[0]) * (MADE - 1));
			made_count--;
		}
		made[made_count++] = object_index;
	}
	return object_index;
}

int ae_dev_cmd_give_weapon(long player_index, long definition_index)
{
	long unit_index = living_unit(player_index), weapon_index;
	struct unit_datum *unit;
	short slot, held = 0;

	if (unit_index == NONE || definition_index == NONE)
		return FALSE;
	/* (a cache weapon in a network game that does not use the cache: refused, as a loadout's is) */
	if (ae_weapon_id_of_definition_any(definition_index) &&
		ae_weapon_selection_guard(&game_variant_global, game_variant_options_get(), "a DEV give"))
	{
		return FALSE;
	}
	unit = unit_get(unit_index);
	if (unit->object.parent_object_index != NONE)
		return FALSE;
	/* (two held: the one in hand goes to the floor for it) */
	for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
		held += unit->unit.weapon_object_indices[slot] != NONE;
	if (held >= 2)
		unit_drop_current_weapon(unit_index, TRUE);
	weapon_index = make_object(definition_index, &unit->object.position, NULL);
	if (weapon_index == NONE)
		return FALSE;
	if (!unit_add_weapon_to_inventory(unit_index, weapon_index, _unit_add_weapon_starting))
	{
		object_delete(weapon_index);
		return FALSE;
	}
	return TRUE;
}

/* ---------- the commands */

static long god_target(char const *who);
static boolean wait_for_player(char const *line, int source);

/* (1.0 rc2) give <weapon> to <bot|name>: the named player, or for "bot" the nearest living bot not a dummy, an enemy
first (a TEST RUN stages a bot holding the rockets); NONE with *wait while none is in the game yet */
static long give_target(char const *who, boolean *wait)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long mine = me(), best = NONE, my_unit = living_unit(me());
	int best_rank = -1;
	real best_distance = 0.0f;

	*wait = FALSE;
	if (strcmp(who, "bot"))
	{
		long named = god_target(who);

		if (named == NONE || living_unit(named) == NONE)
			*wait = TRUE;
		return named == NONE || living_unit(named) == NONE ? NONE : named;
	}
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long unit_index = living_unit(iterator.datum_index);
		int rank;
		real distance = 0.0f;

		if (iterator.datum_index == mine || !is_bot(player) || player->quit_out_of_game ||
			player->quit_out_of_game_time != NONE || ae_dev_dummy_player(iterator.datum_index) || unit_index == NONE)
		{
			continue;
		}
		rank = mine == NONE || !game_engine_has_teams() || player->team_index != player_get(mine)->team_index ? 1 : 0;
		if (my_unit != NONE)
			distance = distance_squared3d(&object_get(my_unit)->object.position, &object_get(unit_index)->object.position);
		if (rank > best_rank || (rank == best_rank && distance < best_distance))
		{
			best = iterator.datum_index;
			best_rank = rank;
			best_distance = distance;
		}
	}
	if (best == NONE)
		*wait = TRUE;
	return best;
}

static void command_give(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char error[160];
	long definition_index, unit_index = living_unit(me());

	if (cmd->words == 3)
	{
		boolean wait;
		long target = give_target(cmd->word[2], &wait);

		definition_index = find_tag(WEAPON_DEFINITION_TAG, cmd->word[0], "weapon", error, sizeof error);
		if (definition_index == NONE)
		{
			answer(source, line, FALSE, "%s", error);
			return;
		}
		if (target == NONE)
		{
			if (wait && wait_for_player(line, source))
				return;
			answer(source, line, FALSE, "no living %s to give to", cmd->word[2]);
			return;
		}
		if (!ae_dev_cmd_give_weapon(target, definition_index))
		{
			answer(source, line, FALSE, "%s could not be given (seated, or not made)", tag_get_name(definition_index));
			return;
		}
		answer(source, line, TRUE, "gave %s to player %ld", tag_get_name(definition_index), (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(target));
		tell_players("DEV: the host gave a bot a %s", last_name(tag_get_name(definition_index)));
		return;
	}

	if (unit_index == NONE)
	{
		answer(source, line, FALSE, "no living player to give to");
		return;
	}
	if (!strcmp(cmd->word[0], "all"))
	{
		struct tag_iterator iterator;
		long tag_index;
		short placed = 0, count = 0;
		real_point3d centre;

		object_get_origin(unit_index, &centre);
		tag_iterator_new(&iterator, WEAPON_DEFINITION_TAG);
		while ((tag_index = tag_iterator_next(&iterator)) != NONE)
			count += !objective(tag_get_name(tag_index)) && ae_weapon_ids_is_listed(tag_index) && count < GIVE_ALL_MOST;
		tag_iterator_new(&iterator, WEAPON_DEFINITION_TAG);
		while ((tag_index = tag_iterator_next(&iterator)) != NONE && placed < GIVE_ALL_MOST)
		{
			real_point3d at = centre;
			real angle;

			if (objective(tag_get_name(tag_index)) || !ae_weapon_ids_is_listed(tag_index))
				continue;
			angle = 2.0f * (real)M_PI * (real)placed / (real)(count ? count : 1);
			at.x += GIVE_ALL_RING * (real)cos(angle);
			at.y += GIVE_ALL_RING * (real)sin(angle);
			at.z += 0.3f;
			placed += make_object(tag_index, &at, NULL) != NONE;
		}
		answer(source, line, TRUE, "%d weapons on the floor round you", (int)placed);
		tell_players("DEV: the host put every weapon on the floor");
		return;
	}
	/* (0.7.6) an AE grenade type by its catalogue name ("give emp"): the most a player carries */
	if (ae_grenade_catalogue_id(cmd->word[0]) >= 0)
	{
		short id = (short)ae_grenade_catalogue_id(cmd->word[0]);
		short given = ae_grenades_give(unit_index, id, -1);

		if (given == NONE)
		{
			answer(source, line, FALSE, "%s is not in this game (the gametype's grenade types, and the grenade pack)",
				ae_grenade_catalogue_entry(id)->display);
			return;
		}
		answer(source, line, TRUE, "gave %d %s (grenade slot %d)", (int)given, ae_grenade_catalogue_entry(id)->display,
			(int)ae_grenades_slot_of(id));
		tell_players("DEV: the host took %s", ae_grenade_catalogue_entry(id)->display);
		return;
	}
	definition_index = find_tag(WEAPON_DEFINITION_TAG, cmd->word[0], "weapon", error, sizeof error);
	if (definition_index == NONE)
	{
		answer(source, line, FALSE, "%s", error);
		return;
	}
	if (!ae_dev_cmd_give_weapon(me(), definition_index))
	{
		answer(source, line, FALSE, "%s could not be given (seated, or not made)", tag_get_name(definition_index));
		return;
	}
	answer(source, line, TRUE, "gave %s", tag_get_name(definition_index));
	tell_players("DEV: the host took a %s", last_name(tag_get_name(definition_index)));
}

static long god_target(char const *who);

/* a line naming a player who is not in the game yet (a dummy still joining) waits, run again each tick, up to 30 s of
game time before it says it failed */
#define DEFERRED 4
#define DEFER_TICKS 900
static struct { char line[LINE]; int source; long due; } deferred[DEFERRED];
static int deferred_count;
/* the deadline of the deferred line running again, NONE for a new line; whether it asked to go on waiting */
static long defer_due = NONE;
static boolean defer_kept;

/* TRUE: the line waits and says nothing yet; FALSE: say it failed */
static boolean wait_for_player(char const *line, int source)
{
	if (defer_due != NONE)
	{
		if (game_time_get() >= defer_due)
			return FALSE;
		defer_kept = TRUE;
		return TRUE;
	}
	if (deferred_count == DEFERRED)
		return FALSE;
	snprintf(deferred[deferred_count].line, sizeof deferred[0].line, "%s", line);
	deferred[deferred_count].source = source;
	deferred[deferred_count].due = game_time_get() + DEFER_TICKS;
	deferred_count++;
	return TRUE;
}

/* the living unit of the player a command names, NONE when there is none (yet) */
static long named_unit(char const *who)
{
	long target = god_target(who);

	/* (a dummy is put at its spot first: what is made at its feet, or the seat it takes, is where it will stand) */
	return target != NONE && player_try_and_get(target) && ae_dev_dummy_placed(target) ? living_unit(target) : NONE;
}

/* a player's name for an answer */
static void player_name_text(long player_index, char *name, int size)
{
	struct player_datum *player = player_get(player_index);
	int index;

	for (index = 0; index < 11 && index < size - 1 && player->name[index]; index++)
		name[index] = player->name[index] < 128 && player->name[index] >= 32 ? (char)player->name[index] : '?';
	name[index] = 0;
}

/* powerup <item> <player>: the powerup's effect on that player's unit at once, nothing left lying */
static void command_powerup_to(long definition_index, char const *who, char const *line, int source)
{
	struct equipment_definition *definition = equipment_definition_get(definition_index);
	long target = god_target(who), unit_index = named_unit(who);
	short type = definition->equipment.powerup_type, duration = (short)(definition->equipment.powerup_time * 30.0f);
	boolean given = FALSE;
	char name[16];

	if (unit_index == NONE || target == NONE)
	{
		if (!wait_for_player(line, source))
			answer(source, line, FALSE, "no living player %s", who);
		return;
	}
	player_name_text(target, name, sizeof name);
	if (type == _equipment_powerup_overshield)
		given = object_double_charge_shield(unit_index);
	else if (type == _equipment_powerup_health)
		given = object_restore_body(unit_index);
	else if (type == _equipment_powerup_active_camouflage && duration > 0)
	{
		player_handle_powerup_minor(target, 0, duration);
		given = TRUE;
	}
	else if (type == _equipment_powerup_full_spectrum_vision && duration > 0)
	{
		player_handle_powerup_minor(target, 1, duration);
		given = TRUE;
	}
	else if (type == _equipment_powerup_double_speed && duration > 0)
	{
		players_globals->double_speed_ticks += duration;
		game_set_players_are_double_speed(TRUE);
		given = TRUE;
	}
	if (!given)
	{
		answer(source, line, FALSE, "%s did not take %s (full already, or not a powerup)", name,
			tag_get_name(definition_index));
		return;
	}
	answer(source, line, TRUE, "%s has %s", name, last_name(tag_get_name(definition_index)));
	tell_players("DEV: the host gave %s a %s", name, last_name(tag_get_name(definition_index)));
}

static void command_spawn(struct ae_dev_cmd const *cmd, char const *line, int source, boolean powerup)
{
	char error[160];
	long definition_index, unit_index = living_unit(me()), object_index;
	real_point3d at;
	real_vector3d forward;
	char const *kind = powerup ? "item" : "vehicle";

	boolean door = !powerup && cmd->words == 2 && (!strcmp(cmd->word[1], "door") || !strcmp(cmd->word[1], "passdoor"));
	/* (powerup <item> [now] [<player>]: the player is the last word, after "now" or alone; powerup <item> ahead: no
	player, the item lies in front of the host) */
	char const *who = NULL;
	/* (spawn <vehicle> flipped: ahead of the host, on its roof) */
	boolean flipped = !powerup && cmd->words == 2 && !strcmp(cmd->word[1], "flipped");
	boolean lies_ahead = powerup && ae_dev_cmd_powerup_place(cmd, &who) == AE_DEV_POWERUP_AHEAD;

	definition_index = find_tag(powerup ? EQUIPMENT_DEFINITION_TAG : VEHICLE_DEFINITION_TAG, cmd->word[0], kind,
		error, sizeof error);
	if (definition_index == NONE)
	{
		answer(source, line, FALSE, "%s", error);
		return;
	}
	if (who)
	{
		command_powerup_to(definition_index, who, line, source);
		return;
	}
	if (!powerup && cmd->words == 2 && !door && !flipped && strcmp(cmd->word[1], "here") && strcmp(cmd->word[1], "ahead"))
	{
		real yaw;

		if (!find_spot_facing(cmd->word[1], &at, &yaw))
		{
			answer(source, line, FALSE, "no spot named %s on this map (dev list spots)", cmd->word[1]);
			return;
		}
		/* (the way the spot faces, as goto turns a player) */
		forward.i = (real)cos(yaw);
		forward.j = (real)sin(yaw);
		forward.k = 0.0f;
	}
	else if (unit_index == NONE)
	{
		answer(source, line, FALSE, "no living player to place it by");
		return;
	}
	else if (lies_ahead)
	{
		real_point3d wanted, stand;

		/* (where a player has room to stand, so it rests on the ground in reach and not in a wall: the room tried as
		goto tries it, nothing moved) */
		ahead_of(unit_index, SPAWN_AHEAD, &wanted, &forward);
		wanted.z -= 0.5f;
		if (!biped_fix_position(unit_index, NONE, &wanted, &stand, 2.0f, FALSE, TRUE, TRUE))
		{
			answer(source, line, FALSE, "no room %g units ahead (at %.1f %.1f %.1f): face open ground", (double)SPAWN_AHEAD,
				wanted.x, wanted.y, wanted.z);
			return;
		}
		at = stand;
		at.z += 0.2f;
	}
	else if (powerup)
	{
		/* (at the player's feet: picked up as they stand there, so "now" and not alike) */
		object_get_origin(unit_index, &at);
		forward.i = 1.0f;
		forward.j = 0.0f;
		forward.k = 0.0f;
	}
	else if (door)
	{
		real_vector3d aim;

		/* (door: the vehicle's driver side (passdoor: its passenger side) faces the host, a metre and a half ahead, level
		with its seat's door) */
		ahead_of(unit_index, DOOR_DISTANCE, &at, &aim);
		forward.i = !strcmp(cmd->word[1], "door") ? -aim.j : aim.j;
		forward.j = !strcmp(cmd->word[1], "door") ? aim.i : -aim.i;
		forward.k = 0.0f;
	}
	else
		ahead_of(unit_index, cmd->words == 2 && !strcmp(cmd->word[1], "here") ? SPAWN_AHEAD * 0.7f : SPAWN_AHEAD,
			&at, &forward);
	if (flipped)
		at.z += 1.0f;
	object_index = make_object(definition_index, &at, &forward);
	if (flipped && object_index != NONE)
	{
		struct object_datum *made = object_get(object_index);

		made->object.up.i = 0.0f;
		made->object.up.j = 0.0f;
		made->object.up.k = -1.0f;
	}
	if (object_index == NONE)
	{
		answer(source, line, FALSE, "%s could not be made", tag_get_name(definition_index));
		return;
	}
	if (lies_ahead)
	{
		real_point3d from;

		object_get_origin(unit_index, &from);
		answer(source, line, TRUE, "made %s at %.1f %.1f %.1f, lying %.1f units ahead of you", tag_get_name(definition_index),
			at.x, at.y, at.z, (double)sqrt((at.x - from.x) * (at.x - from.x) + (at.y - from.y) * (at.y - from.y)));
	}
	else
		answer(source, line, TRUE, "made %s at %.1f %.1f %.1f", tag_get_name(definition_index), at.x, at.y, at.z);
	tell_players("DEV: the host made a %s", last_name(tag_get_name(definition_index)));
}

/* the players a respawn or kill is for: me, all, or bots */
static boolean targeted(long player_index, char const *who)
{
	struct player_datum *player = player_get(player_index);

	if (!strcmp(who, "all"))
		return TRUE;
	if (!strcmp(who, "bots"))
		return is_bot(player);
	return player_index == me();
}

/* (rc2) kill me by <who> after|every: the pending kills (left 0: none) */
static struct
{
	struct ae_dev_cmd cmd;
	char line[160];
	int source;
	long left, every, started, due;
} kill_pending;

/* (0.9.4) kill me by bot | kill me by <name>: the killer, the player named, or for "bot" the nearest living bot (a
dummy put at its spot first, as `dummy 1 6` puts one in front of you facing you, then an enemy, then a teammate); NONE
for none, or one that is the first local player. *wait: a dummy is still on its way to its spot (or the one named is) */
static long kill_by_killer(char const *who, boolean *wait)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long mine = me(), best = NONE, my_unit = living_unit(me());
	int best_rank = -1;
	real best_distance = 0.0f;

	*wait = FALSE;
	if (strcmp(who, "bot"))
	{
		long named = god_target(who);

		if (named == mine)
			return NONE;
		if (named == NONE || living_unit(named) == NONE || !ae_dev_dummy_placed(named))
		{
			*wait = TRUE;
			return NONE;
		}
		return named;
	}
	if (my_unit == NONE)
		return NONE;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long unit_index = living_unit(iterator.datum_index);
		int rank;
		real distance;

		if (iterator.datum_index == mine || !is_bot(player) || player->quit_out_of_game ||
			player->quit_out_of_game_time != NONE)
		{
			continue;
		}
		if (ae_dev_dummy_player(iterator.datum_index) && (unit_index == NONE || !ae_dev_dummy_placed(iterator.datum_index)))
		{
			*wait = TRUE;
			continue;
		}
		if (unit_index == NONE)
			continue;
		rank = ae_dev_dummy_player(iterator.datum_index) ? 2 :
			!game_engine_has_teams() || player->team_index != player_get(mine)->team_index ? 1 : 0;
		distance = distance_squared3d(&object_get(my_unit)->object.position, &object_get(unit_index)->object.position);
		if (rank > best_rank || (rank == best_rank && distance < best_distance))
		{
			best = iterator.datum_index;
			best_rank = rank;
			best_distance = distance;
		}
	}
	/* (a dummy on its way: waited for, so the killer is the one in front of you) */
	if (*wait && best_rank < 2)
		return NONE;
	*wait = FALSE;
	return best;
}

/* (0.9.4) the first local player killed by the killer's weapon: its first trigger's projectile's impact damage, the
killer the damage's owner (so the game counts it as the killer's: the kill feed, the death camera's killer); FALSE
when the killer holds no weapon with a projectile, or the damage did not kill */
void network_damage_host_kill_for_player(long object_index, long player_index);
boolean distributed_player_is_local(long player_index);

static boolean kill_player_by(long victim_index, long killer_index)
{
	struct player_datum *killer = player_get(killer_index);
	struct unit_datum *unit = unit_get(killer->unit_index);
	long victim_unit = living_unit(victim_index), weapon_index, damage_index = NONE;
	struct object_datum *victim, *shooter;
	struct damage_data damage;

	if (victim_unit == NONE)
		return FALSE;
	weapon_index = unit->unit.current_weapon_index == NONE ? NONE :
		unit->unit.weapon_object_indices[unit->unit.current_weapon_index];
	if (weapon_index != NONE)
	{
		struct weapon_definition *weapon = weapon_definition_get(object_get(weapon_index)->definition_index);

		if (weapon->weapon.triggers.count > 0)
		{
			struct weapon_trigger_definition *trigger =
				TAG_BLOCK_GET_ELEMENT(&weapon->weapon.triggers, 0, struct weapon_trigger_definition);

			if (trigger->projectile.index != NONE)
				damage_index = projectile_definition_get(trigger->projectile.index)->projectile.impact_damage.index;
		}
	}
	if (damage_index == NONE && !(game_connection() == _game_connection_network_server && !distributed_player_is_local(killer_index)))
	{
		platform_log("dev kill: player %ld holds no weapon with a projectile (weapon %ld)",
			(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(killer_index), weapon_index);
		return FALSE;
	}
	/* (a killer on another machine: the host drops damage owned by that machine's player, which its machine reports; the
	host's own kill for a player is the engine's way to credit one, as the bomb's goal blast does) */
	if (game_connection() == _game_connection_network_server && !distributed_player_is_local(killer_index))
	{
		network_damage_host_kill_for_player(victim_unit, killer_index);
		return (boolean)(living_unit(victim_index) == NONE);
	}
	victim = object_get(victim_unit);
	shooter = object_get(killer->unit_index);
	damage_data_new(&damage, damage_index);
	damage.owner_player_index = killer_index;
	damage.owner_object_index = killer->unit_index;
	damage.owner_team_index = shooter->object.owner_team_index;
	damage.origin = shooter->object.bounding_sphere_center;
	damage.epicenter = victim->object.bounding_sphere_center;
	vector_from_points3d(&shooter->object.position, &victim->object.position, &damage.direction);
	normalize3d(&damage.direction);
	/* (many lives' worth: shields and body at once) */
	damage.scale = 1000.0f;
	scenario_location_from_point(&damage.location, &damage.epicenter);
	object_cause_damage(&damage, victim_unit, NONE, NONE, NONE, NULL);
	if (living_unit(victim_index) != NONE)
		platform_log("dev kill: the blow of player %ld's weapon left player %ld alive (shield %.2f, body %.2f)",
			(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(killer_index), (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(victim_index),
			(double)object_get(victim_unit)->object.shield_vitality, (double)object_get(victim_unit)->object.body_vitality);
	return (boolean)(living_unit(victim_index) == NONE);
}

static boolean kill_by(long killer_index)
{
	return kill_player_by(me(), killer_index);
}

/* (rc1) kill dummy [head|chest|legs] [bullet|melee|blast] [front|back]: the nearest living dummy killed by a blow the
ragdoll code takes for that kind, on that part, from that side (a TEST RUN's staged ragdoll check). The blow is noted
(units.c notes a lethal damage the same way, just before the kill) and the unit killed in the same tick: the
ragdoll finds the blow by its unit and time. *wait: a dummy is still on its way to its spot */
static long kill_dummy_nearest(boolean *wait)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long my_unit = living_unit(me()), best = NONE;
	real best_distance = 0.0f;

	*wait = FALSE;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long unit_index;
		real distance;

		if (!ae_dev_dummy_player(iterator.datum_index))
			continue;
		unit_index = living_unit(iterator.datum_index);
		if (unit_index == NONE || !ae_dev_dummy_placed(iterator.datum_index))
		{
			*wait = TRUE;
			continue;
		}
		distance = my_unit == NONE ? 0.0f :
			distance_squared3d(&object_get(my_unit)->object.position, &object_get(unit_index)->object.position);
		if (best == NONE || distance < best_distance)
		{
			best = unit_index;
			best_distance = distance;
		}
	}
	if (best != NONE)
		*wait = FALSE;
	return best;
}

static void command_kill_dummy(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	boolean wait;
	long unit_index = kill_dummy_nearest(&wait);
	char const *part = "chest", *kind = "bullet", *side = "front";
	struct object_datum *object;
	real_vector3d forward, direction;
	real_point3d epicenter, at;
	real height, fraction, push = 0.0f, side_sign;
	short category = AE_DAMAGE_CATEGORY_BULLET;
	int index;

	if (unit_index == NONE)
	{
		if (!wait || !wait_for_player(line, source))
			answer(source, line, FALSE, "no living dummy");
		return;
	}
	for (index = 1; index < cmd->words; index++)
	{
		char const *word = cmd->word[index];

		if (!strcmp(word, "head") || !strcmp(word, "chest") || !strcmp(word, "legs"))
			part = word;
		else if (!strcmp(word, "bullet") || !strcmp(word, "melee") || !strcmp(word, "blast"))
			kind = word;
		else if (!strcmp(word, "front") || !strcmp(word, "back"))
			side = word;
	}
	object = object_get(unit_index);
	/* (the dummy's height from its feet to its middle; the part's height a share of it) */
	height = 2.0f * (object->object.bounding_sphere_center.z - object->object.position.z);
	if (height < 0.1f)
		height = 2.0f * object->object.bounding_sphere_radius;
	fraction = !strcmp(part, "legs") ? 0.25f : !strcmp(part, "head") ? 0.92f : 0.65f;
	forward = object->object.forward;
	forward.k = 0.0f;
	if (normalize3d(&forward) <= 0.0f)
	{
		forward.i = 1.0f;
		forward.j = 0.0f;
	}
	/* (front: the blow comes from in front of the dummy, so it travels against the way the dummy faces) */
	side_sign = !strcmp(side, "front") ? 1.0f : -1.0f;
	at.x = object->object.position.x;
	at.y = object->object.position.y;
	at.z = object->object.position.z + height * fraction;
	if (!strcmp(kind, "melee"))
	{
		category = AE_DAMAGE_CATEGORY_MELEE;
		/* (CE's melee: the attacker's middle is the epicenter; the ragdoll turns it into the way away from it) */
		epicenter.x = object->object.position.x + forward.i * 0.5f * side_sign;
		epicenter.y = object->object.position.y + forward.j * 0.5f * side_sign;
		epicenter.z = object->object.bounding_sphere_center.z;
		direction.i = -forward.i * side_sign;
		direction.j = -forward.j * side_sign;
		direction.k = 0.0f;
	}
	else
	{
		real offset = !strcmp(kind, "blast") ? 0.4f : 0.15f;

		if (!strcmp(kind, "blast"))
		{
			category = AE_DAMAGE_CATEGORY_GRENADE;
			push = 6.0f;
		}
		epicenter.x = at.x + forward.i * offset * side_sign;
		epicenter.y = at.y + forward.j * offset * side_sign;
		epicenter.z = at.z;
		direction.i = -forward.i * side_sign;
		direction.j = -forward.j * side_sign;
		direction.k = 0.0f;
	}
	biped_ragdoll_note_killing_blow(unit_index, &epicenter, &direction, push, category);
	unit_kill(unit_index);
	answer(source, line, TRUE, "dummy killed: %s %s %s", part, kind, side);
	tell_players("DEV: the host killed a dummy (%s %s %s)", part, kind, side);
}

static void command_kill(struct ae_dev_cmd const *cmd, char const *line, int source, boolean respawn)
{
	struct data_iterator iterator;
	struct player_datum *player;
	char const *who = cmd->words ? cmd->word[0] : "me";
	short killed = 0, waiting = 0;

	if (!respawn && cmd->words >= 1 && !strcmp(cmd->word[0], "dummy"))
	{
		command_kill_dummy(cmd, line, source);
		return;
	}
	/* (0.9.4: kill me by bot | kill me by <name>, a kill with a killer: the death camera looks at it. It waits, as a
	line naming a dummy does, while the killer is on its way or has no weapon in hand yet) */
	if (!respawn && (cmd->words == 5 || cmd->words == 7))
	{
		/* (rc2: kill me by <who> after|every ...: pending, made in ae_dev_cmd_tick) */
		kill_pending.cmd = *cmd;
		kill_pending.cmd.words = 3;
		kill_pending.left = cmd->times;
		kill_pending.every = cmd->words == 7 || !strcmp(cmd->word[3], "every") ? (long)cmd->number * TICKS_PER_SECOND : 0;
		kill_pending.started = game_time_get();
		kill_pending.due = kill_pending.started + (long)cmd->seed * TICKS_PER_SECOND;
		snprintf(kill_pending.line, sizeof kill_pending.line, "%s", line);
		kill_pending.source = source;
		platform_log("dev kill me by %s: %ld kill(s), the first at game time %ld (now %ld), every %ld ticks", cmd->word[2],
			kill_pending.left, kill_pending.due, kill_pending.started, kill_pending.every);
		answer(source, line, TRUE, "%ld kill(s) by %s pending, the first in %lu s", kill_pending.left, cmd->word[2], cmd->seed);
		return;
	}
	/* (kill <victim> by <killer>: two players named by name or number, the killer's weapon's blow on the victim's unit) */
	if (!respawn && cmd->words == 3 && strcmp(cmd->word[0], "me"))
	{
		long victim = god_target(cmd->word[0]), killer = god_target(cmd->word[2]);

		if (victim == NONE || killer == NONE || victim == killer)
			answer(source, line, FALSE, "no such player pair: %s, %s", cmd->word[0], cmd->word[2]);
		else if (living_unit(victim) == NONE || living_unit(killer) == NONE)
			answer(source, line, FALSE, "both players must be alive");
		else if (!kill_player_by(victim, killer))
			answer(source, line, FALSE, "the killer holds no weapon that can kill");
		else
		{
			answer(source, line, TRUE, "killed %s by %s", cmd->word[0], cmd->word[2]);
			platform_log("dev kill: %s killed by %s", cmd->word[0], cmd->word[2]);
		}
		return;
	}
	if (!respawn && cmd->words == 3)
	{
		boolean wait;
		long killer = kill_by_killer(cmd->word[2], &wait);
		char name[16];

		if (living_unit(me()) == NONE)
		{
			answer(source, line, FALSE, "you are not alive");
			return;
		}
		if (killer == NONE)
		{
			if (!wait || !wait_for_player(line, source))
				answer(source, line, FALSE, "no living %s to kill you", !strcmp(cmd->word[2], "bot") ? "bot" : cmd->word[2]);
			return;
		}
		player_name_text(killer, name, sizeof(name));
		if (!kill_by(killer))
		{
			if (!wait_for_player(line, source))
				answer(source, line, FALSE, "%s holds no weapon that can kill you", name);
			return;
		}
		answer(source, line, TRUE, "1 killed by %s", name);
		tell_players("DEV: the host had %s kill them", name);
		return;
	}

	if (respawn && !quiet_deaths_ready)
		quiet_deaths_clear();
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long player_index = iterator.datum_index, unit_index;

		if (!targeted(player_index, who))
			continue;
		unit_index = living_unit(player_index);
		if (unit_index != NONE && respawn)
		{
			/* (respawn's death is a reset's: nobody's kill, no suicide counted, no feed line, no medal) */
			quiet_death[DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)] = player_index;
			unit_kill_no_statistics(unit_index);
			killed++;
		}
		else if (unit_index != NONE)
		{
			unit_kill(unit_index);
			killed++;
		}
		/* (a round mode's player not spawned yet in the live round: dies as they spawn) */
		else if (!respawn && ae_round_dev_kill_unspawned(player_index))
			killed++;
		if (respawn)
		{
			respawn_wait[DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)] = RESPAWN_WAIT;
			respawn_player[DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)] = player_index;
			respawn_unit[DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)] = player->unit_index;
			waiting++;
		}
	}
	if (respawn)
		answer(source, line, TRUE, "%d players back at once (%d killed first)", (int)waiting, (int)killed);
	else
		answer(source, line, TRUE, "%d killed", (int)killed);
	tell_players(respawn ? "DEV: the host respawned %s" : "DEV: the host killed %s",
		!strcmp(who, "me") ? "themselves" : who);
}

/* (each tick) a respawn's players put back once dead */
static void respawn_update(void)
{
	struct data_iterator iterator;
	struct player_datum *player;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long *wait = &respawn_wait[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)];
		long *due = &respawn_due[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)];

		if (*due > 0)
			*due = living_unit(iterator.datum_index) != NONE || player->quit_out_of_game ? 0 : *due - 1;
		if (*wait <= 0)
			continue;
		/* (another player's slot now, or a bot leaving the game: not brought back) */
		if (respawn_player[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)] != iterator.datum_index ||
			player->quit_out_of_game_time != NONE || player->quit_out_of_game)
		{
			*wait = 0;
			continue;
		}
		/* (a reset's bots wait for its clean-up: by then the bots a smaller bots.count lets go are leaving) */
		if (reset_wait > 0 && is_bot(player))
			continue;
		/* (a round mode puts the dead back at once: a new living unit is the respawn done, not a wait for the old one's
		going) */
		if (player->unit_index != NONE && player->unit_index != respawn_unit[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)] &&
			living_unit(iterator.datum_index) != NONE)
		{
			*wait = 0;
			continue;
		}
		(*wait)--;
		if (player->unit_index == NONE)
		{
			/* (1, not 0: the spawn's own test takes 1 as ready, next tick) */
			player->respawn_timer = MIN(player->respawn_timer, 1);
			*wait = 0;
			*due = RESPAWN_DUE;
		}
		/* (a quiet death asked for that never came is not some later one's) */
		else if (*wait == 0)
			quiet_death[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)] = NONE;
	}
}

static void command_end(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	if (game_engine_showing_postgame())
	{
		answer(source, line, FALSE, "the game is over already");
		return;
	}
	if (!strcmp(cmd->word[0], "round") && ae_round_on())
	{
		char text[160];
		boolean ok = ae_round_dev_round("end", text, sizeof text);

		answer(source, line, ok, "%s", text);
		if (ok)
			tell_players("DEV: the host ended the round");
		return;
	}
	if (!strcmp(cmd->word[0], "round"))
	{
#ifdef HALO_GAME_BROWSER
		if (!game_engine || game_engine->type != game_engine_bomb || !game_engine_bomb_rounds())
		{
			answer(source, line, FALSE, "this gametype has no rounds (end game ends it)");
			return;
		}
		ae_bomb_snd_round_won(0);
		answer(source, line, TRUE, "round ended, won by red");
		tell_players("DEV: the host ended the round");
#else
		/* (no bomb engine on this platform: no round games to end) */
		answer(source, line, FALSE, "this gametype has no rounds (end game ends it)");
#endif
		return;
	}
	/* (a round mode's end is the host's whole game, not a round's) */
	if (ae_round_on())
		game_engine_end_game_final();
	else
		game_engine_end_game();
	answer(source, line, TRUE, "game ended");
	tell_players("DEV: the host ended the game");
}

/* ---------- seat */

/* `seat [driver|gunner|passenger]`: the host sits in the nearest vehicle's first free seat of that kind (driver when none is
named): a vehicle's gun, reticle and view can be tested without driving there */
boolean ae_bots_marks_ride(struct player_datum const *marker);
/* (ae_bots_marks.inc) every bot's call (a ping, NEED A RIDE) ended; how many stood */
long ae_bots_marks_clear(void);
/* (ae_bots_fireteam.inc) a leader's REGROUP: 1 when the squad, formed, was let go to play free */
int ae_bots_fireteam_regroup(long fireteam);

/* call ride: the player makes the wheel's NEED A RIDE call, as the wheel does on the host (a bot driver or a bot to an
empty vehicle comes); the TEST RUN and the bot scorecard's ride scene */
static void command_call(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	long player_index = me();

	if (player_index == NONE || living_unit(player_index) == NONE)
	{
		answer(source, line, FALSE, "no living player to call");
		return;
	}
	/* (rc12 call tone <kind>: a mark's tone as a mark of that kind sounds it, MARK PING SOUND's; call horn: the vehicle
	the host drives honks as its driver's melee press does) */
	if (!strcmp(cmd->word[0], "tone"))
	{
		ae_marks_tone(!strcmp(cmd->word[1], "enemy") ? AE_MARK_KIND_ENEMY : !strcmp(cmd->word[1], "item") ? AE_MARK_KIND_ITEM :
			AE_MARK_KIND_PLACE);
		answer(source, line, TRUE, "the %s mark's tone called", cmd->word[1]);
		return;
	}
	if (!strcmp(cmd->word[0], "horn"))
	{
		struct object_datum *unit = object_try_and_get_and_verify_type(living_unit(player_index), _object_mask_unit);

		if (!unit || unit->object.parent_object_index == NONE)
		{
			answer(source, line, FALSE, "not in a vehicle");
			return;
		}
		ae_horn_honk_heard(unit->object.parent_object_index, TRUE);
		answer(source, line, TRUE, "the vehicle's horn pressed (a Covenant vehicle has none)");
		return;
	}
	if (!strcmp(cmd->word[0], "bots"))
	{
		struct data_iterator iterator;
		struct player_datum *player;
		int calls = 0;

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			long unit_index = living_unit(iterator.datum_index);

			if (unit_index == NONE || player->team_index != player_get(player_index)->team_index ||
				!ae_obj_player_is_bot(iterator.datum_index))
			{
				continue;
			}
			calls += ae_mark_calls_bot_call(DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index), AE_WHEEL_DEFEND,
				AE_MARK_KIND_PLACE, &object_get(unit_index)->object.position) ? 1 : 0;
		}
		answer(source, line, (boolean)(calls > 0), calls ? "%d bot calls made" : "no bot on your team could call (%d)", calls);
		return;
	}
	if (!ae_bots_marks_ride(player_get(player_index)))
	{
		answer(source, line, FALSE, "no ride: no vehicle or bot near, no teams, or bot vehicles off");
		return;
	}
	answer(source, line, TRUE, "ride called");
}

/* the nearest vehicle to the host's unit with a free seat of that kind: it and the seat, NONE when none */
static long free_seat_nearby(long host_unit, char const *kind, short *found_seat)
{
	long nearest = NONE;
	real nearest_distance = 0.0f;
	struct object_iterator vehicles;

	object_iterator_new(&vehicles, _object_mask_vehicle, 0);
	while (object_iterator_next(&vehicles))
	{
		real distance = distance_squared3d(&object_get(host_unit)->object.position,
			&object_get(vehicles.index)->object.position);
		short seat, seats = unit_definition_get(object_get(vehicles.index)->definition_index)->unit.seats.count;

		if (nearest != NONE && distance >= nearest_distance)
			continue;
		for (seat = 0; seat < seats; seat++)
		{
			boolean wanted = (boolean)ae_dev_cmd_seat_wanted(kind, unit_seat_is_driver(vehicles.index, seat) ? 1 : 0,
				unit_seat_is_gunner(vehicles.index, seat) ? 1 : 0);

			if (wanted && !unit_seat_filled(vehicles.index, seat))
			{
				nearest = vehicles.index;
				nearest_distance = distance;
				*found_seat = seat;
				break;
			}
		}
	}
	return nearest;
}

static long last_actor_placed(void);

static void command_seat(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	long host_unit = living_unit(me()), unit_index = host_unit, vehicle;
	short seat = 0;
	char const *kind = cmd->words > 0 ? cmd->word[0] : "driver";

	/* (`seat <kind> actor`: the AI the last `actor` placed takes the seat, a level's marine at a vehicle's gun for the
	squad's MOUNT to ask out) */
	if (cmd->words == 2 && !strcmp(cmd->word[1], "actor"))
	{
		unit_index = last_actor_placed();
		if (unit_index == NONE)
		{
			answer(source, line, FALSE, "no living actor placed (place one first: actor <variant>)");
			return;
		}
	}
	else if (cmd->words == 2)
	{
		/* (another player's unit takes the seat; the vehicle is the nearest to the host) */
		unit_index = named_unit(cmd->word[1]);
		if (unit_index == NONE && host_unit != NONE)
		{
			if (!wait_for_player(line, source))
				answer(source, line, FALSE, "no living player %s", cmd->word[1]);
			return;
		}
	}
	if (unit_index == NONE || host_unit == NONE)
	{
		answer(source, line, FALSE, "no living player to seat");
		return;
	}
	vehicle = free_seat_nearby(host_unit, kind, &seat);
	if (vehicle == NONE)
	{
		answer(source, line, FALSE, "no vehicle with a free %s seat in the game (spawn one: spawn <vehicle> here)", kind);
		return;
	}
	if (!unit_enter_seat(unit_index, vehicle, seat))
	{
		answer(source, line, FALSE, "could not seat the player as the %s of %s", kind,
			tag_get_name(object_get(vehicle)->definition_index));
		return;
	}
	answer(source, line, TRUE, "seated as the %s of %s (seat %d)", kind, tag_get_name(object_get(vehicle)->definition_index),
		(int)seat);
}

/* ---------- ride */

/* ride: the host stands on the nearest vehicle of the named kind, or one
made ahead; the bots expose no command helper for a forced line or circle,
so the requested path is named in the answer but not faked. */
static void command_ride(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char error[160];
	char const *kind = cmd->words > 0 ? cmd->word[0] : "warthog";
	char const *path = cmd->words > 1 ? cmd->word[1] : "circle";
	long definition_index, unit_index = living_unit(me()), vehicle_index = NONE;
	real nearest = 0.0f;
	struct object_iterator vehicles;
	real_point3d at;
	real_vector3d forward, up;

	if (unit_index == NONE)
	{
		answer(source, line, FALSE, "no living player to place");
		return;
	}
	if (!vehicle_riding_enabled())
	{
		answer(source, line, FALSE, "vehicle riding is off (TEST RUN: set network.vehicle_riding true)");
		return;
	}
	definition_index = find_tag(VEHICLE_DEFINITION_TAG, kind, "vehicle", error, sizeof error);
	if (definition_index == NONE)
	{
		answer(source, line, FALSE, "%s", error);
		return;
	}
	object_iterator_new(&vehicles, _object_mask_vehicle, 0);
	while (object_iterator_next(&vehicles))
	{
		real distance;

		if (object_get(vehicles.index)->definition_index != definition_index)
			continue;
		distance = distance_squared3d(&object_get(unit_index)->object.position,
			&object_get(vehicles.index)->object.position);
		if (vehicle_index == NONE || distance < nearest)
		{
			vehicle_index = vehicles.index;
			nearest = distance;
		}
	}
	if (vehicle_index == NONE)
	{
		ahead_of(unit_index, SPAWN_AHEAD, &at, &forward);
		vehicle_index = make_object(definition_index, &at, &forward);
		if (vehicle_index == NONE)
		{
			answer(source, line, FALSE, "%s could not be made", tag_get_name(definition_index));
			return;
		}
	}
	if (object_get(unit_index)->object.parent_object_index != NONE)
		unit_exit_seat_end(unit_index);
	at = object_get(vehicle_index)->object.bounding_sphere_center;
	at.z += object_get(vehicle_index)->object.bounding_sphere_radius + 0.1f;
	forward = object_get(unit_index)->object.forward;
	up = object_get(unit_index)->object.up;
	object_set_position(unit_index, &at, &forward, &up);
	answer(source, line, TRUE, "placed on %s for %s (steady movement has no DEV helper)",
		last_name(tag_get_name(definition_index)), path);
}

/* ---------- flag */

static void command_flag(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	long unit_index = living_unit(me()), weapon_index, team;
	real_point3d stand, at;
	real_vector3d forward;
	boolean handled, ours = !strcmp(cmd->word[0], "ours");
	char const *what = cmd->word[1];
	struct weapon_datum *weapon;

	if (!game_engine || game_engine->type != game_engine_ctf)
	{
		answer(source, line, FALSE, "capture the flag games only");
		return;
	}
	if (hosting() || network_game_distributed_client())
	{
		answer(source, line, FALSE, "a local game only");
		return;
	}
	if (unit_index == NONE)
	{
		answer(source, line, FALSE, "no living player to put the flag by");
		return;
	}
	team = ours ? player_get(me())->team_index : (player_get(me())->team_index + 1) % 2;
	if (!ae_bots_ctf_flag(team, &weapon_index, &stand, &handled) || weapon_index == NONE || !weapon_try_and_get(weapon_index))
	{
		answer(source, line, FALSE, "no %s flag in this game", ours ? "own" : "enemy");
		return;
	}
	weapon = weapon_get(weapon_index);
	/* (held by someone: dropped where they stand first, as a death drops it) */
	if (weapon->object.parent_object_index != NONE && !unit_drop_weapon(weapon->object.parent_object_index, weapon_index))
	{
		answer(source, line, FALSE, "the flag could not be taken from its carrier");
		return;
	}
	if (!strcmp(what, "home"))
	{
		answer(source, line, ae_dev_ctf_flag_set(team, FALSE), "the %s flag is home", ours ? "own" : "enemy");
		return;
	}
	if (!strcmp(what, "carry"))
	{
		short slot, held = 0;
		struct unit_datum *unit;

		/* (ours: the nearest enemy carries it, as a thief would: a dummy or runner first, once it stands at its spot) */
		if (ours)
		{
			long carrier = NONE;

			if (ae_dev_dummy_count())
			{
				/* (a dummy still joining or on its way to its spot: the line waits for it) */
				if (ae_dev_dummy_coming())
				{
					if (wait_for_player(line, source))
						return;
				}
				else
					carrier = god_target("dummy");
				if (carrier != NONE && game_engine_has_teams() &&
					player_get(carrier)->team_index == player_get(me())->team_index)
				{
					carrier = NONE;
				}
			}
			if (carrier == NONE)
				carrier = god_target("enemy");
			unit_index = living_unit(carrier);
			if (unit_index == NONE)
			{
				answer(source, line, FALSE, "no living enemy to carry your flag (dummy 1 3 first)");
				return;
			}
		}
		unit = unit_get(unit_index);
		for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
			held += unit->unit.weapon_object_indices[slot] != NONE;
		if (held >= 2)
			unit_drop_current_weapon(unit_index, TRUE);
		object_get_origin(unit_index, &at);
		object_set_position(weapon_index, &at, global_forward3d, global_up3d);
		if (!unit_add_weapon_to_inventory(unit_index, weapon_index, _unit_add_weapon_normal))
		{
			answer(source, line, FALSE, "the flag could not be taken up");
			return;
		}
		answer(source, line, TRUE, ours ? "the nearest enemy carries your flag" : "you carry the enemy flag");
		return;
	}
	if (!strcmp(what, "stand"))
	{
		/* (loose on its own stand, as a carrier that died there would leave it) */
		at = stand;
		at.z += 0.3f;
	}
	else if (!strcmp(what, "here"))
		object_get_origin(unit_index, &at);
	else
		ahead_of(unit_index, SPAWN_AHEAD, &at, &forward);
	object_set_position(weapon_index, &at, global_forward3d, global_up3d);
	if (!ae_dev_ctf_flag_set(team, TRUE))
	{
		answer(source, line, FALSE, "no %s flag in this game", ours ? "own" : "enemy");
		return;
	}
	/* (as if its carrier had died there: loose, handled, its return time from now) */
	weapon = weapon_get(weapon_index);
	weapon->item.last_owned_time = game_time_get();
	SET_FLAG(weapon->weapon.flags, _weapon_runtime_game_engine_active_bit, TRUE);
	answer(source, line, TRUE, "the %s flag lies %s at %.1f %.1f %.1f", ours ? "own" : "enemy",
		!strcmp(what, "here") ? "at your feet" : !strcmp(what, "stand") ? "on its stand" : "ahead", at.x, at.y, at.z);
}

/* ---------- god */

/* the player `god` protects, NONE for nobody (this game only) */
static long god_player = NONE;

/* the player a command names: me, mate, enemy or dummy (the nearest living one), an absolute index, or the start of a name (any
case) */
static long god_target(char const *who)
{
	struct data_iterator iterator;
	struct player_datum *player;
	size_t length = strlen(who);

	boolean mate = !strcmp(who, "mate"), enemy = !strcmp(who, "enemy"), dummy = !strcmp(who, "dummy");
	long best = NONE;
	real best_distance = 0.0f;

	if (!strcmp(who, "me"))
		return me();
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		size_t letter;
		boolean named = length > 0;

		if (mate || enemy || dummy)
		{
			/* (the nearest living teammate, enemy or dummy of the host's player) */
			struct player_datum *mine = me() != NONE ? player_try_and_get(me()) : NULL;
			long unit_index = living_unit(iterator.datum_index);
			real distance;

			/* (a bot on its way out of the game, as the last test's dummy after a reset, is nobody's target) */
			if (player->quit_out_of_game_time != NONE || player->quit_out_of_game)
				continue;
			if (!mine || iterator.datum_index == me() || unit_index == NONE || living_unit(me()) == NONE ||
				(dummy ? !ae_dev_dummy_player(iterator.datum_index) : mate ? player->team_index != mine->team_index :
				(game_engine_has_teams() && player->team_index == mine->team_index)))
			{
				continue;
			}
			distance = distance_squared3d(&object_get(living_unit(me()))->object.position,
				&object_get(unit_index)->object.position);
			if (best == NONE || distance < best_distance)
			{
				best = iterator.datum_index;
				best_distance = distance;
			}
			continue;
		}

		if (who[0] >= '0' && who[0] <= '9')
		{
			if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == (long)atol(who))
				return iterator.datum_index;
			continue;
		}
		for (letter = 0; named && letter < length; letter++)
		{
			char a = letter < 11 && player->name[letter] < 128 ? (char)player->name[letter] : 0, b = who[letter];

			if (a >= 'A' && a <= 'Z')
				a = (char)(a - 'A' + 'a');
			if (b >= 'A' && b <= 'Z')
				b = (char)(b - 'A' + 'a');
			named = a == b;
		}
		if (named)
			return iterator.datum_index;
	}
	return best;
}

static void command_god(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *who = cmd->words ? cmd->word[0] : "me";
	char name[16];
	long target;
	int index;

	if (!strcmp(who, "off"))
	{
		god_player = NONE;
		answer(source, line, TRUE, "god off");
		platform_log("dev: god off");
		tell_players("DEV: the host ended god mode");
		return;
	}
	target = god_target(who);
	if (target == NONE || !player_try_and_get(target))
	{
		answer(source, line, FALSE, "no player %s", who);
		return;
	}
	for (index = 0; index < 11 && player_get(target)->name[index]; index++)
		name[index] = player_get(target)->name[index] < 128 && player_get(target)->name[index] >= 32 ?
			(char)player_get(target)->name[index] : '?';
	name[index] = 0;
	god_player = target;
	answer(source, line, TRUE, "god on for %s (god off ends it)", name);
	platform_log("dev: god on for %s", name);
	tell_players("DEV: the host made %s unhurtable", name);
}

/* ---------- medal */

static void command_medal(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *who = cmd->words > 1 ? cmd->word[1] : "me";
	long target = god_target(who);
	char name[16];
	int index, given;

	if (target == NONE || !player_try_and_get(target))
	{
		answer(source, line, FALSE, "no player %s", who);
		return;
	}
	for (index = 0; index < 11 && player_get(target)->name[index]; index++)
		name[index] = player_get(target)->name[index] < 128 && player_get(target)->name[index] >= 32 ?
			(char)player_get(target)->name[index] : '?';
	name[index] = 0;
	given = ae_medals_dev_grant(target, (int)cmd->number);
	if (given == 0)
		answer(source, line, FALSE, "no medal %s", cmd->word[0]);
	else if (given < 0)
		answer(source, line, FALSE, given == -1 ? "only the host's game gives medals" : "no player %s", who);
	else
	{
		answer(source, line, TRUE, "medal %s given to %s (player %ld)", cmd->word[0], name,
			(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(target));
		tell_players("DEV: the host gave %s a medal", name);
	}
}

/* firefight start [<map>] [<variant>]: the game started as a TEST RUN's setup starts one (debug.network_test "local:<map>:<variant>",
read again by network_test_restart), from the main menu: a game running goes there first */
static void command_firefight(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char map[64] = "";
	char value[160];
	char const *variant = "firefight";

	if (!_stricmp(cmd->word[0], "objective"))
	{
		char text[160];
		boolean done = firefight_active() && ae_pve_objective_reward_dev(cmd->words >= 3 ? cmd->word[2] : NULL, text, (long)sizeof text);

		answer(source, line, done, "%s", done ? text : "firefight objective reward: no Firefight game is played here, or its score is off");
		return;
	}
	if (!_stricmp(cmd->word[0], "wave") || !_stricmp(cmd->word[0], "clear") || !_stricmp(cmd->word[0], "skull") ||
		!_stricmp(cmd->word[0], "rack") || !_stricmp(cmd->word[0], "win"))
	{
		boolean done = !_stricmp(cmd->word[0], "wave") ? firefight_dev_wave((short)cmd->number) :
			!_stricmp(cmd->word[0], "clear") ? firefight_dev_clear() : !_stricmp(cmd->word[0], "win") ? firefight_dev_win() :
			!_stricmp(cmd->word[0], "rack") ? firefight_dev_rack() : firefight_dev_skull(cmd->word[1]);

		if (done)
			answer(source, line, TRUE, "firefight %s done", cmd->word[0]);
		else
			answer(source, line, FALSE, "firefight %s: no Firefight game is played here (or no such skull)", cmd->word[0]);
		return;
	}

	if (cmd->words >= 2)
		snprintf(map, sizeof(map), "%s", cmd->word[1]);
	else if (game_in_progress() && !main_menu_is_active() && global_scenario_try_and_get())
	{
		char const *name = tag_get_name(global_scenario_index);
		char const *leaf = name ? strrchr(name, '\\') : NULL;

		snprintf(map, sizeof(map), "%s", leaf ? leaf + 1 : name ? name : "");
	}
	if (cmd->words >= 3)
		variant = cmd->word[2];
	if (!map[0])
	{
		answer(source, line, FALSE, "firefight start <map> [<variant>]: no map is being played");
		return;
	}
	snprintf(value, sizeof(value), "local:%s:%s", map, variant);
	if (!config_set("debug.network_test", value) || !config_set("debug.network_test_local_players", "1") ||
		!config_set("debug.network_test_gametype", "") || !config_set("debug.ae_test_screen", "0") ||
		!config_set("debug.network_test_start", "0"))
	{
		answer(source, line, FALSE, "firefight: the settings could not be set");
		return;
	}
	network_test_restart();
	if (!main_menu_is_active())
		main_goto_main_menu();
	answer(source, line, TRUE, "firefight %s on %s starts from the main menu", variant, map);
}

/* range [<profile>]: the firing range, played alone from the menus (firing_range.c); the profile is the Tag Injector folder whose
weapons and AI it lays out, ae_dev (the one `inject take` fills) when none is named */
static void command_range(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *profile = cmd->words >= 1 ? cmd->word[0] : "ae_dev";
	char why[120];

	if (!ae_campaign_range_map(why, (int)sizeof(why)))
	{
		answer(source, line, FALSE, "range: not opened, %s", why);
		return;
	}
	if (game_in_progress() && !main_menu_is_active())
	{
		answer(source, line, FALSE, "range: from the menus only (leave this game first)");
		return;
	}
	firing_range_request(profile);
	if (!ae_campaign_start_range(main_get_difficulty()))
	{
		ae_range_cancel();
		answer(source, line, FALSE, "range: not opened, no profile for player 1");
		return;
	}
	answer(source, line, TRUE, "the firing range starts with the profile %s", profile);
}

static int god_protects(long object_index);

/* the player whose unit, or something the unit carries, object_index is (as god's protection reads it), NONE for none */
static long hit_player(long object_index)
{
	long depth, player_index;

	for (depth = 0; object_index != NONE && depth < 8; depth++)
	{
		player_index = player_index_from_unit_index(object_index);
		if (player_index != NONE)
			return player_index;
		object_index = object_get(object_index)->object.parent_object_index;
	}
	return NONE;
}

int ae_dev_cmd_god_protects(long object_index)
{
	int protects = god_protects(object_index);

	/* (DEV MODE's event stream: a hit on a player, and whether god took it, for the effect expects of `god` and
	`unseen` (tools/ae_test/expect.py's hurt rule); nothing while the stream is off) */
	if (ae_dev_events_on())
	{
		long player_index = hit_player(object_index);

		if (player_index != NONE)
			ae_dev_event("hurt", "\"player\":%d,\"blocked\":%d", (int)DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index),
				protects ? 1 : 0);
	}
	return protects;
}

static int god_protects(long object_index)
{
	long player_index;
	long depth;

	if (god_player == NONE)
		return FALSE;
	/* (DEV MODE turned off, the game over or gone: the protection ends) */
	if (!ae_dev_mode_on() || !(game_engine_running() || game_in_progress()) || game_engine_game_over() ||
		!player_try_and_get(god_player))
	{
		platform_log("dev: god ended: dev mode %d, game running %d, game over %d", (int)ae_dev_mode_on(),
			(int)(game_engine_running() || game_in_progress()), (int)game_engine_game_over());
		god_player = NONE;
		return FALSE;
	}
	/* (a shot that lands on something the player carries, the weapon in hand or on the back, hurts the one who
	carries it: the hit object's parents count too. Their vehicle is a parent of theirs, not the other way round,
	so it still takes its own hits) */
	for (depth = 0; object_index != NONE && depth < 8; depth++)
	{
		player_index = player_index_from_unit_index(object_index);
		if (player_index != NONE && player_index == god_player)
			return TRUE;
		object_index = object_get(object_index)->object.parent_object_index;
	}
	return FALSE;
}

/* the player `unseen` hides from the bots, NONE for nobody (this game only) */
static long unseen_player = NONE;

/* whether `unseen` has the campaign AI's invisible-player switch on (the AI there is the level's actors, not bots) */
static boolean unseen_ai_on = FALSE;

static void unseen_ai_set(boolean on)
{
	if (on)
	{
		ai_debug.invisible_player = TRUE;
		unseen_ai_on = TRUE;
	}
	else if (unseen_ai_on)
	{
		ai_debug.invisible_player = FALSE;
		unseen_ai_on = FALSE;
	}
}

/* replay list|status|info <n>|play <n> and the playback's controls: eyes, free, behind, cinematic, pause, speed, seek, skip, stop */
/* the test recordings `replay stage` makes: a header and no records, of a network version no build plays (they list, and say they were
recorded by an older version), named for them */
#define REPLAY_STAGED_TAG "_theatertest"
#define REPLAY_STAGED_MOST 8
#define REPLAY_STAGED_HEADER_SIZE 384

static void staged_put(unsigned char *at, unsigned long value)
{
	at[0] = (unsigned char)value;
	at[1] = (unsigned char)(value >> 8);
	at[2] = (unsigned char)(value >> 16);
	at[3] = (unsigned char)(value >> 24);
}

/* their own earlier ones removed, then `count` made: how many, -1 when one could not be */
static long replay_stage(long count)
{
	static char names[64][NETWORK_REPLAY_NAME_SIZE];
	char folder[512];
	long listed, index, staged = 0;

	if (count < 0 || count > REPLAY_STAGED_MOST)
		return -1;
	network_replay_folder(folder, sizeof(folder));
	posix_make_directory(folder);
	listed = network_replay_list(names, NUMBEROF(names));
	for (index = 0; index < listed; index++)
	{
		if (strstr(names[index], REPLAY_STAGED_TAG))
			network_replay_delete(names[index]);
	}
	for (index = 1; index <= count; index++)
	{
		unsigned char header[REPLAY_STAGED_HEADER_SIZE];
		char name[NETWORK_REPLAY_NAME_SIZE], path[512 + NETWORK_REPLAY_NAME_SIZE];
		FILE *file;

		memset(header, 0, sizeof(header));
		memcpy(header, "OCREPLAY", 8);
		staged_put(header + 8, 5);
		/* (network version 1: no build plays it) */
		staged_put(header + 12, 1);
		staged_put(header + 28, REPLAY_STAGED_HEADER_SIZE);
		staged_put(header + 32, (unsigned long)(1767268800UL + (unsigned long)index * 3600UL));
		snprintf((char *)header + 40, 128, "levels\\test\\bloodgulch\\bloodgulch");
		snprintf((char *)header + 168, 16, "slayer");
		staged_put(header + 280, (unsigned long)(75 * index * TICKS_PER_SECOND));
		snprintf((char *)header + 288, 64, "THEATER TEST %ld", index);
		snprintf((char *)header + 352, 32, "TEST");
		/* (a stamp of a day far back: a real recording stays above them in the list) */
		snprintf(name, sizeof(name), "20260101-1200%02ld_theatertest%ld.ocreplay", index, index);
		snprintf(path, sizeof(path), "%s/%s", folder, name);
		file = fopen(path, "wb");
		if (!file)
			return -1;
		if (fwrite(header, sizeof(header), 1, file) != 1)
		{
			fclose(file);
			return -1;
		}
		fclose(file);
		staged++;
	}
	return staged;
}

/* replay list|status|info <n>|play <n>|keep [<n>]|unkeep <n>|kept <n>|stage <0-8> and the playback's controls: eyes, free, behind, cinematic, pause, speed, seek,
skip, stop. The playback is Content Evolved's (network_replay_playback.c): its controls are its own, these do what its buttons do
(ae_replay_theater.inc) */
static void command_replay(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	static char names[64][NETWORK_REPLAY_NAME_SIZE];
	char const *verb = cmd->word[0];
	char why[96];

	if (!strcmp(verb, "list"))
	{
		char text[220];
		long count = network_replay_list(names, NUMBEROF(names)), index;
		int used = snprintf(text, sizeof(text), "%ld recordings", count);

		for (index = 0; index < count && used > 0 && used < (int)sizeof(text); index++)
			used += snprintf(text + used, sizeof(text) - (size_t)used, "%s %ld %s", index ? "," : ":", index + 1,
				names[index]);
		answer(source, line, TRUE, "%s", text);
	}
	else if (!strcmp(verb, "status"))
	{
		if (network_replay_playing())
		{
			char text[160];

			ae_replay_theater_status(text, sizeof(text));
			answer(source, line, TRUE, "%s", text);
		}
		else if (network_replay_recording() || network_replay_recording_as_client())
			answer(source, line, TRUE, "recording (%s)", network_replay_recording() ? "as the host" : "as a client");
		else
			answer(source, line, TRUE, "not recording (network.record_replays %s)",
				config_boolean("network.record_replays") ? "on: from the next game's first tick" : "off");
	}
	else if (!strcmp(verb, "info"))
	{
		long count = network_replay_list(names, NUMBEROF(names));
		struct network_replay_info info;

		if (cmd->number > count)
		{
			answer(source, line, FALSE, "there are %ld recordings", count);
			return;
		}
		network_replay_info(names[cmd->number - 1], &info);
		/* (a file the reader refuses is an answer too: what it is) */
		if (!info.playable)
			answer(source, line, TRUE, "%s: refused: %s", names[cmd->number - 1], info.why);
		else
			answer(source, line, TRUE, "%s: %s, %s, %ld s, %lu KB%s", names[cmd->number - 1], info.map, info.variant,
				info.seconds, (unsigned long)(info.bytes / 1024), info.client ? ", a client's" : "");
	}
	else if (!strcmp(verb, "play"))
	{
		long count = network_replay_list(names, NUMBEROF(names));
		char path[512 + NETWORK_REPLAY_NAME_SIZE];
		long pick = cmd->number - 1;

		/* (newest: the newest that is not one of `replay stage`'s test recordings) */
		if (cmd->number == 0)
		{
			for (pick = 0; pick < count && strstr(names[pick], REPLAY_STAGED_TAG); pick++)
				;
			if (pick >= count)
			{
				answer(source, line, FALSE, "there is no recording but the staged test ones");
				return;
			}
		}
		if (pick >= count)
		{
			answer(source, line, FALSE, "there are %ld recordings", count);
			return;
		}
		network_replay_folder(path, 512);
		snprintf(path + strlen(path), sizeof(path) - strlen(path), "/%s", names[pick]);
		if (!network_replay_watch(path, why, sizeof(why)))
			answer(source, line, FALSE, "%s: %s", names[pick], why);
		else
			answer(source, line, TRUE, "playing %s", names[pick]);
	}
	else if (!strcmp(verb, "keep") && cmd->words == 1)
	{
		boolean kept = network_replay_keep_short();

		answer(source, line, kept, "%s", kept ? "the recording is kept however short" : "no recording is being written");
	}
	/* (keep <n>, unkeep <n>, kept <n>: recording n's KEPT mark, which the disk budget never removes a recording for) */
	else if (!strcmp(verb, "keep") || !strcmp(verb, "unkeep") || !strcmp(verb, "kept"))
	{
		long count = network_replay_list(names, NUMBEROF(names));
		long pick = cmd->number - 1;

		if (pick >= count)
			answer(source, line, FALSE, "there are %ld recordings", count);
		else if (!strcmp(verb, "kept"))
			answer(source, line, TRUE, "%s is %s", names[pick], network_replay_kept(names[pick]) ? "KEPT" : "not KEPT");
		else if (!network_replay_keep(names[pick], !strcmp(verb, "keep")))
			answer(source, line, FALSE, "%s: the mark could not be %s", names[pick], !strcmp(verb, "keep") ? "made" : "removed");
		else
			answer(source, line, TRUE, "%s is %s", names[pick], !strcmp(verb, "keep") ? "KEPT: the disk budget never removes it" : "not KEPT");
	}
	else if (!strcmp(verb, "stage"))
	{
		long made = replay_stage(cmd->number);

		if (made < 0)
			answer(source, line, FALSE, "the test recordings could not be made");
		else
			answer(source, line, TRUE, "%ld test recordings staged (their own earlier ones removed)", made);
	}
	else if (!network_replay_playing())
		answer(source, line, FALSE, "no replay is playing");
	/* (the view, the clock and a seek act on a game that has loaded: refused till then, so a TEST RUN setup line is
	sent again rather than answered and dropped) */
	else if (network_replay_playback_starting() && strcmp(verb, "status") && strcmp(verb, "stop"))
		answer_not_yet(source, line, "the replay is still loading");
	else
	{
		struct ae_replay_theater_state state;
		char text[240];

		/* (a view asked for while a seek plays to its second: given once it is there, so a TEST RUN's scene opens on that
		second) */
		ae_replay_theater_read(&state);
		if (state.seeking && (!strcmp(verb, "eyes") || !strcmp(verb, "free") || !strcmp(verb, "behind") ||
			!strcmp(verb, "cinematic")))
		{
			answer_not_yet(source, line, "the replay is still seeking");
			return;
		}
		why[0] = 0;
		if ((!strcmp(verb, "eyes") && !ae_replay_theater_eyes(cmd->word[1], why, sizeof(why))) ||
			(!strcmp(verb, "free") && !ae_replay_theater_view(AE_REPLAY_VIEW_FREE, why, sizeof(why))) ||
			(!strcmp(verb, "behind") && !ae_replay_theater_view(AE_REPLAY_VIEW_BEHIND, why, sizeof(why))) ||
			(!strcmp(verb, "cinematic") && !ae_replay_theater_view(AE_REPLAY_VIEW_CINEMATIC, why, sizeof(why))) ||
			(!strcmp(verb, "pause") && !ae_replay_theater_pause(TRUE, why, sizeof(why))) ||
			(!strcmp(verb, "speed") && !ae_replay_theater_speed(cmd->number, why, sizeof(why))) ||
			(!strcmp(verb, "seek") && !ae_replay_theater_seek(cmd->number, why, sizeof(why))) ||
			(!strcmp(verb, "skip") && !ae_replay_theater_seek(state.position_seconds +
				(!strcmp(cmd->word[1], "ahead") ? 10 : -10), why, sizeof(why))))
		{
			answer(source, line, FALSE, "%s", why[0] ? why : "the command was refused");
			return;
		}
		if (!strcmp(verb, "stop"))
		{
			ae_replay_theater_leave(why, sizeof(why));
			answer(source, line, TRUE, "the replay ends");
			return;
		}
		ae_replay_theater_status(text, sizeof(text));
		answer(source, line, TRUE, "%s", text);
	}
}

static void command_unseen(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *who = cmd->words ? cmd->word[0] : "me";
	char name[16];
	long target;
	int index;

	if (!strcmp(who, "off"))
	{
		unseen_player = NONE;
		unseen_ai_set(FALSE);
		answer(source, line, TRUE, "unseen off");
		platform_log("dev: unseen off");
		tell_players("DEV: the host ended unseen");
		return;
	}
	target = god_target(who);
	if (target == NONE || !player_try_and_get(target))
	{
		answer(source, line, FALSE, "no player %s", who);
		return;
	}
	for (index = 0; index < 11 && player_get(target)->name[index]; index++)
		name[index] = player_get(target)->name[index] < 128 && player_get(target)->name[index] >= 32 ?
			(char)player_get(target)->name[index] : '?';
	name[index] = 0;
	unseen_player = target;
	/* (a campaign level: the actors stop seeing every player, the level's switch has no per-player form) */
	unseen_ai_set((boolean)!game_engine_running());
	answer(source, line, TRUE, "unseen on for %s: the bots do not see them (unseen off ends it)", name);
	platform_log("dev: unseen on for %s", name);
	tell_players("DEV: the host hid %s from the bots", name);
}

/* split join|leave <2-4>: that controller's split screen player joins the game in progress or leaves it */
static void command_split(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	short controller = (short)cmd->number;

	if (!strcmp(cmd->word[0], "pad"))
	{
		ae_split_join_stage_pad(controller);
		answer(source, line, TRUE, "split pad: controller %d counts as a pad", controller + 1);
		return;
	}
	if (!strcmp(cmd->word[0], "force"))
	{
		struct ae_result forced = ae_lobby_join_controller(controller);

		if (forced.ok)
			answer(source, line, TRUE, "split force: controller %d's request was sent", controller + 1);
		else
			answer(source, line, FALSE, "split force: controller %d's request was refused: %s", controller + 1,
				forced.reason[0] ? forced.reason : "no reason given");
		return;
	}
	if (!strcmp(cmd->word[0], "card"))
	{
		ae_split_join_stage_pad(controller);
		if (ae_split_join_card_stage(controller))
			answer(source, line, TRUE, "split card: controller %d's join card is up", controller + 1);
		else
			answer(source, line, FALSE, "split card: this game shows no join card (a multiplayer game under way)");
		return;
	}
	if (!strcmp(cmd->word[0], "join"))
	{
		int reason = ae_split_join_request(controller, TRUE);

		if (reason)
			answer(source, line, TRUE, "split join refused: %s", ae_split_join_words(reason));
		else
			answer(source, line, TRUE, "split join: controller %d asked the host for a player", controller + 1);
		return;
	}
	if (ae_split_leave_request(controller))
		answer(source, line, FALSE, "split leave: controller %d has no player to take out", controller + 1);
	else
		answer(source, line, TRUE, "split leave: controller %d's player leaves", controller + 1);
}

long ae_dev_cmd_unseen_player(void)
{
	if (unseen_player == NONE)
		return NONE;
	/* (DEV MODE turned off, the game over or gone, the player gone: it ends) */
	if (!ae_dev_mode_on() || !(game_engine_running() || game_in_progress()) || game_engine_game_over() ||
		!player_try_and_get(unseen_player))
	{
		platform_log("dev: unseen ended: dev mode %d, game running %d, game over %d", (int)ae_dev_mode_on(),
			(int)(game_engine_running() || game_in_progress()), (int)game_engine_game_over());
		unseen_player = NONE;
		unseen_ai_set(FALSE);
		return NONE;
	}
	return unseen_player;
}

/* roundcard won|lost|tied [reason]: the round card on the local views (ae_round_card.h) */
static void command_roundcard(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char text[160];
	char verdict[AE_DEV_CMD_WORD];
	size_t at;
	boolean ok;

	/* (the words match without case: the card's own lowercase) */
	for (at = 0; cmd->word[0][at] && at < sizeof(verdict) - 1; at++)
		verdict[at] = (char)tolower((unsigned char)cmd->word[0][at]);
	verdict[at] = 0;
	ok = ae_round_card_dev_stage(verdict, cmd->words > 1 ? cmd->word[1] : "", text, sizeof text);
	answer(source, line, ok, "%s", text);
}

/* record_medals <kinds> [<seed>] [page 1-7] [counted <n>] [kinds <1-7>] [ring <kind>]: SERVICE RECORD on a made-up player, in a
record of its own (ae_screen_record.h); ring rings that kind's column on the window's MODES */
static void command_record_medals(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char text[200];
	boolean ok = (boolean)ae_screen_record_dev((int)cmd->number, cmd->seed, (int)cmd->position[0], (long)cmd->position[1],
		(int)cmd->position[2], text, (int)sizeof(text));
	/* (the record's kinds in their AE_RS_KIND_* order) */
	static char const *const kinds[] = { "slayer", "flag", "ball", "hill", "race", "bomb", "other" };
	int at, kind, letter;

	for (at = 1; ok && at + 1 < cmd->words; at++)
		for (kind = 0; kind < (int)(sizeof(kinds) / sizeof(kinds[0])) && !strcmp(cmd->word[at], "ring"); kind++)
		{
			for (letter = 0; kinds[kind][letter] && tolower((unsigned char)cmd->word[at + 1][letter]) == kinds[kind][letter]; letter++)
				;
			if (kinds[kind][letter] || cmd->word[at + 1][letter])
				continue;
			if (!ae_screen_record_window_ring_kind(kind))
			{
				ok = FALSE;
				snprintf(text, sizeof(text), "%s", "ring needs the detail window on MODES (page 4)");
			}
		}

	answer(source, line, ok, "%s", text);
}

/* pgcr_demo <4v4|8v8|ffa8> [slayer|flag|ball|hill|race|bomb] [details]: a made-up post-game report on the player of slot 3, its DETAILS
page open when asked (ae_screen_pgcr.h) */
static void command_pgcr_demo(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char text[200], mode[AE_DEV_CMD_WORD];
	int details = 0, at;

	mode[0] = 0;
	for (at = 1; at < cmd->words; at++)
	{
		if (!strcmp(cmd->word[at], "details"))
			details = 1;
		else
			snprintf(mode, sizeof(mode), "%s", cmd->word[at]);
	}
	answer(source, line, (boolean)ae_screen_pgcr_dev(cmd->word[0], mode, details, text, (int)sizeof(text)), "%s", text);
}

/* the round modes' commands (ae_round.h): round end|next|live, zone now|small|off, down <player> [here], revive <player> */
static void command_round(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char text[160];
	boolean ok;

	switch (cmd->id)
	{
	case AE_DEV_CMD_ROUND:
		ok = ae_round_dev_round(cmd->word[0], text, sizeof text);
		break;
	case AE_DEV_CMD_ZONE:
		if (cmd->words == 2)
		{
			/* (zone look a|b: this machine's drawing alone) */
			ae_zone_world_set_look(cmd->word[1][0]);
			snprintf(text, sizeof text, "the zone's edge is drawn as the %s here", cmd->word[1][0] == 'a' ? "energy wall (a)" :
				"light curtain (b)");
			answer(source, line, TRUE, "%s", text);
			return;
		}
		ok = ae_round_dev_zone(cmd->word[0], text, sizeof text);
		break;
	case AE_DEV_CMD_DOWN:
		ok = ae_round_dev_down(cmd->word[0], cmd->words == 2, text, sizeof text);
		break;
	default:
		ok = ae_round_dev_revive(cmd->word[0], text, sizeof text);
		break;
	}
	answer(source, line, ok, "%s", text);
	if (ok)
		tell_players("DEV: %s", text);
}

/* the running engine's score setter, NULL when it has none */
static void (*score_setter(void))(long, boolean, long)
{
	if (!game_engine)
		return NULL;
	switch (game_engine->type)
	{
	case game_engine_slayer:
		return ae_dev_slayer_score_set;
	case game_engine_oddball:
		return ae_dev_oddball_score_set;
	case game_engine_ctf:
		return ae_dev_ctf_score_set;
	case game_engine_king:
		return ae_dev_king_score_set;
	case game_engine_bomb:
		return ae_dev_bomb_score_set;
	default:
		return NULL;
	}
}

/* every score of the game back to 0 */
static void scores_cleared(void)
{
	void (*set)(long, boolean, long) = score_setter();
	long slot;

	if (!set)
		return;
	for (slot = 0; slot < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; slot++)
	{
		set(slot, TRUE, 0);
		set(slot, FALSE, 0);
	}
}

/* the running engine's units for one point the score command names: King and (most) Oddball count ticks of time */
static long score_units(void)
{
	if (game_engine && game_engine->type == game_engine_king)
		return TICKS_PER_SECOND;
	if (game_engine && game_engine->type == game_engine_oddball)
		return ae_dev_oddball_score_units();
	return 1;
}

static void command_score(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	void (*set)(long, boolean, long) = score_setter();
	long player_index = me(), units = score_units(), points = cmd->number * units;
	long slot = !strcmp(cmd->word[0], "blue") ? 1 : 0;

	if (!set)
	{
		answer(source, line, FALSE, "this gametype has no score to set");
		return;
	}
	if (!strcmp(cmd->word[0], "me"))
	{
		long team_slot;

		if (player_index == NONE)
		{
			answer(source, line, FALSE, "no player here");
			return;
		}
		team_slot = player_get(player_index)->team_index;
		/* (slayer and oddball keep a player's own score beside their team's, which decides the game even in free for
		all: the team's moves with it, as the game's own scoring does; the others score by team) */
		if (game_engine->type == game_engine_slayer || game_engine->type == game_engine_oddball)
		{
			long individual = game_engine->get_player_score(player_index, _get_score_individual);
			long team = game_engine->get_player_score(player_index, _get_score_team);

			set(DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index), FALSE, points);
			set(team_slot, TRUE, team + points - individual);
		}
		else
			set(team_slot, TRUE, points);
	}
	else
		set(slot, TRUE, points);
	answer(source, line, TRUE, "%s now %ld%s", cmd->word[0], cmd->number, units > 1 ? " s" : "");
	tell_players("DEV: the host set %s's score to %ld", cmd->word[0], cmd->number);
}

/* carry_skulls <who> <n>: what a player carries in Headhunter */
static void command_carry_skulls(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	boolean wait = FALSE;
	long player_index = !strcmp(cmd->word[0], "me") ? me() : give_target(cmd->word[0], &wait);

	if (!headhunter_enabled())
		answer(source, line, FALSE, "carry_skulls: Headhunter only");
	else if (player_index == NONE || !headhunter_dev_carry(player_index, cmd->number))
		answer(source, line, FALSE, "carry_skulls: no player %s", cmd->word[0]);
	else
	{
		answer(source, line, TRUE, "%s carries %ld", cmd->word[0], cmd->number);
		tell_players("DEV: the host gave %s %ld skulls", cmd->word[0], cmd->number);
	}
}

/* viewmodel: the weapon in hand's first-person placement, live (ae_view_model.h) */
static void command_viewmodel(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	struct ae_view_model model;
	char key[AE_VIEW_MODEL_KEY];

	if (!ae_view_model_held(me(), key, sizeof key, &model))
	{
		answer(source, line, FALSE, "no weapon in hand");
		return;
	}
	if (cmd->words == 4)
	{
		model.offset[0] = cmd->position[0];
		model.offset[1] = cmd->position[1];
		model.offset[2] = cmd->position[2];
		model.scale = (float)atof(cmd->word[3]);
		if (!ae_view_model_set(key, &model))
		{
			answer(source, line, FALSE, "offsets up to %.0f either way and a scale of %.1f to %.1f", AE_VIEW_MODEL_OFFSET_MAXIMUM,
				AE_VIEW_MODEL_SCALE_MINIMUM, AE_VIEW_MODEL_SCALE_MAXIMUM);
			return;
		}
	}
	else if (cmd->words == 8 && !strcmp(cmd->word[0], "place"))
	{
		/* (the arms and gun as one piece: right, up, forward (model units), yaw, pitch, roll (degrees), scale) */
		model.place[0] = (float)atof(cmd->word[1]);
		model.place[1] = (float)atof(cmd->word[2]);
		model.place[2] = (float)atof(cmd->word[3]);
		model.turn[0] = (float)atof(cmd->word[4]);
		model.turn[1] = (float)atof(cmd->word[5]);
		model.turn[2] = (float)atof(cmd->word[6]);
		model.place_scale = (float)atof(cmd->word[7]);
		if (!ae_view_model_set(key, &model))
		{
			answer(source, line, FALSE, "moves up to %.0f either way, turns up to %.0f degrees and a scale of %.1f to %.1f",
				AE_VIEW_MODEL_PLACE_MAXIMUM, AE_VIEW_MODEL_TURN_MAXIMUM, AE_VIEW_MODEL_SCALE_MINIMUM,
				AE_VIEW_MODEL_SCALE_MAXIMUM);
			return;
		}
	}
	else if (cmd->words == 1 && !strcmp(cmd->word[0], "probe"))
	{
		ae_view_model_probe_request();
		answer(source, line, TRUE, "%s: the next frame's markers go to the log (viewmodel probe: lines)", key);
		return;
	}
	else if (cmd->words == 1 && !strcmp(cmd->word[0], "clear"))
	{
		ae_view_model_reset(key);
		ae_view_model_held(me(), key, sizeof key, &model);
	}
	else if (cmd->words == 1)
	{
		int kept = ae_view_model_save();

		answer(source, line, kept, "%s", kept ? "view_models.txt written" : "view_models.txt could not be written");
		return;
	}
	answer(source, line, TRUE, "%s: viewmodel %g %g %g %g, place %g %g %g %g %g %g %g", key, model.offset[0], model.offset[1],
		model.offset[2], model.scale, model.place[0], model.place[1], model.place[2], model.turn[0], model.turn[1],
		model.turn[2], model.place_scale == 0.0f ? 1.0f : model.place_scale);
}

/* ttk: every kill answered with the killer's time to it (ae_dev_ttk.h) */
/* botstyle: one bot's play style (ae_bots_seat.h, ae_bots_style_rules.h) */
static void command_botstyle(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	struct ae_bots_style style;
	long seat;
	int shown = 0;
	char text[400];

	if (cmd->words == 1)
	{
		ae_bots_seat_style_clear();
		answer(source, line, TRUE, "no bot has a style now");
		return;
	}
	if (cmd->words == 2 && !strcmp(cmd->word[1], "clear"))
	{
		ae_bots_seat_style_unset(cmd->number - 1);
		answer(source, line, TRUE, "bot %ld has no style now", cmd->number);
		return;
	}
	if (cmd->words >= 2)
	{
		if (!ae_bots_style_preset((int)cmd->position[0], (int)cmd->position[1], &style) ||
			!ae_bots_seat_style_set(cmd->number - 1, &style))
		{
			answer(source, line, FALSE, "bot %ld: no such seat", cmd->number);
			return;
		}
		answer(source, line, TRUE, "bot %ld: %s, favourite %s (from its next tick)", cmd->number,
			ae_bots_style_preset_name(style.preset), ae_bots_style_weapon_name(style.weapon));
		return;
	}
	text[0] = 0;
	for (seat = 0; seat < AE_SEAT_MOST; seat++)
	{
		size_t used = strlen(text);

		if (!ae_bots_seat_style_get(seat, &style) || used + 48 >= sizeof text)
			continue;
		snprintf(text + used, sizeof text - used, "%sbot %ld %s/%s", shown ? ", " : "", seat + 1,
			ae_bots_style_preset_name(style.preset), ae_bots_style_weapon_name(style.weapon));
		shown++;
	}
	answer(source, line, TRUE, "%s", shown ? text : "no bot has a style");
}

/* botskill: one bot's own shooting and movement (ae_bots_seat.h) */
static void command_botskill(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	long seat;
	int shooting, movement, shown = 0;
	char text[400];

	if (cmd->words == 1)
	{
		ae_bots_seat_skill_clear();
		answer(source, line, TRUE, "every bot plays the settings again");
		return;
	}
	if (cmd->words == 2)
	{
		ae_bots_seat_skill_unset(cmd->number - 1);
		answer(source, line, TRUE, "bot %ld plays the settings again", cmd->number);
		return;
	}
	if (cmd->words == 3)
	{
		if (!ae_bots_seat_skill_set(cmd->number - 1, (int)cmd->position[0], (int)cmd->position[1]))
		{
			answer(source, line, FALSE, "bot %ld: no such seat", cmd->number);
			return;
		}
		answer(source, line, TRUE, "bot %ld: shooting %s, movement %s (from its next tick)", cmd->number,
			ae_seat_step_name((int)cmd->position[0]), ae_seat_step_name((int)cmd->position[1]));
		return;
	}
	text[0] = 0;
	for (seat = 0; seat < AE_SEAT_MOST; seat++)
	{
		size_t used = strlen(text);

		if (!ae_bots_seat_skill_levels(seat, &shooting, &movement) || used + 48 >= sizeof text)
			continue;
		snprintf(text + used, sizeof text - used, "%sbot %ld %s/%s", shown ? ", " : "", seat + 1,
			ae_seat_level_name(shooting), ae_seat_level_name(movement));
		shown++;
	}
	answer(source, line, TRUE, "%s", shown ? text : "no bot has a pair of its own: all play the settings");
}

/* door power [on|off]: the doors (machines of the door kind) within 15 units of the host get power and are no longer held shut by
the level, or lose power; a level that keeps its doors shut until later has them open for a body near them in a staged test */
static void command_door(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	long player_index = me();
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	real power = cmd->words == 2 && !strcmp(cmd->word[1], "off") ? 0.0f : 1.0f;
	struct object_iterator iterator;
	real_point3d here;
	short doors = 0;

	if (!player || player->unit_index == NONE || !object_try_and_get(player->unit_index))
	{
		answer(source, line, FALSE, "the host player is dead (no place for the doors)");
		return;
	}
	here = object_get(player->unit_index)->object.position;
	object_iterator_new(&iterator, _object_mask_machine, 0);
	while (object_iterator_next(&iterator))
	{
		struct object_datum *object = object_get(iterator.index);

		if (machine_definition_get(object->definition_index)->machine.type != 0 ||
			(real)sqrt(distance_squared3d(&object->object.position, &here)) > 15.0f)
			continue;
		device_set_power(iterator.index, power);
		/* (powered: also no longer held shut by the level) */
		if (power > 0.0f)
			((struct machine_datum *)object)->machine.flags &= ~FLAG(_machine_does_not_operate_automatically_bit);
		doors++;
	}
	answer(source, line, TRUE, "door power: %d door%s within 15 units %s", (int)doors, doors == 1 ? "" : "s",
		power > 0.0f ? "powered" : "without power");
}

/* THE TEST PLAYER (player route): the host's own player walks a route by itself (ae_dev_cmd_rules.h) */
static struct
{
	struct ae_dev_puppet_route route;
	int next;           /* the point it walks to */
	int armed;          /* a route waiting for go: a test's, its setup's end */
	int walking;
	int looking;
	real look_yaw;
	long started;       /* game ticks */
	long jump_ticks;    /* ticks the jump is still held */
	int jumped;         /* the point whose jump was taken */
	real_point3d still_at;
	long still_since;
	int stuck_said;
	long wait_until;    /* a point's wait: it stands until this tick */
	real wait_yaw;      /* facing the point's face, else the way it came */
} puppet;

static void puppet_go(void)
{
	puppet.looking = FALSE;
	puppet.walking = puppet.route.count > 0;
	puppet.armed = FALSE;
	puppet.next = 0;
	puppet.jumped = -1;
	puppet.jump_ticks = 0;
	puppet.started = game_time_get();
	puppet.still_since = puppet.started;
	puppet.stuck_said = FALSE;
	puppet.still_at.x = puppet.still_at.y = puppet.still_at.z = 0.0f;
}

void ae_dev_cmd_puppet_go(void)
{
	if (puppet.armed)
		puppet_go();
}

static void command_player(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	if (!strcmp(cmd->word[0], "route"))
	{
		int added;

		/* (a new route: the last one's points gone, unless this is another line of a route not yet set off) */
		if (puppet.walking || !puppet.armed)
			csmemset(&puppet, 0, sizeof(puppet));
		added = ae_dev_puppet_parse(cmd->rest, &puppet.route);
		puppet.armed = added > 0;
		answer(source, line, added > 0, "player route: %d point%s added, %d in all (player go, or a test's start, sets off)",
			added, added == 1 ? "" : "s", puppet.route.count);
		return;
	}
	if (!strcmp(cmd->word[0], "go"))
	{
		puppet_go();
		answer(source, line, puppet.walking, "player route: %s", puppet.walking ? "off it goes" : "no route");
		return;
	}
	if (!strcmp(cmd->word[0], "look"))
	{
		puppet.looking = TRUE;
		puppet.look_yaw = (real)(atof(cmd->word[1]) * 3.14159265358979 / 180.0);
		answer(source, line, TRUE, "player look: %s degrees while it stands", cmd->word[1]);
		return;
	}
	csmemset(&puppet, 0, sizeof(puppet));
	answer(source, line, TRUE, "player route: stopped");
}

int ae_dev_puppet_action(long absolute_player_index, struct player_action *action)
{
	long player_index = me();
	struct player_datum *player;
	struct ae_dev_puppet_point const *point;
	real_point3d here;
	float yaw, throttle_x, throttle_y;
	long now = game_time_get();

	if ((!puppet.walking && !puppet.looking) || player_index == NONE ||
		DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) != absolute_player_index)
	{
		return 0;
	}
	player = player_try_and_get(player_index);
	if (!player || player->unit_index == NONE || !object_try_and_get(player->unit_index))
		return 0;
	object_get_origin(player->unit_index, &here);
	action->control_flags = 0;
	action->throttle.i = action->throttle.j = 0.0f;
	action->primary_trigger = 0.0f;
	if (!puppet.walking)
	{
		action->desired_facing.yaw = puppet.look_yaw;
		action->desired_facing.pitch = 0.0f;
		return 1;
	}
	/* (a reached point's wait: it stands, facing as it was, and is not stuck) */
	if (now < puppet.wait_until && now >= puppet.wait_until - 60 * 30)
	{
		action->desired_facing.yaw = puppet.wait_yaw;
		action->desired_facing.pitch = 0.0f;
		puppet.still_at = here;
		puppet.still_since = now;
		return 1;
	}
	point = &puppet.route.point[puppet.next];
	/* (a teleport point: put there at once) */
	if (point->teleport)
	{
		real_point3d to;

		to.x = point->x;
		to.y = point->y;
		to.z = point->z;
		if (player_teleport(player_index, NONE, &to))
			platform_log("player route: teleported to point %d", puppet.next + 1);
		puppet.next++;
		platform_log("player route: %d of %d reached, %.1f s", puppet.next, puppet.route.count, (now - puppet.started) / 30.0);
		if (puppet.next >= puppet.route.count)
			puppet.walking = FALSE;
		return 1;
	}
	yaw = action->desired_facing.yaw;
	if (ae_dev_puppet_step(here.x, here.y, here.z, point->x, point->y, point->z, point->walk, &yaw, &throttle_x, &throttle_y))
	{
		/* (a save or a revert as the point is reached) */
		if (point->save)
		{
			main_save_map_nonsafe();
			platform_log("player route: saved at point %d", puppet.next + 1);
		}
		if (point->revert)
		{
			main_revert_map();
			platform_log("player route: reverted at point %d", puppet.next + 1);
		}
		puppet.next++;
		platform_log("player route: %d of %d reached, %.1f s", puppet.next, puppet.route.count, (now - puppet.started) / 30.0);
		if (point->wait > 0.0f)
		{
			puppet.wait_until = now + (long)(point->wait * 30.0f);
			puppet.wait_yaw = point->faced ? (real)(point->face * 3.14159265358979 / 180.0) : yaw;
			platform_log("player route: waits %.1f s at point %d", point->wait, puppet.next);
		}
		if (puppet.next >= puppet.route.count)
		{
			puppet.walking = FALSE;
			return 1;
		}
		if (point->wait > 0.0f)
		{
			action->desired_facing.yaw = yaw;
			return 1;
		}
		point = &puppet.route.point[puppet.next];
		(void)ae_dev_puppet_step(here.x, here.y, here.z, point->x, point->y, point->z, point->walk, &yaw, &throttle_x, &throttle_y);
	}
	action->desired_facing.yaw = yaw;
	action->desired_facing.pitch = 0.0f;
	action->throttle.i = throttle_x;
	action->throttle.j = throttle_y;
	if (point->crouch)
		action->control_flags |= FLAG(_unit_control_crouch_modifier_bit);
	if (point->jump && puppet.jumped != puppet.next &&
		(point->x - here.x) * (point->x - here.x) + (point->y - here.y) * (point->y - here.y) <=
		AE_DEV_PUPPET_JUMP_NEAR * AE_DEV_PUPPET_JUMP_NEAR)
	{
		puppet.jumped = puppet.next;
		puppet.jump_ticks = 2;
		platform_log("player route: jump at point %d", puppet.next + 1);
	}
	if (puppet.jump_ticks > 0)
	{
		action->control_flags |= FLAG(_unit_control_jump_bit);
		puppet.jump_ticks--;
	}
	/* (stuck: under 0.3 moved in 4 s) */
	if (distance_squared3d(&here, &puppet.still_at) > 0.09f)
	{
		puppet.still_at = here;
		puppet.still_since = now;
	}
	else if (now - puppet.still_since > 4 * 30 && !puppet.stuck_said)
	{
		puppet.stuck_said = TRUE;
		platform_log("player route: stuck at %d of %d", puppet.next + 1, puppet.route.count);
	}
	return 1;
}

/* a saved point of a level: its state written to (or read from) "point-<name>.bin" as the level goes on */
static void command_point(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char file[AE_DEV_POINT_NAME + 16];

	snprintf(file, sizeof file, "point-%s.bin", cmd->word[1]);
	if (!strcmp(cmd->word[0], "save"))
		main_save_core_name(file);
	else
		main_load_core_name(file);
	platform_log("point %s: %s (%s)", cmd->word[0], cmd->word[1], file);
	answer(source, line, TRUE, "point %s: %s, as the next frame starts", cmd->word[0], cmd->word[1]);
}

static void command_ttk(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	if (cmd->words == 1)
		ae_dev_ttk_set(!strcmp(cmd->word[0], "on"));
	answer(source, line, TRUE, "ttk is %s%s", ae_dev_ttk_is_on() ? "on" : "off",
		cmd->words == 1 && ae_dev_ttk_is_on() ? ": each kill is answered with its time" : "");
}

static void setting_keep(char const *key);

/* dummy: bots that stand still (ae_dev_dummy.h); in a team game they are on the team the players are not on */
static struct ae_dev_dummy_settings dummy_settings;

/* bots.count and bots.teams back as they were before the first dummy (bots.count only when nobody changed it since) */
static void dummy_settings_back(void)
{
	char count[16], teams[16];

	if (!ae_dev_dummy_settings_take(&dummy_settings, config_integer("bots.count"), count, sizeof count, teams,
		sizeof teams))
		return;
	if (count[0])
		config_set("bots.count", count);
	config_set("bots.teams", teams);
}

/* every dummy leaves and the bots settings they changed go back: how many left */
static int dummies_leave(void)
{
	long wanted;
	char count[8];
	int gone = ae_dev_dummy_clear(&wanted);

	snprintf(count, sizeof count, "%ld", wanted);
	setting_keep("bots.count");
	config_set("bots.count", count);
	ae_dev_dummy_settings_set(&dummy_settings, wanted);
	dummy_settings_back();
	return gone;
}

static void command_dummy(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	long wanted;
	char count[8], error[96], reach_answer[160];
	boolean walk, reach, runner;

	if (cmd->words == 1 && !strcmp(cmd->word[0], "clear"))
	{
		answer(source, line, TRUE, "%d dummies leave", dummies_leave());
		return;
	}
	runner = cmd->words >= 1 && !strcmp(cmd->word[0], "run");
	reach = cmd->words >= 1 && !strcmp(cmd->word[0], "reach");
	/* (a reach run's walkers are walking dummies: their settings as one's) */
	walk = reach || (cmd->words >= 1 && !strcmp(cmd->word[0], "walk"));
	if (reach)
	{
		int walks = ae_dev_reach_start(me(), (int)cmd->number, &wanted, error, sizeof error);

		if (!walks)
		{
			answer(source, line, FALSE, "%s", error);
			return;
		}
		snprintf(reach_answer, sizeof reach_answer, "%d walks by %ld walkers: their lines in the log, the report at the end in "
			"reach/<map>.txt (dummy clear stops it)", walks, cmd->number < walks ? cmd->number : (long)walks);
	}
	else if (runner ? !ae_dev_dummy_add_runner(me(), cmd->position, cmd->goal, cmd->times != 0, &wanted, error, sizeof error) :
		walk ? !ae_dev_dummy_add_walker(me(), !cmd->has_position, cmd->position, cmd->has_goal, cmd->goal, &wanted, error,
		sizeof error) : !ae_dev_dummy_add(me(), (int)cmd->number, cmd->position[1] != 0.0f, cmd->away != 0,
		cmd->position[0], &wanted, error, sizeof error))
	{
		answer(source, line, FALSE, "%s", error);
		return;
	}
	/* (0.9.4: "mate": the dummies join the host's team, ae_dev_dummy_mates) */
	if (runner)
		ae_dev_dummy_mates_set(FALSE);
	else if (!walk)
		ae_dev_dummy_mates_set(cmd->position[2] != 0.0f);
	snprintf(count, sizeof count, "%ld", wanted);
	{
		char before_count[16], before_teams[16];

		snprintf(before_count, sizeof before_count, "%ld", config_integer("bots.count"));
		snprintf(before_teams, sizeof before_teams, "%s", config_string("bots.teams"));
		ae_dev_dummy_settings_keep(&dummy_settings, before_count, before_teams);
	}
	setting_keep("bots.count");
	config_set("bots.count", count);
	ae_dev_dummy_settings_set(&dummy_settings, wanted);
	setting_keep("bots.teams");
	/* (a mate dummy: the teams even, so the bot that joins after an enemy one is the host's team; a walking dummy is always
	the host's team's, so it meets no enemy in a game of no other bots) */
	config_set("bots.teams", runner ? "against" : walk || cmd->position[2] != 0.0f ? "even" : "against");
	if (runner)
		answer(source, line, TRUE, "a runner of the other team at %.1f %.1f %.1f, running to %.1f %.1f %.1f%s",
			(double)cmd->position[0], (double)cmd->position[1], (double)cmd->position[2], (double)cmd->goal[0],
			(double)cmd->goal[1], (double)cmd->goal[2], cmd->times ? " and back, again and again" : "");
	else if (reach)
		answer(source, line, TRUE, "%s", reach_answer);
	else if (walk && cmd->has_goal)
		answer(source, line, TRUE, "a walking dummy %s, to %.1f %.1f %.1f", cmd->has_position ? "at its spot" : "here",
			(double)cmd->goal[0], (double)cmd->goal[1], (double)cmd->goal[2]);
	else if (walk)
		answer(source, line, TRUE, "a walking dummy %s, roaming", cmd->has_position ? "at its spot" : "here");
	else if (cmd->position[1] != 0.0f)
		answer(source, line, TRUE, "%ld dummies here, facing %s", cmd->number, cmd->away ? "away" : "you");
	else
		answer(source, line, TRUE, "%ld dummies %g units ahead, facing %s", cmd->number, (double)cmd->position[0],
			cmd->away ? "away" : "you");
}

extern void ae_network_game_server_close_game(struct network_game_server *server);

/* whether no other machine can be in this game: no network session at all, or this machine hosting alone a game that is
closed to joiners (the tune command closes it, then). An open hosted game is not: a machine that joined after a change
would play with other numbers in its tags */
static boolean tune_local_game(void)
{
	struct network_game_server *server;

	if (game_connection() == _game_connection_local)
		return TRUE;
	server = global_network_game_server_get();
	return game_connection() == _game_connection_network_server && server && !network_game_server_game_is_open(server) &&
		!hosting();
}

/* the game closed to joiners before the first change, when this machine hosts alone; FALSE when other players are in it */
static boolean tune_close_game(void)
{
	struct network_game_server *server;

	if (tune_local_game())
		return TRUE;
	server = global_network_game_server_get();
	if (game_connection() != _game_connection_network_server || !server || hosting())
		return FALSE;
	ae_network_game_server_close_game(server);
	console_printf(FALSE, "tune: the game is closed to joiners now (their tags would differ)");
	return TRUE;
}

/* tune: the held weapon's numbers, changed live in the loaded tags and written as a tune file (ae_weapon_tune.h) */
static void command_tune(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char text[1536], answer_text[180];
	int shown = 0;

	if (cmd->words == 0)
	{
		char *at = text;

		if (!ae_weapon_tune_list(me(), text, sizeof text))
		{
			answer(source, line, FALSE, "no weapon in hand");
			return;
		}
		/* (a line each: the first is the weapon, the rest its keys) */
		while (*at)
		{
			char *end = strchr(at, '\n');

			if (end)
				*end = 0;
			console_printf(FALSE, "%s", at);
			platform_log("dev tune: %s", at);
			shown++;
			if (!end)
				break;
			at = end + 1;
		}
		answer(source, line, TRUE, "%d lines: a changed number has a * before it", shown - 1);
		return;
	}
	if (cmd->words == 1 && !strcmp(cmd->word[0], "save"))
	{
		int kept = ae_weapon_tune_save(me(), answer_text, sizeof answer_text);

		answer(source, line, kept, "%s", kept ? "tune file written" : "tune file not written");
		/* (the file's path, or why there is none) */
		console_printf(FALSE, "%s", answer_text);
		return;
	}
	/* (the loaded tags are this machine's alone: a change with another machine in the game, or able to join it, would put
	them out of step: only a local game, or a hosted one that this machine closes to joiners and plays alone) */
	if (!tune_close_game())
	{
		answer(source, line, FALSE, "tune changes this machine's tags: not with other players in the game");
		return;
	}
	if (cmd->words == 1)
	{
		int dropped = ae_weapon_tune_reset(me());

		answer(source, line, TRUE, "%d numbers back as the map loaded them", dropped);
		return;
	}
	{
		int changed = ae_weapon_tune_set(me(), cmd->word[0], cmd->word[1], answer_text, sizeof answer_text);

		answer(source, line, changed, "%s", answer_text);
	}
}

/* hud: the held weapon's HUD elements, moved at the draw (ae_hud_offsets.h) */
static void command_hud(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	struct ae_view_model unused;
	struct ae_hud_element element;
	char key[AE_VIEW_MODEL_KEY], seen_key[AE_HUD_KEY];
	int index;

	if (cmd->words == 1 && !strcmp(cmd->word[0], "save"))
	{
		int kept = ae_hud_offsets_save();

		answer(source, line, kept, "%s", kept ? "hud_offsets.txt written" : "hud_offsets.txt could not be written");
		return;
	}
	if (!ae_view_model_held(me(), key, sizeof key, &unused))
	{
		answer(source, line, FALSE, "no weapon in hand");
		return;
	}
	ae_hud_offsets_seen_key(seen_key, sizeof seen_key);
	/* (the elements a draw of this weapon's HUD had: the HUD is drawn a frame after the weapon is taken up) */
	if (strcmp(seen_key, key) || !ae_hud_offsets_seen_count())
	{
		answer(source, line, FALSE, "no HUD drawn for %s yet: try again in a moment", key);
		return;
	}
	if (cmd->words == 0)
	{
		struct ae_hud_seen seen;

		for (index = 0; ae_hud_offsets_seen_get(index, &seen); index++)
		{
			ae_hud_offsets_get(key, seen.index, &element);
			console_printf(FALSE, "%d %s %s: %g %g x%g%s", seen.index, ae_hud_offsets_kind_name(seen.kind),
				seen.bitmap[0] ? seen.bitmap : "-", element.dx, element.dy, element.scale, element.hide ? " hidden" : "");
			platform_log("dev hud: %s %d %s %s: %g %g x%g%s", key, seen.index, ae_hud_offsets_kind_name(seen.kind),
				seen.bitmap[0] ? seen.bitmap : "-", element.dx, element.dy, element.scale, element.hide ? " hidden" : "");
		}
		answer(source, line, TRUE, "%s: %d HUD elements%s", key, index,
			ae_hud_style_is_ae() ? " (HUD STYLE AE draws its own: set display.hud_style classic to see them)" : "");
		return;
	}
	if (cmd->words == 1 && !strcmp(cmd->word[0], "reset"))
	{
		int dropped = ae_hud_offsets_clear(key, -1);

		answer(source, line, TRUE, "%s: %d elements as the tag has them", key, dropped);
		return;
	}
	if (cmd->words == 2 && !strcmp(cmd->word[0], "reset"))
	{
		ae_hud_offsets_clear(key, (int)cmd->number);
		answer(source, line, TRUE, "%s: element %ld as the tag has it", key, cmd->number);
		return;
	}
	/* (an element the weapon's HUD has) */
	{
		struct ae_hud_seen seen;
		int found = 0;

		for (index = 0; ae_hud_offsets_seen_get(index, &seen); index++)
			found |= seen.index == (int)cmd->number;
		if (!found)
		{
			answer(source, line, FALSE, "%s has no HUD element %ld (hud lists them)", key, cmd->number);
			return;
		}
	}
	ae_hud_offsets_get(key, (int)cmd->number, &element);
	element.index = (int)cmd->number;
	if (cmd->words == 2)
		element.hide = !strcmp(cmd->word[1], "hide");
	else
	{
		element.dx = cmd->position[0];
		element.dy = cmd->position[1];
		if (cmd->words == 4)
			element.scale = cmd->position[2];
	}
	if (!ae_hud_offsets_set(key, &element))
	{
		answer(source, line, FALSE, "moves up to %.0f either way and a scale of %.1f to %.1f", AE_HUD_OFFSET_MAXIMUM,
			AE_HUD_SCALE_MINIMUM, AE_HUD_SCALE_MAXIMUM);
		return;
	}
	answer(source, line, TRUE, "%s: element %d: %g %g x%g%s", key, element.index, element.dx, element.dy, element.scale,
		element.hide ? " hidden" : "");
}

static void command_time(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	long limit = game_variant_options_get()->time_limit, left;

	if (infection_enabled())
	{
		answer(source, line, FALSE, "Infection keeps its own round time");
		return;
	}
	if (limit <= 0)
	{
		answer(source, line, FALSE, "this game has no time limit");
		return;
	}
	/* (as option: a network game's clients keep their own clock) */
	if (hosting())
	{
		answer(source, line, FALSE, "time changes this machine's clock only: not with other players in it");
		return;
	}
	left = limit * 60L * TICKS_PER_SECOND - game_time_get() + time_extra;
	time_extra += cmd->number * TICKS_PER_SECOND - left;
	answer(source, line, TRUE, "%ld s left", cmd->number);
	tell_players("DEV: the host set the time left to %ld s", cmd->number);
}

long ae_dev_cmd_time_extra(void)
{
	return (ae_dev_mode_on() ? time_extra : 0) + ae_server_playlist_time_extra();
}

static void quiet_deaths_clear(void)
{
	short slot;

	for (slot = 0; slot < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; slot++)
		quiet_death[slot] = NONE;
	quiet_deaths_ready = TRUE;
}

int ae_dev_cmd_quiet_death(long dead_player_index)
{
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(dead_player_index);

	if (!quiet_deaths_ready || dead_player_index == NONE || slot < 0 || slot >= HALO_PORT_MAXIMUM_NETWORK_PLAYERS ||
		quiet_death[slot] != dead_player_index)
	{
		return FALSE;
	}
	quiet_death[slot] = NONE;
	return TRUE;
}

/* reset, first half: every player out of the game's way as a team change takes them (a death that is nobody's kill,
nothing counted, no message: ae_dev_cmd_quiet_death) and back at once; the clean-up waits for their held weapons to
drop */
static void command_reset(char const *line, int source)
{
	struct data_iterator iterator;
	struct player_datum *player;

	/* (a line still waiting for a player is the last test's, and god mode is not the next test's, nor unseen) */
	deferred_count = 0;
	god_player = NONE;
	unseen_player = NONE;
	unseen_ai_set(FALSE);
	if (!quiet_deaths_ready)
		quiet_deaths_clear();
	/* (the dummies leave, with the bots settings they changed back: a reset is the start state; the game is settled when
	they have gone) */
	if (ae_dev_dummy_count())
		dummies_leave();
	/* (the settings first: a bot count going down lets its bots go while they are dead, before any comes back) */
	reset_settings = settings_back();
	/* (a round mode's match starts again: the reset's deaths are no round's) */
	ae_round_dev_restart();
	/* (0.7.8: a test's REGROUP went on into the next test: the fireteams' orders end, their roles give the next ones, and the
	bots' calls end) */
	{
		long slot;

		reset_orders = 0;
		for (slot = 0; slot < ae_fireteam_slot_count(); slot++)
			if (ae_fireteam_team_of(slot) != -1 && ae_fireteam_order_of(slot) != _ae_order_none)
			{
				ae_fireteam_release(slot);
				reset_orders++;
			}
		reset_calls = ae_bots_marks_clear();
	}
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long unit_index = living_unit(iterator.datum_index);

		if (unit_index != NONE)
		{
			quiet_death[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)] = iterator.datum_index;
			unit_kill_no_statistics(unit_index);
		}
		respawn_wait[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)] = RESPAWN_WAIT;
		respawn_player[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)] = iterator.datum_index;
		respawn_unit[DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index)] = player->unit_index;
	}
	reset_wait = RESET_WAIT;
	reset_waited = 0;
	ae_dev_game_reset_begin(&game_state);
	reset_source = source;
	snprintf(reset_line, sizeof reset_line, "%s", line);
}

/* a flag or ball still held by a dead body (its drop is still to come) */
static boolean objective_held_by_dead(void)
{
	struct object_iterator iterator;

	object_iterator_new(&iterator, _object_mask_weapon, 0);
	while (object_iterator_next(&iterator))
	{
		struct object_datum *weapon = object_get(iterator.index);
		struct object_datum *holder;

		if (weapon->object.parent_object_index == NONE || !weapon_is_flag(iterator.index))
			continue;
		holder = object_try_and_get(weapon->object.parent_object_index);
		if (holder && TEST_FLAG(holder->object.damage_flags, _object_dead_bit))
			return TRUE;
	}
	return FALSE;
}

/* the game's objectives back where the game puts them: CTF's flags on their stands, Oddball's ball at a ball spawn, each
by the engine's own return (the players' deaths dropped what they carried). How many went back */
static long objectives_home(void)
{
	struct object_iterator iterator;
	long count = 0;

	if (!game_engine || network_game_distributed_client())
		return 0;
	if (game_engine->type == game_engine_ctf)
		return ae_dev_ctf_flags_home();
	if (game_engine->type != game_engine_oddball)
		return 0;
	object_iterator_new(&iterator, _object_mask_weapon, 0);
	while (object_iterator_next(&iterator))
		count += ae_dev_oddball_ball_home(iterator.index) != FALSE;
	return count;
}

/* reset, second half: what dev commands made deleted (not what is held), the scores and the time back, the rules
option changed, the settings bots and config changed, the flags and the ball home */
static void reset_finish(void)
{
	short index, deleted = 0, kept = 0, settings = reset_settings;
	boolean options;
	long home;

	for (index = 0; index < made_count; index++)
	{
		struct object_datum *object = object_try_and_get(made[index]);

		if (!object)
			continue;
		/* (held, a dead body's too: kept on the list, for the next reset to find on the ground) */
		if (object->object.parent_object_index != NONE)
		{
			made[kept++] = made[index];
			continue;
		}
		object_delete(made[index]);
		deleted++;
	}
	made_count = kept;
	/* (a death the reset asked for that never came is not some later one's) */
	quiet_deaths_clear();
	scores_cleared();
	time_extra = 0;
	ae_dev_game_reset_end(&game_state);
	/* (only this game's kept rules: another game's would go into a different gametype) */
	options = ae_dev_game_options_take(&game_state);
	if (options)
	{
		*game_engine_get_variant() = saved_variant;
		game_set_game_variant_options(&saved_options);
		ae_variant_ext_choose(&saved_ext);
	}
	reset_settings = 0;
	home = objectives_home();
	if (home)
		error(_error_silent, "dev reset: %ld flags or balls home", home);
	answer(reset_source, reset_line, TRUE, "reset: everyone respawns, scores back to 0, time as the game's, %d made objects "
		"deleted (%d held, kept)%s, %d settings back, %ld flags or balls home, %ld squad orders and %ld bot calls ended",
		(int)deleted, (int)kept, options ? ", GAME OPTIONS back" : "", (int)settings, home, reset_orders, reset_calls);
	tell_players("DEV: the host reset the game");
}

/* the player's unit turned to yaw (radians, level), as the script console's teleport turns a player */
static void face(long player_index, real yaw)
{
	long unit_index = living_unit(player_index);
	struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
	real_vector3d forward;

	if (unit_index == NONE || !player)
		return;
	forward.i = (real)cos(yaw);
	forward.j = (real)sin(yaw);
	forward.k = 0.0f;
	unit_get(unit_index)->unit.desired_facing_vector = forward;
	unit_get(unit_index)->unit.desired_aiming_vector = forward;
	unit_get(unit_index)->unit.desired_looking_vector = forward;
	/* the aim itself too: the unit turns toward the desired vectors only on the next tick, and the "ahead" commands
	that follow in the same tick (dummy, range, make: ahead_of, ae_dev_dummy.c) read the aiming vector, so they put
	things where the player faced before the goto, usually behind the new view */
	unit_get(unit_index)->unit.aiming_vector = forward;
	unit_get(unit_index)->unit.looking_vector = forward;
	if (player->local_player_index != NONE)
		player_control_set_facing(player->local_player_index, &forward);
}

static void command_goto(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	real_point3d at, toward;
	real yaw = 0.0f;
	boolean facing = FALSE;

	/* (1.0 rc2 goto bot <x> <y> <z>: the nearest living bot, an enemy first (give's choice), moved there) */
	if (cmd->has_position && cmd->words == 4 && !strcmp(cmd->word[0], "bot"))
	{
		boolean wait;
		long bot = give_target("bot", &wait);

		at.x = cmd->position[0];
		at.y = cmd->position[1];
		at.z = cmd->position[2];
		if (bot == NONE || !player_teleport(bot, NONE, &at))
		{
			answer(source, line, FALSE, "goto bot: %s", bot == NONE ? "no living bot" : "no room there");
			return;
		}
		answer(source, line, TRUE, "moved bot player %ld to %.1f %.1f %.1f", (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(bot), at.x, at.y,
			at.z);
		tell_players("DEV: the host moved a bot to %.0f %.0f %.0f", at.x, at.y, at.z);
		return;
	}
	if (cmd->has_position)
	{
		at.x = cmd->position[0];
		at.y = cmd->position[1];
		at.z = cmd->position[2];
		/* (goto <x> <y> <z> facing <degrees>) */
		if (cmd->words == 5)
		{
			yaw = (real)cmd->number * 3.14159265f / 180.0f;
			facing = TRUE;
		}
	}
	else if (cmd->words == 2)
	{
		struct scenario *scenario = global_scenario_get();
		struct player_starting_location *start;

		if (!scenario || cmd->number >= scenario->players.count)
		{
			answer(source, line, FALSE, "this map has %ld starts (0 up)", scenario ? (long)scenario->players.count : 0L);
			return;
		}
		start = TAG_BLOCK_GET_ELEMENT(&scenario->players, cmd->number, struct player_starting_location);
		at = start->position;
		yaw = start->facing;
		facing = TRUE;
	}
	else if (!find_spot_facing(cmd->word[0], &at, &yaw))
	{
		answer(source, line, FALSE, "no spot named %s on this map (dev list spots)", cmd->word[0]);
		return;
	}
	else
		facing = TRUE;
	/* (goto <spot> facing <spot>: toward the other one, level) */
	if (cmd->words == 3 && !cmd->has_position)
	{
		real other_yaw;

		if (!find_spot_facing(cmd->word[2], &toward, &other_yaw))
		{
			answer(source, line, FALSE, "no spot named %s on this map (dev list spots)", cmd->word[2]);
			return;
		}
		yaw = (real)atan2(toward.y - at.y, toward.x - at.x);
	}
	if (living_unit(me()) == NONE)
	{
		answer(source, line, FALSE, "could not move there (no living player)");
		return;
	}
	/* (the room tried first, nothing moved: a teleport to a point with no room takes a local player's life, and every
	line after it would find nobody) */
	{
		real_point3d fixed;

		if (object_get(living_unit(me()))->object.parent_object_index == NONE &&
			!biped_fix_position(living_unit(me()), NONE, &at, &fixed, 2.0f, FALSE, TRUE, TRUE))
		{
			answer(source, line, FALSE, "no room for a player at %.1f %.1f %.1f (you stay where you are)", at.x, at.y, at.z);
			return;
		}
	}
	if (!player_teleport(me(), NONE, &at))
	{
		answer(source, line, FALSE, "could not move there (no room)");
		return;
	}
	if (facing)
		face(me(), yaw);
	answer(source, line, TRUE, "at %.1f %.1f %.1f%s", at.x, at.y, at.z, facing ? ", facing as set" : "");
	tell_players("DEV: the host moved to %.0f %.0f %.0f", at.x, at.y, at.z);
}

/* a setting's value kept before bots or config first changes it (once: the first value is the one to go back to; never
system.dev_mode) */
static void setting_keep(char const *key)
{
	char value[AE_DEV_SETTING_VALUE];

	if (!ae_dev_settings_wants(&settings_saved, key))
		return;
	/* (a per-player setting: whether player 1 has a value of their own, and which) */
	if (ae_config_player_setting(key))
	{
		char own[AE_DEV_SETTING_VALUE - 1];

		if (ae_player_setting_get(0, key, own, sizeof own))
		{
			ae_dev_settings_own_encode(ae_config_player_has(0, key), own, value, sizeof value);
			ae_dev_settings_keep(&settings_saved, key, value);
		}
	}
	else if (config_text(key, value, sizeof value))
		ae_dev_settings_keep(&settings_saved, key, value);
}

static int setting_put_back(char const *key, char const *value, void *context)
{
	(void)context;
	error(_error_silent, "dev settings: %s back to %s", key,
		ae_setting_is_secret(key, (int)strlen(key)) ? "(a secret's value)" : value);
	if (ae_config_player_setting(key))
	{
		char const *own;

		/* (their own value as it was, or none of their own) */
		ae_dev_settings_own_decode(value, &own);
		return ae_player_setting_put(0, key, own);
	}
	return config_set(key, value);
}

/* the kept settings put back (each said in the log, and so in the event stream): how many */
static short settings_back(void)
{
	return (short)ae_dev_settings_back(&settings_saved, setting_put_back, NULL);
}

void ae_dev_cmd_settings_back(void)
{
	if (settings_saved.count)
		settings_back();
}

static void command_bots(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char count[8];
	int i;

	snprintf(count, sizeof count, "%ld", cmd->number);
	setting_keep("bots.count");
	config_set("bots.count", count);
	for (i = 1; i < cmd->words; i++)
	{
		char const *key = !strcmp(cmd->word[i], "even") || !strcmp(cmd->word[i], "against") ? "bots.teams" :
			"bots.skill";

		setting_keep(key);
		config_set(key, cmd->word[i]);
	}
	answer(source, line, TRUE, "bots %ld (at once in a local game; a hosted game takes it at its next game)",
		cmd->number);
	tell_players("DEV: the host set bots to %ld", cmd->number);
}

static void list_options(char const *line, int source);

static void list_tags(long group, char const *kind, char const *line, int source)
{
	struct tag_iterator iterator;
	long tag_index;
	char text[200];
	int used = 0, count = 0;

	text[0] = 0;
	tag_iterator_new(&iterator, group);
	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		char const *name = last_name(tag_get_name(tag_index));

		if (group == WEAPON_DEFINITION_TAG && objective(tag_get_name(tag_index)))
			continue;
		if (used + (int)strlen(name) + 2 >= (int)sizeof text)
		{
			console_printf(FALSE, "%s", text);
			used = 0;
			text[0] = 0;
		}
		used += snprintf(text + used, sizeof text - used, "%s%s", used ? ", " : "", name);
		count++;
	}
	if (used)
		console_printf(FALSE, "%s", text);
	answer(source, line, TRUE, "%d %ss", count, kind);
}

static void command_list(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	struct scenario *scenario;
	long index;

	if (!strcmp(cmd->word[0], "weapons"))
	{
		list_tags(WEAPON_DEFINITION_TAG, "weapon", line, source);
		return;
	}
	if (!strcmp(cmd->word[0], "vehicles"))
	{
		list_tags(VEHICLE_DEFINITION_TAG, "vehicle", line, source);
		return;
	}
	if (!strcmp(cmd->word[0], "items"))
	{
		list_tags(EQUIPMENT_DEFINITION_TAG, "item", line, source);
		return;
	}
	if (!strcmp(cmd->word[0], "options"))
	{
		list_options(line, source);
		return;
	}
	scenario = global_scenario_get();
	if (!scenario)
	{
		answer(source, line, FALSE, "no map loaded");
		return;
	}
	for (index = 0; index < scenario->cutscene_flags.count; index++)
	{
		struct scenario_cutscene_flag *flag =
			TAG_BLOCK_GET_ELEMENT(&scenario->cutscene_flags, index, struct scenario_cutscene_flag);

		console_printf(FALSE, "%s", flag->name);
	}
	answer(source, line, TRUE, "%ld named spots; starts 0 to %ld (goto start <n>)", (long)scenario->cutscene_flags.count,
		(long)scenario->players.count - 1);
}

static void command_help(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	int id;

	if (cmd->words == 1)
	{
		answer(source, line, TRUE, "%s", ae_dev_cmd_usage(ae_dev_cmd_find(cmd->word[0])));
		return;
	}
	for (id = AE_DEV_CMD_NONE + 1; id < AE_DEV_CMD_COUNT; id++)
		console_printf(FALSE, "%s", ae_dev_cmd_usage(id));
	answer(source, line, TRUE, "DEV MODE commands (with DEV MODE on, no \"dev\" needed; help is dev help)");
}

/* ---------- GAME OPTIONS rows */

/* text as a key: lowercase letters and digits only ("FALL DAMAGE", "fall_damage" and "falldamage" alike) */
static void key_of(char const *text, char *out, int size)
{
	int length = 0;

	for (; text && *text && length < size - 1; text++)
	{
		if (isalnum((unsigned char)*text))
			out[length++] = (char)tolower((unsigned char)*text);
	}
	out[length] = 0;
}

/* opens the GAME OPTIONS model on the game being played: 0 when there is none */
static boolean options_begin(void)
{
	struct game_variant *running = game_engine_running() ? game_engine_get_variant() : NULL;

	return running && ae_setup_edit_begin_rules(running, game_variant_options_get());
}

static void option_in_edit(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	struct ae_setup_access access;
	struct game_variant variant;
	struct game_variant_options options;
	char want_row[64], want_value[64], key[64];
	int option, value, found_row = -1;

	if (!options_begin())
	{
		answer(source, line, FALSE, "no game running");
		return;
	}
	ae_setup_edit_access(&access);
	key_of(cmd->word[0], want_row, sizeof want_row);
	key_of(cmd->word[1], want_value, sizeof want_value);
	for (option = 0; option < AE_SETUP_OPTIONS && found_row < 0; option++)
	{
		struct ae_setup_row const *row = ae_setup_row(option);

		if (!row || !row->label || access.get(access.context, option) < 0)
			continue;
		key_of(row->label, key, sizeof key);
		if (!strcmp(key, want_row) && ae_setup_applies(&access, option))
			found_row = option;
	}
	if (found_row < 0)
	{
		answer(source, line, FALSE, "no GAME OPTIONS row %s in this gametype (dev list options)", cmd->word[0]);
		return;
	}
	/* (only the rows the game reads as it plays: the others (TEAM PLAY, the mode, the loadout...) are set up when a
	game starts, and changing them under a running game breaks it. FLAG RETURN, FLAG PICKUP, SHIELD BLEED, HIJACK, MIXED-TEAM VEHICLES,
	MELEE, MELEE LUNGE, SHOOTABLE GRENADES, FALL STUN, GRAVITY and PLAYER SPEED are read from the AE block each time
	they are used, JUMP HEIGHT from the gametype's options at each jump; WEAPON SPAWNS and RANDOMIZE from the next spawn,
	STARTING FRAGS and STARTING PLASMAS as a player spawns) */
	if (found_row != AE_SO_FALL_DAMAGE && found_row != AE_SO_TIMERS && found_row != AE_SO_X_FLAG_RETURN &&
		found_row != AE_SO_X_FLAG_PICKUP && found_row != AE_SO_X_SHIELD_BLEED && found_row != AE_SO_X_HIJACK &&
		found_row != AE_SO_X_MIXED_VEHICLES && found_row != AE_SO_X_MELEE_LUNGE && found_row != AE_SO_X_MELEE &&
		found_row != AE_SO_X_SHOOTABLE_GRENADES && found_row != AE_SO_X_SPLIT_JOIN && found_row != AE_SO_X_FALL_STUN &&
		found_row != AE_SO_X_GRAVITY && found_row != AE_SO_X_PLAYER_SPEED && found_row != AE_SO_JUMP &&
		found_row != AE_SO_X_SPAWNER_LOOK && found_row != AE_SO_X_SPAWNER_RANDOMIZE &&
		found_row != AE_SO_STARTING_GRENADES && found_row != AE_SO_X_STARTING_PLASMAS)
	{
		answer(source, line, FALSE, "%s is set when a game starts: give the test a gametype with it",
			ae_setup_row(found_row)->label);
		return;
	}
	/* (a network game's clients keep the rules they were given at its start) */
	if (hosting())
	{
		answer(source, line, FALSE, "option changes this machine's game only: not with other players in it");
		return;
	}
	for (value = 0; value < ae_setup_row(found_row)->value_count; value++)
	{
		key_of(ae_setup_value_text(found_row, value), key, sizeof key);
		if (!strcmp(key, want_value))
			break;
	}
	if (value == ae_setup_row(found_row)->value_count)
	{
		char values[160];
		int used = 0, index;

		values[0] = 0;
		for (index = 0; index < ae_setup_row(found_row)->value_count && used < (int)sizeof values - 2; index++)
			used += snprintf(values + used, sizeof values - used, "%s%s", index ? ", " : "",
				ae_setup_value_text(found_row, index));
		answer(source, line, FALSE, "%s takes: %s", ae_setup_row(found_row)->label, values);
		return;
	}
	ae_setup_edit_set(found_row, value);
	/* (the game being played takes the rules at once: what reads them each tick changes now, what the game set up at
	its start stays until the next) */
	if (!ae_setup_edit_copy(&variant, &options))
	{
		answer(source, line, FALSE, "the GAME OPTIONS model is not open");
		return;
	}
	/* (the rules as the game started, for reset: kept at this game's first option) */
	if (ae_dev_game_options_keep(&game_state))
	{
		saved_variant = *game_engine_get_variant();
		saved_options = *game_variant_options_get();
		saved_ext = *ae_variant_ext_game();
	}
	*game_engine_get_variant() = variant;
	game_set_game_variant_options(&options);
	ae_setup_edit_choose_ext();
	answer(source, line, TRUE, "%s is %s in this game", ae_setup_row(found_row)->label,
		ae_setup_value_text(found_row, value));
	tell_players("DEV: the host set %s to %s", ae_setup_row(found_row)->label, ae_setup_value_text(found_row, value));
}

static void list_options_in_edit(char const *line, int source)
{
	struct ae_setup_access access;
	int option, count = 0;

	if (!options_begin())
	{
		answer(source, line, FALSE, "no game running");
		return;
	}
	ae_setup_edit_access(&access);
	for (option = 0; option < AE_SETUP_OPTIONS; option++)
	{
		struct ae_setup_row const *row = ae_setup_row(option);
		int now = access.get(access.context, option);

		if (!row || !row->label || now < 0 || !ae_setup_applies(&access, option))
			continue;
		console_printf(FALSE, "%s: %s", row->label, ae_setup_value_text(option, now));
		/* (and in the log, so in the event stream: an agent reads the rows as the owner does) */
		error(_error_silent, "dev list options: %s: %s", row->label, ae_setup_value_text(option, now));
		count++;
	}
	answer(source, line, TRUE, "%d GAME OPTIONS rows (option <row> <value>)", count);
}

/* option and list options read the game's rules through the GAME OPTIONS model, whose one edit a pause or lobby screen
may have open: that edit is put aside and back, so the screen never applies the dev command's rules */
static void command_option(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	ae_setup_edit_push();
	option_in_edit(cmd, line, source);
	ae_setup_edit_pop();
}

static void list_options(char const *line, int source)
{
	ae_setup_edit_push();
	list_options_in_edit(line, source);
	ae_setup_edit_pop();
}

/* fireteam <order>: the host player's fireteam takes it (attack, defend, watch and go at the host's feet); recruit <bot>:
a bot of the team (the number the logs give it) joins the host player's fireteam as a leader's mark would pull it. The same
paths as the wheel's calls: ae_fireteam_dev_order, ae_fireteam_recruit_brain */
void ae_bots_marks_heard(struct player_datum const *marker, short mark_kind, long object_index, real_point3d const *spot, short wheel_entry);

static void command_fireteam(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	static struct { char const *name; short kind; } const orders[] = { { "follow", _ae_order_follow }, { "regroup", _ae_order_regroup },
		{ "attack", _ae_order_attack }, { "defend", _ae_order_defend }, { "watch", _ae_order_watch }, { "go", _ae_order_go },
		{ "clear", _ae_order_none } };
	long player_index = me();
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	long fireteam = player ? ae_fireteam_led_by(player) : NONE;
	real_point3d here;
	boolean has_here = FALSE;
	short index;

	if (!strcmp(cmd->word[0], "status"))
	{
		long slot;

		for (slot = 0; slot < ae_fireteam_slot_count(); slot++)
			if (ae_fireteam_team_of(slot) != -1)
				error(_error_silent, "dev fireteam: fireteam %ld team %d leader %ld role %d order %d%s", slot, (int)ae_fireteam_team_of(slot),
					(long)ae_fireteam_leader_player(slot), ae_fireteam_role_taken(slot), (int)ae_fireteam_order_of(slot),
					ae_fireteam_order_explicit_of(slot) ? " (the leader's)" : "");
		answer(source, line, TRUE, "fireteam status in the log");
		return;
	}
	if (fireteam == NONE)
	{
		answer(source, line, FALSE, "the host player leads no fireteam (a team game with the marks on, after the first spawn)");
		return;
	}
	if (!strcmp(cmd->word[0], "recruit"))
	{
		long brain = cmd->number - 1;
		int result = AE_RECRUIT_NONE;

		if (cmd->number > 0)
			result = ae_fireteam_recruit_brain(brain, fireteam, FALSE, FALSE);
		else
			/* (none named: the first bot of the team in another fireteam that can come) */
			for (brain = 0; brain < BOTS_BRAINS && result != AE_RECRUIT_OK; brain++)
				if (ae_fireteam_of_brain(brain) != NONE && ae_fireteam_of_brain(brain) != fireteam)
					result = ae_fireteam_recruit_brain(brain, fireteam, FALSE, FALSE);
		if (cmd->number <= 0 && result == AE_RECRUIT_OK)
			brain--;
		if (result == AE_RECRUIT_OK)
			answer(source, line, TRUE, "bot %ld is in fireteam %ld", brain + 1, fireteam);
		else
			answer(source, line, FALSE, "no bot could join (%d)", result);
		return;
	}
	if (player->unit_index != NONE && object_try_and_get(player->unit_index))
	{
		here = object_get(player->unit_index)->object.position;
		has_here = TRUE;
	}
	/* (smart: the wheel's SMART tap on the nearest vehicle with a free seat or weapon on the ground within 15 units of the host,
	else on the fireteam's own order point, else at the host's feet; smart here: no object, smart <word>: only an object whose
	tag's name has the word) */
	if (!strcmp(cmd->word[0], "smart"))
	{
		struct object_iterator iterator;
		long best = NONE;
		real best_distance = 15.0f;
		real_point3d spot;
		char const *only = cmd->words >= 2 ? cmd->word[1] : NULL;
		boolean no_object = (boolean)(only && !strcmp(only, "here"));

		if (!has_here)
		{
			answer(source, line, FALSE, "the host player is dead (no spot for the tap)");
			return;
		}
		/* (a campaign squad not in the level yet: "not yet", the setup asks again) */
		if (ae_fireteam_campaign_on() && ae_companion_bodies() == 0)
		{
			answer_not_yet(source, line, "no companion has a body yet");
			return;
		}
		spot = here;
		object_iterator_new(&iterator, _object_mask_weapon | _object_mask_vehicle, 0);
		while (!no_object && object_iterator_next(&iterator))
		{
			struct object_datum *object = object_get(iterator.index);
			real distance = (real)sqrt(distance_squared3d(&object->object.position, &here));

			if (distance >= best_distance || (TEST_FLAG(_object_mask_vehicle, object->object.type) ?
				!ae_companion_has_free_seat(iterator.index) : object->object.parent_object_index != NONE))
				continue;
			if (only && !strstr(tag_get_name(object->definition_index), only))
				continue;
			best = iterator.index;
			best_distance = distance;
		}
		if (best != NONE)
			spot = object_get(best)->object.position;
		else
			(void)ae_fireteam_order_point_of(fireteam, &spot);
		ae_bots_marks_heard(player, best != NONE ? AE_MARK_KIND_ITEM : AE_MARK_KIND_PLACE, best, &spot, AE_WHEEL_SMART);
		answer(source, line, TRUE, "fireteam %ld: SMART tap on %s", fireteam, best != NONE ? "an object" : "a place");
		return;
	}
	/* (the campaign squad: MOUNT and FALL IN as its wheel gives them) */
	if (ae_fireteam_campaign_on() && has_here && (!strcmp(cmd->word[0], "mount") || !strcmp(cmd->word[0], "regroup")))
	{
		if (ae_companion_bodies() == 0)
		{
			answer_not_yet(source, line, "no companion has a body yet");
			return;
		}
		ae_bots_marks_heard(player, AE_MARK_KIND_PLACE, NONE, &here, !strcmp(cmd->word[0], "mount") ? AE_WHEEL_RIDE : AE_WHEEL_REGROUP);
		answer(source, line, TRUE, "fireteam %ld: %s", fireteam, !strcmp(cmd->word[0], "mount") ? "mount" : "fall in");
		return;
	}
	if (!strcmp(cmd->word[0], "mount"))
	{
		answer(source, line, FALSE, "mount is the campaign squad's");
		return;
	}
	/* (ahead <units>: the point that far along the host's facing; the squad takes the ground under it) */
	if (cmd->words == 3 && has_here)
	{
		real_vector3d forward;

		(void)ahead_of(player->unit_index, (real)cmd->number, &here, &forward);
	}
	for (index = 0; index < (short)(sizeof(orders) / sizeof(orders[0])); index++)
		if (!strcmp(cmd->word[0], orders[index].name))
		{
			boolean needs_point = orders[index].kind >= _ae_order_attack;

			if (needs_point && !has_here)
			{
				answer(source, line, FALSE, "the host player is dead (no spot for the order)");
				return;
			}
			/* (REGROUP as the wheel's: called again while the squad is formed about the host, it plays free) */
			if (orders[index].kind == _ae_order_regroup && ae_bots_fireteam_regroup(fireteam))
			{
				answer(source, line, TRUE, "fireteam %ld: regroup again, the squad plays free", fireteam);
				return;
			}
			if (orders[index].kind != _ae_order_regroup)
				ae_fireteam_order((int)fireteam, orders[index].kind, needs_point ? &here : NULL, NONE);
			answer(source, line, TRUE, "fireteam %ld: %s", fireteam, orders[index].name);
			return;
		}
}

/* biped [list|use <n>|off|check <n>]: the biped packs this PC has */
static void command_biped(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *what = cmd->words ? cmd->word[0] : "list";
	int slot;

	if (!strcmp(what, "list"))
	{
		char text[192];
		size_t used = 0;

		text[0] = 0;
		for (slot = 1; slot <= 4 && used + 40 < sizeof(text); slot++)
		{
			char const *name = ae_weapon_pack_biped_name(slot);

			used += (size_t)snprintf(text + used, sizeof(text) - used, "%s%d %s%s", slot > 1 ? "; " : "", slot,
				name ? name : "none", name && ae_weapon_pack_biped_added(slot) ? " (on the map)" : "");
		}
		answer(source, line, TRUE, "biped packs: %s; PLAYER MODEL now %ld", text, config_integer("debug.player_model"));
		return;
	}
	if (!strcmp(what, "off") || !strcmp(what, "use"))
	{
		long model = !strcmp(what, "use") ? cmd->number : 0;
		char value[8];

		snprintf(value, sizeof(value), "%ld", model);
		config_set("debug.player_model", value);
		answer(source, line, TRUE, "PLAYER MODEL %s: takes effect when the next map loads", model ? "set" : "off");
		return;
	}
	answer(source, line, TRUE, "biped pack %ld: %s", cmd->number, ae_weapon_pack_biped_report((int)cmd->number));
}

/* whether the command changes the game, so waits for the tick */
/* the player's unit turned to look at a point from its eyes, pitch and all (a staged scene's thing on the ground in view) */
static void look_at(long player_index, real_point3d const *point)
{
	long unit_index = living_unit(player_index);
	struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
	real_point3d eye;
	real_vector3d forward, level;
	real length;

	if (unit_index == NONE || !player)
		return;
	unit_get_camera_position(unit_index, &eye);
	forward.i = point->x - eye.x;
	forward.j = point->y - eye.y;
	forward.k = point->z - eye.z;
	length = (real)sqrt(forward.i * forward.i + forward.j * forward.j + forward.k * forward.k);
	if (length < 0.01f)
		return;
	forward.i /= length;
	forward.j /= length;
	forward.k /= length;
	level = forward;
	level.k = 0.0f;
	length = (real)sqrt(level.i * level.i + level.j * level.j);
	if (length > 0.001f)
	{
		level.i /= length;
		level.j /= length;
		unit_get(unit_index)->unit.desired_facing_vector = level;
	}
	unit_get(unit_index)->unit.desired_aiming_vector = forward;
	unit_get(unit_index)->unit.desired_looking_vector = forward;
	unit_get(unit_index)->unit.aiming_vector = forward;
	unit_get(unit_index)->unit.looking_vector = forward;
	if (player->local_player_index != NONE)
		player_control_set_facing(player->local_player_index, &forward);
}

/* campaign_weapons: the settings of AE weapons in levels, and goto: the host stands two steps from a swapped weapon on the ground,
facing it (the first of four sides with room) */
static void command_campaign_weapons(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *verb = cmd->word[0];
	char text[400];

	if (!strcmp(verb, "status"))
	{
		ae_campaign_weapons_status(text, sizeof text);
		answer(source, line, TRUE, "%s", text);
	}
	else if (!strcmp(verb, "on") || !strcmp(verb, "off"))
	{
		config_set("game.campaign_ae_weapons", !strcmp(verb, "on") ? "true" : "false");
		answer(source, line, TRUE, "campaign weapons %s from the next level", verb);
	}
	else if (!strcmp(verb, "share"))
	{
		char value[16];

		snprintf(value, sizeof value, "%ld", cmd->number);
		config_set("game.campaign_ae_weapons_share", value);
		answer(source, line, TRUE, "campaign weapons share %ld%% from the next level", cmd->number);
	}
	else if (!strcmp(verb, "squad"))
	{
		config_set("game.companions_loadout", cmd->word[1]);
		answer(source, line, TRUE, "squad loadout %s for the bodies that spawn from now", cmd->word[1]);
	}
	else
	{
		static real const side[4][2] = { { -1.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, -1.0f }, { 0.0f, 1.0f } };
		float x = 0.0f, y = 0.0f, z = 0.0f;
		int count, each, spot;

		if (!config_boolean("game.campaign_ae_weapons"))
		{
			answer(source, line, FALSE, "campaign weapons are off (set game.campaign_ae_weapons before the level)");
			return;
		}
		count = ae_campaign_weapons_spot((int)cmd->number, &x, &y, &z);
		if (!count)
		{
			answer_not_yet(source, line, "no weapon on the ground has been swapped yet");
			return;
		}
		if (cmd->number > count)
		{
			answer(source, line, FALSE, "campaign weapons: %d swapped on the ground, not %ld", count, cmd->number);
			return;
		}
		if (living_unit(me()) == NONE)
		{
			answer(source, line, FALSE, "could not move there (no living player)");
			return;
		}
		/* (the nth swapped weapon, else the next one with room beside it: a weapon inside a vehicle's hold or a wall has none) */
		for (spot = (int)cmd->number; spot <= count; spot++)
		{
			ae_campaign_weapons_spot(spot, &x, &y, &z);
			for (each = 0; each < 4; each++)
			{
				real_point3d at, fixed;

				at.x = x + side[each][0] * 2.0f;
				at.y = y + side[each][1] * 2.0f;
				at.z = z + 0.1f;
				if (object_get(living_unit(me()))->object.parent_object_index == NONE &&
					!biped_fix_position(living_unit(me()), NONE, &at, &fixed, 2.0f, FALSE, TRUE, TRUE))
					continue;
				if (!player_teleport(me(), NONE, &at))
					continue;
				face(me(), (real)atan2(y - at.y, x - at.x));
				answer(source, line, TRUE, "at %.1f %.1f %.1f, facing the weapon %d of %d at %.1f %.1f %.1f", at.x, at.y, at.z,
					spot, count, x, y, z);
				tell_players("DEV: the host moved to %.0f %.0f %.0f", at.x, at.y, at.z);
				return;
			}
		}
		answer(source, line, FALSE, "no room beside any swapped weapon from the %ld-th on", cmd->number);
	}
}

/* skip_training: the setting of the first level's short start (game.campaign_skip_training), taking effect from the next level */
static void command_skip_training(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *verb = cmd->word[0];
	char text[200];

	if (strcmp(verb, "status"))
		config_set("game.campaign_skip_training", !strcmp(verb, "on") ? "true" : "false");
	ae_skip_training_status(text, sizeof text);
	answer(source, line, TRUE, "%s", text);
}

/* script_refuse: the script the next MCC level's script check refuses (debug.script_refuse), for the notice of switched off scripts */
static void command_script_refuse(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *verb = cmd->word[0];
	char text[240];

	if (strcmp(verb, "status"))
		config_set("debug.script_refuse", !strcmp(verb, "off") ? "" : verb);
	ae_script_notice_status(text, sizeof text);
	answer(source, line, TRUE, "%s", text);
}

/* actor: an AI of an actor variant the map has (its tag's name or a part of it), placed ahead of the host facing them and
in no encounter, as the firing range places its AI; or those placed killed, each still alive (a kill in the tick of its
placing does not take, so a list places them in one test and kills them in the next): a model's look alive and dead,
staged */
#define ACTORS_PLACED 8
static long actors_placed[ACTORS_PLACED];
static int actors_placed_count;

/* the living unit the last `actor` placed: NONE if none is */
static long last_actor_placed(void)
{
	int each;

	for (each = actors_placed_count - 1; each >= 0; each--)
	{
		struct unit_datum const *unit = (struct unit_datum const *)object_try_and_get_and_verify_type(actors_placed[each],
			_object_mask_unit);

		if (unit && !TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
			return actors_placed[each];
	}
	return NONE;
}

/* (a unit killed by a bullet to the chest from in front, noted as kill dummy notes it: the body falls as a shot one
does) */
static void actor_shot_dead(long unit_index, struct unit_datum const *unit)
{
	real_vector3d forward = unit->object.forward, direction;
	real_point3d epicenter;
	real height = 2.0f * (unit->object.bounding_sphere_center.z - unit->object.position.z);

	forward.k = 0.0f;
	if (normalize3d(&forward) <= 0.0f)
	{
		forward.i = 1.0f;
		forward.j = 0.0f;
	}
	epicenter.x = unit->object.position.x + forward.i * 0.15f;
	epicenter.y = unit->object.position.y + forward.j * 0.15f;
	epicenter.z = unit->object.position.z + height * 0.65f;
	direction.i = -forward.i;
	direction.j = -forward.j;
	direction.k = 0.0f;
	biped_ragdoll_note_killing_blow(unit_index, &epicenter, &direction, 0.0f, AE_DAMAGE_CATEGORY_BULLET);
	unit_kill(unit_index);
}

/* (a frag grenade's explosion, the map's first grenade's, at a unit's feet: its damage and push as a thrown one's;
FALSE when the map has none) */
static boolean actor_blasted(struct unit_datum const *unit)
{
	struct game_globals *globals = scenario_get_game_globals();
	struct game_globals_grenade *grenade;
	char const *marker_names[1] = { "" };
	real_point3d point = unit->object.position;
	long effect_index;

	if (!globals || globals->grenades.count <= 0)
		return FALSE;
	grenade = TAG_BLOCK_GET_ELEMENT(&globals->grenades, 0, struct game_globals_grenade);
	if (grenade->projectile.index == NONE)
		return FALSE;
	effect_index = projectile_definition_get(grenade->projectile.index)->projectile.effect.index;
	if (effect_index == NONE)
		return FALSE;
	point.z += 0.05f;
	effect_new_unattached_from_markers(effect_index, NONE, NULL, 1, marker_names, &point, global_up3d, 0.0f, 0.0f,
		NULL, NULL, TRUE);
	return TRUE;
}

void ae_dev_cmd_actors_in_view(int *placed, int *in_view)
{
	enum { VIEW_DISTANCE = 60 };
	long host = me() != NONE ? living_unit(me()) : NONE;
	int each;

	*placed = *in_view = 0;
	for (each = 0; each < actors_placed_count; each++)
	{
		struct unit_datum const *unit = (struct unit_datum const *)object_try_and_get_and_verify_type(actors_placed[each],
			_object_mask_unit);
		real_vector3d to;
		real distance;

		if (!unit)
			continue;
		(*placed)++;
		if (host == NONE)
			continue;
		to.i = unit->object.position.x - object_get(host)->object.position.x;
		to.j = unit->object.position.y - object_get(host)->object.position.y;
		to.k = unit->object.position.z - object_get(host)->object.position.z;
		distance = normalize3d(&to);
		/* (ahead within 50 degrees of where the player looks, the unit's looking vector as the camera follows it,
		within VIEW_DISTANCE: on the picture, walls aside) */
		if (distance > 0.0f && distance <= VIEW_DISTANCE &&
			dot_product3d(&to, &unit_get(host)->unit.looking_vector) >= 0.64f)
			(*in_view)++;
	}
}

/* the structure's floor straight below a point, within 60 units: how far down it is (-1 none) */
static real drop_at(real_point3d const *at)
{
	struct collision_result collision;
	real_point3d start = *at;
	real_vector3d down;

	down.i = 0.0f;
	down.j = 0.0f;
	down.k = -60.0f;
	start.z += 0.2f;
	if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
		&start, &down, NONE, &collision) && collision.type == _collision_result_structure)
		return at->z - collision.point.z;
	return -1.0f;
}

void ae_dev_cmd_drops(float *below, float *ahead)
{
	long host = me() != NONE ? living_unit(me()) : NONE;
	real_vector3d look;
	int step;

	*below = *ahead = -1.0f;
	if (host == NONE)
		return;
	*below = drop_at(&object_get(host)->object.position);
	look = unit_get(host)->unit.looking_vector;
	look.k = 0.0f;
	if (normalize3d(&look) <= 0.0f)
		return;
	/* (a walk off a ledge: the deepest floor 2, 4 or 6 units ahead, where a step off lands) */
	for (step = 1; step <= 3; step++)
	{
		real_point3d point = object_get(host)->object.position;
		real drop;

		point.x += look.i * 2.0f * (real)step;
		point.y += look.j * 2.0f * (real)step;
		drop = drop_at(&point);
		if (drop > *ahead)
			*ahead = drop;
	}
}

static void command_actor(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char error[200];
	long variant, unit_index, host = living_unit(me());
	real_point3d point;
	real_vector3d forward, facing;

	if (!strcmp(cmd->word[0], "kill"))
	{
		int each, killed = 0;

		for (each = 0; each < actors_placed_count; each++)
		{
			long actor_placed = actors_placed[each];
			struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(actor_placed,
				_object_mask_unit);

			if (!unit || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
				continue;
			if (cmd->words < 2)
				actor_shot_dead(actor_placed, unit);
			else if (!actor_blasted(unit))
			{
				answer(source, line, FALSE, "actor: the map has no grenade to blast with");
				return;
			}
			killed++;
		}
		actors_placed_count = 0;
		if (!killed)
			answer(source, line, FALSE, "actor: none placed is alive");
		else
			answer(source, line, TRUE, cmd->words < 2 ? "actor: %d killed" : "actor: %d blasted", killed);
		return;
	}
	if (host == NONE)
	{
		answer(source, line, FALSE, "actor: you have no living unit");
		return;
	}
	variant = find_tag(ACTOR_VARIANT_DEFINITION_TAG, cmd->word[0], "actor variant", error, sizeof error);
	/* (not found as written: its underscores read as spaces, a variant's name with spaces in one word) */
	if (variant == NONE && strchr(cmd->word[0], '_'))
	{
		char spaced[128];
		int at;

		snprintf(spaced, sizeof spaced, "%s", cmd->word[0]);
		for (at = 0; spaced[at]; at++)
			if (spaced[at] == '_')
				spaced[at] = ' ';
		variant = find_tag(ACTOR_VARIANT_DEFINITION_TAG, spaced, "actor variant", error, sizeof error);
	}
	if (variant == NONE)
	{
		answer(source, line, FALSE, "%s", error);
		return;
	}
	ahead_of(host, (real)cmd->number, &point, &forward);
	/* (stood on the ground there: on a rise the point at the host's height was under the ground, and a unit made there
	is outside the map, never active and never drawn) */
	{
		struct collision_result collision;
		real_vector3d down;
		real lifts[2] = { 0.4f, 2.5f };
		int lift;

		down.i = 0.0f;
		down.j = 0.0f;
		down.k = -3.0f;
		/* (the floor below the point first, so a room's ceiling is never taken; the rise's top second) */
		for (lift = 0; lift < 2; lift++)
		{
			real_point3d start = point;

			start.z += lifts[lift];
			if (collision_test_vector(FLAG(_collision_test_structure_bit) |
				FLAG(_collision_test_front_facing_surfaces_bit), &start, &down, NONE, &collision) &&
				collision.type == _collision_result_structure)
			{
				point = collision.point;
				point.z += 0.3f;
				break;
			}
		}
	}
	facing.i = -forward.i;
	facing.j = -forward.j;
	facing.k = 0.0f;
	unit_index = actor_port_place_free(variant, &point, &facing);
	if (unit_index == NONE)
	{
		answer(source, line, FALSE, "actor: %s could not be placed (no AI on this map, or its unit is missing)",
			tag_get_name(variant));
		return;
	}
	if (actors_placed_count == ACTORS_PLACED)
	{
		memmove(actors_placed, actors_placed + 1, (ACTORS_PLACED - 1) * sizeof(actors_placed[0]));
		actors_placed_count--;
	}
	actors_placed[actors_placed_count++] = unit_index;
	answer(source, line, TRUE, "actor: %s placed %ld ahead", tag_get_name(variant), cmd->number);
}

/* pad: what the game takes each local player's pad to be, and a staged scene of the Steam Controller's words (the pad itself
is not needed): the world, the battery, the connection, the notice held on screen, and SETTINGS opened on the scene */
static void command_pad(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	char const *verb = cmd->word[0], *what = cmd->word[1];
	int player = (int)cmd->number;
	char text[480];

	if (!strcmp(verb, "status"))
		ae_steam_pad_status(text, sizeof text);
	else if (!strcmp(verb, "reset"))
	{
		int each;

		ae_pad_notice_reset();
		ae_screen_paddles_dismiss();
		for (each = 0; each < 4; each++)
		{
			ae_steam_pad_stage_world(each, "off");
			ae_steam_pad_stage_battery(each, "off", -1);
			ae_steam_pad_stage_mode(each, "off");
		}
		snprintf(text, sizeof text, "pad: staging and notices cleared");
	}
	else if (!strcmp(verb, "pulse"))
	{
		struct ae_ds5_rumble rumble;
		int strength = ae_ds5_settings_port(player).strength;

		if (!ae_ds5_pulse_named(what, strength, &rumble) || rumble.ms <= 0)
		{
			answer(source, line, FALSE, "pad: %s has no pulse", what);
			return;
		}
		ae_ds5_pulse(player, rumble.left, rumble.right, rumble.ms);
		answer(source, line, TRUE, "pad: player %d %s: left %d right %d for %d ms (strength %d %%)", player + 1, what, rumble.left,
			rumble.right, rumble.ms, strength);
		return;
	}
	else if (!strcmp(verb, "hold"))
	{
		ae_pad_notice_hold(!strcmp(what, "on"));
		snprintf(text, sizeof text, "pad: the controller notice %s", !strcmp(what, "on") ? "stays on screen" : "fades as usual");
	}
	else if (!strcmp(verb, "world"))
	{
		answer(source, line, ae_steam_pad_stage_world(player, what), "pad: player %d world %s", player + 1, what);
		return;
	}
	else if (!strcmp(verb, "mode"))
	{
		answer(source, line, ae_steam_pad_stage_mode(player, what), "pad: player %d connection %s", player + 1, what);
		return;
	}
	else if (!strcmp(verb, "battery"))
	{
		char const *kind = cmd->times >= 0 && strcmp(what, "charging") ? "level" : what;

		answer(source, line, ae_steam_pad_stage_battery(player, kind, (int)(cmd->times >= 0 ? cmd->times : strcmp(what, "charging") ? -1 : 14)),
			"pad: player %d battery %s", player + 1, what);
		return;
	}
	else
	{
		boolean opened = (boolean)ae_screen_settings_dev_open((short)player, !strcmp(what, "settings") ? 0 : !strcmp(what, "controls") ? 1 : 2,
			cmd->words > 2 ? cmd->word[2] : "", text, (int)sizeof(text));

		answer(source, line, opened, "%s", text);
		return;
	}
	answer(source, line, TRUE, "%s", text);
}

/* the commands that run in a campaign level's tick too (it has no game engine): the companions, a move, a vehicle, a seat, the pause menu,
god, the test player, a saved point and a powerup lying ahead */
static boolean campaign_command(struct ae_dev_cmd const *cmd)
{
	return ae_dev_cmd_runs_in_campaign(cmd);
}

static boolean in_tick(int id)
{
	switch (id)
	{
	case AE_DEV_CMD_GIVE:
	case AE_DEV_CMD_SPAWN:
	case AE_DEV_CMD_POWERUP:
	case AE_DEV_CMD_RESPAWN:
	case AE_DEV_CMD_KILL:
	case AE_DEV_CMD_END:
	case AE_DEV_CMD_SCORE:
	case AE_DEV_CMD_CARRY_SKULLS:
	case AE_DEV_CMD_GOTO:
	case AE_DEV_CMD_TIME:
	case AE_DEV_CMD_RESET:
	case AE_DEV_CMD_OPTION:
	case AE_DEV_CMD_FIRETEAM:
	case AE_DEV_CMD_ROUND:
	case AE_DEV_CMD_ZONE:
	case AE_DEV_CMD_DOWN:
	case AE_DEV_CMD_REVIVE:
	case AE_DEV_CMD_GOD:
	case AE_DEV_CMD_UNSEEN:
	case AE_DEV_CMD_SPLIT:
	case AE_DEV_CMD_SEAT:
	case AE_DEV_CMD_RIDE:
	case AE_DEV_CMD_DUMMY:
	case AE_DEV_CMD_CALL:
	case AE_DEV_CMD_FLAG:
	case AE_DEV_CMD_ITEM:
	case AE_DEV_CMD_SPAWNER:
	case AE_DEV_CMD_AMMO:
	case AE_DEV_CMD_MEDAL:
	case AE_DEV_CMD_COMPANION:
	case AE_DEV_CMD_CAMPAIGN_WEAPONS:
	case AE_DEV_CMD_PAUSE:
	case AE_DEV_CMD_HINT:
		return TRUE;
	default:
		return FALSE;
	}
}

static void run(struct ae_dev_cmd const *cmd, char const *line, int source)
{
	/* (a campaign level has no game engine: the companions and a goto still run in its tick) */
	if (in_tick(cmd->id) && !game_engine_running() && !(campaign_command(cmd) && game_in_progress()))
	{
		answer(source, line, FALSE, "no game running");
		return;
	}
	/* (the postgame: the game is over, nothing in it changes; on a host the postgame's own path updates the engine
	outside the tick) */
	if (in_tick(cmd->id) && game_engine_game_over())
	{
		answer(source, line, FALSE, "the game is over");
		return;
	}
	switch (cmd->id)
	{
	case AE_DEV_CMD_GIVE:
		command_give(cmd, line, source);
		break;
	case AE_DEV_CMD_SPAWN:
		command_spawn(cmd, line, source, FALSE);
		break;
	case AE_DEV_CMD_POWERUP:
		command_spawn(cmd, line, source, TRUE);
		break;
	case AE_DEV_CMD_RESPAWN:
		command_kill(cmd, line, source, TRUE);
		break;
	case AE_DEV_CMD_KILL:
		command_kill(cmd, line, source, FALSE);
		break;
	case AE_DEV_CMD_END:
		command_end(cmd, line, source);
		break;
	case AE_DEV_CMD_SCORE:
		command_score(cmd, line, source);
		break;
	case AE_DEV_CMD_CARRY_SKULLS:
		command_carry_skulls(cmd, line, source);
		break;
	case AE_DEV_CMD_GOTO:
		command_goto(cmd, line, source);
		break;
	case AE_DEV_CMD_HINT:
	{
		char text[200];
		int ok = cmd->words == 0 ? ae_hint_say(text, sizeof text) :
			!strcmp(cmd->word[0], "now") ? ae_hint_now(text, sizeof text) :
			ae_hint_tour(!strcmp(cmd->word[0], "tour") ? (int)cmd->number : 0, text, sizeof text);

		answer(source, line, ok, "hint: %s", text);
		break;
	}
	case AE_DEV_CMD_BOTS:
		command_bots(cmd, line, source);
		break;
	case AE_DEV_CMD_OPTION:
		command_option(cmd, line, source);
		break;
	case AE_DEV_CMD_AGENT:
		if (!strcmp(cmd->word[0], "check"))
		{
			ae_test_run_agent_check((int)cmd->number, cmd->word[2], cmd->rest, system_milliseconds());
			answer(source, line, TRUE, "check %ld: %s", cmd->number, cmd->word[2]);
		}
		else if (!strcmp(cmd->word[0], "say"))
		{
			ae_test_run_agent_say(cmd->rest, system_milliseconds());
			answer(source, line, TRUE, "said");
		}
		else
		{
			ae_test_run_agent_clear();
			answer(source, line, TRUE, "cleared");
		}
		break;
	case AE_DEV_CMD_FIRETEAM:
		command_fireteam(cmd, line, source);
		break;
	case AE_DEV_CMD_CONFIG:
	{
		/* (a secret setting's value, ae_secret_settings.h, is in neither the log nor the event stream) */
		int secret = ae_setting_is_secret(cmd->word[0], (int)strlen(cmd->word[0]));
		char shown[LINE];

		snprintf(shown, sizeof shown, "config %s (a secret's value)", cmd->word[0]);
		answering_shown = secret ? shown : NULL;
		setting_keep(cmd->word[0]);
		/* (a per-player setting is player 1's own: the profile's value would win over config's) */
		if (ae_config_player_setting(cmd->word[0]) ? ae_player_setting_put(0, cmd->word[0], cmd->rest) :
			config_set(cmd->word[0], cmd->rest))
			answer(source, line, TRUE, "%s = %s for this run", cmd->word[0], secret ? "(set)" : cmd->rest);
		else
			answer(source, line, FALSE, "no setting %s, or %s does not fit it", cmd->word[0], secret ? "the value" : cmd->rest);
		answering_shown = NULL;
		break;
	}
	case AE_DEV_CMD_MARK:
		answer(source, line, TRUE, "marked");
		break;
	case AE_DEV_CMD_SHOT:
		capture_request_screenshot();
		answer(source, line, TRUE, "screenshot next frame");
		break;
	case AE_DEV_CMD_LIST:
		command_list(cmd, line, source);
		break;
	case AE_DEV_CMD_HELP:
		command_help(cmd, line, source);
		break;
	case AE_DEV_CMD_TIME:
		command_time(cmd, line, source);
		break;
	case AE_DEV_CMD_GAMETYPE:
		answer(source, line, FALSE, "gametype is not built yet (a TEST RUN list's gametype line sets it)");
		break;
	case AE_DEV_CMD_VIEWMODEL:
		command_viewmodel(cmd, line, source);
		break;
	case AE_DEV_CMD_TTK:
		command_ttk(cmd, line, source);
		break;
	case AE_DEV_CMD_DOOR:
		command_door(cmd, line, source);
		break;
	case AE_DEV_CMD_PLAYER:
		command_player(cmd, line, source);
		break;
	case AE_DEV_CMD_POINT:
		command_point(cmd, line, source);
		break;
	case AE_DEV_CMD_FORGE:
	{
		char text[200];
		int done;

		if (!_stricmp(cmd->word[0], "start"))
			done = ae_forge_dev_start(cmd->word[1], text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "mode"))
			done = ae_forge_dev_mode(!_stricmp(cmd->word[1], "monitor"), text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "status"))
			done = ae_forge_dev_status(text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "host"))
			done = ae_forge_dev_host(cmd->word[1], cmd->words > 2 ? cmd->word[2] : "slayer", text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "join"))
			done = ae_forge_dev_join(cmd->word[1], text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "ready"))
			done = ae_forge_dev_ready(text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "load"))
			done = ae_forge_dev_load(cmd->word[1], text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "camera"))
			done = ae_forge_dev_camera(cmd->position, (int)cmd->number, cmd->goal[0], cmd->goal[1], text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "shot"))
			done = ae_forge_dev_shot(text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "maps"))
			done = ae_forge_dev_maps(text, (int)sizeof(text));
		else if (!_stricmp(cmd->word[0], "play"))
			done = ae_forge_dev_play(cmd->word[1], cmd->word[2], text, (int)sizeof(text));
		else
		{
			char const *edit = cmd->word[0];
			int op = !_stricmp(edit, "place") ? AE_FORGE_DEV_PLACE : !_stricmp(edit, "copy") ? AE_FORGE_DEV_COPY :
				!_stricmp(edit, "delete") ? AE_FORGE_DEV_DELETE : !_stricmp(edit, "grab") ? AE_FORGE_DEV_GRAB :
				!_stricmp(edit, "snap") ? AE_FORGE_DEV_SNAP : !_stricmp(edit, "save") ? AE_FORGE_DEV_SAVE :
				!_stricmp(edit, "gametype") ? AE_FORGE_DEV_GAMETYPE : !_stricmp(edit, "volume") ? AE_FORGE_DEV_VOLUME :
				!_stricmp(edit, "testspawn") ? AE_FORGE_DEV_TESTSPAWN : !_stricmp(edit, "ai") ? AE_FORGE_DEV_AI :
				!_stricmp(edit, "route") ? AE_FORGE_DEV_ROUTE : !_stricmp(edit, "kill") ? AE_FORGE_DEV_KILL :
				!_stricmp(edit, "move") ? AE_FORGE_DEV_MOVE : !_stricmp(edit, "send") ? AE_FORGE_DEV_SEND :
				!_stricmp(edit, "dump") ? AE_FORGE_DEV_DUMP : !_stricmp(edit, "clear") ? AE_FORGE_DEV_CLEAR :
				!_stricmp(edit, "export") ? AE_FORGE_DEV_EXPORT : !_stricmp(edit, "import") ? AE_FORGE_DEV_IMPORT :
				!_stricmp(edit, "face") ? AE_FORGE_DEV_FACE : !_stricmp(edit, "where") ? AE_FORGE_DEV_WHERE :
				!_stricmp(edit, "ff") ? (!_stricmp(cmd->word[1], "ammo") ? AE_FORGE_DEV_AMMO : AE_FORGE_DEV_FF) : AE_FORGE_DEV_LIST;
			char const *tag = op == AE_FORGE_DEV_PLACE || op == AE_FORGE_DEV_SAVE || op == AE_FORGE_DEV_VOLUME || op == AE_FORGE_DEV_AI || op == AE_FORGE_DEV_SEND ||
				op == AE_FORGE_DEV_EXPORT || op == AE_FORGE_DEV_IMPORT ? cmd->word[1] :
				op == AE_FORGE_DEV_GAMETYPE ? cmd->word[2] : NULL;

			/* (settings biped|hands <team> <name> | fog <atmosphere>) */
			if (!_stricmp(edit, "settings"))
			{
				op = !_stricmp(cmd->word[1], "biped") ? AE_FORGE_DEV_BIPED : !_stricmp(cmd->word[1], "hands") ? AE_FORGE_DEV_HANDS :
					AE_FORGE_DEV_FOG;
				tag = op == AE_FORGE_DEV_FOG ? NULL : cmd->word[3];
			}
			done = ae_forge_dev_edit(op, tag, (int)cmd->number, cmd->has_position,
				cmd->position, cmd->goal[0], text, (int)sizeof(text));
		}

		/* (forge start while Forge's tags are written: being made, so a TEST RUN's setup waits for them) */
		if (done < 0)
			answer_being_made(source, line, text);
		else
			answer(source, line, done ? TRUE : FALSE, "%s", text);
		break;
	}
	case AE_DEV_CMD_BOTSKILL:
		command_botskill(cmd, line, source);
		break;
	case AE_DEV_CMD_BOTSTYLE:
		command_botstyle(cmd, line, source);
		break;
	case AE_DEV_CMD_DUMMY:
		command_dummy(cmd, line, source);
		break;
	case AE_DEV_CMD_HUD:
		command_hud(cmd, line, source);
		break;
	case AE_DEV_CMD_TUNE:
		command_tune(cmd, line, source);
		break;
	case AE_DEV_CMD_VIEW:
		if (!strcmp(cmd->word[0], "bots"))
		{
			char text[160];
			boolean ok = ae_view_bots_command(cmd->words > 1 ? cmd->word[1] : "on", cmd->number, text, sizeof(text));

			answer(source, line, ok, "%s", text);
		}
		else
			answer(source, line, FALSE, "the dev views are not built yet (view bots is)");
		break;
	case AE_DEV_CMD_RESET:
		command_reset(line, source);
		break;
	case AE_DEV_CMD_ROUND:
	case AE_DEV_CMD_ZONE:
	case AE_DEV_CMD_DOWN:
	case AE_DEV_CMD_REVIVE:
		command_round(cmd, line, source);
		break;
	case AE_DEV_CMD_GOD:
		command_god(cmd, line, source);
		break;
	case AE_DEV_CMD_MEDAL:
		command_medal(cmd, line, source);
		break;
	case AE_DEV_CMD_CAMPAIGN_WEAPONS:
		command_campaign_weapons(cmd, line, source);
		break;
	case AE_DEV_CMD_INTRO:
		/* (the runner reads the line when it loads the level: nothing to do once the level is up) */
		answer(source, line, TRUE, "the level's intro was asked for at its load");
		break;
	case AE_DEV_CMD_CAMPAIGN:
	{
		struct ae_campaign campaign;
		short difficulty = cmd->words == 2 || cmd->words == 4 ? (short)atoi(cmd->word[1]) : 1;

		if (game_in_progress() && !main_menu_is_active())
		{
			answer(source, line, FALSE, "campaign: from the menus only (leave this game first)");
			break;
		}
		memset(&campaign, 0, sizeof campaign);
		if (cmd->number == 0)
		{
			answer(source, line, ae_campaign_continue(&campaign), "campaign: CONTINUE from the saved game");
			break;
		}
		if (cmd->words >= 3)
			ae_companion_won_after(atoi(cmd->word[cmd->words - 1]));
		answer(source, line, ae_campaign_start(&campaign, (short)(cmd->number - 1), difficulty), "campaign level %ld starts", cmd->number);
		break;
	}
	case AE_DEV_CMD_COMPANION:
	{
		char text[200];

		/* (kill and revert wait while the companions asked for have no body yet (the level's intro, their join): "not
		yet", so a TEST RUN's setup asks again until they are there) */
		if (cmd->words == 1 && (!strcmp(cmd->word[0], "kill") || !strcmp(cmd->word[0], "dry") || !strcmp(cmd->word[0], "bare") || !strcmp(cmd->word[0], "nades") || !strcmp(cmd->word[0], "down") ||
			!strcmp(cmd->word[0], "wait") ||
			!strcmp(cmd->word[0], "revert")) &&
			ae_companion_bodies() == 0)
		{
			answer_not_yet(source, line, "no companion has a body yet");
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "kill"))
		{
			int killed = ae_companion_kill();

			answer(source, line, killed > 0, killed > 0 ? "%d companion(s) killed" : "no companion is asked for (%d)", killed);
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "dry"))
		{
			int emptied = ae_companion_dry();

			answer(source, line, emptied > 0, emptied > 0 ? "%d companion(s) with no ammunition" : "no companion has a body (%d)", emptied);
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "bare"))
		{
			int emptied = ae_companion_dry();

			ae_bots_squad_dev_bare(emptied > 0);
			answer(source, line, emptied > 0, emptied > 0 ? "%d companion(s) with no ammunition, no weapon fetched" : "no companion has a body (%d)", emptied);
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "nades"))
		{
			int emptied = ae_companion_no_grenades();

			answer(source, line, emptied > 0, emptied > 0 ? "%d companion(s) with no grenades" : "no companion has a body (%d)", emptied);
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "wait"))
			answer(source, line, TRUE, "%ld companion(s) have a body", (long)ae_companion_bodies());
		/* (near: "not yet" until every companion with a body is that close to the player) */
		else if (cmd->words == 2 && !strcmp(cmd->word[0], "near"))
		{
			real farthest = ae_companion_farthest();

			if (ae_companion_bodies() <= 0 || farthest < 0.0f || farthest > (real)cmd->number)
				answer_not_yet(source, line, "a companion is farther than that");
			else
				answer(source, line, TRUE, "every companion is within %ld of the player (farthest %.1f)", (long)cmd->number, farthest);
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "down"))
		{
			int downed = ae_companion_down_humans();

			answer(source, line, downed > 0, downed > 0 ? "%d human player(s) killed" : "no human player is alive (%d)", downed);
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "revert"))
		{
			main_revert_map();
			answer(source, line, TRUE, "the level reverts to its checkpoint");
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "won"))
		{
			main_won_map();
			answer(source, line, TRUE, "the level is won");
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "off"))
		{
			ae_companion_stop();
			answer(source, line, TRUE, "companions sent off");
		}
		else if (cmd->words == 1 && !strcmp(cmd->word[0], "reset"))
		{
			int kept = ae_companion_reset();

			answer(source, line, TRUE, kept < 0 ? "no companions to reset" : "%d companion(s) kept, put beside you", kept);
		}
		else
			answer(source, line, ae_companion_spawn((int)cmd->number, text, sizeof text) > 0, "%s", text);
		break;
	}
	case AE_DEV_CMD_FIREFIGHT:
		command_firefight(cmd, line, source);
		break;
	case AE_DEV_CMD_RANGE:
		command_range(cmd, line, source);
		break;
	case AE_DEV_CMD_SKIP_TRAINING:
		command_skip_training(cmd, line, source);
		break;
	case AE_DEV_CMD_SCRIPT_REFUSE:
		command_script_refuse(cmd, line, source);
		break;
	case AE_DEV_CMD_PAD:
		command_pad(cmd, line, source);
		break;
	case AE_DEV_CMD_ACTOR:
		command_actor(cmd, line, source);
		break;
	case AE_DEV_CMD_UNSEEN:
		command_unseen(cmd, line, source);
		break;
	case AE_DEV_CMD_MAPS:
	{
		/* (answer's own line holds 240 characters: the library cuts its line there, with "...") */
		char text[240];
		int done = ae_map_library_dev(cmd->rest, text, sizeof(text));

		answer(source, line, done ? TRUE : FALSE, "%s", text);
		break;
	}
	case AE_DEV_CMD_SPLIT:
		command_split(cmd, line, source);
		break;
	case AE_DEV_CMD_BIPED:
		command_biped(cmd, line, source);
		break;
	case AE_DEV_CMD_REPLAY:
		command_replay(cmd, line, source);
		break;
	case AE_DEV_CMD_SEAT:
		command_seat(cmd, line, source);
		break;
	case AE_DEV_CMD_RIDE:
		command_ride(cmd, line, source);
		break;
	case AE_DEV_CMD_CALL:
		command_call(cmd, line, source);
		break;
	case AE_DEV_CMD_ROUNDCARD:
		command_roundcard(cmd, line, source);
		break;
	case AE_DEV_CMD_FLAG:
		command_flag(cmd, line, source);
		break;
	case AE_DEV_CMD_RECORD_MEDALS:
		command_record_medals(cmd, line, source);
		break;
	case AE_DEV_CMD_PGCR_DEMO:
		command_pgcr_demo(cmd, line, source);
		break;
	case AE_DEV_CMD_PARTY:
	{
		char party_text[400];
		boolean party_ok = (boolean)ae_party_online_dev(cmd, party_text, (int)sizeof(party_text));

		answer(source, line, party_ok, "%s", party_text);
		break;
	}
	case AE_DEV_CMD_MOTD_RESET:
		ae_screen_motd_reset();
		answer(source, line, TRUE, "MESSAGE OF THE DAY forgot what was seen: the next main menu opens it first");
		break;
	case AE_DEV_CMD_MOTD_OFFLINE:
		ae_screen_motd_offline();
		answer(source, line, TRUE, "MESSAGE OF THE DAY asks no master until the game restarts");
		break;
	case AE_DEV_CMD_CAMERA:
		if (!ae_dev_camera_set_third((short)cmd->number, !strcmp(cmd->word[0], "third")))
		{
			answer(source, line, FALSE, "no view %ld", cmd->number + 1);
			break;
		}
		answer(source, line, TRUE, "view %ld: third person %s", cmd->number + 1, !strcmp(cmd->word[0], "third") ? "on" : "off");
		break;
	case AE_DEV_CMD_HITCH:
		/* (0.9.0) this machine's game stops once, as a long frame would (the game's own Sleep); with after, from
		ae_dev_cmd_tick once that many seconds have gone (a TEST RUN's joiner sets it in the menus, before its join) */
		if (cmd->seed)
		{
			hitch_ms = (unsigned long)cmd->number;
			hitch_due = system_milliseconds() + cmd->seed * 1000ul;
			answer(source, line, TRUE, "a hitch of %ld ms in %lu s, in a game", cmd->number, cmd->seed);
			break;
		}
		hitch_now((unsigned long)cmd->number);
		answer(source, line, TRUE, "a hitch of %ld ms", cmd->number);
		break;
	case AE_DEV_CMD_JOIN_LAN:
		/* (0.9.0 TEST RUN's joiner) from the menus: search the LAN and join the first game, as JOIN LAN GAMES would */
		if (game_in_progress() && !main_menu_is_active())
		{
			answer(source, line, FALSE, "join_lan: from the menus only (leave this game first)");
			break;
		}
		ae_ui_replace_menus();
		answer(source, line, (boolean)ae_lobby_join_first_available().ok, "join_lan: searching the LAN");
		break;
	case AE_DEV_CMD_PAUSE:
	{
		boolean opened = (boolean)ae_pause_dev_open((boolean)(cmd->words == 1));

		answer(source, line, opened, opened ? (cmd->words == 1 ? "pause: the classic pause menu is open" : "pause: the pause menu is open") :
			"pause: no pause menu opened (one is open already, or the game does not allow one)");
		break;
	}
	case AE_DEV_CMD_JOIN_CLOSED:
	{
		/* a join refused as closed (code 5, a host changing maps) over the menus: the join helper's waiting dialog and its
		tries, each refused while refusals are left */
		struct ae_flow_screen flow;

		if (game_in_progress() && !main_menu_is_active())
		{
			answer(source, line, FALSE, "join_closed: from the menus only (leave this game first)");
			break;
		}
		memset(&flow, 0, sizeof(flow));
		ae_flow_full_density(&flow);
		answer(source, line, (boolean)ae_join_helper_stage_closed((int)cmd->number, &flow.density),
			"join_closed: the host refuses %ld tr%s as closed", cmd->number, cmd->number == 1 ? "y" : "ies");
		break;
	}
	case AE_DEV_CMD_MENU:
	{
		/* (0.9.3 menu settings [player <n>] find <text>: SETTINGS' top level with the text in FIND A SETTING's field, from
		the menus or over an open SETTINGS; menu game_options <filter> [change <option>=<value> ...]: the screen opened
		with the changes made, a TEST RUN's staged scene) */
		if (!strcmp(cmd->word[0], "settings"))
		{
			char menu_text[160];
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active() && !ae_screen_settings_is_open())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first), or with SETTINGS open");
				break;
			}
			/* (menu settings [player <n>] row <key>: that row's group, the row focused) */
			if (!strcmp(cmd->word[1], "row") || (!strcmp(cmd->word[1], "player") && !strcmp(cmd->word[3], "row")))
			{
				char const *key = cmd->word[!strcmp(cmd->word[1], "row") ? 2 : 4];

				menu_ok = (boolean)ae_screen_settings_open_row(key, (short)cmd->number);
				answer(source, line, menu_ok, menu_ok ? "dev: menu settings row %s opened" : "menu settings: no row %s", key);
				if (menu_ok)
					platform_log("dev: menu settings row %s opened", key);
				break;
			}
			menu_ok = (boolean)ae_screen_settings_dev_find((short)cmd->number, cmd->rest, menu_text,
				(int)sizeof(menu_text));
			answer(source, line, menu_ok, "%s", menu_text);
			break;
		}
		/* (0.9.3 menu tournament [focus <id>]; menu matchmaking [online] [focus <id>]; menu career [player <n>] [focus <id>]: the
		tournament's screens, from the menus; `menu matchmaking social ...` still opens the tournament (an alias for one release)) */
		/* (rc8: Firefight's lobby and screens, staged scenes) */
		if (!strcmp(cmd->word[0], "firefight"))
		{
			char menu_why[120];
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_firefight_dev_menu(cmd, menu_why, (int)sizeof(menu_why));
			answer(source, line, menu_ok, menu_ok ? "firefight %s done" : "menu firefight: %s", menu_ok ? cmd->word[1] : menu_why);
			break;
		}
		/* (rc8: the randomizer's screens, staged scenes) */
		if (!strcmp(cmd->word[0], "randomizer"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_screen_randomizer_open_staged(cmd->word[1]);
			answer(source, line, menu_ok, menu_ok ? "randomizer %s open" : "menu randomizer %s: did not open", cmd->word[1]);
			break;
		}
		/* (the Theater over the recordings in the folder; delete: its delete dialog open on the first) */
		if (!strcmp(cmd->word[0], "theater"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			int each, empty = 0, delete_dialog = 0;

			for (each = 1; each < cmd->words; each++)
			{
				if (!strcmp(cmd->word[each], "empty"))
					empty = 1;
				else if (!strcmp(cmd->word[each], "delete"))
					delete_dialog = 1;
			}
			menu_ok = (boolean)ae_screen_theater_open_staged(empty, delete_dialog);
			answer(source, line, menu_ok, menu_ok ? "theater open" : "menu theater: did not open");
			break;
		}
		/* (rc9: the FORGE doors, staged: menu forge [hub|building|needs|maps|keys]) */
		if (!strcmp(cmd->word[0], "forge"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_screen_forge_open_staged(cmd->words > 1 ? cmd->word[1] : "hub");
			answer(source, line, menu_ok, menu_ok ? "forge menu open" : "menu forge: did not open (this build has no Forge?)");
			break;
		}
		/* (rc8: DAILY CHALLENGE, a staged scene: a made-up day, no server asked) */
		if (!strcmp(cmd->word[0], "daily"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_screen_daily_open_staged(cmd->words > 1 ? cmd->word[1] : "today");
			answer(source, line, menu_ok, menu_ok ? "daily %s open" : "menu daily %s: did not open", cmd->words > 1 ? cmd->word[1] : "today");
			break;
		}
		/* (rc8: the campaign's rule screens, staged scenes) */
		if (!strcmp(cmd->word[0], "skulls") || !strcmp(cmd->word[0], "skullrules") || !strcmp(cmd->word[0], "scoring") ||
			!strcmp(cmd->word[0], "coopoptions") || !strcmp(cmd->word[0], "saved") || !strcmp(cmd->word[0], "leaderboard"))
		{
			boolean menu_ok = FALSE;
			int each, flag_a = 0, flag_b = 0;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			for (each = 1; each < cmd->words; each++)
			{
				if (!strcmp(cmd->word[each], "questions") || !strcmp(cmd->word[each], "reset") || !strcmp(cmd->word[each], "changed") ||
					!strcmp(cmd->word[each], "empty") || !strcmp(cmd->word[each], "on") || !strcmp(cmd->word[each], "last"))
					flag_a = 1;
				else if (!strcmp(cmd->word[each], "delete") || !strcmp(cmd->word[each], "best"))
					flag_b = 1;
			}
			if (!strcmp(cmd->word[0], "skulls"))
				menu_ok = (boolean)ae_screen_skulls_open_staged(flag_a);
			else if (!strcmp(cmd->word[0], "skullrules"))
				menu_ok = (boolean)ae_screen_skull_rules_open_staged(flag_a);
			else if (!strcmp(cmd->word[0], "scoring"))
				menu_ok = (boolean)ae_screen_scoring_open_staged(cmd->words < 2 || flag_a);
			else if (!strcmp(cmd->word[0], "coopoptions"))
				menu_ok = (boolean)ae_screen_coop_options_open_staged(flag_a);
			else if (!strcmp(cmd->word[0], "saved"))
				menu_ok = (boolean)ae_screen_saved_games_open_staged(flag_a, flag_b);
			else
				menu_ok = (boolean)ae_screen_leaderboard_open_staged((short)(cmd->number - 1), flag_a);
			answer(source, line, menu_ok, menu_ok ? "%s open" : "menu %s: did not open", cmd->word[0]);
			break;
		}
		if (!strcmp(cmd->word[0], "challenges"))
		{
			ae_screen_challenges_close();
			answer(source, line, (boolean)ae_screen_challenges_open("MENU", (short)cmd->number), "menu challenges");
			break;
		}
		if (!strcmp(cmd->word[0], "matchmaking") || !strcmp(cmd->word[0], "career") || !strcmp(cmd->word[0], "tournament"))
		{
			char const *focus = NULL, *filter = NULL;
			int each, social = !strcmp(cmd->word[0], "tournament") ? 1 : 0;
			boolean menu_ok, open_party = FALSE;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			for (each = 1; each < cmd->words; each++)
			{
				if (!strcmp(cmd->word[each], "focus") && each + 1 < cmd->words)
					focus = cmd->word[++each];
				else if (!strcmp(cmd->word[each], "filter") && each + 1 < cmd->words)
					filter = cmd->word[++each];
				else if (!strcmp(cmd->word[each], "social"))
					social = 1;
				else if (!strcmp(cmd->word[each], "online"))
					social = 0;
				else if (!strcmp(cmd->word[each], "party"))
					open_party = TRUE;
			}
			if (!strcmp(cmd->word[0], "career"))
				{
					/* (a staged scene opens fresh: the one already up closes first) */
					ae_screen_career_close();
					menu_ok = (boolean)ae_screen_career_open("MENU", (short)cmd->number, focus);
				}
			else
			{
				ae_screen_party_close();
				ae_screen_matchmaking_close();
				menu_ok = social ? (boolean)ae_screen_tournament_open_filter(NULL, focus, filter) :
					(boolean)ae_screen_matchmaking_open("MULTIPLAYER");
				/* (rc5: `party` after `menu tournament`: the PARTY manager open over it, as X opens it) */
				if (menu_ok && open_party)
					menu_ok = (boolean)ae_screen_tournament_party_open();
			}
			answer(source, line, menu_ok, menu_ok ? "%s open" : "menu %s: did not open", cmd->word[0]);
			break;
		}
		/* (menu profiles [edit [colours|plain]]: PROFILES, the first profile's EDIT page over it, from the menus) */
		if (!strcmp(cmd->word[0], "profiles"))
		{
			boolean opened, staged = FALSE;
			int words;
			long walk = -1;
			float turn = 0.0f;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			words = cmd->words;
			/* (walk <ms> and turn <deg> after the rest: him held there; the rules have checked them) */
			while (words >= 3 && (!strcmp(cmd->word[words - 2], "walk") || !strcmp(cmd->word[words - 2], "turn")))
			{
				if (!strcmp(cmd->word[words - 2], "walk"))
					walk = atol(cmd->word[words - 1]);
				else
					turn = (float)atof(cmd->word[words - 1]) * 3.14159265f / 180.0f;
				staged = TRUE;
				words -= 2;
			}
			if (words == 2 && !strcmp(cmd->word[1], "first-start"))
			{
				opened = (boolean)ae_screen_profiles_first_start_open_staged();
				menu_chief_stage_end();
				answer(source, line, opened, opened ? "profiles first-start open" : "menu profiles first-start: did not open");
				break;
			}
			opened = (boolean)ae_screen_profiles_dev_open(words < 2 ? 0 : words == 2 ? 1 :
				!strcmp(cmd->word[1], "progress") ? (!strcmp(cmd->word[2], "export") ? 4 : !strcmp(cmd->word[2], "files") ? 5 : 6) :
				!strcmp(cmd->word[2], "colours") ? 2 : 3);
			if (opened && staged)
				menu_chief_stage(walk, turn);
			else
				menu_chief_stage_end();
			answer(source, line, opened, opened ? "profiles open" : "menu profiles: did not open (no profile to edit?)");
			break;
		}
		/* (0.9.4 menu campaign [seat | players <2-4>] [error]: CAMPAIGN with the players seated, or the co-op error dialog, from the menus) */
		if (!strcmp(cmd->word[0], "campaign"))
		{
			boolean menu_ok;
			int each, players = 1, error = 0, workshop = AE_CAMPAIGN_STAGE_REAL, dialog_off = 0;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			for (each = 1; each < cmd->words; each++)
			{
				if (!strcmp(cmd->word[each], "seat"))
					players = 2;
				error |= !strcmp(cmd->word[each], "error");
				/* (workshop [demo|fault|none|saved|damaged]: the custom campaign scenes) */
				if (!strcmp(cmd->word[each], "workshop") && workshop == AE_CAMPAIGN_STAGE_REAL)
					workshop = AE_CAMPAIGN_STAGE_WORKSHOP;
				if (workshop != AE_CAMPAIGN_STAGE_REAL && !strcmp(cmd->word[each], "demo"))
					workshop = AE_CAMPAIGN_STAGE_DEMO;
				if (workshop != AE_CAMPAIGN_STAGE_REAL && !strcmp(cmd->word[each], "fault"))
					workshop = AE_CAMPAIGN_STAGE_FAULT;
				if (workshop != AE_CAMPAIGN_STAGE_REAL && !strcmp(cmd->word[each], "none"))
					workshop = AE_CAMPAIGN_STAGE_NONE;
				if (workshop != AE_CAMPAIGN_STAGE_REAL && !strcmp(cmd->word[each], "saved"))
					workshop = AE_CAMPAIGN_STAGE_SAVED;
				if (workshop != AE_CAMPAIGN_STAGE_REAL && !strcmp(cmd->word[each], "damaged"))
					workshop = AE_CAMPAIGN_STAGE_DAMAGED;
			}
			if (cmd->number >= 2)
				players = (int)cmd->number;
			menu_ok = (boolean)ae_screen_campaign_open_staged(players, error, workshop);
			if (menu_ok)
			{
				int save_level = 0, save_difficulty = 0, difficulty = -1;
				char const *focus = "";

				/* (save <level> <difficulty>, focus <row>, difficulty <0-3>: the screen's made-up saved game, first focus and difficulty) */
				for (each = 1; each + 1 < cmd->words; each++)
				{
					if (!strcmp(cmd->word[each], "save") && each + 2 < cmd->words)
					{
						save_level = atoi(cmd->word[each + 1]);
						save_difficulty = atoi(cmd->word[each + 2]);
					}
					else if (!strcmp(cmd->word[each], "focus"))
						focus = cmd->word[each + 1];
					else if (!strcmp(cmd->word[each], "difficulty"))
						difficulty = atoi(cmd->word[each + 1]);
				}
				ae_screen_campaign_stage_more(save_level, save_difficulty, focus, difficulty);
				dialog_off = !strcmp(focus, "dialog") && !ae_campaign_rows_dialog_enabled();
			}
			answer(source, line, menu_ok, menu_ok ? "CAMPAIGN open%s%s%s" : "menu campaign: did not open%s%s%s",
				dialog_off ? " (the SOLO ONLY dialog is off in this build)" : "",
				players > 1 ? (players == 2 ? " (2 players seated)" : players == 3 ? " (3 players seated)" : " (4 players seated)") : "",
				workshop == AE_CAMPAIGN_STAGE_WORKSHOP ? " (a custom campaign)" : workshop == AE_CAMPAIGN_STAGE_DEMO ?
				" (the made-up campaign)" : workshop == AE_CAMPAIGN_STAGE_FAULT ? " (a made-up fault)" :
				workshop == AE_CAMPAIGN_STAGE_NONE ? " (no custom campaign)" : workshop == AE_CAMPAIGN_STAGE_SAVED ?
				" (a made-up saved game)" : workshop == AE_CAMPAIGN_STAGE_DAMAGED ? " (a made-up saved game that cannot go on)" : "");
			break;
		}
		/* (1.0 menu steam <state> [<percent>]: STEAM ACCOUNT staged on a made-up client state, no Steam traffic; menu steam
		first-start: the first-start page, whatever its key says; both from the menus) */
		/* (1.0 menu maps [<page> [<state>]]: MAPS & MODS staged from made-up data) */
		if (!strcmp(cmd->word[0], "maps"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_screen_maps_hub_open_staged((int)cmd->number, (int)cmd->seed);
			answer(source, line, menu_ok, menu_ok ? "MAPS & MODS open (made-up data)" : "menu maps: did not open");
			break;
		}
		if (!strcmp(cmd->word[0], "mcc"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_mcc_offer_open_found_notice_staged(NULL);
			answer(source, line, menu_ok, menu_ok ? "mcc found-notice open" : "menu mcc found-notice: did not open");
			break;
		}
		if (!strcmp(cmd->word[0], "steam"))
		{
			boolean menu_ok;
			int stage = 0;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			if (!strcmp(cmd->word[1], "first-start"))
			{
				ae_screen_steam_close();
				menu_ok = (boolean)ae_screen_steam_first_open_staged();
			}
			else if (!strcmp(cmd->word[1], "open"))
			{
				ae_screen_steam_close();
				menu_ok = (boolean)ae_screen_steam_open("DEV");
			}
			else
			{
				ae_steam_stage_find(cmd->word[1], &stage);
				menu_ok = (boolean)ae_screen_steam_open_staged(stage, (int)cmd->number);
			}
			answer(source, line, menu_ok, menu_ok ? "steam %s open" : "menu steam %s: did not open", cmd->word[1]);
			break;
		}
		/* (rc5 menu changemap [folder] [all] [version <n>] [<map words>]: CHANGE MAP with a map, or its folder's row, focused, from
the menus; all lists every version of a map, version <n> puts its version choice on the n-th copy) */
		if (!strcmp(cmd->word[0], "changemap"))
		{
			boolean menu_ok;
			char name[64] = "";
			int each, first = 1, folder = 0, all_versions = 0, version = 0;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			/* (the keywords first, in any order: folder, all, version <n>) */
			for (;;)
			{
				if (cmd->words > first && !strcmp(cmd->word[first], "folder"))
					folder = 1;
				else if (cmd->words > first && !strcmp(cmd->word[first], "all"))
					all_versions = 1;
				else if (cmd->words > first + 1 && !strcmp(cmd->word[first], "version") && atoi(cmd->word[first + 1]) > 0)
				{
					version = atoi(cmd->word[first + 1]);
					first++;
				}
				else
					break;
				first++;
			}
			for (each = first; each < AE_DEV_CMD_WORDS && cmd->word[each][0]; each++)
				snprintf(name + strlen(name), sizeof(name) - strlen(name), "%s%s", each > first ? " " : "", cmd->word[each]);
			menu_ok = (boolean)ae_screen_change_map_open_on(name, folder, all_versions, version);
			answer(source, line, menu_ok, menu_ok ? "CHANGE MAP open%s" : "menu changemap: did not open (no map has those words in its name?)",
				folder ? ", on a folder" : "");
			break;
		}
		/* (0.9.4 menu playlist [edit <name>]: CREATE GAME offline with the PLAYLISTS board open, from the menus) */
		if (!strcmp(cmd->word[0], "playlist"))
		{
			boolean menu_ok;
			char name[64] = "";
			int each;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			for (each = 2; each < AE_DEV_CMD_WORDS && cmd->word[each][0]; each++)
				snprintf(name + strlen(name), sizeof(name) - strlen(name), "%s%s", each > 2 ? " " : "", cmd->word[each]);
			menu_ok = (boolean)ae_screen_create_game_playlists_open(name);
			answer(source, line, menu_ok, menu_ok ? "PLAYLISTS open%s%s" : "menu playlist: did not open%s%s", name[0] ? " on " : "", name);
			break;
		}
		/* (menu classic <page>: a screen of the PC menus, "profile" the profile menu, ae_settings/hud/hud a page of its ARENA
		EVOLVED section, from the menus) */
		if (!strcmp(cmd->word[0], "classic"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = ae_classic_screen_open(cmd->word[1]);
			answer(source, line, menu_ok, menu_ok ? "classic %s open" : "menu classic %s: no such screen", cmd->word[1]);
			break;
		}
		/* (menu pve_xp [rankup|same]: his XP card over the menus with a made-up summary) */
		if (!strcmp(cmd->word[0], "pve_xp"))
		{
			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			ae_pve_xp_card_stage(cmd->number == 1);
			answer(source, line, TRUE, "pve_xp: his XP card is up (%s)", cmd->number == 1 ? "rankup" : "same");
			break;
		}
		/* (rc12 menu xp_page settled: the next XP page opens in its end state) */
		if (!strcmp(cmd->word[0], "xp_page"))
		{
			if (cmd->number >= 3)
			{
				answer(source, line, ae_xp_page_open_sample(cmd->number == 5 ? 4 : cmd->number == 4 ? 2 : 1), "xp_page: the made-up multiplayer game%s", cmd->number == 5 ? " in four seats" : cmd->number == 4 ? " in two seats" : "");
				break;
			}
			if (cmd->number == 2)
			{
				answer(source, line, ae_xp_page_open_career(), "xp_page: the CAREER XP page of the last game");
				break;
			}
			ae_screen_xp_page_stage_settled(cmd->number == 1);
			answer(source, line, TRUE, "xp_page: the next page opens %s", cmd->number == 1 ? "in its beat" : "settled");
			break;
		}
		/* (rc12 menu pve_career [section|empty]: PVE CAREER over the menus with made-up records) */
		if (!strcmp(cmd->word[0], "pve_career"))
		{
			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			ae_screen_pve_career_close();
			ae_screen_pve_career_section(cmd->number < 4 ? (int)cmd->number : 0);
			answer(source, line, ae_screen_pve_career_open(0, cmd->number == 4 ? 2 : 1), "pve_career: opened (%s)", cmd->number == 4 ? "a profile with no record" : "made-up records");
			break;
		}
		/* (0.9.4 menu lan: LAN GAMES, searching the network, from the menus; LAN co-op is never listed) */
		if (!strcmp(cmd->word[0], "lan"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			ae_screen_browser_close();
			menu_ok = (boolean)ae_screen_browser_open(AE_BROWSER_LAN);
			answer(source, line, menu_ok, menu_ok ? "LAN GAMES open" : "menu lan: did not open");
			break;
		}
		/* (0.9.4 button canon: menu browser: the SERVER BROWSER (the internet's list), menu gametype: CHANGE GAMETYPE, from the menus) */
		if (!strcmp(cmd->word[0], "browser") || !strcmp(cmd->word[0], "gametype"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			if (!strcmp(cmd->word[0], "browser"))
			{
				ae_screen_browser_close();
				/* (menu browser demo [empty|full]: made-up games and lists, never written) */
				if (cmd->word[1][0] && !strcmp(cmd->word[1], "demo"))
					menu_ok = (boolean)ae_screen_browser_open_demo(!cmd->word[2][0] ? 1 : !strcmp(cmd->word[2], "empty") ? 2 : 3);
				else
					menu_ok = (boolean)ae_screen_browser_open(AE_BROWSER_INTERNET);
			}
			else
				menu_ok = (boolean)ae_screen_change_gametype_open(0, NULL);
			answer(source, line, menu_ok, menu_ok ? "%s open" : "menu %s: did not open", cmd->word[0]);
			break;
		}
		/* (rc2 menu hostvote [lan] [now|join]: CREATE GAME hosting with the playlist in use, its map vote opened by the command, from the menus) */
		if (!strcmp(cmd->word[0], "hostvote"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_screen_create_game_hostvote_open((int)(cmd->number & 1), (int)(cmd->number >> 1));
			answer(source, line, menu_ok, menu_ok ? "hosted vote lobby open" : "menu hostvote: did not open");
			break;
		}
		/* (0.9.4 menu coop [players <1-4>]: the CO-OP LOBBY, level 1 hosted on this PC (LAN), from the menus) */
		if (!strcmp(cmd->word[0], "coop"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			menu_ok = (boolean)ae_screen_coop_lobby_open_staged((int)cmd->number);
			answer(source, line, menu_ok, menu_ok ? "CO-OP LOBBY open" : "menu coop: did not open");
			break;
		}
		/* (rc menu whats_new [seen <version>]: WHAT'S NEW, from the menus; with seen, the read state set first) */
		if (!strcmp(cmd->word[0], "whats_new"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			if (cmd->words > 1)
				ae_screen_whats_new_stage(cmd->word[2]);
			menu_ok = (boolean)ae_screen_whats_new_open(build_identity_version());
			answer(source, line, menu_ok, menu_ok ? "whats_new open" : "menu whats_new: did not open");
			break;
		}
		/* (0.9.4 menu tab; menu credits; menu network [reached|unreached|unknown]: the TAB menu and its pages, from the menus; an open
		TAB menu leaves first) */
		if (!strcmp(cmd->word[0], "credits") || !strcmp(cmd->word[0], "network") || !strcmp(cmd->word[0], "tab"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			ae_screen_tab_menu_close();
			if (!strcmp(cmd->word[0], "tab"))
				menu_ok = (boolean)ae_screen_tab_menu_open(NULL, 0);
			else if (!strcmp(cmd->word[0], "credits"))
				menu_ok = (boolean)ae_screen_credits_open(0);
			else
				menu_ok = (boolean)(cmd->words > 1 ? ae_screen_network_status_open_staged(0, cmd->word[1]) :
					ae_screen_network_status_open(0));
			answer(source, line, menu_ok, menu_ok ? "%s open" : "menu %s: did not open", cmd->word[0]);
			break;
		}
		/* (rc2 menu music [song|playlist] [mcc|standin|none]: MENU MUSIC on its screen, the songs from the installation, stand-in songs
		or none (as no MCC); an open one leaves first; number = the screen, seed = the source) */
		if (!strcmp(cmd->word[0], "music"))
		{
			boolean menu_ok;
			static char const *const sources[] = { "as it is", "MCC", "stand-in songs", "no MCC" };

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			ae_screen_music_close();
			if (cmd->seed > 0)
				ae_mcc_music_dev_source(cmd->seed == 1 ? 0 : cmd->seed == 2 ? 1 : 2);
			menu_ok = (boolean)ae_screen_music_open_at((int)cmd->number);
			answer(source, line, menu_ok, menu_ok ? "MENU MUSIC open (%s)" : "menu music: did not open (%s)",
				sources[cmd->seed < 4 ? cmd->seed : 0]);
			break;
		}
		/* ((rc2) menu records [player <n>]: CAREER's RECORDS, players beside bots, from the menus; an open one leaves first) */
		if (!strcmp(cmd->word[0], "records"))
		{
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			ae_screen_record_window_remove();
			ae_screen_bot_record_remove();
			ae_screen_records_close();
			menu_ok = (boolean)ae_screen_records_open((short)cmd->number);
			answer(source, line, menu_ok, menu_ok ? "RECORDS open (player %d)" : "menu records: did not open (player %d)",
				(int)cmd->number + 1);
			break;
		}
		/* (0.9.4 menu bots [player <n>] [focus <name>] [sort ...]: CAREER's BOTS list, from the menus; an open one leaves first) */
		if (!strcmp(cmd->word[0], "bots"))
		{
			char const *focus = NULL;
			int each;
			boolean menu_ok;

			if (game_in_progress() && !main_menu_is_active())
			{
				answer(source, line, FALSE, "menu: from the menus only (leave this game first)");
				break;
			}
			for (each = 1; each + 1 < cmd->words; each += 2)
				if (!strcmp(cmd->word[each], "focus"))
					focus = cmd->word[each + 1];
			ae_screen_bot_record_remove();
			ae_screen_bot_records_close();
			menu_ok = (boolean)ae_screen_bot_records_open((short)cmd->number, focus, (int)cmd->seed);
			answer(source, line, menu_ok, menu_ok ? "BOTS open (player %d)" : "menu bots: did not open (player %d)",
				(int)cmd->number + 1);
			break;
		}
		/* (0.9.3 menu game_options <filter> [change <option>=<value> ...]: the screen opened with the changes made, a
		TEST RUN's staged scene) */
		char const *changes[3];
		char why[120];
		int count = 0, each;

		/* (rc12 menu game_options <filter> for <gametype> ...: the gametype's, "_" for a space) */
		char gametype[32];
		boolean has_gametype = (boolean)(cmd->words >= 4 && !strcmp(cmd->word[2], "for"));

		gametype[0] = 0;
		if (has_gametype)
		{
			for (each = 0; cmd->word[3][each] && each < (int)sizeof gametype - 1; each++)
				gametype[each] = cmd->word[3][each] == '_' ? ' ' : cmd->word[3][each];
			gametype[each] = 0;
		}
		for (each = has_gametype ? 4 : 2; each + 1 < cmd->words && count < 3; each += 2)
			changes[count++] = cmd->word[each + 1];
		if (!ae_screen_game_options_dev(cmd->word[1], gametype, changes, count, why, (int)sizeof why))
			answer(source, line, FALSE, "menu game_options: %s", why);
		else
			answer(source, line, TRUE, "GAME OPTIONS open on %s, %d change%s made", cmd->word[1], count, count == 1 ? "" : "s");
		break;
	}
	case AE_DEV_CMD_ARCHIVE:
	{
		/* (1.0 archive status|list|get|cancel: the community map archive's library, ae_glue_ce_archive.h) */
		char archive_text[300];
		boolean archive_ok = (boolean)ae_ce_archive_dev(cmd, archive_text, (int)sizeof(archive_text));

		answer(source, line, archive_ok, "%s", archive_text);
		break;
	}
	case AE_DEV_CMD_ITEM:
	{
		/* (1.0 rc2 item respawn <entry> in <seconds>: item_timers.c shifts the entry's spawn cycle; this machine's game only) */
		char label[64];

		if (hosting())
		{
			answer(source, line, FALSE, "item respawn changes this machine's game only: not with other players in it");
			break;
		}
		if (item_timers_dev_respawn(cmd->word[1], cmd->number, label, (long)sizeof label))
			answer(source, line, TRUE, "%s respawns in %ld s", label, cmd->number);
		else
			answer(source, line, FALSE, "%s", label);
		break;
	}
	case AE_DEV_CMD_NETEXT:
	{
		char status_lines[20][AE_NET_EXTENSIONS_STATUS_LINE];
		long status_count = ae_net_extensions_status(status_lines, 20), status_line;

		for (status_line = 0; status_line < status_count; status_line++)
			answer(source, line, TRUE, "%s", status_lines[status_line]);
		break;
	}
	case AE_DEV_CMD_CAMPAIGN_SCORE:
	{
		char text[320];
		boolean ok = ae_pve_score_dev(cmd->word[0], cmd->words >= 2 ? cmd->word[1] : NULL, text, sizeof text);

		answer(source, line, ok, "%s", text);
		break;
	}
	case AE_DEV_CMD_SKULLS:
	{
		char text[320];

		skulls_dev_status(text, (long)sizeof text);
		answer(source, line, TRUE, "%s", text);
		break;
	}
	case AE_DEV_CMD_PROFILE_MOVE:
	{
		/* (profile_move: a profile's progress file, ae_glue_profile_move.h) */
		char move_text[360];
		boolean move_ok;

		/* (an import or an undo changes the records a game writes: not while one runs) */
		if (cmd->words >= 1 && (!strcmp(cmd->word[0], "import") || !strcmp(cmd->word[0], "undo") || !strcmp(cmd->word[0], "export")) &&
			game_in_progress() && !main_menu_is_active())
		{
			answer(source, line, FALSE, "profile_move: not while a game is running (leave this game first)");
			break;
		}
		move_ok = (boolean)ae_profile_move_dev(cmd, move_text, (int)sizeof(move_text));

		answer(source, line, move_ok, "%s", move_text);
		break;
	}
	case AE_DEV_CMD_RANDOMIZER:
		/* (the campaign randomizer, randomizer.c: the settings read as the next level loads) */
		if (!strcmp(cmd->word[0], "on") || !strcmp(cmd->word[0], "off"))
		{
			config_set("game.randomizer", !strcmp(cmd->word[0], "on") ? "true" : "false");
			answer(source, line, TRUE, "randomizer %s from the next level", cmd->word[0]);
		}
		else if (!strcmp(cmd->word[0], "seed"))
		{
			char value[16];

			snprintf(value, sizeof value, "%ld", cmd->number);
			config_set("game.randomizer_seed", value);
			answer(source, line, TRUE, "randomizer seed %ld from the next level", cmd->number);
		}
		else if (!strcmp(cmd->word[0], "pack"))
		{
			randomizer_pack_write();
			answer(source, line, TRUE, "randomizer: the tag pack is queued (nothing when it is current)");
		}
		else if (!strcmp(cmd->word[0], "save"))
		{
			game_state_save_to_persistent_storage();
			answer(source, line, TRUE, "randomizer: the saved game is written");
		}
		else if (!strcmp(cmd->word[0], "reroll"))
		{
			randomizer_reroll();
			answer(source, line, TRUE, "randomizer: the next level rolls a new layout");
		}
		else
		{
			char text[640];

			randomizer_status(text, (unsigned int)sizeof text);
			answer(source, line, TRUE, "%s", text);
		}
		break;
	case AE_DEV_CMD_NAV:
		/* (1.0 BOT NAV, ae_bot_nav.h: the map's ground dumped for the nav tools, or the map's nav file) */
		if (!strcmp(cmd->word[0], "show"))
		{
			char value[8];

			snprintf(value, sizeof value, "%ld", cmd->number);
			config_set("debug.bot_nav_show", value);
			answer(source, line, TRUE, "nav show: %s", cmd->number == 2 ? "all" : cmd->number == 1 ? "routes" : "off");
		}
		else if (!strcmp(cmd->word[0], "dump"))
		{
			char path[520], why[160];
			boolean ok = ae_bot_nav_dump(path, (long)sizeof path, why, (long)sizeof why);

			answer(source, line, ok, ok ? "nav dump: %s: %s" : "nav dump: %s%s", ok ? path : "", why);
		}
		else
		{
			struct ae_bot_nav_map const *nav_map = ae_bot_nav_map();

			answer(source, line, TRUE, "nav: %s: %s%s", ae_bot_nav_map_file()[0] ? ae_bot_nav_map_file() : "(no map)",
				ae_bot_nav_source(), nav_map ? "" : " (no routes)");
			if (nav_map)
				answer(source, line, TRUE, "nav: %d routes (%d points), %d keepouts, %d links, %d avoids, %d refused lines",
					nav_map->route_count, nav_map->point_count, nav_map->keepout_count, nav_map->link_count,
					nav_map->avoid_count, nav_map->error_count);
		}
		break;
	case AE_DEV_CMD_MODS:
	{
		/* (the mods list, ae_mods_list.h: one answer line) */
		char said[240];
		int done = ae_mods_list_command(ae_mods_list_engine(), cmd->word[0], cmd->words > 1 ? cmd->word[1] : NULL,
			cmd->number, said, sizeof said);

		answer(source, line, done ? TRUE : FALSE, "mods: %s", said);
		platform_log("dev: mods %s: %s", cmd->word[0], said);
		break;
	}
	case AE_DEV_CMD_PLAYLISTS:
		/* (0.9.4 playlists demo|forget|real: CREATE GAME's PLAYLISTS staged in memory, ae_playlists_store.h) */
		ae_playlists_store_stage(!strcmp(cmd->word[0], "demo") ? AE_PLAYLISTS_STAGE_DEMO :
			!strcmp(cmd->word[0], "forget") ? AE_PLAYLISTS_STAGE_OLD : AE_PLAYLISTS_STAGE_REAL);
		ae_screen_create_game_playlists_restaged();
		answer(source, line, TRUE, "playlists: %s", !strcmp(cmd->word[0], "real") ? "the files again" : "a made-up set held in memory");
		break;
	case AE_DEV_CMD_BOTRECORD:
	{
		/* (0.9.4 botrecord: the bots' service records' staging, ae_glue_bot_records.h) */
		char record_text[240];
		boolean record_ok = (boolean)ae_bot_records_dev(cmd, record_text, (int)sizeof(record_text));

		answer(source, line, record_ok, "%s", record_text);
		break;
	}
	case AE_DEV_CMD_SOCIAL:
	{
		/* (0.9.3 social exp|reset|match|mode|roster|pending|maps: the offline social career's staging, ae_glue_social.h) */
		char social_text[240];
		boolean social_ok = (boolean)ae_social_dev(cmd, social_text, (int)sizeof(social_text));

		answer(source, line, social_ok, "%s", social_text);
		break;
	}
	case AE_DEV_CMD_LOBBY_FILL:
		/* (menus phase 1) the main menu's party at that size, test guests after player 1 */
		answer(source, line, (boolean)ae_screen_main_menu_party_fill((int)cmd->number), "the party is %ld/4",
			cmd->number);
		break;
	case AE_DEV_CMD_INJECT:
	{
		/* (the tag injector's DEV profile: ae_tag_inject.c) */
		char text[230];
		boolean done = ae_tag_inject_command(cmd->words, cmd->word[0], cmd->word[1], cmd->word[2], text,
			(unsigned int)sizeof text);

		answer(source, line, done, "%s", text);
		break;
	}
	case AE_DEV_CMD_AMMO:
	{
		long unit_index = living_unit(me()), weapon_index;
		struct weapon_datum *weapon;
		struct weapon_definition *definition;
		short magazine;

		if (unit_index == NONE ||
			(weapon_index = unit_inventory_get_weapon(unit_index, unit_get(unit_index)->unit.current_weapon_index)) == NONE ||
			!(weapon = weapon_try_and_get(weapon_index)))
		{
			answer(source, line, FALSE, "no weapon in hand");
			break;
		}
		definition = weapon_definition_get(weapon->definition_index);
		for (magazine = 0; magazine < definition->weapon.magazines.count && magazine < 2; magazine++)
		{
			struct weapon_magazine_definition *magazine_definition = TAG_BLOCK_GET_ELEMENT(
				&definition->weapon.magazines, magazine, struct weapon_magazine_definition);
			struct weapon_magazine *state = &weapon->weapon.magazines[magazine];

			state->rounds_total = (short)((long)magazine_definition->rounds_total_maximum * cmd->number / 100);
			state->rounds_loaded = (short)MIN((long)state->rounds_total,
				(long)magazine_definition->rounds_loaded_maximum * cmd->number / 100);
		}
		answer(source, line, TRUE, "the weapon in hand has %ld percent of its ammunition", cmd->number);
		break;
	}
	case AE_DEV_CMD_SPAWNER:
	{
		char text[120];
		real_point3d at, spot;
		long unit = living_unit(me());

		if (hosting())
		{
			answer(source, line, FALSE, "spawner changes this machine's game only: not with other players in it");
			break;
		}
		if (unit == NONE)
		{
			answer(source, line, FALSE, "no living player to stand by a spawner");
			break;
		}
		object_get_origin(unit, &at);
		if (!ae_spawners_dev_stage(cmd->word[0], cmd->number, &at, &spot, text, (int)sizeof text))
		{
			answer(source, line, FALSE, "%s", text);
			break;
		}
		look_at(me(), &spot);
		answer(source, line, TRUE, "%s", text);
		break;
	}
	case AE_DEV_CMD_WEAPONSET:
	{
		char text[96], word[16];
		int k;

		for (k = 0; k < 15 && cmd->word[0][k]; k++)
			word[k] = (char)tolower((unsigned char)cmd->word[0][k]);
		word[k] = 0;
		answer(source, line, ae_spawners_set_choose(word, text, sizeof text), "%s", text);
		break;
	}
	default:
		answer(source, line, FALSE, "unknown command");
		break;
	}
}

/* ---------- the way in */

static int dev_cmd_line(const char *line, int source, struct ae_dev_cmd *parsed);

int ae_dev_cmd_line(const char *line, int source)
{
	static struct ae_dev_cmd cmd;
	char shown[LINE];
	int taken;

	if (!ae_dev_cmd_parse(line, ae_dev_mode_on(), &cmd))
		return FALSE;
	/* (a secret setting's value, ae_secret_settings.h, is in no answer: not a refusal's either, whatever gate gives it) */
	if (cmd.id == AE_DEV_CMD_CONFIG && cmd.words >= 1 && ae_setting_is_secret(cmd.word[0], (int)strlen(cmd.word[0])))
	{
		snprintf(shown, sizeof shown, "config %s (a secret's value)", cmd.word[0]);
		answering_shown = shown;
	}
	taken = dev_cmd_line(line, source, &cmd);
	answering_shown = NULL;
	return taken;
}

static int dev_cmd_line(const char *line, int source, struct ae_dev_cmd *parsed)
{
	struct ae_dev_cmd cmd = *parsed;
	int gate;

	if (cmd.error[0])
	{
		answer(source, line, FALSE, "%s", cmd.error);
		return TRUE;
	}
	/* (0.7.9) the bots' minds are on the host: their view says so on a client */
	if (cmd.id == AE_DEV_CMD_VIEW && !strcmp(cmd.word[0], "bots") && network_game_distributed_client())
	{
		answer(source, line, FALSE, "bots think on the host: view bots shows nothing on a client");
		return TRUE;
	}
	/* (a replay's playback: its game stays as recorded) */
	if (network_replay_playing() && ae_dev_cmd_during_replay(cmd.id) != AE_DEV_CMD_REPLAY_ALLOWED)
	{
		if (ae_dev_cmd_during_replay(cmd.id) == AE_DEV_CMD_REPLAY_NOTHING)
			answer(source, line, TRUE, "nothing reset: a replay plays, its game as recorded");
		else
			answer(source, line, FALSE, "%s", ae_dev_cmd_replay_refusal());
		return TRUE;
	}
	gate = ae_dev_cmd_gate(cmd.id, ae_dev_mode_setting(), network_game_distributed_client() && !network_replay_playing());
	if (gate != AE_DEV_CMD_ALLOWED)
	{
		answer(source, line, FALSE, "%s", ae_dev_cmd_gate_text(gate));
		return TRUE;
	}
	if (!in_tick(cmd.id))
	{
		run(&cmd, line, source);
		return TRUE;
	}
	/* (no game's tick will come to run it: the menus, a screen test. Said now, not in some later game) */
	if (!(game_engine_running() || (campaign_command(&cmd) && game_in_progress())))
	{
		answer(source, line, FALSE, "no game running");
		return TRUE;
	}
	if (queued == QUEUE)
	{
		answer(source, line, FALSE, "too many commands waiting for the game's tick");
		return TRUE;
	}
	snprintf(queue[queued].line, sizeof queue[queued].line, "%s", line);
	queue[queued].source = source;
	queued++;
	/* (taken: how it went is said when it runs) */
	answered_ok = TRUE;
	return TRUE;
}

int ae_dev_cmd_hs_line(const char *line, int *succeeded)
{
	answered_ok = TRUE;
	if (!ae_dev_cmd_line(line, evaluating_source))
		return FALSE;
	*succeeded = answered_ok;
	return TRUE;
}

int ae_dev_cmd_evaluate_from(const char *expression, int source)
{
	int previous = evaluating_source;
	boolean result;

	evaluating_source = source >= 0 && source < AE_DEV_CMD_SOURCES ? source : AE_DEV_CMD_FROM_CONSOLE;
	result = hs_compile_and_evaluate(expression);
	evaluating_source = previous;
	return result;
}

void ae_dev_cmd_new_game(void)
{
	csmemset(&puppet, 0, sizeof(puppet));
	god_player = NONE;
	unseen_player = NONE;
	unseen_ai_set(FALSE);
	dummy_settings_back();
	ae_dev_dummy_forget();
	ae_dev_ttk_new_game();
	ae_weapon_tune_new_game();
	ae_dev_game_new(&game_state);
	/* (the split screen joins asked of the last game, and the pads a test counted, end with it) */
	ae_split_join_new_game();
	new_game_set_up = TRUE;
	/* (DEV MODE turned off out of a game: the settings it changed go back before this one) */
	if (settings_saved.count && !ae_dev_mode_on())
		settings_back();
}

/* the lines waiting for a player to join, run again; the ones whose time ran out say they failed */
static void deferred_run(void)
{
	char lines[DEFERRED][LINE];
	int sources[DEFERRED];
	long dues[DEFERRED];
	int count = deferred_count, index;

	for (index = 0; index < count; index++)
	{
		snprintf(lines[index], LINE, "%s", deferred[index].line);
		sources[index] = deferred[index].source;
		dues[index] = deferred[index].due;
	}
	deferred_count = 0;
	for (index = 0; index < count; index++)
	{
		struct ae_dev_cmd cmd;

		if (!ae_dev_cmd_parse(lines[index], TRUE, &cmd) || cmd.error[0])
			continue;
		defer_due = dues[index];
		defer_kept = FALSE;
		run(&cmd, lines[index], sources[index]);
		defer_due = NONE;
		if (defer_kept && deferred_count < DEFERRED)
		{
			snprintf(deferred[deferred_count].line, sizeof deferred[0].line, "%s", lines[index]);
			deferred[deferred_count].source = sources[index];
			deferred[deferred_count].due = dues[index];
			deferred_count++;
		}
	}
}

/* a new game: the waiting lines were the last game's */
static void deferred_drop(void)
{
	int index;

	for (index = 0; index < deferred_count; index++)
		answer(deferred[index].source, deferred[index].line, FALSE, "not run: a new game started");
	deferred_count = 0;
}

void ae_dev_cmd_tick(void)
{
	int index, count = queued;

	ae_forge_dev_tick();

	/* (kill me by ... after|every: a new game (the game time went back) forgets it; else when due, and alive, the kill is
	made through the plain command, then the next is due that many ticks on) */
	if (kill_pending.left > 0)
	{
		if (!game_engine_running() || game_time_get() < kill_pending.started)
		{
			platform_log("dev kill me by: pending kills dropped (no game, or a new one)");
			kill_pending.left = 0;
		}
		else if (game_time_get() >= kill_pending.due && living_unit(me()) != NONE)
		{
			kill_pending.left--;
			kill_pending.started = game_time_get();
			kill_pending.due = kill_pending.every ? game_time_get() + kill_pending.every : 0;
			platform_log("dev kill me by: pending kill made at game time %ld (%ld left)", game_time_get(), kill_pending.left);
			command_kill(&kill_pending.cmd, kill_pending.line, kill_pending.source, FALSE);
			if (!kill_pending.every)
				kill_pending.left = 0;
		}
	}

	/* (hitch ... after: due, and in a game now) */
	if (hitch_due && (long)(system_milliseconds() - hitch_due) >= 0)
	{
		hitch_due = 0;
		hitch_now(hitch_ms);
	}

	/* (a network session began, or a remote player joined: every tuned number goes back before the game goes on) */
	if (ae_weapon_tune_count() && (!tune_local_game() || hosting()))
		console_printf(FALSE, "tune: %d numbers put back (a network game)", ae_weapon_tune_reset_all());

	if (!ae_dev_mode_on())
	{
		/* (off: nothing of this game is kept for a later one, whose start would go unseen. Cleared once: the ticks
		after cost a test) */
		if (!state_kept)
			return;
		queued = 0;
		deferred_count = 0;
		announced = FALSE;
		time_extra = 0;
		made_count = 0;
		reset_wait = 0;
		ae_dev_game_reset_end(&game_state);
		ae_dev_game_options_drop(&game_state);
		/* (the settings bots and config changed go back now: kept, a later reset would put back stale values) */
		dummy_settings_back();
		settings_back();
		ae_dev_dummy_forget();
		ae_dev_ttk_set(FALSE);
		memset(respawn_wait, 0, sizeof(respawn_wait));
		quiet_deaths_clear();
		state_kept = FALSE;
		return;
	}
	state_kept = TRUE;
	/* (a new game (its set-up seen, or its clock started again): its own time and rules, nothing made yet, said again;
	a line still waiting, and a reset not finished, were the last game's) */
	if (new_game_set_up || game_time_get() < announced_time)
	{
		new_game_set_up = FALSE;
		announced = FALSE;
		time_extra = 0;
		made_count = 0;
		if (reset_wait > 0)
			answer(reset_source, reset_line, FALSE, "not finished: a new game started");
		reset_wait = 0;
		ae_dev_game_reset_end(&game_state);
		ae_dev_game_options_drop(&game_state);
		memset(respawn_wait, 0, sizeof(respawn_wait));
		quiet_deaths_clear();
		for (index = 0; index < queued; index++)
			answer(queue[index].source, queue[index].line, FALSE, "not run: a new game started");
		queued = 0;
		count = 0;
		deferred_drop();
	}
	announced_time = game_time_get();
	if (!announced && hosting() && game_engine_running())
	{
		ae_chat_host_notice("DEV MODE is on: the host can give weapons, make vehicles and change the game");
		announced = TRUE;
	}
	ae_dev_events_tick();
	respawn_update();
	/* (the game is over: its dummies are forgotten, the bots settings they changed put back) */
	if (game_engine_game_over() && ae_dev_dummy_count())
	{
		dummy_settings_back();
		ae_dev_dummy_forget();
	}
	ae_dev_dummy_tick();
	if (reset_wait > 0 && --reset_wait == 0)
	{
		/* (a dead carrier's flag or ball not dropped yet: a little longer, so it goes home with the rest) */
		if (!game_engine_game_over() && reset_waited < RESET_WAIT_MORE && objective_held_by_dead())
		{
			reset_wait = 1;
			reset_waited++;
		}
		else if (game_engine_game_over())
			answer(reset_source, reset_line, FALSE, "the game ended before the reset was done");
		/* (asked in another game: never finished in this one) */
		else if (!ae_dev_game_reset_current(&game_state))
			answer(reset_source, reset_line, FALSE, "not finished: a new game started");
		else
			reset_finish();
	}
	queued = 0;
	deferred_run();
	for (index = 0; index < count; index++)
	{
		struct ae_dev_cmd cmd;

		/* (checked when it came; parsed again here, the state is the tick's) */
		if (ae_dev_cmd_parse(queue[index].line, TRUE, &cmd) && !cmd.error[0])
			run(&cmd, queue[index].line, queue[index].source);
	}
}

/* names compared as the console sorts them: any case */
static int before(char const *a, char const *b)
{
	for (; *a && tolower((unsigned char)*a) == tolower((unsigned char)*b); a++, b++)
		;
	return tolower((unsigned char)*a) < tolower((unsigned char)*b);
}

int ae_dev_cmd_settled(void)
{
	short slot;

	if (queued || deferred_count || reset_wait > 0 || ae_dev_dummy_count())
		return FALSE;
	for (slot = 0; slot < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; slot++)
	{
		if (respawn_wait[slot] > 0 || respawn_due[slot] > 0)
			return FALSE;
	}
	/* (a replay's playback has no player of its own: settled once it plays) */
	if (network_replay_playing())
		return game_in_progress();
	return living_unit(me()) != NONE;
}

int ae_dev_cmd_waiting(void)
{
	return queued != 0 || deferred_count != 0;
}

int ae_dev_cmd_completions(const char *prefix, const char **items, int count, int maximum)
{
	const char *names[AE_DEV_CMD_COUNT];
	int found, i;

	if (!ae_dev_mode_on() || !prefix || count < 0)
		return count;
	found = ae_dev_cmd_complete(prefix, names, AE_DEV_CMD_COUNT);
	for (i = 0; i < found && count < maximum; i++)
	{
		int at = count++;

		/* (in place: the list stays sorted) */
		while (at > 0 && before(names[i], items[at - 1]))
		{
			items[at] = items[at - 1];
			at--;
		}
		items[at] = names[i];
	}
	return count;
}
