/*
AE_SETUP_OPTIONS.H

The game setup spike's GAME OPTIONS model (ae_setup_options.c; notes/plans/2026-10-21-game-setup-spike.md): every
gametype rule as a row in a topic (MATCH, RESPAWN, SPARTAN, LOADOUT, WEAPONS, TEAMS, VEHICLES, the mode's own,
CONTROLS, HUD & AIDS, SOUND and NHE), each tagged with where it came from (CLASSIC, COMMUNITY, AE, NHE), its label, value texts and helps, which rows a gametype shows, and the one list the
screen scrolls (group headers in it), its groups' counts and changes and the LB / RB jumps between them. Pure C, no
engine includes (unit test: port/linux/tests/ae_setup_options_test.c).

The model deals in value INDEXES (a row's texts, in order); the glue (ae_glue_setup_options.c) maps an index to the
gametype's fields, in the same order, and checks the counts match. Ideas from the shelved M4's ae_game_options.c.
*/

#ifndef __AE_SETUP_OPTIONS_H
#define __AE_SETUP_OPTIONS_H

/* the left column's topics, top to bottom (the mode's own is AE_SG_MODE: SLAYER, CAPTURE THE FLAG ...) */
enum ae_setup_group { AE_SG_MATCH, AE_SG_RESPAWN, AE_SG_SPARTAN, AE_SG_LOADOUT, AE_SG_WEAPONS, AE_SG_TEAMS,
	AE_SG_VEHICLES, AE_SG_MODE, AE_SG_CONTROLS, AE_SG_HUD, AE_SG_SOUND, AE_SG_NHE,
	/* Firefight's five pages (a Firefight variant's rules show only these: ae_setup_firefight.c) */
	AE_SG_FF_WAVES, AE_SG_FF_ENEMIES, AE_SG_FF_UNITS, AE_SG_FF_VEHICLES, AE_SG_FF_SKULLS, AE_SETUP_GROUPS };

/* where a rule came from: Halo CE's own, OpenCE or ChupathingyCE (COMMUNITY), Arena Evolved's, NHE's */
enum ae_setup_source { AE_SRC_CLASSIC, AE_SRC_COMMUNITY, AE_SRC_AE, AE_SRC_NHE };

/* the filter chips (LB / RB): ALL, CHANGED (from the gametype the edit started from), then one per source */
enum ae_setup_filter { AE_SF_ALL, AE_SF_CHANGED, AE_SF_CLASSIC, AE_SF_COMMUNITY, AE_SF_AE, AE_SF_NHE, AE_SETUP_FILTERS };

/* the vehicle kinds (game_engine.h's NUMBER_OF_VARIANT_VEHICLES: the glue checks it) */
enum { AE_SETUP_VEHICLE_KINDS = 6 };

