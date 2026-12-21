/*
GAME_ENGINE.H

header included in hcex build.
*/

#ifndef __GAME_ENGINE_H
#define __GAME_ENGINE_H
#pragma once

#include "math/real_math.h"
#include "game/game_engine_firefight.h" /* port: Halo: Reach Firefight gametype definitions */

/* ---------- constants */

enum
{
	_game_engine_disable_dynamic_light_bit = 0,
	_game_engine_disable_integrated_lights_bit,
	_game_engine_5_or_more_players_bit,
};

enum
{
	_game_variant_draw_object_in_motion_sensor_bit = 0,
	_game_variant_allow_friendly_navpoints_bit,
	_game_variant_infinite_grenades_bit,
	_game_variant_no_shields_bit,
	_game_variant_always_invisible_bit,
	/* (the starting equipment: generic, else the map's) */
	_game_variant_generic_starting_equipment_bit,
	/* port: players standing on a vehicle are carried by it (the gametype's VEHICLE RIDING: vehicle_riding.c); OpenCE's
	and Content Evolved's bit. Arena Evolved's SENSOR RANGE sat here (bits 6-7) before the merge: it is the two bits of
	game_variant's own flags word now (_game_variant_sensor_range_first_bit), as the layout fix of the Content Evolved merge */
	_game_variant_vehicle_riding_bit = 6,
	/* port: players can enter a vehicle occupied by an opponent (OpenCE's and Content Evolved's bit 7) */
	_game_variant_enemy_vehicle_entry_bit = 7,
	_game_variant_controller_crouch_bit = 8, /* AE hook */
	_game_variant_melee_unzoom_bit = 9, /* AE hook */
	_game_variant_block_mouse_aim_assist_bit = 10, /* AE hook */
	_game_variant_vehicles_destructible_bit = 11, /* AE hook */
	/* port: a custom loadout's later pack (pack_loadout source 3): the
	PRIMARY's two bits (12-13) and the SECONDARY's (14-15) say the third,
	fourth or fifth pack named (port/linux/game/ae_weapon_slots.h) */
	_game_variant_pack_start_later_first_bit = 12, /* AE hook */
	/* port: a player's landing does no damage, from any height (pits and
	kill volumes still kill); the port's own bits from 16, clear of the
	game's */
	_game_variant_no_falling_damage_bit = 16,
	/* port: TIMERS (the power items' spawns) and TRAINING
	(every item's spawn and the match's player spawns too) */
	_game_variant_item_timers_bit = 17,
	_game_variant_training_bit = 18,
	/* port: two bits, how a player's health comes back (enum health_style):
	bit 19 alone is REACH */
	_game_variant_health_style_first_bit = 19,
	_game_variant_health_regeneration_bit = _game_variant_health_style_first_bit,
	_game_variant_health_style_second_bit = 20,
	/* port: NO SPREAD (ARENA OPTIONS), its NHE level: the pistol's first
	shot from rest and the sniper rifle's unzoomed shots go exactly where
	they aim (held fire still spreads the pistol), as Halo 1: NHE's maps'
	do (enum no_spread_level) */
	_game_variant_no_spread_bit = 21,
	/* port: PRE-GAME COUNTDOWN (ARENA OPTIONS): a 3-2-1 countdown on a black
	screen starts the game (not on Halo 1: NHE's maps, which have their own) */
	_game_variant_pregame_countdown_bit = 22,
	/* port: PRACTICE MODE (ARENA OPTIONS): every weapon and powerup the map
	spawns respawns every 30 seconds */
	_game_variant_practice_bit = 23,
	/* port: NO SPREAD's FULL level: the pistol's and the sniper rifle's
	shots always exact, held fire too (no bloom); set with
	_game_variant_no_spread_bit, so a build that knows only that bit plays
	NHE's */
	_game_variant_no_spread_full_bit = 24,
	/* port: SPAWN HEAT allowed (the host's): inverted, so that every
	TRAINING gametype from before keeps it (0, ON); each player's own MINE /
	ENEMY / OFF still decides what they see (spawn_heat.c) */
	_game_variant_no_spawn_heat_bit = 25,
	/* port: TIMERS' second bit (enum timers_level, with
	_game_variant_item_timers_bit): 17 alone HUD, 17 + 26 HUD + WAYPOINTS,
	26 alone LINE OF SIGHT, so that older builds show a strip, or nothing */
	_game_variant_item_waypoints_bit = 26,
	/* port: the objective's indicator only in line of sight (AE COMP) */
	_game_variant_objective_in_sight_bit = 27,
	/* port: NHE EXTRAS: all players on red, no team swap after a game, no
	bored camera, the match clock counting up (the Halo 1: NHE set) */
	_game_variant_nhe_extras_bit = 28,
	/* port: two bits, DROP SECONDARY (enum drop_secondary) */
	_game_variant_drop_secondary_first_bit = 29,
	_game_variant_drop_secondary_second_bit = 30,
	/* (bit 31 reserved for WEAPON INDICATORS: write it as 0x80000000UL, not
	FLAG(31), whose 1 << 31 on an int is undefined; never through
	menu_functions.c's _option_flags, whose values are long) */
};

/* port: TIMERS' levels (game_variant_timers_level): OFF; HUD, the power
items' strip; HUD + WAYPOINTS, the strip and their waypoints; LINE OF
SIGHT, waypoints only while the spot is in view (no strip) */
enum timers_level
{
	_timers_off = 0,
	_timers_hud,
	_timers_hud_waypoints,
	_timers_line_of_sight,
	NUMBER_OF_TIMERS_LEVELS
};

#define GAME_VARIANT_TIMERS_MASK \
	(FLAG(_game_variant_item_timers_bit) | FLAG(_game_variant_item_waypoints_bit))

/* port: DROP SECONDARY (game_variant_drop_secondary): CE, as the game
does; ALWAYS, a dead player's second weapon always drops; ALWAYS EXCEPT
POWER, unless it is a power weapon. The field's 3 reads as ALWAYS EXCEPT
POWER, as the gametype editor shows it */
enum drop_secondary
{
	_drop_secondary_ce = 0,
	_drop_secondary_always,
	_drop_secondary_always_except_power,
	NUMBER_OF_DROP_SECONDARY_VALUES
};

#define GAME_VARIANT_DROP_SECONDARY_MASK \
	(FLAG(_game_variant_drop_secondary_first_bit) | FLAG(_game_variant_drop_secondary_second_bit))

/* port: NHE MODE (universal_variant.nhe_mode, a byte): on Halo 1: NHE's
maps the mode their scripts play; BY VEHICLES, the vehicle set's (as
before: none Vanilla, ghosts Timer Only, warthogs NHE & Timer, scorpions NHE
& Powerups, all Training). Values past TRAINING read as BY VEHICLES
(game_variant_nhe_mode) */
enum nhe_mode
{
	_nhe_mode_by_vehicles = 0,
	_nhe_mode_vanilla,
	_nhe_mode_timer_only,
	_nhe_mode_nhe_and_timer,
	_nhe_mode_nhe_and_powerups,
	_nhe_mode_training,
	NUMBER_OF_NHE_MODES
};

