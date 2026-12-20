/*
AE_PVE_CAREER_DATA.H

What PVE CAREER shows (ae_screen_pve_career.h), read from Content Evolved's records through his public functions (ae_glue_pve_career.c),
or made up for DEV MODE. A player's profile only: a guest has none.
*/

#ifndef AE_PVE_CAREER_DATA_H
#define AE_PVE_CAREER_DATA_H

#include "halo_firefight.h"

enum
{
	AE_PVEC_MAPS = 10,
	AE_PVEC_ACH_MAX = 48,
	AE_PVEC_CHALLENGES_MAX = 16,
	/* the achievement groups, as his list is ordered (ids 0 .. 16, 17 .. 27, 28 ..) */
	AE_PVEC_GROUP_CAMPAIGN = 0,
	AE_PVEC_GROUP_FIREFIGHT,
	AE_PVEC_GROUP_SKULLS
};

struct ae_pvec_map
{
	char key[8], name[32];
	/* his Firefight record of the map (best set / round / wave of a Firefight game), and the campaign's (score, time, difficulty,
	   skulls, medals) */
	int has_firefight, has_campaign;
	struct firefight_map_record firefight;
	long camp_score, camp_seconds, camp_difficulty, camp_skulls, camp_medals;
};

struct ae_pvec_achievement
{
	char title[48], description[96];
	int points, earned, group;
};

struct ae_pvec_challenge
{
	char title[64], description[96];
	long progress, target, xp;
	int done, weekly;
};

struct ae_pve_career_data
{
	int sample, have_profile;
	short local;
	char name[48];
	struct firefight_emblem_info emblem;
	int have_emblem;
	long service_xp;
	struct ae_pvec_map maps[AE_PVEC_MAPS];
	long ff_games, ff_kills, ff_sets;
	struct ae_pvec_achievement ach[AE_PVEC_ACH_MAX];
	int ach_count, ach_earned, ach_points;
	struct ae_pvec_challenge chal[AE_PVEC_CHALLENGES_MAX];
	int chal_count;
};

/* reads the local player's records into data (the profile's); 0 when the player has no profile */
int ae_glue_pve_career_read(short local, struct ae_pve_career_data *data);
/* DEV MODE's made-up records */
void ae_glue_pve_career_sample(struct ae_pve_career_data *data);

#endif
