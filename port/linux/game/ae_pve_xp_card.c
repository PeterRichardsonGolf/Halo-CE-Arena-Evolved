/* ae_pve_xp_card.c: his XP card under AE's menus (ae_pve_xp_card.h). */

#include "cseries.h"
#include <stdio.h>
#include <string.h>
#include "halo_firefight.h"
#include "service_rank.h"
#include "ae_pve_xp_card.h"
#include "ae_pve_xp_card_rules.h"
#include "ae_xp_page.h"

void platform_log(char const *format, ...);

int ae_pve_xp_card_event(struct ae_event const *event)
{
	int what;

	if (!firefight_hud_xp_exit_shown())
		return 0;
	what = ae_pve_xp_card_action(event->action);
	if (what)
	{
		platform_log("ae pve xp: his card closed (%s)", what == 2 ? "B" : "A");
		firefight_hud_xp_exit_press(what == 2 ? TRUE : FALSE);
	}
	return 1;
}

int ae_pve_xp_card_pointer(struct ae_pointer const *pointer)
{
	if (!firefight_hud_xp_exit_shown())
		return 0;
	if (pointer->left_clicks)
	{
		platform_log("ae pve xp: his card closed (click)");
		firefight_hud_xp_exit_press(FALSE);
	}
	return 1;
}

int ae_pve_xp_card_up(void)
{
	static int logged;
	int up = firefight_hud_xp_exit_shown() ? 1 : 0;

	if (up && !logged)
		platform_log("ae pve xp: his card up");
	logged = up;
	return up;
}

int ae_pve_xp_card_stage(int rank_up)
{
	struct firefight_postgame_xp_summary summary;

	static struct { char const *label; long count, xp; } const lines[] =
	{
		{ "Kills", 212, 14850 }, { "Medals", 37, 3700 }, { "Sets cleared", 2, 8000 }, { "Waves cleared", 10, 2500 },
		{ "Kill bonus", 0, 5300 }, { "Score bonus", 0, 3220 }, { "Match complete", 0, 500 },
	};
	int each;

	memset(&summary, 0, sizeof(summary));
	/* (a Firefight game of seven lines, as the approved XP page's mockups have it; the start is three ranks under the end for the
	rank-up page and well inside a rank for the other) */
	summary.start_xp = rank_up ? 52300 : 24500;
	for (each = 0; each < 7; each++)
	{
		snprintf(summary.lines[each].label, sizeof(summary.lines[each].label), "%s", lines[each].label);
		summary.lines[each].xp = lines[each].xp;
		summary.lines[each].count = lines[each].count;
		summary.total_gained_xp += lines[each].xp;
	}
	summary.line_count = 7;
	summary.match_bonus_xp = 500;
	summary.combat_xp = summary.total_gained_xp - 500;
	summary.current_xp = summary.start_xp + summary.total_gained_xp;
	ae_xp_page_stage_game();
	service_rank_compute_from_xp(summary.start_xp, &summary.before_rank);
	service_rank_compute_from_xp(summary.current_xp, &summary.after_rank);
	summary.promoted = summary.after_rank.tour_number != summary.before_rank.tour_number ||
		summary.after_rank.rank_in_tour != summary.before_rank.rank_in_tour;
	firefight_hud_xp_card_show(&summary);
	platform_log("ae pve xp: card staged (%s): %s%s", rank_up ? "rankup" : "same", summary.promoted ? "promoted" : "same rank",
		"");
	return summary.promoted ? 1 : 0;
}