/* port: NO SPREAD's levels (game_variant_no_spread_level): OFF, stock
spread; NHE, _game_variant_no_spread_bit alone; FULL,
_game_variant_no_spread_full_bit (set with the NHE bit). Bit 24 on its own
(which ARENA OPTIONS never writes) is FULL too: the FULL bit decides,
whatever the NHE bit is */
enum no_spread_level
{
	_no_spread_off = 0,
	_no_spread_nhe,
	_no_spread_full,
};

#define GAME_VARIANT_NO_SPREAD_MASK \
	(FLAG(_game_variant_no_spread_bit) | FLAG(_game_variant_no_spread_full_bit))
#define GAME_VARIANT_NO_SPREAD_NHE FLAG(_game_variant_no_spread_bit)
#define GAME_VARIANT_NO_SPREAD_FULL GAME_VARIANT_NO_SPREAD_MASK

/* port: how a player's health comes back (the gametype's HEALTH, the
campaign's game.health): CLASSIC only from health packs; REACH, Halo:
REACH timers: shields recharge 6 s after the last hit and fill in 3 s,
health refills 4 s after the last damage that reached the body, up to the top
of the third it is in, and a health pack ends the shields' wait; HALO 2 and HALO 3
(the games use the same numbers), HALO 2 timers: shields recharge 5 s
after the last shield damage and fill in 2 s, health refills in 5 s starting
10 s after the last damage that reached the body (objects/damage.c) */
enum health_style
{
	_health_style_classic = 0,
	_health_style_reach,
	_health_style_halo3,
	_health_style_halo2,
};

#define GAME_VARIANT_HEALTH_STYLE_MASK \
	(FLAG(_game_variant_health_style_first_bit) | FLAG(_game_variant_health_style_second_bit))

enum game_engine_type
{
	game_engine_none = 0,
	game_engine_ctf,
	game_engine_slayer,
	game_engine_oddball,
	game_engine_king,
	game_engine_race,
	/* port: Bomb (game_engine_bomb.c), in the slot Bungie's cut terminator
	game type had; played only between ChupathingyCE machines that agree on
	Delta Peer's bomb capability (docs/bomb.md) */
	game_engine_bomb,
	/* port: Firefight (port/linux/game/firefight.c), after Bomb: the slot
	Content Evolved gives it is Bomb's here */
	game_engine_firefight,
	game_engine_stub,
	number_of_game_engines,
	first_usable_game_engine_index = game_engine_ctf,
	last_usable_game_engine_index = game_engine_firefight,
};

enum get_score_type
{
	_get_score_individual = 0,
	_get_score_team,
};

/* ---------- macros */

/* ---------- structures */

struct game_globals;
struct player_starting_location;
struct weapon_datum;
union real_argb_color;
union real_point2d;
union real_point3d;
union real_rgb_color;

/* port: universal_variant.weapon_pack: a MASK of pack slots (port/linux/game/ae_weapon_slots.h): bit n-1 names
slot n; 1, the battle rifle's slot alone, is the byte's value from before the mask */
enum weapon_pack
{
	_weapon_pack_none = 0,
	_weapon_pack_battle_rifle, /* packs/ae_battle_rifle.aepack, slot 1 (bit 0) */
	WEAPON_PACK_MAXIMUM = 255 /* (the byte is eight slots' mask; builds before the NEEDLER pack read 128 and over as none) */
};

/* port: weapon pack: universal_variant.pack_loadout, the two slots' two bits */
enum pack_loadout_slot
{
	_pack_loadout_primary = 0,
	_pack_loadout_secondary,
	NUMBER_OF_PACK_LOADOUT_SLOTS
};

enum pack_loadout_source
{
	_pack_loadout_stock = 0,
	_pack_loadout_pack,       /* the lowest named pack's weapon 0 (the BR, for the BR's byte) */
	_pack_loadout_second_pack, /* the second lowest named pack's weapon 0 (older builds: stock) */
	_pack_loadout_later_pack /* the third, fourth or fifth named, as the flags' bits from 12 say (before 0.3.9:
	stock) */
};

#define PACK_LOADOUT_SLOT_SHIFT(slot) ((slot) * 2)
#define PACK_LOADOUT_SOURCE_MASK 3

/* port: universal_variant.starting_frags' "no grenades" */
#define STARTING_GRENADES_NONE 0xFF

struct universal_variant
{
	boolean teams;
	byte nhe_mode; /* port: was pad0 (zero in every builder): enum nhe_mode */
	/* port: was pad1 (zero in every builder): the frag grenades each player
	starts with, 1-4 (no more than the game's rule for the player count
	allows: 1 with 9 or more players, 2 with 5 or more); STARTING_GRENADES_NONE,
	no grenades at all (frag or plasma); 0 or anything else, the game's rule
	(the globals' most, 4, under 5 players). 1-4 and none also override a
	map's own (custom) starting equipment's grenades. AE COMP's 2, AE SWAT's
	none */
	byte starting_frags;
	/* port: was pad2 (zero in every builder): BALL MELEE (ARENA OPTIONS), 1
	LETHAL: in an oddball game a melee blow by a player holding the ball
	kills (game_engine_ball_melee_lethal); 0 or anything else, STOCK. Older
	builds ignore it (the byte travels with the variant, the file's and the
	network variant's sizes are unchanged) */
	byte ball_melee;
	unsigned long flags;
	long goal_radar;
	boolean odd_man_out;
	/* port: was pad4 (zero in every builder): the WEAPON PACK the game uses
	(enum weapon_pack): 0 none, 1 the AE battle rifle pack; 2-255: the mask of the pack
	slots (ae_weapon_slots.h; builds before the NEEDLER pack read 128 and over as none). Older builds ignore it (the byte travels
	with the variant, the file's and the network variant's sizes are
	unchanged) */
	byte weapon_pack;
	/* port: pad5 as before: COMBAT FEEDBACK in bits 0-1 and the SILENT options in the high nibble
	(port/linux/game/ae_hit_feedback.h, ae_silent.h) */
	byte pad5;
	/* port: was pad6 (zero in every builder): the weapon pack's use. With a custom loadout, where
	each slot's weapon comes from (enums pack_loadout_slot, pack_loadout_source): bits 0-1 the PRIMARY
	slot's source, bits 2-3 the SECONDARY's, 0 the stock value
	(game_variant_options.primary_weapon / secondary_weapon, which then holds
	ASSAULT RIFLE / PISTOL for the pack's rifle: older builds, and maps
	without the pack, play that), 1 the pack's weapon 0; anything else the
	stock value. Bit 4 (PACK_MAP_SPAWNS_BIT): BATTLE RIFLE ON MAP, every
	map item the gametype would spawn as an assault rifle spawns the pack's
	weapon 0. Bits 5 and 6, whatever the pack: INFINITE AMMO and BOTTOMLESS
	CLIP (port/linux/game/ae_weapon_rules.h); bit 7 MAP GRENADES OFF (same file) */
	byte pack_loadout;
	long respawn_time_growth;
	long respawn_time;
	long suicide_penalty;
	long lives;
	real health;
	long score_to_win;
	long weapon_set;
	long vehicle_set;
};

