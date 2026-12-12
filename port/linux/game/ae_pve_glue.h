/*
AE_PVE_GLUE.H

What Content Evolved's campaign score, campaign medals, service rank and Firefight stats (campaign_score.c,
campaign_medals.c, service_rank.c, firefight_stats.c) ask of this build and that it has no copy of (ae_pve_glue.c):
the multiplayer score panel's numbers, the social service and the community server. None of those runs here.
None of these systems plays in a multiplayer game (ae_pve_rules.h), and nothing leaves the machine without the
community services' opt-in (ae_stats_upload_allowed).
*/

#ifndef __AE_PVE_GLUE_H
#define __AE_PVE_GLUE_H

/* whether this game's medals, score, rank and stats may be written: a campaign level or a Firefight game, never a
multiplayer game's */
int ae_pve_records_allowed(void);
/* whether this game pays his service XP: a campaign level, a Firefight game or a multiplayer game (his multiplayer match end: 1500 for a
finished match, 100 a kill, 50 an assist; firefight_stats.c). Records, medals and score stay ae_pve_records_allowed */
int ae_service_xp_allowed(void);
/* the medals' paths of his score (his medals are shown): PVE's, and a multiplayer game under HUD STYLE CLASSIC or HYBRID. The records
and stats stay ae_pve_records_allowed */
int ae_medals_allowed(void);
/* the medal popup of his score (campaign_medals_awarded): ae_medals_allowed, and under HUD STYLE CLASSIC / HYBRID in a multiplayer game
the log line `hud style: content evolved medal shown: <name>`, once per medal, so a list can measure that his medal drew */
int ae_medals_popup_allowed(short player_index, short medal);

/* whether the stats may leave this machine, or a socket listen for the stats' web page: the community services'
opt-in is given (network.community_services), and the game is a Firefight or campaign game, never a multiplayer
game's. The pre-release security review reads every use of it */
int ae_stats_upload_allowed(void);

/* whether the stats' loopback socket may listen: the community services' opt-in alone (no game is running when
it starts) */
int ae_stats_socket_allowed(void);

/* the stats' web request (the community server's client of Content Evolved's build): this build has none, so
nothing is ever sent; 0 for a request that failed */
int update_request(const char *method, const char *url, const char *headers, const char *body, char *response,
	int response_size, char *error, int error_size);

#endif /* __AE_PVE_GLUE_H */
