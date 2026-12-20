/*
AE_PAUSE_ROWS.H

The AE pause menu's rows (0.4.0; ae_pause_rows.c, the screen ae_screen_pause.c; the approved design): which rows a player's pause has for the game it is in, each row's label,
help line, look and confirm. Pure: no engine includes (unit test port/linux/tests/ae_pause_rows_test.c).

A multiplayer game: RESUME, SETTINGS, CHANGE TEAMS (a team game's), SCOREBOARD, ADD PLAYER and REMOVE PLAYER (split screen in
progress, when a free pad or a second player is on this PC), then the host's rows in three groups
(0.7.4): "GAME (HOST)": GAME OPTIONS and CHANGE MAP (an AE lobby's game: the next game's); "PEOPLE": PLAYERS (a team
game's: the host puts anyone on the other team) and BOTS; "THIS GAME": RESTART GAME (an AE lobby's game: again at once
with those), RESTART ROUND (a round game's) and END GAME; then QUIT, apart: pinned under the list when the list has
headers (ae_pause_row_pinned). A campaign:
RESUME, SETTINGS, REVERT TO SAVED, SAVE AND QUIT; network co-op: RESUME, SETTINGS, FRIENDLY FIRE, QUIT (the classic
pause's own rows: co-op has no revert). A multiplayer map played alone: RESUME, SETTINGS, QUIT.
*/

#ifndef __AE_PAUSE_ROWS_H
#define __AE_PAUSE_ROWS_H

enum
{
	AE_PAUSE_RESUME, AE_PAUSE_SETTINGS, AE_PAUSE_TEAMS, AE_PAUSE_SCOREBOARD, AE_PAUSE_HOST_HEADER, AE_PAUSE_OPTIONS,
	AE_PAUSE_MAP, AE_PAUSE_BOTS, AE_PAUSE_END, AE_PAUSE_FRIENDLY_FIRE, AE_PAUSE_REVERT, AE_PAUSE_QUIT,
	AE_PAUSE_RESTART_GAME, AE_PAUSE_RESTART_ROUND, AE_PAUSE_PLAYERS, AE_PAUSE_PEOPLE_HEADER, AE_PAUSE_GAME_HEADER,
	AE_PAUSE_INVITE,
	/* (0.7.7) a dedicated server's player with a role: its group header and RUN THE SERVER */
	AE_PAUSE_SERVER_HEADER, AE_PAUSE_SERVER,
	/* (1.0) split screen in a game in progress: another controller of this PC joins; this player leaves, the others stay */
	AE_PAUSE_ADD_PLAYER, AE_PAUSE_REMOVE_PLAYER,
	/* (rc9) a Forge session: SAVE MAP, after RESUME */
	AE_PAUSE_SAVE_MAP,
	AE_PAUSE_ROW_KINDS,
	AE_PAUSE_ROWS_MAXIMUM = 20
};
/* the game the pause is over */
enum { AE_PAUSE_MULTIPLAYER, AE_PAUSE_CAMPAIGN, AE_PAUSE_COOP, AE_PAUSE_ALONE };
/* a row's look: a group header (not focusable), an action (A does it), a sub-screen (a chevron, its value muted), a
value stepped in place (left / right; A steps it too) */
enum { AE_PAUSE_LOOK_HEADER, AE_PAUSE_LOOK_ACTION, AE_PAUSE_LOOK_SUB, AE_PAUSE_LOOK_VALUE };

struct ae_pause_facts
{
	int game;              /* AE_PAUSE_MULTIPLAYER .. */
	int host;              /* this PC hosts the game */
	int teams;             /* a team game */
	int lobby;             /* the host's game came from AE's CREATE GAME: its GAME OPTIONS and CHANGE MAP (the next
	                          game's) are there to change */
	int local_players;     /* the players on this PC (QUIT's help) */
	int moves;             /* (0.7.4) the host's PLAYERS page: put players on the other team (a team game, whatever CHANGE
	                          TEAMS' own setting says); (0.7.6) kick and ban, in any game */
	int team_game;         /* (0.7.6) the game has teams */
	int rounds;            /* a game played in rounds (SEARCH AND DESTROY, Bomb's): RESTART ROUND (0.7.0) */
	int invite;            /* (0.7.6) the game has an invite link to copy (a host's, or the one a joiner joined through):
	                          INVITE A FRIEND, under PEOPLE for the host, after SCOREBOARD for a joiner */
	int social;            /* (0.9.3) a social career game (ae_glue_social_game.h): no CHANGE TEAMS and none of the host's rows; QUIT
	                          asks what it costs (a skill step) */
	char social_quit_help[96]; /* its QUIT row's help ("Leave the game: your Team Slayer skill moves back one win.") */
	int unsaved;           /* a campaign game whose QUIT saves nothing (a level that keeps no saved game file,
	                          ae_saved_game_file.h): QUIT, not SAVE AND QUIT */
	int add_player;        /* (1.0) ADD PLAYER: 0 no row (no free controller of this PC has a pad), 1 a row, 2 a row that says
	                          why it is not available (add_reason) */
	char add_reason[64];   /* the host's or the game's reason, as ae_split_join_rules.h says it */
	int squad;             /* a campaign level hosted for the AI squad alone (ae_companion_squad_only): co-op to the game */
	int coop_revert;       /* a network co-op game's host with a checkpoint of the players now in the game: REVERT TO SAVED
	                          (everyone goes back with the host) */
	int remove_player;     /* (1.0) REMOVE PLAYER: more than one player plays on this PC */
	int forge;             /* (rc9) a Forge session (Content Evolved's Forge, played alone or hosted): SAVE MAP after RESUME, and QUIT asks
	                          what leaving costs */
	int forge_saved;       /* ... its map has been saved in this session */
	char forge_name[64];   /* ... the saved map's name (upper case), when it has been */
	char forge_time[16];   /* ... and the time of its last save ("21:14"), when known */
	int server_role;       /* (0.7.7) a joiner of a dedicated server: the role the server says they have there (1
	                          moderator, 2 admin, 3 owner; 0 none): PEOPLE (their PLAYERS page: the player card's server
	                          rows) and SERVER (RUN THE SERVER: its page); others see nothing new */
};

/* the rows in order (headers among them); their count */
short ae_pause_rows(struct ae_pause_facts const *facts, short *rows, short maximum);
const char *ae_pause_row_label(int row, struct ae_pause_facts const *facts);
const char *ae_pause_row_help(int row, struct ae_pause_facts const *facts);
int ae_pause_row_look(int row);
/* whether A asks first (CHANGE TEAMS, END GAME, the RESTARTs, QUIT, REVERT TO SAVED; CHANGE MAP asks once its map is picked), and the dialog's
title, body and its yes (the second choice; CANCEL first, the safe one) */
int ae_pause_row_confirm(int row, struct ae_pause_facts const *facts, const char **title, const char **body,
	const char **yes);
/* whether the last row (QUIT) is pinned under the list, apart from its rows (a list with headers: the host's) */
short ae_pause_row_pinned(short const *rows, short count);
/* a focus that landed on a header moved past it the way it was going (up -1, down 1), else back (the list's ends
do not wrap): the index to focus */
short ae_pause_row_skip(short const *rows, short count, short focus, short direction);

#endif