struct ctf_variant
{
	boolean assault;
	boolean reset_on_capture;
	boolean flag_must_reset;
	boolean flag_at_home_to_score;
	long single_flag_time;
	/* port: Kills Score (the editor's): a kill scores a point for the
	killer's team, and a capture is worth points_per_capture (5 to 100, 25 by
	default) in place of one; the score to win is in captures, each worth
	that much. Off (0): the Xbox's capture the flag */
	long points_per_capture;
	long kills_score;
};

struct slayer_variant
{
	boolean no_death_bonus;
	boolean no_kill_penalty;
	boolean kill_in_order;
};

struct king_variant
{
	boolean moving_hill;
	/* port: Multi-Hill: this many hills in play at once (2 to 5), else one
	(game_engine_king.c). Zero in January's gametypes, whose union keeps it */
	byte multi_hill;
};

/* the balls of an oddball game */
enum
{
	MAXIMUM_ODDBALLS = 16,
};

struct oddball_variant
{
	boolean random_start;
	boolean ball_spawn_delay;
	long speed_with_ball;
	long trait_with_ball;
	long trait_without_ball;
	long oddball_ball_type;
	long ball_spawn_count;
};

struct race_variant
{
	long race_type;
	long team_scoring;
};

/* port: Bomb's rules (game_engine_bomb.c) */
enum
{
	/* a goal starts a new round: every player respawns and the bomb resets */
	_bomb_new_round_on_score_bit = 0,
	/* melee only: no starting weapons, none on the map, no grenades or
	powerups; a map's player-usable energy sword, if it has one, in hand
	(game_variant_options_default) */
	_bomb_melee_only_bit,
};

/* port: the player traits a Bomb gametype starts with
(game_engine_traits_default) */
enum
{
	_bomb_traits_none = 0,
	_bomb_traits_grifball,
	/* Grifball's, everyone faster (175%), the carrier faster still (200%):
	Open Pitch, for a big map */
	_bomb_traits_open_pitch,
	NUMBER_OF_BOMB_TRAITS
};

struct bomb_variant
{
	/* seconds the carrier stands in the goal to score; 0: on contact */
	long arm_time;
	/* seconds a dropped bomb lies before it resets; 0: never */
	long reset_time;
	/* seconds a round lasts (it ends without a score); 0: no limit */
	long round_time;
	/* _bomb_*_bit */
	byte flags;
	/* _bomb_traits_* */
	byte traits;
	byte pad[10];
};

union game_engine_variant
{
	struct ctf_variant ctf;
	struct slayer_variant slayer;
	struct king_variant king;
	struct oddball_variant oddball;
	struct race_variant race;
	struct bomb_variant bomb;
	/* port: Firefight's variant (24 bytes) */
	struct game_engine_firefight_variant firefight;
};

typedef char verify_game_engine_variant_size[sizeof(union game_engine_variant) == 0x18 ? 1 : -1];

struct game_variant
{
	wchar_t human_readable_game_description[12];
	long game_engine_index;
	struct universal_variant universal_variant;
	union game_engine_variant game_engine_variant;
	word flags;
};

typedef char verify_game_variant_size[sizeof(struct game_variant) == 0x68 ? 1 : -1];

/* port: the PC version's gametype options that the Xbox's variant has not
(its gametype editor's, port/linux/game/menu_functions.c). A saved gametype
keeps them after its signature (playlist_profile.c), the network game
carries them (network_game_manager.h), and the game plays by them
(game_variant_options_get). */
enum
{
	_friendly_fire_on = 0,
	_friendly_fire_off,
	_friendly_fire_shields_only,
	_friendly_fire_explosives_only,
	NUMBER_OF_FRIENDLY_FIRE_MODES
};

enum
{
	/* other players on the motion tracker: all (the variant's draw object
	in motion sensor bit set), friends only, none */
	_radar_players_all = 0,
	_radar_players_friends,
	_radar_players_none,
	_radar_players_enemies, /* AE hook */
	NUMBER_OF_RADAR_PLAYERS
};

enum
{
	_loadout_category = 0,
	_loadout_custom,
	NUMBER_OF_LOADOUTS
};

enum
{
	_loadout_weapon_none = 0,
	_loadout_weapon_random,
	_loadout_weapon_assault_rifle,
	_loadout_weapon_pistol,
	_loadout_weapon_shotgun,
	_loadout_weapon_sniper_rifle,
	_loadout_weapon_rocket_launcher,
	_loadout_weapon_plasma_pistol,
	_loadout_weapon_plasma_rifle,
	_loadout_weapon_needler,
	NUMBER_OF_LOADOUT_WEAPONS,
	_loadout_weapon_fuel_rod = NUMBER_OF_LOADOUT_WEAPONS, /* AE hook */
	_loadout_weapon_flamethrower, /* AE hook */
	NUMBER_OF_AE_LOADOUT_WEAPONS /* AE hook */
};

enum
{
	_variant_vehicle_warthog = 0,
	_variant_vehicle_ghost,
	_variant_vehicle_scorpion,
	_variant_vehicle_rocket_warthog,
	_variant_vehicle_banshee,
	_variant_vehicle_gun_turret,
	NUMBER_OF_VARIANT_VEHICLES,
	MAXIMUM_VARIANT_VEHICLE_COUNT = 4,
	/* a team's vehicles: those of a vehicle set (universal_variant's
	vehicle_set values), else every one the map places, as Halo PC places
	them (PC), else its counts */
	VARIANT_VEHICLE_SET_PC = 0xFE,
	VARIANT_VEHICLE_SET_CUSTOM = 0xFF
};

/* port: OpenCE's gametypes (port/linux/game/game_modes.c): a mode's rules
over its game engine's (Slayer's; Headhunter's King's), and Hardcore's over
any */
enum
{
	_game_mode_none = 0,
	_game_mode_swat,
	_game_mode_infection,
	_game_mode_gun_game,
	_game_mode_headhunter,
	NUMBER_OF_GAME_MODES
};

enum
{
	/* Gun Game's weapons: the strongest first, the weakest first, or in an
	order the host draws for each game */
	_gun_game_order_strongest_first = 0,
	_gun_game_order_weakest_first,
	_gun_game_order_random,
	NUMBER_OF_GUN_GAME_ORDERS
};

enum
{
	/* port: this fork's takes on a mode (game_variant_options' mode_variant):
	Floodfection, Infection with green zombies and the Flood's fog over every
	map; Tag Gun Game, Gun Game with its weapons drawn for each game, the
	Tag Injector's multiplayer profile's among them */
	_game_mode_variant_none = 0,
	_game_mode_variant_floodfection,
	_game_mode_variant_tag_gun_game,
	NUMBER_OF_GAME_MODE_VARIANTS
};

/* port: a gametype's starting grenades of a kind (game_variant_options):
the game's own, else one more than the count, so that the zero an older
build leaves in that byte is the game's own */
enum
{
	_starting_grenades_game = 0,
	MAXIMUM_STARTING_GRENADES = 4,
	NUMBER_OF_STARTING_GRENADES_VALUES = MAXIMUM_STARTING_GRENADES + 2
};

/* (the starting equipment, generic or the map's, is the variant's own:
_game_variant_generic_starting_equipment_bit) */
/* port: game_variant_options' firefight_plasma_flinch: its value set by this
build, 0 (OFF) to 4 (100%) under it */
#define FIREFIGHT_PLASMA_FLINCH_SET 0x80

