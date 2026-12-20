/* PVE CAREER's data from Content Evolved's records (see ae_pve_career_data.h). Reads through his public functions; writes none. */

#include <stdio.h>
#include <string.h>

#include "cseries.h"
#include "interface/player_ui.h"
#include "ae_glue_social.h"
#include "ae_pve_career_data.h"
#include "ae_pve_career_rules.h"
#include "campaign_score.h"

static struct { char const *key, *name; } const levels[AE_PVEC_MAPS] =
{
	{ "a10", "PILLAR OF AUTUMN" }, { "a30", "HALO" }, { "a50", "TRUTH AND RECONCILIATION" }, { "b30", "THE SILENT CARTOGRAPHER" },
	{ "b40", "ASSAULT ON THE CONTROL ROOM" }, { "c10", "343 GUILTY SPARK" }, { "c20", "THE LIBRARY" }, { "c40", "TWO BETRAYALS" },
	{ "d20", "KEYES" }, { "d40", "THE MAW" },
};

static void narrow(wchar_t const *wide, char *out, int size)
{
	int at = 0;

	for (; wide && wide[at] && at < size - 1; at++)
		out[at] = wide[at] < 128 ? (char)wide[at] : '?';
	out[at] = 0;
}

static int group_of(int id)
{
	return id < _ach_ff_first_set ? AE_PVEC_GROUP_CAMPAIGN : id < _ach_skull_iron ? AE_PVEC_GROUP_FIREFIGHT : AE_PVEC_GROUP_SKULLS;
}

int ae_glue_pve_career_read(short local, struct ae_pve_career_data *data)
{
	struct firefight_career_stats career;
	struct firefight_mcc_rank_info rank;
	long profile = player_ui_get_active_player_profile_index(local);
	char name[48];
	int each;
	short count;

	memset(data, 0, sizeof(*data));
	data->local = local;
	if (profile == NONE)
		return 0;
	data->have_profile = 1;
	if (ae_social_profile_name(local, name, sizeof(name)))
		snprintf(data->name, sizeof(data->name), "%s", name);
	else
		snprintf(data->name, sizeof(data->name), "Player %d", (int)local + 1);
	firefight_stats_get_emblem(profile, &data->emblem);
	data->have_emblem = data->emblem.foreground >= 0;
	firefight_stats_get_mcc_rank(profile, &rank);
	data->service_xp = rank.total_xp;
	memset(&career, 0, sizeof(career));
	firefight_stats_get_career(profile, &career);
	data->ff_games = career.ff_matches;
	data->ff_kills = career.ff_kills;
	data->ff_sets = career.total_sets_completed;
	for (each = 0; each < AE_PVEC_MAPS; each++)
	{
		struct ae_pvec_map *map = &data->maps[each];
		struct campaign_score_record camp;
		char path[32];

		snprintf(map->key, sizeof(map->key), "%s", levels[each].key);
		snprintf(map->name, sizeof(map->name), "%s", levels[each].name);
		if (firefight_stats_get_map_record(map->key, profile, &map->firefight) &&
			ae_pvec_record_is_firefight(map->firefight.best_set, map->firefight.best_wave))
			map->has_firefight = 1;
		snprintf(path, sizeof(path), "levels\\%s\\%s", map->key, map->key);
		if (campaign_score_level_record(path, profile, &camp))
		{
			map->has_campaign = 1;
			map->camp_score = camp.score;
			map->camp_seconds = camp.seconds;
			map->camp_difficulty = camp.difficulty;
			map->camp_skulls = camp.skulls;
			map->camp_medals = camp.medals;
		}
	}
	(void)count;
	for (each = 0; each < HALO_ACHIEVEMENT_COUNT && each < AE_PVEC_ACH_MAX; each++)
	{
		struct ae_pvec_achievement *ach = &data->ach[data->ach_count];
		wchar_t const *title, *description;

		if (!firefight_stats_get_achievement_info((short)each, NULL, &title, &description))
			continue;
		narrow(title, ach->title, sizeof(ach->title));
		narrow(description, ach->description, sizeof(ach->description));
		ach->points = firefight_stats_get_achievement_points((short)each);
		ach->earned = firefight_stats_is_achievement_unlocked(profile, (short)each) ? 1 : 0;
		ach->group = group_of(each);
		if (ach->earned)
		{
			data->ach_earned++;
			data->ach_points += ach->points;
		}
		data->ach_count++;
	}
	for (each = 0; each < 2; each++)
	{
		short category;

		for (category = _ff_challenge_cat_campaign; category <= _ff_challenge_cat_firefight; category++)
		{
			struct firefight_challenge_view list[8];
			short got = firefight_stats_get_challenges(profile, category, (short)each, list, 8), at;

			for (at = 0; at < got && data->chal_count < AE_PVEC_CHALLENGES_MAX; at++)
			{
				struct ae_pvec_challenge *c = &data->chal[data->chal_count++];

				snprintf(c->title, sizeof(c->title), "%s", list[at].title);
				snprintf(c->description, sizeof(c->description), "%s", list[at].description);
				c->progress = list[at].progress;
				c->target = list[at].target;
				c->xp = list[at].xp_reward;
				c->done = list[at].completed ? 1 : 0;
				c->weekly = each;
			}
		}
	}
	return 1;
}

