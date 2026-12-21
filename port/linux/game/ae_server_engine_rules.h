/*
AE_SERVER_ENGINE_RULES.H

The bit of server_rotation.h's engines that a game engine is, for the server's rule table: the five of Halo CE's
(CTF to Race, in the engine's order) and the Bomb engine's after them (SEARCH AND DESTROY, AE ASSAULT), which the
universal rules that name it (ae_pickups) apply to. 0 for another engine (Firefight), which takes no rule.
*/

#ifndef __AE_SERVER_ENGINE_RULES_H
#define __AE_SERVER_ENGINE_RULES_H

static inline long ae_server_engine_bit(long game_engine_index)
{
	if (game_engine_index >= game_engine_ctf && game_engine_index <= game_engine_race)
		return 1L << (game_engine_index - game_engine_ctf);
	return game_engine_index == game_engine_bomb ? (long)_server_engine_bomb : 0;
}

#endif