struct game_variant_options
{
	/* minutes; 0: none */
	short time_limit;
	short friendly_fire;
	/* seconds added to a team killer's respawn */
	short friendly_fire_penalty;
	/* seconds; 0: never (the Xbox game's) */
	short vehicle_respawn_time;
	boolean auto_team_balance;
	byte radar_players;
	/* red's and blue's (free for all: red's) */
	byte vehicle_set[2];
	byte vehicle_counts[2][NUMBER_OF_VARIANT_VEHICLES];
	/* the weapons: the weapon set's (category), else each player starts
	with these (custom: _loadout_weapon_none, _random, or a weapon) */
	byte loadout;
	byte primary_weapon;
	byte secondary_weapon;
	/* no weapons spawn on the map (its grenades and powerups do): for
	a loadout of none, melee only */
	boolean no_map_weapons;
	/* port: OpenCE's gametypes (game_modes.c): the mode (_game_mode_*), and
	Hardcore's rules (no motion sensor, no aim assist, a kill restores the
	killer's health and shields) */
	byte mode;
	boolean hardcore;
	/* Infection: the zombies chosen at the start, their speed and their
	skull's melee damage (percent), their respawn time and the countdown
	before the first are chosen (seconds), and whether they have shields */
	byte infection_initial_zombies;
	byte infection_zombie_speed;
	byte infection_skull_damage;
	byte infection_respawn_time;
	byte infection_countdown;
	boolean infection_zombie_shields;
	/* Gun Game: the weapons' order (_gun_game_order_*), and whether a melee
	kill takes the victim back a weapon */
	byte gun_game_order;
	boolean gun_game_melee_demotes;
	/* port: Teamplay Options' FORCE TEAM SPAWNS: a team game other than CTF
	spawns its players as CTF does, only at the map's CTF starting locations
	of their own team (game_engine_get_starting_location_rating). Taken from
	reserved, which older builds zero and ignore: the host alone picks spawns */
	boolean force_team_spawns;
	/* port (AE): JUMP, the players' jump speed, percent of Halo CE's: 0 Halo CE's, else 50 to 200
	(port/linux/game/ae_jump_rules.h). Taken from reserved, which older builds zero and ignore */
	byte jump_percent;
	/* port (AE 0.7.5): WEAPON PACKS' second mask byte, slots 9-16 (bit n-9 names slot n: ae_weapon_slots.h), and each
	loadout slot's START pack (0: by the variant's rank fields; else a pack slot, 1-16, which the variant's fields then
	leave stock). Taken from reserved, which older builds zero and ignore: they read the variant's byte alone, and a
	host whose game names a slot past 8 refuses them (ae_silent.c) */
	byte weapon_pack_high;
	byte pack_start[2];
	byte reserved[1];
};

typedef char verify_game_variant_options_size[sizeof(struct game_variant_options) == 0x2C ? 1 : -1];
/* (builds before OpenCE's gametypes saved and sent only the first 0x1C bytes;
stock OpenCE saves and sends 0x2C bytes) */
#define GAME_VARIANT_OPTIONS_V1_SIZE 0x1C
#define GAME_VARIANT_OPTIONS_OPENCE_SIZE 0x2C

struct game_engine
{
	char const *name;
	long type;
	void (*dispose)(void);
	boolean (*initialize_for_new_map)(void);
	void (*dispose_from_old_map)(void);
	void (*player_added)(long player_index);
	void (*game_ending)(void);
	void (*game_starting)(void);
	void (*statistics_append)(long statistic);
	void (*handle_client_message)(void *message);
	void (*handle_server_message)(void *message);
	void (*pregame_post_rasterize)(void);
	void (*post_rasterize_objects)(void);
	void (*player_update_each_tick)(
		long player_index);
	void (*objective_weapon_update)(
		long item_index,
		struct weapon_datum *weapon);
	boolean (*picking_up)(
		long weapon_index,
		long player_index);
	void (*weapon_dropped)(
		long weapon_index);
	void (*update)(void);
	long (*get_player_score)(
		long player_index,
		enum get_score_type score_type);
	wchar_t *(*format_player_score)(
		long player_index,
		wchar_t *string);
	wchar_t *(*format_score_name)(
		wchar_t *string);
	wchar_t *(*format_team_name)(
		long team_index,
		wchar_t *string);
	boolean (*allow_pick_up)(
		long unit_index,
		long weapon_index);
	void (*player_damaged_player)(
		long damaging_player_index,
		long dead_player_index,
		boolean damage_type);
	void (*player_killed_player)(
		long killing_player_index,
		long killing_object_index,
		long dead_player_index,
		boolean friendly_fire);
	boolean (*format_message)(
		long player_index,
		long message,
		long message_data,
		wchar_t *buffer,
		long buffer_size);
	real (*starting_location_rating)(
		long player_index,
		struct player_starting_location const *starting_location);
	void (*prespawn_player_update)(
		long player_index);
	void (*player_update)(
		long player_index);
	void (*team_index_override)(void);
	boolean (*player_can_see_goal)(
		long player_index,
		long goal_index);
	boolean (*test_flag)(
		long flag);
	boolean (*test_trait)(
		long trait,
		long value);
	long (*did_player_win)(
		long player_index);
};
#ifndef HALO_64BIT

typedef char verify_game_engine_size[sizeof(struct game_engine) == 0x88 ? 1 : -1];
typedef char verify_game_engine_player_update_each_tick_offset[
	offsetof(struct game_engine, player_update_each_tick) == 0x34 ? 1 : -1];
typedef char verify_game_engine_objective_weapon_update_offset[
	offsetof(struct game_engine, objective_weapon_update) == 0x38 ? 1 : -1];
typedef char verify_game_engine_format_player_score_offset[
	offsetof(struct game_engine, format_player_score) == 0x4C ? 1 : -1];
typedef char verify_game_engine_format_score_name_offset[
	offsetof(struct game_engine, format_score_name) == 0x50 ? 1 : -1];
typedef char verify_game_engine_format_team_name_offset[
	offsetof(struct game_engine, format_team_name) == 0x54 ? 1 : -1];
typedef char verify_game_engine_format_message_offset[
	offsetof(struct game_engine, format_message) == 0x64 ? 1 : -1];
typedef char verify_game_engine_player_update_offset[
	offsetof(struct game_engine, player_update) == 0x70 ? 1 : -1];
#endif

/* port: player traits (docs/bomb.md, "Player traits"): percents of a
player's health, of the damage it deals and resists, and of its speed (100
changes nothing), and its shields. A Bomb game type plays by them: every
player's, and its bomb carrier's on top; its host sends them over Delta
Peer (TRAITS: delta_wire.h has the same ranges) */
enum
{
	PLAYER_TRAIT_HEALTH_MINIMUM = 10,
	PLAYER_TRAIT_HEALTH_MAXIMUM = 400,
	PLAYER_TRAIT_DAMAGE_MINIMUM = 25,
	PLAYER_TRAIT_DAMAGE_MAXIMUM = 400,
	PLAYER_TRAIT_RESISTANCE_MINIMUM = 25,
	PLAYER_TRAIT_RESISTANCE_MAXIMUM = 400,
	PLAYER_TRAIT_SPEED_MINIMUM = 50,
	PLAYER_TRAIT_SPEED_MAXIMUM = 200,
	PLAYER_TRAIT_JUMP_MINIMUM = 50,
	PLAYER_TRAIT_JUMP_MAXIMUM = 200,
	PLAYER_TRAIT_GRAVITY_MINIMUM = 25,
	PLAYER_TRAIT_GRAVITY_MAXIMUM = 200,
	PLAYER_TRAIT_MELEE_MINIMUM = 50,
	PLAYER_TRAIT_MELEE_MAXIMUM = 200,
};