enum ae_setup_option
{
	/* MATCH (the score to win is the mode's: one row per engine) */
	AE_SO_KILLS_TO_WIN, AE_SO_CAPTURES_TO_WIN, AE_SO_HILL_SCORE, AE_SO_BALL_SCORE, AE_SO_LAPS_TO_WIN,
	AE_SO_ROUNDS_TO_WIN, AE_SO_TIME_LIMIT, AE_SO_COUNTDOWN, AE_SO_NAME,
	/* PLAYERS */
	AE_SO_LIVES, AE_SO_RESPAWN_TIME, AE_SO_RESPAWN_GROWTH, AE_SO_SUICIDE_PENALTY, AE_SO_SHIELDS,
	AE_SO_MAXIMUM_HEALTH, AE_SO_ACTIVE_CAMO, AE_SO_MOTION_SENSOR, AE_SO_SENSOR_RANGE, AE_SO_ODD_MAN_OUT,
	AE_SO_CONTROLLER_CROUCH, AE_SO_MELEE_UNZOOMS, AE_SO_MOUSE_AIM_ASSIST,
	AE_SO_HARDCORE,                                            /* OpenCE's gametypes' HARDCORE (game_modes.c) */
	/* TEAMS */
	AE_SO_TEAM_PLAY, AE_SO_FRIENDLY_FIRE, AE_SO_FRIENDLY_SPLATTER, AE_SO_BETRAYAL_PENALTY, AE_SO_FORCE_EVEN_TEAMS, AE_SO_FRIENDS_ON_SCREEN,
	/* EQUIPMENT */
	AE_SO_WEAPON_SET, AE_SO_MAP_WEAPONS, AE_SO_GRENADES_ON_MAP,
	AE_SO_WEAPON_PACKS,                                        /* opens the WEAPON PACKS screen: the rows below it */
	AE_SO_AE_WEAPONS, AE_SO_AE_WEAPON_SET,                     /* the AECW block: spawners on, and their set (ae_spawners.h) */
	AE_SO_PACK_BATTLE_RIFLE, AE_SO_PACK_SMG, AE_SO_PACK_SMG_SILENCED, AE_SO_PACK_CARBINE, AE_SO_PACK_AR_SILENCED,
	AE_SO_PACK_DMR, AE_SO_PACK_EVO_RIFLE, AE_SO_PACK_NEEDLER,
	AE_SO_PACK_SNIPER_BOLT, AE_SO_PACK_MAGNUM_SCOPED, AE_SO_PACK_BRUTE_SHOT, AE_SO_PACK_AR_MODERN, /* (0.7.5: slots 9-12) */
	AE_SO_PACK_SIDEARM, AE_SO_PACK_ENERGY_SWORD, /* (slots 13-14) */
	AE_SO_PACKS_ON_MAP, AE_SO_STARTING_EQUIPMENT, AE_SO_STARTING_GRENADES, AE_SO_LOADOUT,
	AE_SO_PRIMARY, AE_SO_SECONDARY, AE_SO_INFINITE_GRENADES, AE_SO_INFINITE_AMMO, AE_SO_BOTTOMLESS_CLIP,
	/* VEHICLES (a side's set, then its counts; blue's in team games only) */
	AE_SO_VEHICLE_RESPAWN, AE_SO_VEHICLES_DESTRUCTIBLE, AE_SO_VEHICLE_SET_RED,
	AE_SO_VEHICLE_COUNT_RED,                                   /* + kind */
	AE_SO_VEHICLE_SET_BLUE = AE_SO_VEHICLE_COUNT_RED + AE_SETUP_VEHICLE_KINDS,
	AE_SO_VEHICLE_COUNT_BLUE,                                  /* + kind */
	/* the mode's own */
	AE_SO_DEATH_BONUS = AE_SO_VEHICLE_COUNT_BLUE + AE_SETUP_VEHICLE_KINDS, AE_SO_KILL_PENALTY, AE_SO_KILL_IN_ORDER,
	/* (OpenCE's gametypes' MODE, Slayer's, and its own rows: Infection's while it is INFECTION, Gun Game's while
	GUN GAME: game_engine.h's struct game_variant_options, game_modes.c) */
	AE_SO_OPENCE_MODE, AE_SO_INFECTION_ZOMBIES, AE_SO_INFECTION_SPEED, AE_SO_INFECTION_DAMAGE, AE_SO_INFECTION_RESPAWN,
	AE_SO_INFECTION_COUNTDOWN, AE_SO_INFECTION_SHIELDS, AE_SO_GUN_GAME_ORDER, AE_SO_GUN_GAME_MELEE,
	AE_SO_ASSAULT, AE_SO_SINGLE_FLAG, AE_SO_FLAG_MUST_RESET, AE_SO_FLAG_AT_HOME,
	AE_SO_MOVING_HILL,
	AE_SO_TRAIT_WITH_BALL, AE_SO_TRAIT_WITHOUT_BALL, AE_SO_SPEED_WITH_BALL, AE_SO_BALL_TYPE, AE_SO_RANDOM_START,
	AE_SO_BALL_COUNT, AE_SO_BALL_MELEE,
	AE_SO_RACE_TYPE, AE_SO_TEAM_SCORING,
	/* (Bomb's: game_engine.h's struct bomb_variant) */
	AE_SO_BOMB_ARM_TIME, AE_SO_BOMB_RESET_TIME, AE_SO_BOMB_ROUND_TIME, AE_SO_BOMB_NEW_ROUND, AE_SO_BOMB_MELEE_ONLY,
	AE_SO_BOMB_DROP, AE_SO_BOMB_TRAITS,
	AE_SO_OBJECTIVES,
	/* ARENA */
	AE_SO_HEALTH, AE_SO_FALL_DAMAGE, AE_SO_NO_SPREAD, AE_SO_COMBAT_FEEDBACK, AE_SO_DROP_SECONDARY, AE_SO_PRACTICE,
	AE_SO_TIMERS, AE_SO_TRAINING, AE_SO_SPAWN_HEAT,
	/* SOUND */
	AE_SO_SOUND_PRESET, AE_SO_SILENT_MOVEMENT, AE_SO_SILENT_WEAPONS,
	/* NHE */
	AE_SO_NHE_MODE, AE_SO_NHE_EXTRAS,
	/* RESPAWN: CLASSIC or MODERN spawns (universal_variant.ball_melee's bits 4-5: ae_spawn_modern.h) */
	AE_SO_SPAWNS,
	/* SPARTAN: JUMP HEIGHT, the players' jump height (game_variant_options.jump_percent, the jump's speed:
	ae_traits_rules.h) */
	AE_SO_JUMP,
	/* HUD & AIDS: ENEMY MARKS THROUGH WALLS (universal_variant.ball_melee's bit 7: ae_mark_rules.h) */
	AE_SO_MARKS_THROUGH_WALLS,
	/* HUD & AIDS: CUSTOM CROSSHAIRS (universal_variant.ball_melee's bit 2, SET = off: ae_crosshair_rules.h) */
	AE_SO_CUSTOM_CROSSHAIRS,
	/* the second-generation game's settings (the AE block: ae_variant_ext_rules.h) */
	AE_SO_X_ROUNDS, AE_SO_X_ROUND_TIME, AE_SO_X_ROUNDS_RESET, AE_SO_X_RESOLVE_TIES,
	AE_SO_X_RESPAWN_MODIFIER,
	AE_SO_X_DAMAGE_RESISTANCE, AE_SO_X_EXTRA_DAMAGE, AE_SO_X_OVERSHIELDS, AE_SO_X_MAX_ACTIVE,
	AE_SO_X_WEAPON_RESPAWN, AE_SO_X_CAMO_ON_MAP, AE_SO_X_OVERSHIELDS_ON_MAP,
	AE_SO_X_DEATH_POINT_LOSS, AE_SO_X_SUICIDE_POINT_LOSS, AE_SO_X_BONUS_POINTS,
	AE_SO_X_HILL_MOVES, AE_SO_X_UNCONTESTED_HILL, AE_SO_X_TEAM_TIME, AE_SO_X_HILL_CAMO, AE_SO_X_HILL_RESISTANCE,
	AE_SO_X_HILL_DAMAGE,
	AE_SO_X_TERRITORIES_MODE, AE_SO_X_TERRITORIES, AE_SO_X_CONTROL_TIME, AE_SO_X_CONTEST_TIME,
	AE_SO_X_BALL_WAYPOINT, AE_SO_X_BALL_CAMO, AE_SO_X_BALL_TOUGHNESS, AE_SO_X_BALL_VEHICLES,
	AE_SO_X_JUG_MOVEMENT, AE_SO_X_JUG_CAMO, AE_SO_X_JUG_RESISTANCE, AE_SO_X_JUG_DAMAGE, AE_SO_X_JUG_AMMO,
	AE_SO_X_JUG_OVERSHIELD,
	AE_SO_X_FLAG_RESET, AE_SO_X_FLAG_SUDDEN_DEATH, AE_SO_X_FLAG_SLOW,
	AE_SO_X_FLAG_MELEE, AE_SO_X_FLAG_CAMO, AE_SO_X_FLAG_RESISTANCE, AE_SO_X_FLAG_DRIVE, AE_SO_X_FLAG_WAYPOINT,
	AE_SO_X_BOMB_STICKY, AE_SO_X_BOMB_TOUCH_RETURN, AE_SO_X_BOMB_SUDDEN_DEATH,
	AE_SO_X_BOMB_SLOW, AE_SO_X_BOMB_MELEE, AE_SO_X_BOMB_DRIVE, AE_SO_X_BOMB_CAMO, AE_SO_X_BOMB_RESISTANCE,
	AE_SO_X_BOMB_INDICATOR,
	/* TEAMS: KEEP PARTIES TOGETHER (the AE block's match_flags bit 2, SET = off: ae_party_teams_rules.h) */
	AE_SO_X_KEEP_PARTIES,
	AE_SO_X_FLAG_RETURN, AE_SO_X_FLAG_PICKUP, AE_SO_X_SHIELD_BLEED, AE_SO_X_HIJACK,
	AE_SO_X_MIXED_VEHICLES,
	/* (0.7.9: the AE block's melee_lunge and shootable_grenades) */
	AE_SO_X_MELEE_LUNGE, AE_SO_X_SHOOTABLE_GRENADES,
	/* (0.8.1: the AE block's melee_rule) */
	AE_SO_X_MELEE,
	/* (the AE block's split_join) */
	AE_SO_X_SPLIT_JOIN,
	/* (the AE block's player_model: PLAYER MODEL, a biped pack's biped for every player) */
	AE_SO_X_PLAYER_MODEL,
	/* (the AE block's fall_stun: FALL STUN, the hard landing's lock on movement and jump) */
	AE_SO_X_FALL_STUN,
	/* (the AE block's gravity_percent and speed_percent: GRAVITY and PLAYER SPEED, ae_traits_rules.h) */
	AE_SO_X_GRAVITY, AE_SO_X_PLAYER_SPEED,
	/* (the AE block's spawner_look: WEAPON SPAWNS, the AE weapon spawners' RACKS or CLASSIC, ae_spawners.h) */
	AE_SO_X_SPAWNER_LOOK,
	/* (the AE block's spawner_randomize: RANDOMIZE, when a RACKS rack draws its weapon, ae_spawners.h) */
	AE_SO_X_SPAWNER_RANDOMIZE,
	/* (0.9.2) the WEAPON PACKS screen's one switch for every pack: ON when any pack slot is named, ON sets every pack
	this PC has (and any the gametype already names), OFF clears them all. The per-pack rows above stay as the
	model's own (DEV MODE's HALO_AE_TEST_SET names them, the start weapons and the summary read them) but no
	screen lists them */
	AE_SO_PACKS_ALL,
	/* (rc12, the AE block's juggernaut_flags and bomb_type: JUGGERNAUT MOTION SENSOR, JUGGERNAUT BETRAYAL POINT LOSS and BOMB TYPE) */
	AE_SO_X_JUG_MOTION_SENSOR, AE_SO_X_JUG_BETRAYAL, AE_SO_X_BOMB_TYPE,
	/* (the AE block's starting_plasmas: STARTING PLASMAS, the plasma grenades a player spawns with) */
	AE_SO_X_STARTING_PLASMAS,
	/* Firefight's rules, in the order of Content Evolved's five pages (ae_setup_firefight.c; the glue's encodings keep them in the
	variant and in the Firefight options). They apply to a Firefight variant only, and no other row does */
	AE_SO_FF_FIRST,
	AE_SO_FF_SET_LIMIT = AE_SO_FF_FIRST,
	AE_SO_FF_START_LIVES, AE_SO_FF_ROUND_LIVES, AE_SO_FF_BONUS_LIVES, AE_SO_FF_MAX_LIVES,
	AE_SO_FF_PREP_TIME, AE_SO_FF_WAVE_LIMIT, AE_SO_FF_BONUS_ROUND, AE_SO_FF_BONUS_DUR, AE_SO_FF_FACTION,
	AE_SO_FF_ALLEGIANCE, AE_SO_FF_DIFFICULTY, AE_SO_FF_ESCALATION, AE_SO_FF_ENEMY_HP, AE_SO_FF_ENEMY_SHD,
	AE_SO_FF_WAVE_SIZE, AE_SO_FF_BOSS_FREQ, AE_SO_FF_PLASMA_FLINCH, AE_SO_FF_ENEMY_LOADOUT, AE_SO_FF_U_GRUNTS,
	AE_SO_FF_U_JACKALS, AE_SO_FF_U_ELITES, AE_SO_FF_U_SPECOPS, AE_SO_FF_U_ZEALOTS, AE_SO_FF_U_HUNTERS,
	AE_SO_FF_U_FLOOD_C, AE_SO_FF_U_FLOOD_K, AE_SO_FF_U_SENTS, AE_SO_FF_DROPSHIPS, AE_SO_FF_BOSS_VEH, AE_SO_FF_ORDNANCE,
	AE_SO_FF_ALLIES, AE_SO_FF_GENERATORS, AE_SO_FF_GEN_FAIL, AE_SO_FF_GEN_ATTACKERS, AE_SO_FF_PROG_SKULLS,
	AE_SO_FF_START_SKULLS, AE_SO_FF_PRIMARY, AE_SO_FF_SECONDARY, AE_SO_FF_SHIELDS, AE_SO_FF_SPEED, AE_SO_FF_GRAVITY,
	AE_SO_FF_AMMO, AE_SO_FF_GEN_HP, AE_SO_FF_TAG_PROFILE,
	AE_SO_FF_LAST,
	AE_SETUP_OPTIONS = AE_SO_FF_LAST
};
enum { AE_SETUP_FF_ROWS = AE_SO_FF_LAST - AE_SO_FF_FIRST };

