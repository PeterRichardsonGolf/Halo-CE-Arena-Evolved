/* The XP page's data from the game and from the career (see ae_xp_page.h). Reads Content Evolved's records through his public
   functions; writes none. */

#include <stdio.h>
#include <string.h>

#include "cseries.h"
#include "interface/player_ui.h"
#include "game/game.h"
#include "main/main.h"
#include "../src/ae_draw.h"
#include "ae_career_draw.h"
#include "ae_career_view_rules.h"
#include "ae_glue_career_xp.h"
#include "ae_game_side.h"
#include "ae_glue_career.h"
#include "ae_glue_social.h"
#include "ae_glue_social_game.h"
#include "ae_social_rules.h"
#include "ae_mcc_career.h"
#include "ae_hooks.h"
#include "ae_pve_art.h"
#include "ae_pve_career_rules.h"
#include "campaign_score.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "ae_screen_xp_page.h"
#include "ae_xp_page.h"
#include "service_rank.h"

void platform_log(char const *format, ...);
boolean main_menu_is_active(void);

/* the Firefight game being played, noted each frame until it is left (the page's subtitle: his summary has no word of it) */
/* a multiplayer game was played since his card was last taken: its service XP is the CAREER XP page's line, not a page of its own */
static int played_multiplayer;

static struct
{
	int valid, firefight;
	char map[24];
	int difficulty;
	long sets, points;
} played;

static void upper(char *text)
{
	for (; *text; text++)
		if (*text >= 'a' && *text <= 'z')
			*text = (char)(*text - 32);
}

/* a campaign level's name by its map key (his ten Firefight maps) */
static char const *level_name(char const *key)
{
	static struct { char const *key, *name; } const levels[] =
	{
		{ "a10", "PILLAR OF AUTUMN" }, { "a30", "HALO" }, { "a50", "TRUTH AND RECONCILIATION" }, { "b30", "THE SILENT CARTOGRAPHER" },
		{ "b40", "ASSAULT ON THE CONTROL ROOM" }, { "c10", "343 GUILTY SPARK" }, { "c20", "THE LIBRARY" }, { "c40", "TWO BETRAYALS" },
		{ "d20", "KEYES" }, { "d40", "THE MAW" },
	};
	int each;

	for (each = 0; each < (int)(sizeof(levels) / sizeof(levels[0])); each++)
		if (!strcmp(levels[each].key, key))
			return levels[each].name;
	return NULL;
}

static void map_key_of_path(char const *path, char *key, int size)
{
	char const *base = path ? path : "", *at;
	int length = 0;

	for (at = base; *at; at++)
		if (*at == '\\' || *at == '/')
			base = at + 1;
	for (; base[length] && base[length] != '.' && length < size - 1; length++)
		key[length] = base[length] >= 'A' && base[length] <= 'Z' ? (char)(base[length] + 32) : base[length];
	key[length] = 0;
}

static long profile_of(short local)
{
	long profile = player_ui_get_active_player_profile_index(local);

	return profile;
}