enum
{
	/* the variant's (its no shields option) */
	_trait_shields_unchanged = 0,
	_trait_shields_none,
	_trait_shields_normal,
	/* charged past full, as the overshield powerup charges them (three
	times), and charged again whenever they drain */
	_trait_shields_overshield,
	NUMBER_OF_TRAIT_SHIELDS
};

struct player_traits
{
	short health;
	short damage;
	short resistance;
	short speed;
	/* _trait_shields_* */
	byte shields;
	/* drawn in a bright color of its own */
	byte highlight;
	byte pad[2];
	/* of its jump's speed, of gravity on it in the air, and of its melee
	blow's reach: only for players whose machine has Delta Peer's
	bomb_movement (game_engine_traits_jump_multiplier) */
	short jump;
	short gravity;
	short melee;
	short pad2;
};

struct game_traits
{
	struct player_traits everyone;
	struct player_traits carrier;
};

#ifdef HALO_GAME_BROWSER
/* (game_engine_bomb.c) a variant's traits (none but a Bomb game type's), and
traits kept in their ranges */
void game_engine_traits_default(struct game_variant const *variant, struct game_traits *traits);
void game_engine_traits_clean(struct game_traits *traits);
/* whether the game plays by traits now (a Bomb game type) */
boolean game_engine_traits_active(void);
/* the traits' damage multiplier (1 when none), and whether a player has
shields by them (NONE: the game type's own rule) */
real game_engine_traits_damage_multiplier(long damaging_player_index, long damaged_player_index);
long game_engine_traits_shields(long player_index);
/* the traits' jump, gravity and melee reach multipliers of a player (1 when
none, or when its machine or the host lacks them: it moves and strikes as
it always did) */
real game_engine_traits_jump_multiplier(long player_index);
real game_engine_traits_gravity_multiplier(long player_index);
real game_engine_traits_melee_multiplier(long player_index);
/* the host's: its game's traits, for Delta Peer to send (none for a game
that is no Bomb game type) */
void game_engine_bomb_host_traits(struct game_variant const *variant);
/* a melee-only Bomb game: and the map's energy sword in the unit's hands,
if the map has one players can use */
boolean game_engine_bomb_melee_only(void);
void game_engine_bomb_give_sword(long unit_index);
/* whether a weapon is a melee-only game's unseen fists (the pistol, given
where the map has no sword): not drawn, no HUD of its own, can't shoot */
boolean game_engine_bomb_hides_weapon(long definition_index);
/* a player's view's Bomb HUD (game_engine.c draws it after the HUD): the
round's clock and each team's rounds, the planted bomb's countdown, and the
carrier's arming */
void game_engine_bomb_rasterize(long player_index);
/* whether the map's scripts are off: a Bomb game on a court with a game of
its own (game_engine_bomb.c, bomb_courts) */
boolean game_engine_bomb_scripts_off(void);
/* whether a map's placed weapon is placed: a Bomb game on a court places
none of the court's own ball (the bomb takes its place) */
struct scenario_object_datum;
boolean game_engine_bomb_weapon_placement_allowed(struct scenario_object_datum const *placement,
	struct tag_block *palette);
/* whether a weapon's pickup line is not shown (the bomb's: the game's own
message says who has it) */
boolean game_engine_bomb_hides_pickup(long weapon_definition_index);
/* the game's report's Bomb members (JSON, without braces, into text): a
player's line's, and the game's; their length, 0 for none (another game
type) */
long game_engine_bomb_report_player(long player_index, char *text, long size);
long game_engine_bomb_report_game(char *text, long size);
/* a player's carry seconds, carrier kills and kills as carrier (the event
log's); FALSE when no Bomb game is running */
boolean game_engine_bomb_player_statistics(long player_index, long *carry_seconds, long *carrier_kills,
	long *kills_as_carrier);
/* the network test's (network_test.c): the bomb, a team's goal, a team's
score, the round, and the goal the bomb is planted in, arming (the host's;
NONE: none) */
long game_engine_bomb_weapon(void);
long game_engine_bomb_planted_goal(void);
boolean game_engine_bomb_goal(long team_index, union real_point3d *position);
long game_engine_bomb_team_score(long team_index);
long game_engine_bomb_round(void);
/* a goal's countdown and blast: whether a death counts nothing (the scoring
team's own in the blast) and when its player respawns, the countdown's
second now (0: none), and whether no one spawns (the blast's pause) */
boolean game_engine_bomb_silent_death(long killing_player_index, long dead_player_index, boolean friendly_fire);
long game_engine_bomb_silent_respawn_ticks(void);
long game_engine_bomb_countdown(void);
boolean game_engine_bomb_holds_spawns(void);
/* whether the game is played in rounds (a Bomb game type): a team change
waits for the player's next respawn or the next round (team_change.c) */
boolean game_engine_bomb_rounds(void);
/* whether a landing hurts: not in Grifball (one hit kills, and a fall would
be one); falling for too long still kills */
boolean game_engine_bomb_landing_damage(void);
/* a unit struck by a melee blow that didn't kill it: a carrier's fumble */
void game_engine_bomb_unit_struck(long unit_index);
#endif

/* port: the most a game type's state for the distributed netcode's clients
may take (port/linux/game/network_distributed.c's MAXIMUM_GAME_STATE_SIZE,
less the postgame state game_engine_write_network_state puts first) */
#define GAME_ENGINE_MAXIMUM_NETWORK_STATE_SIZE (0xF00 - 4)

/* ---------- prototypes/GAME_ENGINE.C */

/* port: the gametype's vehicles of each team (game_variant_options): the
map's placement of a vehicle allowed, by its type and the nearer team's
spawn points (counted from game_engine_vehicle_placement_begin) */
struct scenario_object_datum;
struct tag_block;
short game_engine_vehicle_placement_fill(struct scenario_object_datum const *placement, struct tag_block *palette); /* AE hook */
void game_engine_vehicle_placement_begin(
	void);
#ifdef HALO_CUSTOM_EDITION
/* port: whether a Halo PC map's vehicles are chosen by their placements'
spawn flags in this game, and whether a placement is (game_engine.c) */
boolean game_engine_ce_vehicles_by_placement(void);
boolean game_engine_ce_vehicle_placement_allowed(struct scenario_object_datum const *placement);
#endif
boolean game_engine_vehicle_placement_allowed(
	struct scenario_object_datum const *placement,
	struct tag_block *palette);
/* port: the local player whose motion sensor is drawn (FRIENDS radar) */
void game_engine_motion_sensor_viewer(
	short local_player_index);
