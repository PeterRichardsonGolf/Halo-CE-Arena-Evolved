/* bots.h: computer players for the multiplayer games hosted here, local, system link and internet (port/linux/game/bots.c)

A bot is a player of a local (split screen) or system link game whose
controls come from code on the host instead of a controller (the clients
drive it with the input the host relays them, as they drive its players): it is in the lobby, the scores and the game's
rules as any player is, spawns, respawns and scores. Each bot is the one
player of a machine of its own at the top of the machine indices
(BOTS_MACHINE: 127 down), which no real machine holds: the host gives the
machines that join the lowest free slots, none a bot is of
(network_game_server_add_new_client). The bots have no view and no controller: nothing is
drawn for them. */
#ifndef HALO_BOTS_H
#define HALO_BOTS_H

struct player_action;
struct network_player;

/* the most bots in one game: the Xbox's 15 (with one player, its 16) where the session has 16 machines; a desktop
build's 128 machines take 120 (owner 2026-10-26: OFFLINE games with as many bots as LAN's, and a soak of the most) */
#if HALO_PORT_MAXIMUM_NETWORK_MACHINES >= 128
#define BOTS_MAXIMUM 120
#else
#define BOTS_MAXIMUM 15
#endif
/* the first bot's machine index (the last machine indices of the session) */
#define BOTS_FIRST_MACHINE (HALO_PORT_MAXIMUM_NETWORK_MACHINES - BOTS_MAXIMUM)
#define BOTS_BRAINS 127 /* AE hook */
/* a bot's machine index, and the bot of one (his names for AE's layout: the bots take the machine indices from
BOTS_FIRST_MACHINE up, a bot's index the offset from it) */
#define BOTS_MACHINE(bot_index) (BOTS_FIRST_MACHINE + (bot_index))
#define BOTS_INDEX(machine_index) ((machine_index) - BOTS_FIRST_MACHINE)

enum
{
	/* bots.teams: in a team game, the bots on both teams (evening them
	with the players), or all on the team the players are not on */
	_bots_teams_even = 0,
	_bots_teams_against,
};

/* the settings (bots.enabled and bots.count, bots.skill, bots.teams) */
long bots_wanted_count(void);
/* the count wanted in place of bots.count's (the benchmark's games: benchmark.c), or bots.count's again (-1) */
void bots_set_count_override(long count);
short bots_skill(void);
/* a skill's level by its name (recruit up to demon; the normal level for any other) */
short bots_skill_named(char const *name);
short bots_teams(void);
int bots_replace_on_join(void);
short bots_difficulty_from_string(char const *skill);
float bots_difficulty_multiplier_penalty(short difficulty);
float bots_score_multiplier_penalty(void);

/* a machine is a bot's: one of the bots' indices that no machine that joined
holds (the host's alone knows: network_game_server_port_machine_joined) */
int bots_machine_is_bot(long machine_index);
/* (network_server_manager.c's) whether a machine that joined holds the index */
unsigned char network_game_server_port_machine_joined(long machine_index);
/* whether this machine hosts a game bots may play in: any multiplayer game it hosts (local, system link,
internet public or private) */
int bots_game_allowed(void);
/* bots.keep_min, in a game other machines join: players who join take bots' places, bots theirs when they leave */
int bots_keep_player_count(void);
/* the network player for bot number `bot_index` (0 up): its machine,
controller, name and no team or colour yet */
void bots_network_player(long bot_index, struct network_player *player);
/* whether the game hosted here appears in the server browser; and a bot's name, "BOT-" before it in such a game
(eleven characters at most) */
int bots_server_listed(void);
void bots_name(long bot_index, int listed, wchar_t *name, long count);

/* the game tick (players_update_before_game): every bot's controls this
tick, into the actions of the players by their index; nothing outside a
local game */
void bots_update_actions(struct player_action *actions);

/* a campaign AI squad member's controls this tick (ae_companion.c; ae_bots_squad.inc): its slot (the bot machine's number), its
player's datum index and the action it fills */
void bots_squad_drive(long slot, long player_index, struct player_action *action);

/* the walks over the level's walkable surfaces to one point, for the squad hints (ae_bots_travel.inc): made whole, so asked for
seldom. A drop down a ledge, a step up and a narrow gap count as walked. ae_bots_walk_map makes one (outward: the walks from the point,
else those to it; FALSE: no walkable ground there); ae_bots_walk_length is the walk between it and a point (negative: none; its
ground, whether it has a floor), ae_bots_walk_points the places it goes through */
#define AE_BOTS_WALK_MAPS 2
int ae_bots_walk_map(int map, real_point3d const *point, int outward);
real ae_bots_walk_length(int map, real_point3d const *from, real_point3d *ground, int *floor);
int ae_bots_walk_points(int map, real_point3d const *from, real_point3d *points, int most);
/* the squad brain's counts, one line of text */
void bots_squad_report_lines(float closest_pair);
/* the campaign squad's warp, last: whether a member's walk failed lately (its ticks since progress), a warp counted by reason
(AE_COMPANION_WARP_*, then 5 catch-up, 6 a co-op rescue) */
boolean bots_squad_member_stalled(long slot, long now, long *ticks);
boolean bots_squad_member_order_refuses_warp(long slot, long now, char const *warp);
void bots_squad_count_warp(int reason);
/* a member's controls' cost, milliseconds, in a game tick: the squad's busiest tick is its cost line's ms */
void bots_squad_note_cost(double milliseconds, long tick);
void bots_squad_cost_reset(void);
/* a squad member's brain starts again (its fight, path and goal forgotten), as for a new body */
void bots_squad_reset(long slot);
/* the squad brain's view for the companions' last resorts: the player under a roof (TRACK FOLLOW's test), a member cut off from
the player by a barrier, a member fighting */
int bots_squad_indoors(void);
int bots_squad_member_cut_off(long slot);
/* 1 while the member is on the player's leash (no point order, no vehicle it was sent to): only then is it brought to them */
int bots_squad_member_on_leash(long slot);
int bots_squad_member_fighting(long slot);
/* the squad hints' (ae_hint.c): a member's unit when it lives, on foot (NONE); the slot of the nearest such member to a point;
the standing order's serial, *standing when one holds the squad away from the player */
long bots_squad_hint_unit(long slot);
long bots_squad_hint_nearest(union real_point3d const *at);
long bots_squad_hint_order(int *standing);

/* a map's start and end (players.c) */
void bots_initialize_for_new_map(void);
void bots_dispose_from_old_map(void);

#endif