void ae_glue_pve_career_sample(struct ae_pve_career_data *data)
{
	static long const best[AE_PVEC_MAPS] = { 61050, 48300, 22410, 0, 35900, 0, 0, 9870, 0, 12880 };
	static int const ach_earned[3] = { 14, 4, 3 };
	int each, group, at = 0;
	struct firefight_emblem_info emblem = FIREFIGHT_EMBLEM_DEFAULT;

	memset(data, 0, sizeof(*data));
	data->sample = 1;
	data->have_profile = 1;
	snprintf(data->name, sizeof(data->name), "Spartan117");
	data->emblem = emblem;
	data->emblem.nameplate = 0;
	data->have_emblem = 1;
	data->service_xp = 90370;
	for (each = 0; each < AE_PVEC_MAPS; each++)
	{
		struct ae_pvec_map *map = &data->maps[each];

		snprintf(map->key, sizeof(map->key), "%s", levels[each].key);
		snprintf(map->name, sizeof(map->name), "%s", levels[each].name);
		if (best[each] > 0)
		{
			map->has_firefight = 1;
			map->firefight.best_score = best[each];
			map->firefight.best_set = 2;
			map->firefight.best_round = 3;
			map->firefight.best_wave = 1;
			map->firefight.best_seconds = 1902;
			map->firefight.best_difficulty = 2;
			map->firefight.best_skulls = 2;
			map->firefight.best_medals = 37;
			map->has_campaign = 1;
			map->camp_score = best[each] * 2;
			map->camp_seconds = 2400 + each * 60;
			map->camp_difficulty = each % 4;
			map->camp_skulls = each % 3;
			map->camp_medals = 20 + each;
		}
	}
	data->ff_games = 23;
	data->ff_kills = 4812;
	data->ff_sets = 31;
	for (group = 0; group < 3; group++)
	{
		int total = group == 0 ? 17 : 11, local;

		for (local = 0; local < total && at < AE_PVEC_ACH_MAX; local++, at++)
		{
			struct ae_pvec_achievement *ach = &data->ach[at];

			snprintf(ach->title, sizeof(ach->title), "%s %d", group == 0 ? "CAMPAIGN" : group == 1 ? "FIREFIGHT" : "SKULL", local + 1);
			snprintf(ach->description, sizeof(ach->description), "Sample achievement %d.", at + 1);
			ach->points = 10 + local * 5;
			ach->earned = local < ach_earned[group];
			ach->group = group;
			if (ach->earned)
			{
				data->ach_earned++;
				data->ach_points += ach->points;
			}
		}
	}
	data->ach_count = at;
	{
		static struct { char const *title, *desc; long progress, target, xp; int done, weekly; } const list[] =
		{
			{ "PILLAR TO POST", "Finish a mission in under 25 minutes.", 0, 1, 2500, 0, 0 },
			{ "WAVE BREAKER", "Clear 10 waves in Firefight.", 10, 10, 3000, 1, 0 },
			{ "HEROIC VALOR", "Earn 20 medals on Heroic.", 12, 20, 5000, 0, 0 },
			{ "SET SURVIVOR", "Clear a Firefight set without dying.", 0, 1, 6000, 0, 0 },
			{ "ODST ENDURANCE", "Clear 5 sets in one game.", 1, 5, 18000, 0, 1 },
			{ "DECORATED VETERAN", "Earn 50 medals in Firefight.", 37, 50, 15000, 0, 1 },
			{ "LEGENDARY CONQUEROR", "Finish a mission on Legendary.", 0, 1, 20000, 0, 1 },
			{ "FIREFIGHT MILLIONAIRE", "Score 1,000,000 points in Firefight.", 120000, 1000000, 18000, 0, 1 },
		};

		for (each = 0; each < 8; each++)
		{
			struct ae_pvec_challenge *c = &data->chal[data->chal_count++];

			snprintf(c->title, sizeof(c->title), "%s", list[each].title);
			snprintf(c->description, sizeof(c->description), "%s", list[each].desc);
			c->progress = list[each].progress;
			c->target = list[each].target;
			c->xp = list[each].xp;
			c->done = list[each].done;
			c->weekly = list[each].weekly;
		}
	}
}
