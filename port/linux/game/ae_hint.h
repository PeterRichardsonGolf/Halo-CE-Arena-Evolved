/*
AE_HINT.H

SQUAD HINTS: finds where a campaign level wants the player next (ae_hint_rules.h has the rules): the level's guide points, the nav
points on the HUD, a switch a script waits for, a place a script waits for the player at. Reads the level, changes nothing in it.
*/
#ifndef AE_HINT_H
#define AE_HINT_H

/* once a campaign tick: where the player has been, and DEV MODE's tour */
void ae_hint_tick(void);

/* DEV MODE `hint`: the goal and the candidates into the log, the goal in text; 0 with no goal */
int ae_hint_say(char *text, unsigned int size);
/* DEV MODE `hint tour`: a step every that many seconds, 0 stops it */
int ae_hint_tour(int seconds, char *text, unsigned int size);
/* DEV MODE `hint now`: a lead at once, without the two minutes stuck */
int ae_hint_now(char *text, unsigned int size);

/* THE LEAD (game.companions_hints): the squad's side (ae_bots_squad.inc). Whether a member leads the player; its goal, and
*stand when it waits or looks back; and how its walk goes (0: no way there, the lead ends) */
int ae_hint_leading(long slot);
int ae_hint_lead(long slot, float goal[3], int *stand);
void ae_hint_lead_walk(long slot, int going);
/* the member who leads this view's player now, for the FOLLOW marker, and since when; NONE: none does */
long ae_hint_leader(short local_player_index, long *since);

/* the saved point taken, and gone back to (game_state.c): the places visited since are not */
void ae_hint_checkpoint(void);
void ae_hint_reverted(void);

#endif