/* the weapon packs' rows are AE_SO_PACK_FIRST + (slot - 1): slots as ae_weapon_slots.h numbers them */
#define AE_SO_PACK_FIRST AE_SO_PACK_BATTLE_RIFLE
enum { AE_SETUP_PACKS = 14 };
/* AE WEAPON SET's values: the built-in sets, in ae_weaponset_rules.h's order (casual, comp, BTB) */
enum { AE_SETUP_AE_WEAPON_SETS = 3 };
/* PRIMARY / SECONDARY: values 0-11 are the game's weapons (10 and 11 the fuel rod and the flamethrower: a map
without them gives a rocket launcher), then one per weapon id of the registry (ae_weapon_registry.h): the value of id n is
AE_SETUP_WEAPON_PACK_FIRST + n - 1 (ids 1-14 are the legacy pack slots, so those values are what they always were).
AE_SETUP_WEAPON_ID_LAST is the largest id a START names (a u16); AE_SETUP_WEAPON_VALUES_MAXIMUM caps the list */
enum { AE_SETUP_WEAPON_STOCK = 12, AE_SETUP_WEAPON_PACK_FIRST = 12, AE_SETUP_WEAPON_ID_LAST = 0xFFFF,
	AE_SETUP_WEAPON_VALUES_MAXIMUM = 64 };

