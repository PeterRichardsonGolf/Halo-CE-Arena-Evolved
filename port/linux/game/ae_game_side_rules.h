/*
AE_GAME_SIDE_RULES.H

Which side a running game is on: PVE (a campaign level, split screen or network co-op, or a Firefight game) or MP (a game
played under any other multiplayer gametype). Pure rule, no engine calls: ae_game_side.c reads the engine and asks it.
*/

#ifndef __AE_GAME_SIDE_RULES_H
#define __AE_GAME_SIDE_RULES_H

enum ae_game_side
{
	AE_SIDE_NONE = 0,   /* no game: menus, lobby screens, loading; or a multiplayer map with no engine yet */
	AE_SIDE_PVE,        /* campaign, co-op, Firefight */
	AE_SIDE_MP          /* every other gametype */
};

/* variant of the game a network client has been told of, when no game engine runs on this machine yet */
#define AE_SIDE_VARIANT_UNKNOWN (-1)
#define AE_SIDE_VARIANT_OTHER 0
#define AE_SIDE_VARIANT_FIREFIGHT 1

/*
Rules, in this order:
1. not in a game -> NONE
2. the engine is Firefight -> PVE
3. an engine is running -> MP
4. the scenario is a solo (campaign) one -> PVE
5. a network client with no engine yet: its game's variant is Firefight -> PVE, another engine -> MP
6. otherwise NONE
*/
enum ae_game_side ae_game_side_rule(int in_game, int engine_running, int engine_firefight, int scenario_solo,
	int network_client, int network_variant_engine);

#endif /* __AE_GAME_SIDE_RULES_H */