/* port: the gametype's friendly fire on a teammate's hit of the object */
enum
{
	_friendly_damage_all = 0,
	_friendly_damage_none,
	_friendly_damage_shields
};
short game_engine_friendly_damage(
	long attacker_player_index,
	long object_index,
	boolean explosive);
/* port: the PC options of a variant that has none of its own (saved before
them, or built in): the Xbox game's play */
void game_variant_options_default(
	struct game_variant const *variant,
	struct game_variant_options *options);
void game_engine_playlist_initialize(
	void);
/* port: a loadout weapon's (_loadout_weapon_*) definition, NONE if the map
has none */
long game_engine_loadout_weapon_definition(
	byte weapon);

long game_globals_get_weapon(
	struct game_globals *game_globals,
	long weapon_list_index);

void game_engine_playlist_begin(
	void);

boolean game_engine_get_current_stage(
	struct game_variant *variant,
	char *map_name);

long list_index_to_weapon_definition_index(
	long weapon_list_index);

long weapon_definition_index_to_list_index(
	long weapon_definition_index);

void game_engine_state_message(
	long player_index,
	long state_message,
	long state_message_player_index);

void game_engine_player_depower_active_camo(
	long player_index);

/* port: a change of team from the pause menu resets the player's gametype score */
void game_engine_player_reset_score(long player_index);

/* port: each gametype owns its team scores. */
long ctf_get_team_score(long team_index);
long slayer_get_team_score(long team_index);
long oddball_get_team_score(long team_index);
long king_get_team_score(long team_index);
long race_get_team_score(long team_index);
long game_engine_get_team_score(
	long team_index);

long players_in_game(
	void);

real get_blink_alpha(
	void);

long game_engine_player_get_team_index(
	long player_index);

void game_engine_update_player_always_invis(
	long player_index);

boolean game_engine_player_has_flag(
	long player_index);

void game_show_score(
	long player_index,
	long score);

void get_postgame_hilite_colors(
	union real_argb_color *winner_color,
	union real_argb_color *normal_color,
	union real_argb_color *hilite_color);

/* port: what the multiplayer score's HUD panel shows of the player
(port/linux/game/campaign_score.c): the game's kind, their score as its game
type has it, their place (1 for the first; a tie marked), their team's
standing in a team game, and the game's time (left, with a time limit) */
enum
{
	_game_engine_hud_no_team = 0,
	_game_engine_hud_winning,
	_game_engine_hud_losing,
	_game_engine_hud_tied,
};

struct game_engine_hud_score
{
	wchar_t kind[48];
	wchar_t score[64];
	long place;
	boolean place_tied;
	short team_standing;
	boolean time_left;
	wchar_t time[32];
};

boolean game_engine_hud_score_get(
	long player_index,
	struct game_engine_hud_score *hud_score);
boolean game_engine_running(
	void);
boolean game_engine_showing_postgame(
	void);
boolean game_engine_game_over(
	void);
boolean game_engine_in_play(
	void);

boolean game_engine_get_state_message(
	long player_index,
	wchar_t *message,
	long maximum_length);

boolean game_engine_force_single_screen(
	void);

void game_engine_dispose(
	void);

void game_engine_dispose_from_old_map(
	void);

void game_engine_game_ending(
	void);

void game_engine_game_starting(
	void);

void game_engine_statistics_append(
	long statistic);

void game_engine_handle_client_message(
	void *message);

void game_engine_handle_server_message(
	void *message);

void game_engine_post_rasterize_objects(
	void);

void game_engine_post_rasterize(
	void);

void game_engine_nonplayer_post_rasterize(
	void);
void game_engine_update(
	void);

void game_engine_update_non_deterministic(
	real delta_seconds);

boolean match_game_type(
	long game_type,
	long count,
	short const *game_types);
void game_engine_flag_reset(
	long weapon_index,
	union real_point3d const *position);

void game_engine_initialize(
	struct game_variant *variant);

void game_engine_initialize_for_new_map(
	void);
/* port: the game's rules in the log, after the scripts' setup (game.c) */
void game_engine_log_rules(
	void);
/* port: NHE MODE (universal_variant.nhe_mode) applied for the new map, once
its scripts are known (game.c), and the vehicles placed then, in the log;
the vehicle sets the game plays by (NHE MODE's on Halo 1: NHE's maps, else
the gametype's) */
void game_engine_apply_nhe_mode(
	void);
void game_engine_log_vehicles_placed(
	void);
/* port: DROP SECONDARY: whether an item leaving a unit's inventory is owned
until now (items.c), and the drop in the log (debug.item_log) */
long game_engine_drop_owned_time(
	long item_index,
	long owned_time);
void game_engine_log_item_dropped(
	long item_index,
	long owned_before,
	long owned_now);
long game_engine_effective_vehicle_set(
	void);
byte game_engine_effective_team_vehicle_set(
	short side);
void game_engine_player_added(
	long player_index);

real game_engine_get_distance_rating_for_spawn(
	long player_index,
	union real_point3d const *position);

/* port: why a spawn rates 0 (game_engine_get_starting_location_rating_ex),
for TRAINING's spawn heat (spawn_heat.c) */
enum spawn_rating_zero_reason
{
	_spawn_rating_rated = 0,		/* not 0 */
	_spawn_rating_zero_game_type,	/* not one of the game type's spawns */
	_spawn_rating_zero_vehicle,		/* a vehicle on it */
	_spawn_rating_zero_team,		/* CTF: the other team's (or neither's) */
	_spawn_rating_zero_enemy,		/* an enemy within 2 world units */
	_spawn_rating_zero_teammate,	/* a teammate within 0.25 world units */
	_spawn_rating_zero_other,		/* the gametype's own rule */

	NUMBER_OF_SPAWN_RATING_ZERO_REASONS
};

real game_engine_get_distance_rating_for_spawn_ex(
	long player_index,
	union real_point3d const *position,
	long ignore_unit_index,
	short *zero_reason);

void game_engine_variant_cleanup(
	struct game_variant *variant);

boolean game_engine_display_team_indicators(
	void);

boolean game_engine_can_score(
	void);

real game_engine_get_starting_location_rating(
	long player_index,
	struct player_starting_location const *starting_location);
real game_engine_get_starting_location_rating_ex(
	long player_index,
	struct player_starting_location const *starting_location,
	long ignore_unit_index,
	short *zero_reason);
boolean game_engine_should_spawn_player(
	long player_index);
void game_engine_client_respawn_countdown(
	long player_index);
void game_engine_postspawn_player_update(
	long player_index);

boolean game_engine_allow_pick_up(
	long unit_index,
	long weapon_index);

boolean game_engine_picking_up(
	long unit_index,
	long weapon_index);

boolean game_engine_test_flag(
	long flag);

boolean game_engine_test_trait(
	long trait,
	long value);

void game_engine_prespawn_player_update(
	long player_index);

long game_engine_did_player_win(
	long player_index);
long game_engine_did_player_win_default(
	long player_index);

struct game_variant *game_engine_get_variant(
	void);

struct game_variant *game_engine_get_variant_by_name(
	struct game_variant *variant,
	char const *name);

boolean game_engine_get_goal_in_use(
	short goal_index);
real_point3d *game_engine_get_goal_position(
	real_point3d *position,
	short goal_index);