/* the screen a row is on: GAME OPTIONS' list, the WEAPON PACKS screen (EQUIPMENT > WEAPON PACKS: the one WEAPON PACKS
switch and PACK WEAPONS ON MAP), or both (PRIMARY / SECONDARY, mirrored) */
enum { AE_SETUP_PAGE_MAIN = 0, AE_SETUP_PAGE_PACKS = 1, AE_SETUP_PAGE_BOTH = 2 };
/* the WEAPON PACKS screen's two sections, as headers in its list (an entry -1 - section, past the groups) */
enum { AE_SETUP_SECTION_PACKS = AE_SETUP_GROUPS, AE_SETUP_SECTION_START, AE_SETUP_SECTIONS_END };

/* the engines as game_engine.h numbers them (the glue checks): ctf 1, slayer 2, oddball 3, king 4, race 5, bomb 6 (the
builds with Bomb: game_engine_bomb.c; Grifball is a Bomb gametype) */
enum { AE_SETUP_ENGINE_CTF = 1, AE_SETUP_ENGINE_SLAYER = 2, AE_SETUP_ENGINE_ODDBALL = 3, AE_SETUP_ENGINE_KING = 4,
	AE_SETUP_ENGINE_RACE = 5, AE_SETUP_ENGINE_BOMB = 6, AE_SETUP_ENGINE_FIREFIGHT = 7 };
