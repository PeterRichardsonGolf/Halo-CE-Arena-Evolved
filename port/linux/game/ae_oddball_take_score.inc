/*
AE_ODDBALL_TAKE_SCORE.INC

JUGGERNAUT's BETRAYAL POINT LOSS (ae_juggernaut.c): a point off a player's and his team's score, never below none.
Included by source/game/game_engine_oddball.c after its globals, which it reads (ae_juggernaut_attach takes it as
oddball_add_score's opposite).
*/

static void ae_oddball_take_score(long player_index)
{
	struct player_datum *player = player_get(player_index);
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);

	if (oddball_globals.individual_score[slot] > 0)
		oddball_globals.individual_score[slot]--;
	if (oddball_globals.team_score[player->team_index] > 0)
		oddball_globals.team_score[player->team_index]--;
}