void game_engine_set_goal_position(
	short goal_index,
	union real_point3d const *position,
	real height,
	char const *name,
	long player_index,
	short team_index,
	long ignore_player_index);

boolean game_engine_has_teams(
	void);

boolean game_engine_allow_pause(
	void);

boolean game_engine_allow_dynamic_lighting(
	void);

boolean game_engine_infinite_grenades(
	long player_index);

boolean game_engine_no_falling_damage(
	long player_index);

short game_engine_health_style(
	void);

short game_engine_no_spread(
	void);

/* port: a gametype's NO SPREAD level (enum no_spread_level) from its flags,
and its name and its HEALTH's for the logs ("off", "nhe", "full"; "classic",
"reach", "halo 3", "halo 2") */
short game_variant_no_spread_level(
	unsigned long flags);
char const *game_variant_no_spread_name(
	unsigned long flags);
char const *game_variant_health_style_name(
	unsigned long flags);

/* port: the AE gametype options from a variant's flags / its nhe_mode byte
(enum timers_level, drop_secondary, nhe_mode), and their names for the logs */
short game_variant_timers_level(
	unsigned long flags);
short game_variant_drop_secondary(
	unsigned long flags);
short game_variant_nhe_mode(
	byte nhe_mode);
char const *game_variant_timers_name(
	unsigned long flags);
char const *game_variant_drop_secondary_name(
	unsigned long flags);
char const *game_variant_nhe_mode_name(
	byte nhe_mode);

/* port: the running game's: TIMERS' level, SPAWN HEAT allowed, the
objective in line of sight, NHE EXTRAS, DROP SECONDARY, NHE MODE */
short game_engine_timers_level(
	void);
boolean game_engine_spawn_heat_allowed(
	void);
boolean game_engine_objective_in_sight(
	void);
boolean game_engine_nhe_extras(
	void);
short game_engine_drop_secondary(
	void);
short game_engine_nhe_mode(
	void);

/* port: the WEAPON PACK gametype fields. game_variant_weapon_pack: a
gametype's pack from its byte (enum weapon_pack: values past the reserved range
read as none); game_variant_pack_loadout_slot: where its custom loadout's
slot (enum pack_loadout_slot) comes from (TRUE: the pack's weapon 0, else the
stock value named in game_variant_options) and game_variant_pack_map_spawns:
BATTLE RIFLE ON MAP, both from their own bytes alone (the caller checks the
pack), for a variant not yet the running game's. The game_engine_ ones read
the running game's variant and need its weapon pack not none: with no game, or
the pack none, they read stock / off */
short game_variant_weapon_pack(
	byte weapon_pack);
/* port (AE 0.7.5): a gametype's whole pack mask, its variant's byte and its PC options' second byte (slots 9-16);
options may be NULL (the first byte alone) */
unsigned int game_variant_weapon_pack_mask(
	struct game_variant const *variant,
	struct game_variant_options const *options);
/* the pack slot a variant's loadout slot starts with (its options' START byte, else its rank), or 0 */
short game_variant_pack_start_slot(
	struct game_variant const *variant,
	struct game_variant_options const *options,
	short slot);
/* the running game's whole pack mask (0 with no game) */
unsigned int game_engine_weapon_pack_mask(
	void);
boolean game_variant_pack_loadout_slot(
	byte pack_loadout,
	unsigned long flags,
	byte extra,
	short slot);
short game_variant_pack_loadout_weapon_slot(
	byte weapon_pack,
	byte pack_loadout,
	unsigned long flags,
	byte extra,
	short slot);
#define PACK_MAP_SPAWNS_BIT 0x10
boolean game_variant_pack_map_spawns(
	byte pack_loadout);
char const *game_variant_weapon_pack_name(
	byte weapon_pack);
char const *game_variant_weapon_pack_mask_name(
	unsigned int mask);
short game_engine_weapon_pack(
	void);
boolean game_engine_pack_loadout_slot(
	short slot);
short game_engine_pack_loadout_weapon_slot(
	short slot);
boolean game_engine_pack_map_spawns(
	void);

boolean game_engine_practice(
	void);

/* port: PRE-GAME COUNTDOWN's length: the game's first 3 seconds of game time
(the 3, the 2 and the 1) */
#define PREGAME_COUNTDOWN_TICKS (3 * TICKS_PER_SECOND)

boolean game_engine_pregame_countdown(
	void);
long game_engine_pregame_countdown_ticks_left(
	void);
/* port: whether a tick of this game's time is one of its PRE-GAME
COUNTDOWN's (the host's check of what a client sends) */
boolean game_engine_pregame_countdown_covers(
	long time);

/* port: MATCH CLOCK (display.match_clock) */
enum
{
	_match_clock_off = 0,
	_match_clock_down,
	_match_clock_up,
	/* (the time left, the time played smaller above it) */
	_match_clock_both
};

short game_engine_match_clock_setting(
	void);
/* port: a time as M:SS (the match clock's, the scoreboard's, the power
list's) */
void game_engine_format_clock(
	long ticks,
	boolean round_up,
	wchar_t *string,
	long count);
boolean game_engine_match_clock(
	wchar_t *string,
	long count);
/* port: MATCH CLOCK BOTH's second line, the time played over the time left
(FALSE where there is none: another setting, no time limit, no clock) */
boolean game_engine_match_clock_elapsed(
	wchar_t *string,
	long count);
/* port: whether game_engine_match_clock's time is the time left (DOWN or
BOTH with a time limit), not the time played */
boolean game_engine_match_clock_counts_down(
	void);
/* port: ENEMY NAME COLOR (display.enemy_name_color) RED: enemies' names in
red, under the reticle and over heads; FALSE for CLASSIC, the HUD's blue */
boolean game_engine_enemy_name_red(
	void);
/* port: how far a local player's view's scoreboard has faded in (0 closed,
1 shown), as last drawn */
real game_engine_scoreboard_shown(
	short local_player_index);
/* port: whether a local player's view's scoreboard is opening or open this
frame (BACK held, or the postgame's delay), before it is drawn */
boolean game_engine_scoreboard_held(
	short local_player_index);

struct scenario_netgame_equipment;

long game_engine_item_respawn_period(
	struct scenario_netgame_equipment const *equipment);

/* port: the power items' strip: TIMERS (bit 17: HUD, HUD + WAYPOINTS) or
TRAINING */
boolean game_engine_item_timers(
	void);
/* port: item_timers.c runs: any TIMERS level (LINE OF SIGHT too) or TRAINING */
boolean game_engine_item_timers_active(
	void);

boolean game_engine_training(
	void);

boolean game_engine_matches_game_type(
	short const *game_types);

boolean game_engine_has_shield(
	long player_index);

boolean game_engine_draw_object_in_motion_sensor(
	long unit_index);

boolean game_engine_hud_draw_motion_sensor(
	long player_index);

boolean game_engine_player_has_stealth_weapon(
	long player_index);

void game_engine_weapon_fired(
	long player_index);

short game_engine_player_get_custom_motion_sensor_positions(
	long player_index,
	union real_point2d *positions,
	byte *goal_indices,
	short maximum_count);

void game_engine_render_nav_points(
	short local_player_index);

union real_rgb_color *game_engine_player_get_change_color(
	union real_rgb_color *change_color,
	long player_index);