void ae_xp_ladder_at(int kind, long xp, struct ae_xp_ladder *out)
{
	memset(out, 0, sizeof(*out));
	out->insignia_index = out->tour_index = -1;
	if (kind == AE_XP_PAGE_PVE)
	{
		struct firefight_mcc_rank_info info, next;
		char base[48];

		service_rank_compute_from_xp(xp, &info);
		ae_xpp_split_grade(info.rank_name, base, sizeof(base), &out->grade);
		snprintf(out->name, sizeof(out->name), "%s", base);
		upper(out->name);
		out->rank = info.rank_in_tour;
		out->rank_count = FIREFIGHT_SERVICE_RANKS;
		out->tour = info.tour_number;
		out->tour_count = FIREFIGHT_SERVICE_TOURS;
		out->index = (info.tour_number - 1) * FIREFIGHT_SERVICE_RANKS + info.rank_in_tour - 1;
		out->rank_start = xp - info.xp_in_rank;
		out->rank_cost = info.xp_for_next_rank;
		if (out->tour == FIREFIGHT_SERVICE_TOURS && out->rank == FIREFIGHT_SERVICE_RANKS)
			out->rank_cost = 0;
		else
		{
			service_rank_compute_from_xp(out->rank_start + out->rank_cost, &next);
			snprintf(out->next, sizeof(out->next), "%s", next.rank_name);
			upper(out->next);
		}
		out->insignia_index = info.rank_in_tour - 1;
		out->tour_index = info.tour_number - 1;
		out->insignia_image = ae_pve_art_rank_image(0, out->insignia_index);
		out->tour_image = ae_pve_art_rank_image(1, out->tour_index);
		snprintf(out->label, sizeof(out->label), "SERVICE RANK");
		return;
	}
	{
		int step = ae_xp_step(xp), rank = ae_xp_rank(step);

		snprintf(out->name, sizeof(out->name), "%s", ae_xp_rank_name(rank));
		upper(out->name);
		out->rank = rank;
		out->rank_count = AE_XP_RANKS;
		out->tour = ae_xp_tour(step);
		out->tour_count = AE_XP_TOURS;
		out->index = step;
		out->rank_start = ae_xp_step_start(step);
		out->rank_cost = step >= AE_XP_STEPS - 1 ? 0 : ae_xp_step_start(step + 1) - out->rank_start;
		if (rank < AE_XP_RANKS)
			snprintf(out->next, sizeof(out->next), "%s", ae_xp_rank_name(rank + 1));
		else
			snprintf(out->next, sizeof(out->next), "the next tour");
		upper(out->next);
		if (ae_career_art_shown())
		{
			out->insignia_image = ae_mcc_career_menu_image(0, rank);
			out->tour_image = ae_mcc_career_menu_image(1, out->tour);
			out->square = 1;
		}
		snprintf(out->label, sizeof(out->label), "CAREER RANK");
	}
}

static void row_add(struct ae_xp_page_data *data, char const *label, long count, long xp, int challenge)
{
	struct ae_xp_page_row *row;

	if (data->row_count >= AE_XPP_ROWS)
		return;
	row = &data->rows[data->row_count++];
	snprintf(row->label, sizeof(row->label), "%s", label);
	upper(row->label);
	row->count = count;
	row->xp = xp;
	row->challenge = challenge;
	data->gained += xp;
}

static void player_read(short local, struct ae_xp_page_data *data)
{
	char name[48];

	data->local = local;
	if (ae_social_profile_name(local, name, sizeof(name)))
		snprintf(data->name, sizeof(data->name), "%s", name);
	else
		snprintf(data->name, sizeof(data->name), "Player %d", (int)local + 1);
}