/* value indexes the model reads to decide what shows */
enum { AE_SETUP_TEAM_PLAY_YES = 0, AE_SETUP_LOADOUT_CUSTOM = 1, AE_SETUP_VEHICLE_SET_CUSTOM = 9,
	AE_SETUP_SOUND_SPLIT_SCREEN = 1, AE_SETUP_BOMB_MELEE_ONLY_YES = 0, AE_SETUP_OPENCE_INFECTION = 2,
	AE_SETUP_OPENCE_GUN_GAME = 3 };

/* the gametype being edited, as the glue gives it (tests: a fake) */
struct ae_setup_access
{
	int (*get)(void *context, int option);       /* the value index now; -1: not in this build */
	int (*changed)(void *context, int option);   /* differs from the gametype the edit started from */
	void *context;
	int engine;                                  /* game_engine.h's number (fixed for an edit) */
	int ae_rules;                                /* arena_gametype_has_ae_rules (WEAPON SET with a custom loadout) */
	int nhe_here;                                /* the picked map is an NHE map, or the NHE disc is loaded: NHE's group shows */
	int (*weapon_carried)(void *context, unsigned int weapon_id); /* this PC's weapon cache carries the weapon (NULL: every one) */
	int player_model_offered;                    /* the gametype may name a PLAYER MODEL (not AE COMP, TRAINING or a drill) */
};