boolean game_engine_player_has_change_color(
	long player_index);

long find_netgame_flags(
	union real_point3d const *position,
	real radius,
	real height,
	short type,
	short team_index,
	long maximum_count,
	long *flag_indices);

long find_netgame_flag(
	union real_point3d const *position,
	real radius,
	real height,
	short type,
	short team_index);

boolean game_engine_should_end_game(
	void);

void game_engine_clear_goal_position(
	short goal_index);

void game_engine_objective_weapon_deleted(
	long weapon_index);

long get_flag_definition_index(
	void);

long get_ball_definition_index(
	void);

void game_engine_override_map_name(
	char const *map_name);

void game_engine_override_game_variant(
	struct game_variant const *variant);

void game_engine_switch_to_postgame(
	void);

void game_engine_load_stage(
	char const *map_name);

void game_engine_end_game(
	void);
void game_engine_end_game_final(void); /* AE hook */

void ticks_to_unicode_time_string(
	long ticks,
	unsigned long character_count,
	wchar_t *string);

void game_engine_player_damaged_player(
	long damaging_player_index,
	long dead_player_index,
	boolean damage_type);

boolean game_engine_player_is_out_of_lives(
	long player_index);

boolean game_engine_man_out(
	long player_index);

boolean game_engine_hud_draw_messages(
	long player_index);

boolean game_engine_force_autopickup(
	long unit_index,
	long weapon_index);

void game_engine_play_multiplayer_sound(
	long sound_index);
#ifdef HALO_GAME_BROWSER
boolean game_engine_multiplayer_sound_exists(
	long sound_index);
#endif
void game_engine_update_multiplayer_sound(
	void);
void game_engine_intialize_queued_sounds(
	void);

long game_engine_remap_object_definition(long definition_index);
/* port: the item timers' (item_timers.c) */
long game_engine_remap_item_definition(long definition_index);
boolean game_engine_weapon_is_rocket_launcher(long definition_index);
boolean game_engine_weapon_is_sniper_rifle(long definition_index);
boolean game_engine_weapon_is_pistol(long definition_index);
boolean game_engine_weapon_is_assault_rifle(long definition_index);	/* port */
boolean game_engine_weapon_is_shotgun(long definition_index);	/* port */

extern boolean game_engine_vehicle_always_spawn;
long game_engine_remap_vehicle(long vehicle_definition_index);
/* port: TRUE while the vehicle being made is kept whatever the gametype's
vehicles (game_engine_remap_vehicle): a Forge map's vehicle set to ALWAYS
SPAWN (port/forge/src/forge_3d_mode.c) */
extern boolean game_engine_vehicle_always_spawn;
long game_engine_remap_equipment(long equipment_definition_index);
void game_show_score_team(
	long team_index,
	long score);
void game_show_score_you_ally_enemy(
	long player_index,
	long you_score,
	long ally_score,
	long enemy_score,
	long other_player_index);
void game_show_score_extended(
	long player_index,
	long score,
	long team_index);
long game_engine_remap_weapon(long weapon_definition_index);


boolean game_engine_allow_integrated_lights(
	long object_index);

void game_engine_player_killed(
	long killing_player_index,
	long killing_object_index,
	long dead_player_index,
	boolean friendly_fire);

/* ---------- globals */

extern struct game_engine *game_engine;

/* ---------- public code */

real game_engine_get_damage_multiplier(
	long damaging_player_index,
	long damaged_player_index);

/* port: BALL MELEE LETHAL: TRUE when the game is oddball with the option on
and the player (a player datum index) holds the ball (objects/damage.c) */
boolean game_engine_ball_melee_lethal(
	long damaging_player_index);

#ifdef HALO_64BIT
long game_engine_did_player_win_default(
	long player_index);

void game_show_score_extended(
	long player_index,
	long score,
	long team_index);

#endif
#ifdef HALO_BIG_ENDIAN
/* port: a big-endian console (port/linux/game/network_distributed.h): the
game types' states the host sends (game_engine_write_network_state) are
little-endian on the wire, as the PCs and the original Xbox send them. Each
game type's turns its own between this machine's order and the wire's
(either way: their layouts are fixed), a state of another size left as it
is (its read refuses it). */
void distributed_wire_swap(void *data, long count, long size);
/* the fields from first to last of the state, numbers of size bytes each
with no padding between them */
#define GAME_ENGINE_NETWORK_STATE_SWAP(state, first, last, size) \
	distributed_wire_swap(&(state)->first, \
		(long)(((byte *)&(state)->last + sizeof((state)->last) - (byte *)&(state)->first) / (size)), (size))
void game_engine_slayer_network_state_byte_swap(byte *buffer, long size);
void game_engine_ctf_network_state_byte_swap(byte *buffer, long size);
void game_engine_oddball_network_state_byte_swap(byte *buffer, long size);
void game_engine_king_network_state_byte_swap(byte *buffer, long size);
void game_engine_race_network_state_byte_swap(byte *buffer, long size);
void game_engine_bomb_network_state_byte_swap(byte *buffer, long size);
#endif
/* port: (game_engine_ctf.c) a team's flag as the bots see it: where it is, who carries it, whether it is home,
and where home is; FALSE for a team with no flag this game */
boolean game_engine_ctf_flag_state(long team_index, real_point3d *position, long *carrier_player_index,
	boolean *at_home, real_point3d *home);
/* port: whether touching one's own flag away from home returns it */
boolean game_engine_ctf_touch_returns(void);
/* port: whether a capture needs the capturer's own flag at home */
boolean game_engine_ctf_home_to_score(void);

/* port: (game_engine_king.c) the hill as the bots see it: its points, its height, its middle and its number;
FALSE while there is none */
boolean game_engine_king_hill(real_point3d *points, long maximum, long *point_count, real *bottom, real *top,
	real_point3d *center, long *hill_id);
/* port: whether a point is on the hill, as a player's middle is counted */
boolean game_engine_king_point_on_hill(real_point3d const *position);
/* port: (game_engine_king.c, the bots') the hills in play (Multi-Hill's several, else one; none: 0), one of
them as game_engine_king_hill gives the first, and the hill a point is on (NONE for none) */
long game_engine_king_hill_count(void);
boolean game_engine_king_hill_at(long hill_index, real_point3d *points, long maximum, long *point_count, real *bottom,
	real *top, real_point3d *center, long *hill_id);
long game_engine_king_point_hill_index(real_point3d const *position);

/* port: (game_engine_oddball.c, for the Proving Grounds bots) a ball's object, NONE for none: the balls are the
weapons weapon_is_flag says are, their owner team index the ball's; and the player holding it, NONE for none */
long game_engine_oddball_ball(short index);
long game_engine_oddball_carrier(short index);

/* port: (game_engine_race.c, for the Proving Grounds bots) the race's type (_race_type_normal, any order, rally),
whether a player may touch race flag flag_number next (the single rally flag in rally; the first again once all are
touched), and the reach a touch counts within (on foot, or in a vehicle) */
short game_engine_race_type(void);
boolean game_engine_race_can_touch(long player_index, long flag_number);
real game_engine_race_touch_radius(boolean in_vehicle);

#endif // __GAME_ENGINE_H