int ae_xp_page_from_summary(struct firefight_postgame_xp_summary const *summary, short local, struct ae_xp_page_data *data)
{
	struct firefight_career_stats career;
	long best = 0;
	short each, count;
	long profile = profile_of(local);

	memset(data, 0, sizeof(*data));
	if (summary->total_gained_xp <= 0 || summary->line_count <= 0)
		return 0;
	data->kind = AE_XP_PAGE_PVE;
	snprintf(data->title, sizeof(data->title), "SERVICE XP");
	player_read(local, data);
	for (each = 0; each < summary->line_count; each++)
		row_add(data, summary->lines[each].label, summary->lines[each].count, summary->lines[each].xp, 0);
	data->start_xp = summary->start_xp;
	firefight_stats_get_emblem(profile, &data->emblem);
	data->have_emblem = data->emblem.foreground >= 0;
	/* (the subtitle: the game just left, as noted while it was played) */
	if (played.valid)
	{
		char const *name = level_name(played.map);
		char points[24], line[120];

		ae_cv_number(played.points, points, sizeof(points));
		snprintf(line, sizeof(line), "%s", played.firefight ? "FIREFIGHT" : "CAMPAIGN");
		if (name)
			snprintf(line + strlen(line), sizeof(line) - strlen(line), " \xC2\xB7 %s", name);
		if (ae_pvec_difficulty_name(played.difficulty)[0])
			snprintf(line + strlen(line), sizeof(line) - strlen(line), " \xC2\xB7 %s", ae_pvec_difficulty_name(played.difficulty));
		if (played.firefight && played.sets > 0)
			snprintf(line + strlen(line), sizeof(line) - strlen(line), " \xC2\xB7 %ld SET%s", played.sets, played.sets == 1 ? "" : "S");
		if (played.points > 0)
			snprintf(line + strlen(line), sizeof(line) - strlen(line), " \xC2\xB7 %s POINTS", points);
		snprintf(data->subtitle, sizeof(data->subtitle), "%s", line);
	}
	else
		snprintf(data->subtitle, sizeof(data->subtitle), "YOUR LAST GAME");
	memset(&career, 0, sizeof(career));
	firefight_stats_get_career(profile, &career);
	count = firefight_stats_get_map_record_count(profile);
	for (each = 0; each < count; each++)
	{
		struct firefight_map_record record;

		if (firefight_stats_get_indexed_map_record(each, profile, NULL, 0, &record) && record.best_score > best)
			best = record.best_score;
	}
	snprintf(data->life_label[0], sizeof(data->life_label[0]), "TOTAL XP");
	ae_cv_number(summary->current_xp, data->life_value[0], sizeof(data->life_value[0]));
	snprintf(data->life_label[1], sizeof(data->life_label[1]), "FIREFIGHT GAMES");
	ae_cv_number(career.ff_matches, data->life_value[1], sizeof(data->life_value[1]));
	snprintf(data->life_label[2], sizeof(data->life_label[2]), "BEST SCORE");
	if (best > 0)
		ae_cv_number(best, data->life_value[2], sizeof(data->life_value[2]));
	else
		snprintf(data->life_value[2], sizeof(data->life_value[2]), "%s", AE_CV_DASH);
	played.valid = 0;
	return 1;
}

int ae_xp_page_from_career(short local, char const *subtitle, struct ae_xp_page_data *data)
{
	struct ae_career_last last;
	struct ae_career_view view;
	struct ae_xp_award const *award;
	long other;

	memset(data, 0, sizeof(*data));
	if (!ae_career_xp_last(local, &last) || last.paid_count <= 0 || !ae_career_xp_view(local, &view) || view.guest)
		return 0;
	award = &last.award;
	data->kind = AE_XP_PAGE_MP;
	snprintf(data->title, sizeof(data->title), "CAREER XP");
	snprintf(data->subtitle, sizeof(data->subtitle), "%s", subtitle ? subtitle : "");
	player_read(local, data);
	/* (the player's emblem is Content Evolved's, for every game) */
	firefight_stats_get_emblem(player_ui_get_active_player_profile_index(local), &data->emblem);
	data->have_emblem = data->emblem.foreground >= 0;
	if (award->finish > 0)
		row_add(data, "Finished", 0, award->finish, 0);
	if (award->win > 0)
		row_add(data, "Win", 0, award->win, 0);
	if (award->kills > 0)
		row_add(data, "Kills", award->kills / AE_XP_PER_KILL, award->kills, 0);
	if (award->medals > 0)
		row_add(data, "Medals", award->medals / AE_XP_PER_MEDAL, award->medals, 0);
	if (award->objectives > 0)
		row_add(data, "Objective", award->objectives / AE_XP_PER_OBJECTIVE, award->objectives, 0);
	if (last.challenge_xp > 0)
		row_add(data, last.challenge[0] ? last.challenge : "Challenge", 0, last.challenge_xp, 1);
	/* (any XP of the game the parts do not say: kept as a line, so that the rows add up to the total) */
	other = last.gained - data->gained;
	if (other > 0)
		row_add(data, "Other", 0, other, 0);
	data->start_xp = view.xp - last.gained;
	if (data->start_xp < 0)
		data->start_xp = 0;
	/* (his service XP the same game paid, as his multiplayer match end pays it: asked while the game is still the one in progress; his
	stats are the first profile's) */
	if (local == 0 && game_in_progress() && ae_game_side() == AE_SIDE_MP)
	{
		struct firefight_postgame_xp_summary service;

		firefight_stats_get_postgame_xp_summary(&service);
		data->also_service_xp = service.total_gained_xp;
	}
	snprintf(data->life_label[0], sizeof(data->life_label[0]), "TOTAL XP");
	ae_cv_number(view.xp, data->life_value[0], sizeof(data->life_value[0]));
	snprintf(data->life_label[1], sizeof(data->life_label[1]), "GAMES");
	{
		/* (every playlist's games of the profile, as CAREER's OVERALL row counts them) */
		char key[AE_SR_KEY];
		long games = 0;
		int each;

		if (ae_social_screen_key(local, key, sizeof(key)))
			for (each = 0; each < ae_social_playlist_count(); each++)
			{
				struct ae_career_social const *entry = ae_career_social_find(ae_career_store(), key, ae_social_playlist_at(each)->id);

				games += entry ? entry->games : 0;
			}
		ae_cv_number(games, data->life_value[1], sizeof(data->life_value[1]));
	}
	snprintf(data->life_label[2], sizeof(data->life_label[2]), "CHALLENGES");
	snprintf(data->life_value[2], sizeof(data->life_value[2]), "TODAY %d OF 3", view.daily_done);
	return data->row_count > 0;
}

