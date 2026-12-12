/*
AE_CAMPAIGN_GLUE.H

What this build runs beside Content Evolved's campaign: the tick of the companions, the script notice and DEV MODE's waiting
commands (a campaign level has no game engine to tick them), the note that a saved game was taken, and DEV MODE's verbs for
his score (campaign_score.h). The score itself, the medals, the end card and the records are his: nothing here counts a point.
*/

#ifndef __AE_CAMPAIGN_GLUE_H
#define __AE_CAMPAIGN_GLUE_H

/* once a game tick, from game.c */
void ae_campaign_tick(void);
/* the engine took a saved game (game_state.c) */
void ae_saved_game_taken_note(void);

/* DEV MODE's campaign_score verb: status | on | off | reset | add <points>. text is the answer; 1 when it was done */
int ae_pve_score_dev(char const *verb, char const *amount, char *text, long size);
/* DEV MODE's firefight objective reward [<points>]: points as a Firefight objective gives them, to the local player */
int ae_pve_objective_reward_dev(char const *amount, char *text, long size);

#endif /* __AE_CAMPAIGN_GLUE_H */