struct ae_setup_row
{
	const char *label;
	short group;
	short engines;                     /* a mask of 1 << engine; 0: every engine */
	short team_only;
	short source;                      /* AE_SRC_*: the badge of every row but a CLASSIC one */
	const char *const *values;
	short value_count;
	const char *const *helps;          /* one per value, or one for every value (help_count 1) */
	short help_count;
	short page;                        /* AE_SETUP_PAGE_* */
};

/* NULL for a number out of range */
struct ae_setup_row const *ae_setup_row(int option);
/* NAME's value text: the edit copy's name (the model keeps a copy; the screen sets it each frame) */
void ae_setup_name_set(const char *name);
/* PLAYER MODEL's values: the display names of the biped packs this PC has, by slot (1 to 4; NULL for none there); the
row is listed only while this PC has a pack, or the gametype already names one */
void ae_setup_player_model_set(char const *const *names);
/* (Firefight's STARTING SKULLS and ITEM SET: each one value, the text the glue gives it: "NONE", "3 ON", a set's name) */
void ae_setup_firefight_summary_set(int option, const char *text);
/* "" out of range */
const char *ae_setup_value_text(int option, int value_index);
const char *ae_setup_help(int option, int value_index);
/* the label as shown (in a free-for-all game red's vehicle set is the only one: VEHICLE SET) */
const char *ae_setup_label(struct ae_setup_access const *access, int option);
/* the group's name; the mode's is the engine's (SLAYER, CAPTURE THE FLAG, ...) */
const char *ae_setup_group_name(struct ae_setup_access const *access, int group);

/* whether the gametype has the option at all (its engine), and whether the screen shows it now */
int ae_setup_applies(struct ae_setup_access const *access, int option);
int ae_setup_visible(struct ae_setup_access const *access, int option);
int ae_setup_team(struct ae_setup_access const *access);

/* the screen's list: the visible rows in order, each group's under its header (an entry < 0 is a header:
-1 - group); a group with no visible row has no header. Returns the entries written (at most maximum) */
short ae_setup_entries(struct ae_setup_access const *access, short *entries, short maximum);
/* the rows' order in their groups (the options once each, for the unit test) */
int ae_setup_display_order_count(void);
int ae_setup_display_order_at(int index);
/* the same under a filter chip (AE_SF_*): only its rows; NHE's group shows under NHE even off an NHE map */
short ae_setup_entries_filtered(struct ae_setup_access const *access, int filter, short *entries, short maximum);
/* a filter chip's count: the rows it lists (ALL: every row shown now, NHE's only on an NHE map) */
short ae_setup_filter_count(struct ae_setup_access const *access, int filter);
/* the chip's name (ALL, CHANGED, CLASSIC, COMMUNITY, AE, NHE) and its help line */
const char *ae_setup_filter_name(int filter);
/* (0.9.3) a chip LB / RB / a click may go to: ALL and CHANGED always (CHANGED with nothing changed shows its card), the
others only with rows */
int ae_setup_filter_selectable(struct ae_setup_access const *access, int filter);
/* (0.9.3) the rows the CHANGED chip lists (their count is returned) as words for the RESET EVERY OPTION question: the
first three labels, "A, B and C", then "A, B, C and N more"; written into text */
short ae_setup_changed_names(struct ae_setup_access const *access, char *text, int size);
const char *ae_setup_filter_help(int filter);
/* a row's source badge: "" for a CLASSIC row, else AE, COMMUNITY or NHE */
const char *ae_setup_source_badge(struct ae_setup_row const *row);
static inline int ae_setup_entry_is_header(short entry) { return entry < 0; }
static inline int ae_setup_entry_group(short entry) { return -1 - entry; }

