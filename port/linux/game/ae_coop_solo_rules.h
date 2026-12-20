/*
AE_COOP_SOLO_RULES.H

Arena Evolved: a campaign played alone with the AI squad is hosted as the network co-op of one machine (ae_companion.h), but
it is a single-player game: no other human is in it. Pure (port/linux/tests/ae_coop_solo_rules_test.c).

- A player counts as a remote human when no local player holds it and its machine is not a bot's (the squad's machines).
  One that has joined and is still loading counts too: the vote and the garbage rules must not change under them.
- The session is "only local humans" when it is a network co-op game, at least one human plays on this machine and no
  remote human is in it. Then the game keeps single player's garbage collection and its cutscene skip.
*/
#ifndef AE_COOP_SOLO_RULES_H
#define AE_COOP_SOLO_RULES_H

/* the number of remote humans among count players (local[i] nonzero: a local player's; bot[i] nonzero: a bot machine's) */
int ae_coop_solo_remote_humans(int count, const int *local, const int *bot);

/* whether a co-op session of local_humans players on this machine and remote_humans others is single player in all but name */
int ae_coop_solo_session(int is_network_coop, int local_humans, int remote_humans);

#endif
