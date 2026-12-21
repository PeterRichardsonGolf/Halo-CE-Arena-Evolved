/*
AE_FIREFIGHT_GLUE.H

What Firefight (firefight*.c, from Content Evolved) leaves to this build: the host's
rules over the network extension's packet and the bots' score (ae_firefight_glue.c).
The score, the medals and the stats are Content Evolved's own.
*/

#ifndef __AE_FIREFIGHT_GLUE_H
#define __AE_FIREFIGHT_GLUE_H

/* the host's Firefight rules over ae_net_extensions' packet: the host's current rules as values with their wire widths
(0 when maximum is too small), the widths alone, the rules a client received applied for its game (held to what the game
reads), cleared when that game or its session ends, and whether a received set is in use */
int ae_firefight_net_rules(unsigned long *values, unsigned char *widths, int maximum);
int ae_firefight_net_widths(unsigned char *widths, int maximum);
void ae_firefight_net_apply(unsigned long const *values, int count);
void ae_firefight_net_clear(void);
int ae_firefight_net_active(void);
/* the bots take nothing off a Firefight score here */
float bots_score_multiplier_penalty(void);

#endif
