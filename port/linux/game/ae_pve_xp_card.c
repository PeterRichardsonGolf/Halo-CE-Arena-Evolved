/* ae_pve_xp_card.c: his XP card under AE's menus (ae_pve_xp_card.h). */

#include "cseries.h"
#include <stdio.h>
#include <string.h>
#include "halo_firefight.h"
#include "service_rank.h"
#include "ae_pve_xp_card.h"
#include "ae_pve_xp_card_rules.h"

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

	memset(&summary, 0, sizeof(summary));
	/* (a match of two lines: the match's own 500 and 4000 for the sets cleared; the start is just under a rank's end for the
	rank-up card and well inside one for the other) */
	summary.start_xp = rank_up ? 23738 : 24500;
	summary.match_bonus_xp = 500;
	summary.combat_xp = 4000;
	summary.total_gained_xp = summary.match_bonus_xp + summary.combat_xp;
	summary.current_xp = summary.start_xp + summary.total_gained_xp;
	snprintf(summary.lines[0].label, sizeof(summary.lines[0].label), "Match complete");
	summary.lines[0].xp = 500;
	summary.lines[0].count = 1;
	snprintf(summary.lines[1].label, sizeof(summary.lines[1].label), "Sets cleared");
	summary.lines[1].xp = 4000;
	summary.lines[1].count = 1;
	summary.line_count = 2;
	service_rank_compute_from_xp(summary.start_xp, &summary.before_rank);
	service_rank_compute_from_xp(summary.current_xp, &summary.after_rank);
	summary.promoted = summary.after_rank.tour_number != summary.before_rank.tour_number ||
		summary.after_rank.rank_in_tour != summary.before_rank.rank_in_tour;
	firefight_hud_xp_card_show(&summary);
	platform_log("ae pve xp: card staged (%s): %s%s", rank_up ? "rankup" : "same", summary.promoted ? "promoted" : "same rank",
		"");
	return summary.promoted ? 1 : 0;
}
