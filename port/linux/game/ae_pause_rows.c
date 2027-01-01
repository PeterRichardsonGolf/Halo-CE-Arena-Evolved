/*
AE_PAUSE_ROWS.C

The AE pause menu's rows (ae_pause_rows.h). The help lines are the approved mockups' (mockups-040/pause/work/pause.py),
said the way each row's engine call works (team_change.c's CHANGE TEAMS, menu_functions.c's END GAME).
*/

#include <stddef.h>
#include <stdio.h>

#include "ae_pause_rows.h"

static int team_game(struct ae_pause_facts const *facts)
{
	return facts->game == AE_PAUSE_MULTIPLAYER && facts->teams;
}

short ae_pause_rows(struct ae_pause_facts const *facts, short *rows, short maximum)
{
	short list[AE_PAUSE_ROWS_MAXIMUM], count = 0, index;

	list[count++] = AE_PAUSE_RESUME;
	/* (rc9: in Forge the map is saved from here, right after RESUME) */
	if (facts->forge)
		list[count++] = AE_PAUSE_SAVE_MAP;
	list[count++] = AE_PAUSE_SETTINGS;
	switch (facts->game)
	{
	case AE_PAUSE_MULTIPLAYER:
		if (team_game(facts) && !facts->social)
			list[count++] = AE_PAUSE_TEAMS;
		list[count++] = AE_PAUSE_SCOREBOARD;
		if (facts->add_player && !facts->social)
			list[count++] = AE_PAUSE_ADD_PLAYER;
		if (facts->remove_player && !facts->social)
			list[count++] = AE_PAUSE_REMOVE_PLAYER;
		/* (0.9.3 a social game: nothing of the host's, the game is the player's own offline) */
		if (facts->social)
			break;
		if (facts->invite && !facts->host)
			list[count++] = AE_PAUSE_INVITE;
		/* (0.7.7, the approved E-2: a server's moderator, admin or owner) */
		if (!facts->host && facts->server_role > 0)
		{
			list[count++] = AE_PAUSE_PEOPLE_HEADER;
			list[count++] = AE_PAUSE_PLAYERS;
			list[count++] = AE_PAUSE_SERVER_HEADER;
			list[count++] = AE_PAUSE_SERVER;
		}
		if (facts->host)
		{
			/* (0.7.4, the owner: the host's rows in groups; QUIT last and apart) GAME (HOST): the next game's options and
			map; PEOPLE; THIS GAME: the one running */
			if (facts->lobby)
			{
				list[count++] = AE_PAUSE_HOST_HEADER;
				list[count++] = AE_PAUSE_OPTIONS;
				list[count++] = AE_PAUSE_MAP;
			}
			list[count++] = AE_PAUSE_PEOPLE_HEADER;
			if (facts->invite)
				list[count++] = AE_PAUSE_INVITE;
			if (facts->moves)
				list[count++] = AE_PAUSE_PLAYERS;
			list[count++] = AE_PAUSE_BOTS;
			list[count++] = AE_PAUSE_GAME_HEADER;
			/* (0.7.0, the owner: the map and the options picked here want a restart to be any use) */
			if (facts->lobby)
				list[count++] = AE_PAUSE_RESTART_GAME;
			if (facts->rounds)
				list[count++] = AE_PAUSE_RESTART_ROUND;
			list[count++] = AE_PAUSE_END;
		}
		break;
	case AE_PAUSE_CAMPAIGN:
		list[count++] = AE_PAUSE_REVERT;
		break;
	case AE_PAUSE_COOP:
		if (facts->coop_revert)
			list[count++] = AE_PAUSE_REVERT;
		list[count++] = AE_PAUSE_FRIENDLY_FIRE;
		break;
	default:
		break;
	}
	list[count++] = AE_PAUSE_QUIT;
	for (index = 0; index < count && index < maximum; index++)
		rows[index] = list[index];
	return index;
}

const char *ae_pause_row_label(int row, struct ae_pause_facts const *facts)
{
	switch (row)
	{
	case AE_PAUSE_RESUME: return "RESUME";
	case AE_PAUSE_SAVE_MAP: return "SAVE MAP";
	case AE_PAUSE_SETTINGS: return "SETTINGS";
	case AE_PAUSE_TEAMS: return "CHANGE TEAMS";
	case AE_PAUSE_SCOREBOARD: return "SCOREBOARD";
	case AE_PAUSE_HOST_HEADER: return "GAME (HOST)";
	case AE_PAUSE_PEOPLE_HEADER: return "PEOPLE";
	case AE_PAUSE_GAME_HEADER: return "THIS GAME";
	case AE_PAUSE_OPTIONS: return "GAME OPTIONS";
	case AE_PAUSE_MAP: return "CHANGE MAP";
	case AE_PAUSE_PLAYERS: return "PLAYERS";
	case AE_PAUSE_INVITE: return "INVITE A FRIEND";
	case AE_PAUSE_ADD_PLAYER: return "ADD PLAYER";
	case AE_PAUSE_REMOVE_PLAYER: return "REMOVE PLAYER";
	case AE_PAUSE_SERVER_HEADER: return "SERVER";
	case AE_PAUSE_SERVER: return "RUN THE SERVER";
	case AE_PAUSE_BOTS: return "BOTS";
	case AE_PAUSE_END: return "END GAME";
	case AE_PAUSE_RESTART_GAME: return "RESTART GAME";
	case AE_PAUSE_RESTART_ROUND: return "RESTART ROUND";
	case AE_PAUSE_FRIENDLY_FIRE: return "FRIENDLY FIRE";
	case AE_PAUSE_REVERT: return "REVERT TO SAVED";
	case AE_PAUSE_QUIT: return facts && facts->game == AE_PAUSE_CAMPAIGN && !facts->unsaved ? "SAVE AND QUIT" : "QUIT";
	}
	return "";
}