void ae_xp_page_sample(int kind, int rank_up, struct ae_xp_page_data *data)
{
	memset(data, 0, sizeof(*data));
	data->kind = kind;
	data->local = 0;
	snprintf(data->name, sizeof(data->name), "Spartan117");
	if (kind == AE_XP_PAGE_PVE)
	{
		static struct { char const *label; long count, xp; } const lines[] =
		{
			{ "Kills", 212, 14850 }, { "Medals", 37, 3700 }, { "Sets cleared", 2, 8000 }, { "Waves cleared", 10, 2500 },
			{ "Kill bonus", 0, 5300 }, { "Score bonus", 0, 3220 }, { "Match complete", 0, 500 },
		};
		int each, total = 0;
		struct firefight_emblem_info emblem = FIREFIGHT_EMBLEM_DEFAULT;

		snprintf(data->title, sizeof(data->title), "SERVICE XP");
		snprintf(data->subtitle, sizeof(data->subtitle), "FIREFIGHT \xC2\xB7 HALO \xC2\xB7 HEROIC \xC2\xB7 2 SETS \xC2\xB7 48,300 POINTS");
		for (each = 0; each < 7; each++)
		{
			row_add(data, lines[each].label, lines[each].count, lines[each].xp, 0);
			total += (int)lines[each].xp;
		}
		/* (rank up: the game starts 8,530 XP under the end of a rank three ranks up; else well inside a rank) */
		data->start_xp = rank_up ? 23738 : 24500;
		emblem.nameplate = 0;
		data->emblem = emblem;
		data->have_emblem = 1;
		snprintf(data->life_label[0], sizeof(data->life_label[0]), "TOTAL XP");
		ae_cv_number(data->start_xp + total, data->life_value[0], sizeof(data->life_value[0]));
		snprintf(data->life_label[1], sizeof(data->life_label[1]), "FIREFIGHT GAMES");
		snprintf(data->life_value[1], sizeof(data->life_value[1]), "23");
		snprintf(data->life_label[2], sizeof(data->life_label[2]), "BEST SCORE");
		snprintf(data->life_value[2], sizeof(data->life_value[2]), "61,050");
		return;
	}
	snprintf(data->title, sizeof(data->title), "CAREER XP");
	snprintf(data->subtitle, sizeof(data->subtitle), "TEAM SLAYER ON BLOOD GULCH \xC2\xB7 WIN \xC2\xB7 50 TO 38");
	row_add(data, "Finished", 0, 50, 0);
	row_add(data, "Win", 0, 50, 0);
	row_add(data, "Kills", 17, 34, 0);
	row_add(data, "Medals", 12, 48, 0);
	row_add(data, "Objective", 2, 20, 0);
	row_add(data, "Win 2 games", 0, 300, 1);
	data->start_xp = rank_up ? ae_xp_step_start(ae_xp_step(10350) + 1) - 200 : 10350;
	snprintf(data->life_label[0], sizeof(data->life_label[0]), "TOTAL XP");
	ae_cv_number(data->start_xp + data->gained, data->life_value[0], sizeof(data->life_value[0]));
	snprintf(data->life_label[1], sizeof(data->life_label[1]), "GAMES");
	snprintf(data->life_value[1], sizeof(data->life_value[1]), "51");
	snprintf(data->life_label[2], sizeof(data->life_label[2]), "CHALLENGES");
	snprintf(data->life_value[2], sizeof(data->life_value[2]), "TODAY 1 OF 3");
	data->also_service_xp = 3400;
}