/* the WEAPON PACKS screen's list: PACKS' header, the WEAPON PACKS switch (AE_SO_PACKS_ALL) and PACK WEAPONS ON MAP, START WEAPONS' header,
PRIMARY and SECONDARY (the rows the gametype has). Returns the entries written (at most maximum) */
short ae_setup_packs_entries(struct ae_setup_access const *access, short *entries, short maximum);
/* a section's header ("PACKS", "START WEAPONS"; a group's name below AE_SETUP_SECTION_PACKS; "" past them) */
const char *ae_setup_section_name(struct ae_setup_access const *access, int section);

/* the packs (slot 1-14, ae_weapon_slots.h's order): on in the gametype */
int ae_setup_pack_on(struct ae_setup_access const *access, int slot);
/* PRIMARY / SECONDARY's number of values (the game's weapons and one per registry id up to the largest) */
short ae_setup_weapon_value_count(void);
/* whether a start weapon (a registry id) is offered: the registry row is active, the weapon packs are on and the cache
carries it (access->weapon_carried) */
int ae_setup_weapon_offered(struct ae_setup_access const *access, unsigned int weapon_id);
/* WEAPON PACKS' value: the packs on by name ("SMG, CARBINE"), "N ON" past 14 characters, "NONE" */
void ae_setup_packs_summary(struct ae_setup_access const *access, char *text, int size);
/* a pack row's help on the WEAPON PACKS screen (its fact, then what on / off / not installed means),
NULL for another row */
const char *ae_setup_pack_help(struct ae_setup_access const *access, int option, int installed, char *text, int size);

/* the values a row offers now: PRIMARY / SECONDARY offer the stock weapons and, with the weapon packs on, every active
registry weapon the cache carries, and always the value it has (a saved gametype's weapon is never reset silently);
other rows every value */
int ae_setup_value_offered(struct ae_setup_access const *access, int option, int value_index);
/* the next offered value from current (direction -1 / 1), round past the ends; current when it is the only one */
/* (repeat: a held direction's repeat step: round past the ends on a fresh press, stop at the end on a repeat) */
short ae_setup_value_step(struct ae_setup_access const *access, int option, short current, short direction, int repeat);
/* the same through a screen's own rule for what is offered (CREATE GAME's MORE) */
short ae_setup_value_step_filtered(struct ae_setup_access const *access, int option, short current, short direction,
	int repeat, int (*offered)(struct ae_setup_access const *access, int option, int value));
/* the offered values' indexes in order (at most maximum); returns their count */
short ae_setup_offered_values(struct ae_setup_access const *access, int option, short *indexes, short maximum);

/* the rail: per group, its header's entry (-1 none shown), its visible rows and its changed rows (shown or not) */
struct ae_setup_group_info { short header, rows, changed; };
void ae_setup_groups(struct ae_setup_access const *access, short const *entries, short count,
	struct ae_setup_group_info *groups);
/* the group an entry is in (a header's own), -1 for none */
short ae_setup_group_at(short const *entries, short count, short index);
/* LB / RB: the first row of the next (direction > 0) or previous shown group from the one index is in, wrapping;
index when there is only one group */
short ae_setup_group_step(short const *entries, short count, short index, short direction);
/* the first row of a group (the rail's click), -1 when it shows none */
short ae_setup_group_first_row(short const *entries, short count, int group);
/* a row next to index past headers (direction -1 / 1), or index at the list's end */
short ae_setup_row_step(short const *entries, short count, short index, short direction);
/* N CHANGED: the options the gametype has (shown now or not) that differ from where the edit started */
short ae_setup_changes(struct ae_setup_access const *access);

#endif