const char *ae_pause_row_help(int row, struct ae_pause_facts const *facts)
{
	switch (row)
	{
	case AE_PAUSE_RESUME: return "";
	case AE_PAUSE_SAVE_MAP:
		if (facts && facts->forge_saved && facts->forge_name[0] && facts->forge_time[0])
		{
			static char saved[192];

			snprintf(saved, sizeof(saved), "Saves %s over its last save (%s). Save a copy under another name from Forge's own menu.",
				facts->forge_name, facts->forge_time);
			return saved;
		}
		if (facts && facts->forge_saved)
			return "Saves this map over its last save. Save a copy under another name from Forge's own menu.";
		return "Name your map, then it saves. After that, this row and QUICK SAVE MAP save it at once.";
	case AE_PAUSE_SETTINGS: return "Your controls, view, HUD and audio. Changes apply live.";
	case AE_PAUSE_TEAMS: return "Switch to the other team: you respawn on it (round games: at your next death).";
	case AE_PAUSE_SCOREBOARD: return "The full scoreboard: kills, deaths, assists, objective.";
	case AE_PAUSE_OPTIONS: return "The host changes the gametype's rules; they apply next game.";
	case AE_PAUSE_MAP: return "Pick the next map: this game ends, and the lobby comes back on it.";
	case AE_PAUSE_BOTS: return "How many bots play and how well: at once, in this game too.";
	case AE_PAUSE_ADD_PLAYER:
		if (facts && facts->add_player == 2 && facts->add_reason[0])
			return facts->add_reason;
		return "Another controller on this PC joins the game in progress, with a view of its own.";
	case AE_PAUSE_REMOVE_PLAYER: return "Take this player out of the game. The others on this PC stay.";
	case AE_PAUSE_INVITE: return "Copy this game's invite link for a friend: they join the game in progress.";
	case AE_PAUSE_PLAYERS:
		if (facts && !facts->host && facts->server_role > 0)
			return facts->server_role >= 2 ? "Move, mute, kick or ban a player on this server: {A} on a player opens their card." :
				"Move, mute or kick a player on this server: {A} on a player opens their card.";
		return "Move a player to the other team, or kick or ban one: {A} on a player opens their card.";
	case AE_PAUSE_SERVER: return "The server's games: what plays next, end this one, a line for everyone. Only its "
		"moderators, admins and owner see this row.";
	case AE_PAUSE_END: return "End this game for everyone and go to the post-game screen.";
	case AE_PAUSE_RESTART_GAME: return "Start this game again now, for everyone, with the options and map picked here.";
	case AE_PAUSE_RESTART_ROUND: return "Play this round again, for everyone: no one scores it.";
	case AE_PAUSE_FRIENDLY_FIRE: return facts && facts->squad ? "Whether your shots hurt your squad." :
		"Whether your shots hurt the other players, on this PC, from now on.";
	case AE_PAUSE_REVERT: return "Back to the last checkpoint.";
	case AE_PAUSE_QUIT:
		if (facts && facts->forge)
			return "Leave Forge. Anything placed since your last save is lost.";
		if (facts && facts->social && facts->social_quit_help[0])
			return facts->social_quit_help;
		if (facts && facts->game == AE_PAUSE_CAMPAIGN && facts->unsaved)
			return "Go back to the main menu. This map keeps no saved game.";
		if (facts && facts->game == AE_PAUSE_CAMPAIGN)
			return "Save at the last checkpoint and go back to the main menu.";
		if (facts && facts->game == AE_PAUSE_COOP && facts->squad)
			return "Leave the level and go back to the main menu.";
		if (facts && facts->game == AE_PAUSE_COOP)
			return "Leave the co-op game: every player on this PC leaves.";
		return facts && facts->local_players > 1 ? "Leave this game. In split screen: this player only." :
			"Leave this game.";
	}
	return "";
}

int ae_pause_row_look(int row)
{
	switch (row)
	{
	case AE_PAUSE_HOST_HEADER: case AE_PAUSE_PEOPLE_HEADER: case AE_PAUSE_GAME_HEADER: case AE_PAUSE_SERVER_HEADER:
		return AE_PAUSE_LOOK_HEADER;
	case AE_PAUSE_SETTINGS: case AE_PAUSE_TEAMS: case AE_PAUSE_SCOREBOARD: case AE_PAUSE_OPTIONS: case AE_PAUSE_MAP:
	case AE_PAUSE_BOTS: case AE_PAUSE_PLAYERS: case AE_PAUSE_SERVER:
		return AE_PAUSE_LOOK_SUB;
	case AE_PAUSE_FRIENDLY_FIRE: return AE_PAUSE_LOOK_VALUE;
	}
	return AE_PAUSE_LOOK_ACTION;
}