void ae_xp_page_tick(void)
{
	struct firefight_postgame_xp_summary summary;
	struct ae_xp_page_data data;

	/* (the game being played: noted while it is on, kept after it is left until the page has used it) */
	if (game_in_progress() && !main_menu_is_active() && (firefight_active() || (global_scenario && global_scenario->type == _scenario_type_solo)))
	{
		played.valid = 1;
		/* (a multiplayer game left with no card to take does not hold back this game's) */
		played_multiplayer = 0;
		played.firefight = firefight_active() ? 1 : 0;
		map_key_of_path(main_get_map_name(), played.map, sizeof(played.map));
		played.difficulty = game_difficulty_level_get();
		played.sets = played.firefight ? ff_state.current_set + (ff_state.match_won ? 1 : 0) : 0;
		played.points = played.firefight ? ff_state.team_score : campaign_score_player_points(0);
	}
	if (game_in_progress() && !main_menu_is_active() && ae_game_side() == AE_SIDE_MP)
		played_multiplayer = 1;
	if (game_in_progress() && !main_menu_is_active())
	{
		/* (a card still up when the next game is running, a TEST RUN's reload between two campaign tests: it is not the game's) */
		if (ae_screen_xp_page_up())
		{
			ae_screen_xp_page_close();
			platform_log("ae xp page: closed, a game is running");
		}
		return;
	}
	if (!ae_menus_active())
		return;
	if (ae_screen_xp_page_up() || !ae_pve_xp_exit_take(&summary))
		return;
	if (played_multiplayer)
	{
		/* (a multiplayer game's service XP is the CAREER XP page's "Also +N SERVICE XP" and PVE CAREER's) */
		played_multiplayer = 0;
		played.valid = 0;
		platform_log("ae xp page: his card of a multiplayer game is not shown (its service XP is on the CAREER XP page)");
		return;
	}
	if (!ae_xp_page_from_summary(&summary, 0, &data))
	{
		platform_log("ae xp page: his card had nothing to show");
		return;
	}
	if (!ae_screen_xp_page_open(&data, NULL))
		platform_log("ae xp page: could not open");
}

void ae_xp_page_stage_game(void)
{
	memset(&played, 0, sizeof(played));
	played.valid = 1;
	played.firefight = 1;
	snprintf(played.map, sizeof(played.map), "a30");
	played.difficulty = 2;
	played.sets = 2;
	played.points = 48300;
}

int ae_xp_page_open_career(void)
{
	struct ae_xp_page_data data;

	if (!ae_xp_page_from_career(0, "TEAM SLAYER ON BLOOD GULCH \xC2\xB7 WIN \xC2\xB7 50 TO 38", &data))
		return 0;
	return ae_screen_xp_page_open(&data, NULL);
}

/* DEV MODE: the made-up multiplayer game on its own (with the service XP line), or in two split-screen seats (the second one with a rank up) */
int ae_xp_page_open_sample(int split)
{
	struct ae_xp_page_data seats[4];
	int count = split == 4 ? 4 : split ? 2 : 1, each;

	for (each = 0; each < count; each++)
	{
		ae_xp_page_sample(AE_XP_PAGE_MP, each % 2 == 1, &seats[each]);
		seats[each].local = (short)each;
		seats[each].view = (short)each;
		seats[each].views = (short)count;
		snprintf(seats[each].name, sizeof(seats[each].name), "Spartan%d", 117 + each);
	}
	return ae_screen_xp_page_open_seats(seats, count, NULL);
}