int ae_pause_row_confirm(int row, struct ae_pause_facts const *facts, const char **title, const char **body,
	const char **yes)
{
	switch (row)
	{
	case AE_PAUSE_REMOVE_PLAYER:
		*title = "Remove this player?";
		*body = "This player leaves the game now, and their view goes. The others on this PC play on.";
		*yes = "REMOVE";
		return 1;
	case AE_PAUSE_TEAMS:
		*title = "Change teams?";
		*body = "You die now, not counted, and respawn on the other team (round games: at your next death). The "
			"host's rule may keep the teams as they are.";
		*yes = "CHANGE TEAMS";
		return 1;
	case AE_PAUSE_END:
		*title = "End the game?";
		*body = "The game ends for everyone now, as its time limit would. The post-game screen comes next.";
		*yes = "END GAME";
		return 1;
	case AE_PAUSE_MAP:
		*title = "End the game?";
		*body = "This game ends for everyone now. The lobby comes back on the map you picked.";
		*yes = "END GAME";
		return 1;
	case AE_PAUSE_RESTART_GAME:
		*title = "Restart the game?";
		*body = "This game ends for everyone now and starts again at once, with the options and the map picked "
			"here. The scores start from zero.";
		*yes = "RESTART";
		return 1;
	case AE_PAUSE_RESTART_ROUND:
		*title = "Restart the round?";
		*body = "Everyone goes back to their spawn and this round starts again. No one scores it.";
		*yes = "RESTART ROUND";
		return 1;
	case AE_PAUSE_REVERT:
		*title = "Revert to saved?";
		*body = "You go back to the last checkpoint. What you did since it is lost.";
		*yes = "REVERT";
		return 1;
	case AE_PAUSE_QUIT:
		if (facts && facts->forge)
		{
			static char lost[120];

			if (facts->forge_saved && facts->forge_time[0])
			{
				snprintf(lost, sizeof(lost), "Anything placed since your last save (%s) is lost.", facts->forge_time);
				*body = lost;
			}
			else
				*body = facts->forge_saved ? "Anything placed since your last save is lost." :
					"Your map is not saved: everything placed is lost.";
			*title = "Leave Forge?";
			*yes = "LEAVE";
		}
		else if (facts && facts->game == AE_PAUSE_CAMPAIGN && facts->unsaved)
		{
			*title = "Quit?";
			*body = "This map keeps no saved game: it starts over next time. The main menu comes back.";
			*yes = "QUIT";
		}
		else if (facts && facts->game == AE_PAUSE_CAMPAIGN)
		{
			*title = "Save and quit?";
			*body = "Your game is saved at the last checkpoint, and the main menu comes back.";
			*yes = "SAVE AND QUIT";
		}
		else if (facts && facts->game == AE_PAUSE_ALONE)
		{
			*title = "Quit?";
			*body = "This map played alone is not saved. The main menu comes back.";
			*yes = "QUIT";
		}
		else if (facts && facts->game == AE_PAUSE_COOP && facts->squad)
		{
			*title = "Quit?";
			*body = "You leave the level. The main menu comes back.";
			*yes = "QUIT";
		}
		else if (facts && facts->game == AE_PAUSE_COOP)
		{
			*title = "Leave the game?";
			*body = "Every player on this PC leaves the co-op game.";
			*yes = "LEAVE";
		}
		else
		{
			*title = "Leave the game?";
			*body = facts && facts->local_players > 1 ? "This player leaves the game; the others on this PC stay." :
				"You leave this game.";
			*yes = "LEAVE";
		}
		return 1;
	}
	return 0;
}

short ae_pause_row_pinned(short const *rows, short count)
{
	short at;

	if (count < 2 || rows[count - 1] != AE_PAUSE_QUIT)
		return 0;
	for (at = 0; at < count - 1; at++)
	{
		if (ae_pause_row_look(rows[at]) == AE_PAUSE_LOOK_HEADER)
			return 1;
	}
	return 0;
}

short ae_pause_row_skip(short const *rows, short count, short focus, short direction)
{
	short step = direction < 0 ? -1 : 1, at;

	if (focus < 0 || focus >= count || ae_pause_row_look(rows[focus]) != AE_PAUSE_LOOK_HEADER)
		return focus;
	for (at = (short)(focus + step); at >= 0 && at < count; at = (short)(at + step))
	{
		if (ae_pause_row_look(rows[at]) != AE_PAUSE_LOOK_HEADER)
			return at;
	}
	for (at = (short)(focus - step); at >= 0 && at < count; at = (short)(at - step))
	{
		if (ae_pause_row_look(rows[at]) != AE_PAUSE_LOOK_HEADER)
			return at;
	}
	return focus;
}
