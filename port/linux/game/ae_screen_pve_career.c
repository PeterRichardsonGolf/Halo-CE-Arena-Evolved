/*
AE_SCREEN_PVE_CAREER.C

See ae_screen_pve_career.h. Layout (the approved mockups 30-33, u at 1080): the section chips at y 200 with LB / RB, the list from y 284
(rows 50 u, pitch 56, ten shown) at x 96 .. 979, the player card at 1071 .. 1847 x 176 .. 878, the help line at y 924, the prompts at the foot.
*/

#include <stdio.h>
#include <string.h>

#include "cseries.h"
#include "../src/ae_draw.h"
#include "ae_career_draw.h"
#include "ae_career_view_rules.h"
#include "ae_input.h"
#include "ae_pve_art.h"
#include "ae_pve_career_data.h"
#include "ae_pve_career_rules.h"
#include "ae_screen_pve_career.h"
#include "ae_setup_flow.h"
#include "ae_sound.h"
#include "ae_strings.h"
#include "ae_ui.h"
#include "ae_widgets.h"
#include "ae_xp_page.h"

void platform_log(char const *format, ...);

enum
{
	PVEC_HIT = 0x77B0,
	HIT_PROMPTS = PVEC_HIT + 1,
	HIT_CHIPS = PVEC_HIT + 2,
	HIT_ROWS = PVEC_HIT + 3,
	ROWS_MAX = 64,
	ROW_FOLDER = 0,
	ROW_ITEM = 1
};

struct pvec_row
{
	int kind;
	char label[64], count[24], value[24];
	/* the item's index in its section's data, the earned / done state, and a dim (not earned) */
	int index, done, dim, chip;
};

static struct
{
	struct ae_flow_screen flow;
	struct ae_pve_career_data data;
	struct ae_chip chip[AE_PVEC_SECTIONS];
	char tab_label[AE_PVEC_SECTIONS][32];
	int section, focus, first;
	struct pvec_row rows[ROWS_MAX];
	int row_count;
	short player;
	int on_stack;
	struct ae_rect row_rect[AE_PVEC_SHOWN];
} pv;

static struct ae_screen_class const pv_class;
static int open_section;

static char const *const SECTION_NAMES[AE_PVEC_SECTIONS] = { "FIREFIGHT", "CAMPAIGN", "ACHIEVEMENTS", "CHALLENGES" };

static void row_item(char const *label, char const *value, int index, int done, int dim, int chip)
{
	struct pvec_row *row;

	if (pv.row_count >= ROWS_MAX)
		return;
	row = &pv.rows[pv.row_count++];
	memset(row, 0, sizeof(*row));
	row->kind = ROW_ITEM;
	snprintf(row->label, sizeof(row->label), "%s", label);
	snprintf(row->value, sizeof(row->value), "%s", value);
	row->index = index;
	row->done = done;
	row->dim = dim;
	row->chip = chip;
}

static void row_folder(char const *label, char const *count)
{
	struct pvec_row *row;

	if (pv.row_count >= ROWS_MAX)
		return;
	row = &pv.rows[pv.row_count++];
	memset(row, 0, sizeof(*row));
	row->kind = ROW_FOLDER;
	snprintf(row->label, sizeof(row->label), "%s", label);
	snprintf(row->count, sizeof(row->count), "%s", count);
	row->index = -1;
}

static void rows_build(void)
{
	struct ae_pve_career_data const *d = &pv.data;
	int each, group;
	char text[40], count[24];

	pv.row_count = 0;
	if (pv.section == AE_PVEC_FIREFIGHT || pv.section == AE_PVEC_CAMPAIGN)
	{
		for (each = 0; each < AE_PVEC_MAPS; each++)
		{
			struct ae_pvec_map const *m = &d->maps[each];
			int firefight = pv.section == AE_PVEC_FIREFIGHT, has = firefight ? m->has_firefight : m->has_campaign;

			if (!has)
				snprintf(text, sizeof(text), "%s", AE_CV_DASH);
			else if (firefight)
				ae_cv_number(m->firefight.best_score, text, sizeof(text));
			else
				snprintf(text, sizeof(text), "%s", ae_pvec_difficulty_name((int)m->camp_difficulty));
			row_item(m->name, text, each, 0, !has && 0, 0);
		}
		return;
	}
	if (pv.section == AE_PVEC_ACHIEVEMENTS)
	{
		static char const *const group_names[3] = { "CAMPAIGN", "FIREFIGHT", "SKULLS" };

		for (group = 0; group < 3; group++)
		{
			int total = 0, earned = 0;

			for (each = 0; each < d->ach_count; each++)
				if (d->ach[each].group == group)
				{
					total++;
					earned += d->ach[each].earned;
				}
			snprintf(count, sizeof(count), "%d OF %d", earned, total);
			row_folder(group_names[group], count);
			for (each = 0; each < d->ach_count; each++)
				if (d->ach[each].group == group)
				{
					snprintf(text, sizeof(text), "%d", d->ach[each].points);
					row_item(d->ach[each].title, text, each, d->ach[each].earned, !d->ach[each].earned, d->ach[each].earned);
				}
		}
		return;
	}
	for (group = 0; group < 2; group++)
	{
		int total = 0, done = 0;

		for (each = 0; each < d->chal_count; each++)
			if (d->chal[each].weekly == group)
			{
				total++;
				done += d->chal[each].done;
			}
		snprintf(count, sizeof(count), "%d OF %d", done, total);
		row_folder(group ? "THIS WEEK" : "TODAY", count);
		for (each = 0; each < d->chal_count; each++)
			if (d->chal[each].weekly == group)
			{
				char grouped[24];

				ae_xpp_number(d->chal[each].xp, grouped, sizeof(grouped));
				row_item(d->chal[each].title, grouped, each, d->chal[each].done, 0, d->chal[each].done);
			}
	}
}

static int first_item(void)
{
	int each;

	for (each = 0; each < pv.row_count; each++)
		if (pv.rows[each].kind == ROW_ITEM)
			return each;
	return 0;
}

static void section_set(int section)
{
	pv.section = section;
	rows_build();
	pv.focus = first_item();
	pv.first = 0;
	platform_log("ae pve career: section %s", SECTION_NAMES[section]);
}

static int step_focus(int direction)
{
	int next = pv.focus;

	do
		next += direction;
	while (next >= 0 && next < pv.row_count && pv.rows[next].kind == ROW_FOLDER);
	if (next < 0 || next >= pv.row_count)
		return 0;
	pv.focus = next;
	return 1;
}

static void group_starts(int *starts, int *count)
{
	int each;

	*count = 0;
	for (each = 0; each < pv.row_count; each++)
		if (pv.rows[each].kind == ROW_FOLDER && each + 1 < pv.row_count)
			starts[(*count)++] = each + 1;
}

/* ---------- input */

static int pv_handle(struct ae_screen *screen, struct ae_event const *event)
{
	int starts[8], groups, next;

	(void)screen;
	switch (event->action)
	{
	case AE_ACTION_UP:
	case AE_ACTION_DOWN:
		if (step_focus(event->action == AE_ACTION_UP ? -1 : 1))
			ae_sound_request(AE_SOUND_CURSOR, event->repeat);
		return 1;
	case AE_ACTION_TAB_PREVIOUS:
	case AE_ACTION_TAB_NEXT:
		section_set(ae_section_step(pv.section, AE_PVEC_SECTIONS, event->action == AE_ACTION_TAB_NEXT ? 1 : -1));
		ae_sound_request(AE_SOUND_CURSOR, 0);
		return 1;
	case AE_ACTION_PAGE_UP:
	case AE_ACTION_PAGE_DOWN:
	{
		int direction = event->action == AE_ACTION_PAGE_DOWN ? 1 : -1;

		if (pv.section == AE_PVEC_ACHIEVEMENTS || pv.section == AE_PVEC_CHALLENGES)
		{
			group_starts(starts, &groups);
			next = ae_pvec_group_jump(pv.focus, starts, groups, direction);
		}
		else
			next = ae_pvec_page(pv.focus, pv.row_count, direction, AE_PVEC_SHOWN);
		if (next != pv.focus && next >= 0 && next < pv.row_count && pv.rows[next].kind == ROW_ITEM)
		{
			pv.focus = next;
			ae_sound_request(AE_SOUND_CURSOR, 0);
		}
		return 1;
	}
	case AE_ACTION_BACK:
		return 0;
	default:
		return 1;
	}
}

static void pv_pointer(struct ae_screen *screen, struct ae_pointer const *pointer)
{
	struct ae_event event;
	struct ae_hit hit;

	if (ae_prompts_pointer(pv.flow.prompts, pv.flow.prompt_count, pointer, HIT_PROMPTS, &event))
	{
		if (event.action == AE_ACTION_BACK)
		{
			ae_sound_request(AE_SOUND_BACK, 0);
			ae_ui_pop();
		}
		else
			pv_handle(screen, &event);
		return;
	}
	if (pointer->left_clicks && ae_hit_at(pointer->x, pointer->y, 0, &hit) && hit.id == HIT_CHIPS && hit.index >= 0 &&
		hit.index < AE_PVEC_SECTIONS)
	{
		if (hit.index != pv.section)
		{
			section_set(hit.index);
			ae_sound_request(AE_SOUND_CURSOR, 0);
		}
		return;
	}
	if (pointer->wheel_steps)
	{
		step_focus(pointer->wheel_steps > 0 ? -1 : 1);
		return;
	}
	if (ae_hit_at(pointer->x, pointer->y, 0, &hit) && hit.id == HIT_ROWS && hit.index >= 0 && hit.index < pv.row_count &&
		pv.rows[hit.index].kind == ROW_ITEM && pointer->moved)
		pv.focus = hit.index;
}

static void pv_leave(struct ae_screen *screen)
{
	(void)screen;
	pv.on_stack = 0;
	ae_pve_art_forget();
	platform_log("ae pve career: closed");
}

/* ---------- drawing */

static float cap_top(int font, float size, float center)
{
	return center - ae_draw_cap_height(font, size) * 0.5f;
}

static void text(int font, float size, float x, float cy, int align, unsigned int color, char const *value)
{
	ae_draw_text(font, size, x, cap_top(font, size, cy), align, color, value);
}

static void tracked(float size, float x, float cy, int align, unsigned int color, char const *value)
{
	ae_draw_text_tracked(AE_FONT_BODY, size, 0.09f, x, cap_top(AE_FONT_BODY, size, cy), align, color, value);
}

static void grid_cell(float u, float x, float label_cy, float value_cy, char const *label, char const *value)
{
	tracked(15.0f * u, x, label_cy, AE_ALIGN_LEFT, AE_COLOR_MUTED, label);
	text(AE_FONT_ROW, 30.0f * u, x, value_cy, AE_ALIGN_LEFT, AE_COLOR_TITLE, value);
}

static void wrapped(float u, float x, float cy, float width, float size_u, unsigned int color, char const *value)
{
	char lines[2][160];
	int count = ae_wrap_text(AE_FONT_BODY, size_u * u, value, width, lines, 2), line;

	for (line = 0; line < count; line++)
		text(AE_FONT_BODY, size_u * u, x, cy + (float)line * (size_u + 6.0f) * u, AE_ALIGN_LEFT, color, lines[line]);
}

/* LB, the four section chips (the picked one filled), RB: the pickers' row of chips at y 186 .. 214 */
static void chips_draw(float u, float fx, float fy)
{
	struct ae_density const *density = &pv.flow.density;
	float glyph = ae_size_glyph(density), x = fx + 96.0f * u, y = fy + 186.0f * u, chips_x, end, room = 760.0f * u;
	struct ae_rect rects[AE_PVEC_SECTIONS];
	int each;

	for (each = 0; each < AE_PVEC_SECTIONS; each++)
	{
		pv.chip[each].label = pv.tab_label[each];
		pv.chip[each].count = -1;
		pv.chip[each].flags = each == pv.section ? AE_CHIP_ON : 0;
	}
	chips_x = x + ae_draw_button_width(AE_FONT_LAST_DEVICE, AE_BUTTON_LEFT_SHOULDER, glyph) + 10.0f * u;
	ae_chips_layout(density, room, pv.chip, AE_PVEC_SECTIONS, rects);
	ae_widget_chip_key(AE_FONT_LAST_DEVICE, AE_BUTTON_LEFT_SHOULDER, glyph, x, y + rects[0].height * 0.5f);
	ae_widget_chips(density, chips_x, y, room, pv.chip, AE_PVEC_SECTIONS, HIT_CHIPS);
	end = chips_x + rects[AE_PVEC_SECTIONS - 1].x + rects[AE_PVEC_SECTIONS - 1].width + 10.0f * u;
	ae_widget_chip_key(AE_FONT_LAST_DEVICE, AE_BUTTON_RIGHT_SHOULDER, glyph, end, y + rects[0].height * 0.5f);
}

static void list_draw(float u, float fx, float fy)
{
	float x = fx + 96.0f * u, w = 883.0f * u, y;
	int each, shown_from, count = pv.row_count;
	char const *left_head = pv.section == AE_PVEC_FIREFIGHT ? "FIREFIGHT MAP" : pv.section == AE_PVEC_CAMPAIGN ? "MISSION" :
		pv.section == AE_PVEC_ACHIEVEMENTS ? "ACHIEVEMENT" : "CHALLENGE";
	char const *right_head = pv.section == AE_PVEC_FIREFIGHT ? "BEST SCORE" : pv.section == AE_PVEC_CAMPAIGN ? "BEST DIFFICULTY" :
		pv.section == AE_PVEC_ACHIEVEMENTS ? "POINTS" : "REWARD";

	/* (the column header on its own band, as the lists' first row) */
	ae_draw_rect(x, fy + 232.0f * u, w, 42.0f * u, 0.0f, AE_COLOR_ROW);
	tracked(15.0f * u, x + 20.0f * u, fy + 253.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, left_head);
	tracked(15.0f * u, x + w - 20.0f * u, fy + 253.0f * u, AE_ALIGN_RIGHT, AE_COLOR_MUTED, right_head);
	pv.first = ae_pvec_window(pv.first, pv.focus, count, AE_PVEC_SHOWN);
	shown_from = pv.first;
	y = fy + 284.0f * u;
	for (each = shown_from; each < count && each < shown_from + AE_PVEC_SHOWN; each++)
	{
		struct pvec_row const *row = &pv.rows[each];
		int on = each == pv.focus && row->kind == ROW_ITEM;
		float cy = y + 25.0f * u;
		unsigned int ink = on ? AE_COLOR_SELECTION_TEXT : row->dim ? AE_COLOR_MUTED : AE_COLOR_TITLE;

		ae_draw_rect(x, y, w, 50.0f * u, 0.0f, on ? AE_COLOR_SELECTION : AE_COLOR_ROW);
		if (on)
			ae_draw_rect(x, y, 4.0f * u, 50.0f * u, 0.0f, AE_COLOR_ACCENT);
		if (row->kind == ROW_FOLDER)
		{
			float label_w;

			/* (a chevron pointing down, drawn: the font has no triangle) */
			ae_draw_line(x + 20.0f * u, cy - 4.0f * u, x + 27.0f * u, cy + 3.0f * u, 2.0f * u, AE_COLOR_ACCENT);
			ae_draw_line(x + 27.0f * u, cy + 3.0f * u, x + 34.0f * u, cy - 4.0f * u, 2.0f * u, AE_COLOR_ACCENT);
			text(AE_FONT_ROW, 22.0f * u, x + 50.0f * u, cy, AE_ALIGN_LEFT, AE_COLOR_TITLE, row->label);
			label_w = ae_draw_text_width(AE_FONT_ROW, 22.0f * u, row->label);
			text(AE_FONT_ROW, 20.0f * u, x + 50.0f * u + label_w + 14.0f * u, cy, AE_ALIGN_LEFT, AE_COLOR_MUTED, row->count);
		}
		else
		{
			float right = x + w - 20.0f * u;

			text(AE_FONT_ROW, 24.0f * u, x + 20.0f * u, cy, AE_ALIGN_LEFT, ink, row->label);
			if (pv.section == AE_PVEC_CHALLENGES && !row->done)
			{
				float unit_w = ae_draw_text_tracked_width(AE_FONT_BODY, 15.0f * u, 0.08f, "XP");

				tracked(15.0f * u, right, cy + 2.0f * u, AE_ALIGN_RIGHT, on ? AE_COLOR_SELECTION_TEXT : AE_COLOR_MUTED, "XP");
				text(AE_FONT_ROW, 22.0f * u, right - unit_w - 8.0f * u, cy, AE_ALIGN_RIGHT, ink, row->value);
			}
			else if (pv.section == AE_PVEC_CHALLENGES)
			{
				ae_draw_rect(right - 62.0f * u, cy - 11.0f * u, 62.0f * u, 22.0f * u, 0.0f, AE_COLOR_ACCENT);
				ae_draw_text_tracked(AE_FONT_ROW, 15.0f * u, 0.08f, right - 31.0f * u, cap_top(AE_FONT_ROW, 15.0f * u, cy), AE_ALIGN_CENTER,
					AE_COLOR_SELECTION_TEXT, "DONE");
			}
			else
			{
				text(AE_FONT_ROW, 22.0f * u, right, cy, AE_ALIGN_RIGHT, ink, row->value);
				if (pv.section == AE_PVEC_ACHIEVEMENTS && row->chip)
				{
					float value_w = ae_draw_text_width(AE_FONT_ROW, 22.0f * u, row->value), chip_x = right - value_w - 14.0f * u - 62.0f * u;

					ae_draw_rect(chip_x, cy - 11.0f * u, 62.0f * u, 22.0f * u, 0.0f, AE_COLOR_ACCENT);
					ae_draw_text_tracked(AE_FONT_ROW, 15.0f * u, 0.08f, chip_x + 31.0f * u, cap_top(AE_FONT_ROW, 15.0f * u, cy), AE_ALIGN_CENTER,
						AE_COLOR_SELECTION_TEXT, "DONE");
				}
			}
		}
		if (each - shown_from < AE_PVEC_SHOWN)
			ae_hit_add(x, y, w, 50.0f * u, HIT_ROWS, AE_PART_ROW, (short)each);
		y += 56.0f * u;
	}
	if (shown_from + AE_PVEC_SHOWN < count)
	{
		char more[32];

		snprintf(more, sizeof(more), "v %d more", count - shown_from - AE_PVEC_SHOWN);
		text(AE_FONT_BODY, 18.0f * u, x + w * 0.5f, fy + 861.0f * u, AE_ALIGN_CENTER, AE_COLOR_MUTED, more);
	}
}

static void card_draw(float u, float fx, float fy)
{
	struct ae_pve_career_data const *d = &pv.data;
	float x = fx + 1071.0f * u, w = 776.0f * u, top = fy + 176.0f * u;
	struct ae_xp_ladder ladder;
	char line[96], grouped[24], meta[64];
	int image;
	float bar_y, rx;

	ae_draw_rect(x, top, w, 702.0f * u, 0.0f, AE_COLOR_PANEL);
	ae_xp_ladder_at(AE_XP_PAGE_PVE, d->service_xp, &ladder);
	/* the nameplate as he draws it, the emblem, the name, the rank line, the insignia and the tour's shield */
	image = ae_pve_art_plate_image(d->have_emblem ? d->emblem.nameplate : 0, 0);
	if (image)
		ae_draw_image(image, x, top, w, 128.0f * u, 0xFFFFFFFFu);
	else
		ae_draw_rect(x, top, w, 128.0f * u, 0.0f, 0x0B1E38E6u);
	if (d->have_emblem)
	{
		image = ae_pve_art_emblem_image(&d->emblem);
		if (image)
			ae_draw_image(image, x + 18.0f * u, top + 16.0f * u, 96.0f * u, 96.0f * u, 0xFFFFFFFFu);
	}
	text(AE_FONT_ROW, 32.0f * u, x + 136.0f * u, top + 46.0f * u, AE_ALIGN_LEFT, AE_COLOR_TITLE, d->name);
	if (ladder.grade > 0)
		snprintf(line, sizeof(line), "%s \xC2\xB7 GRADE %d", ladder.name, ladder.grade);
	else
		snprintf(line, sizeof(line), "%s", ladder.name);
	tracked(18.0f * u, x + 136.0f * u, top + 88.0f * u, AE_ALIGN_LEFT, 0xB8D6FFFFu, line);
	rx = x + w - 24.0f * u - 52.0f * u;
	ae_pve_art_draw_rank(1, ladder.tour_index, rx, top + 128.0f * u - 24.0f * u - 52.0f * u, 52.0f * u, 52.0f * u, 1, 1.0f);
	ae_pve_art_draw_rank(0, ladder.insignia_index, rx - 16.0f * u - 92.0f * u, top + 18.0f * u, 92.0f * u, 92.0f * u, 0, 1.0f);
	/* the service rank */
	tracked(16.0f * u, x + 24.0f * u, top + 158.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, "SERVICE RANK");
	ae_xpp_number(d->service_xp, grouped, sizeof(grouped));
	snprintf(meta, sizeof(meta), "RANK %d OF %d \xC2\xB7 TOUR %d OF %d \xC2\xB7 %s XP", ladder.rank, ladder.rank_count, ladder.tour, ladder.tour_count, grouped);
	tracked(16.0f * u, x + w - 24.0f * u, top + 158.0f * u, AE_ALIGN_RIGHT, AE_COLOR_MUTED, meta);
	bar_y = top + 184.0f * u;
	{
		float before, gain;

		ae_xpp_bar_split(d->service_xp, 0, ladder.rank_start, ladder.rank_cost, &before, &gain);
		ae_draw_rect(x + 24.0f * u, bar_y, w - 48.0f * u, 8.0f * u, 0.0f, AE_COLOR_RULE);
		ae_draw_rect(x + 24.0f * u, bar_y, (w - 48.0f * u) * before, 8.0f * u, 0.0f, AE_COLOR_ACCENT);
	}
	if (ladder.rank_cost > 0)
	{
		ae_xpp_number(ladder.rank_start + ladder.rank_cost - d->service_xp, grouped, sizeof(grouped));
		snprintf(line, sizeof(line), "%s XP TO GO", grouped);
		tracked(18.0f * u, x + 24.0f * u, top + 217.0f * u, AE_ALIGN_LEFT, AE_COLOR_TEXT, line);
		snprintf(line, sizeof(line), "NEXT: %s", ladder.next);
		tracked(18.0f * u, x + w - 24.0f * u, top + 217.0f * u, AE_ALIGN_RIGHT, AE_COLOR_MUTED, line);
	}
	else
		tracked(18.0f * u, x + 24.0f * u, top + 217.0f * u, AE_ALIGN_LEFT, AE_COLOR_TEXT, "THE LAST RANK");
	ae_draw_rect(x + 24.0f * u, top + 254.0f * u, w - 48.0f * u, u, 0.0f, AE_COLOR_RULE);
}

static void detail_draw(float u, float fx, float fy)
{
	struct ae_pve_career_data const *d = &pv.data;
	float x = fx + 1095.0f * u, w = 730.0f * u, col2 = x + 243.0f * u, col3 = x + 486.0f * u, top = fy + 176.0f * u;
	struct pvec_row const *row = pv.focus >= 0 && pv.focus < pv.row_count ? &pv.rows[pv.focus] : NULL;
	char text_a[96], text_b[96], grouped[24];

	if (!row || row->kind != ROW_ITEM)
		return;
	if (pv.section == AE_PVEC_FIREFIGHT || pv.section == AE_PVEC_CAMPAIGN)
	{
		struct ae_pvec_map const *m = &d->maps[row->index];
		int firefight = pv.section == AE_PVEC_FIREFIGHT, has = firefight ? m->has_firefight : m->has_campaign;

		snprintf(text_a, sizeof(text_a), "%s \xC2\xB7 BEST GAME", m->name);
		tracked(16.0f * u, x, top + 282.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, text_a);
		if (!has)
		{
			text(AE_FONT_BODY, 20.0f * u, x, top + 326.0f * u, AE_ALIGN_LEFT, AE_COLOR_TEXT, firefight ? "No Firefight game on this map yet." : "No mission record on this map yet.");
		}
		else if (firefight)
		{
			struct firefight_map_record const *r = &m->firefight;

			ae_cv_number(r->best_score, grouped, sizeof(grouped));
			grid_cell(u, x, top + 321.0f * u, top + 352.0f * u, "SCORE", grouped);
			ae_pvec_reached_text(r->best_set, r->best_round, r->best_wave, text_a, sizeof(text_a));
			grid_cell(u, col2, top + 321.0f * u, top + 352.0f * u, "SET \xC2\xB7 ROUND \xC2\xB7 WAVE", text_a);
			grid_cell(u, col3, top + 321.0f * u, top + 352.0f * u, "DIFFICULTY", ae_pvec_difficulty_name(r->best_difficulty));
			ae_pvec_time_text(r->best_seconds, text_a, sizeof(text_a));
			grid_cell(u, x, top + 393.0f * u, top + 424.0f * u, "TIME", text_a);
			snprintf(text_a, sizeof(text_a), "%d", (int)r->best_skulls);
			grid_cell(u, col2, top + 393.0f * u, top + 424.0f * u, "SKULLS ON", text_a);
			ae_cv_number(r->best_medals, grouped, sizeof(grouped));
			grid_cell(u, col3, top + 393.0f * u, top + 424.0f * u, "MEDALS", grouped);
		}
		else
		{
			ae_cv_number(m->camp_score, grouped, sizeof(grouped));
			grid_cell(u, x, top + 321.0f * u, top + 352.0f * u, "SCORE", grouped);
			ae_pvec_time_text(m->camp_seconds, text_a, sizeof(text_a));
			grid_cell(u, col2, top + 321.0f * u, top + 352.0f * u, "TIME", text_a);
			grid_cell(u, col3, top + 321.0f * u, top + 352.0f * u, "DIFFICULTY", ae_pvec_difficulty_name((int)m->camp_difficulty));
			snprintf(text_a, sizeof(text_a), "%ld", m->camp_skulls);
			grid_cell(u, x, top + 393.0f * u, top + 424.0f * u, "SKULLS ON", text_a);
			snprintf(text_a, sizeof(text_a), "%ld", m->camp_medals);
			grid_cell(u, col2, top + 393.0f * u, top + 424.0f * u, "MEDALS", text_a);
		}
		if (firefight)
		{
			ae_draw_rect(x, top + 462.0f * u, w, u, 0.0f, AE_COLOR_RULE);
			tracked(16.0f * u, x, top + 490.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, "ALL FIREFIGHT");
			ae_cv_number(d->ff_games, grouped, sizeof(grouped));
			grid_cell(u, x, top + 529.0f * u, top + 560.0f * u, "GAMES", grouped);
			ae_cv_number(d->ff_kills, grouped, sizeof(grouped));
			grid_cell(u, col2, top + 529.0f * u, top + 560.0f * u, "KILLS", grouped);
			ae_cv_number(d->ff_sets, grouped, sizeof(grouped));
			grid_cell(u, col3, top + 529.0f * u, top + 560.0f * u, "SETS CLEARED", grouped);
		}
		return;
	}
	if (pv.section == AE_PVEC_ACHIEVEMENTS)
	{
		struct ae_pvec_achievement const *a = &d->ach[row->index];
		int each, skull_total = 0, skull_earned = 0;

		tracked(16.0f * u, x, top + 282.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, "ACHIEVEMENT");
		tracked(16.0f * u, x + w, top + 282.0f * u, AE_ALIGN_RIGHT, a->earned ? AE_COLOR_ACCENT : AE_COLOR_MUTED, a->earned ? "EARNED" : "NOT YET");
		text(AE_FONT_ROW, 36.0f * u, x, top + 330.0f * u, AE_ALIGN_LEFT, AE_COLOR_TITLE, a->title);
		wrapped(u, x, top + 376.0f * u, w, 20.0f, AE_COLOR_TEXT, a->description);
		snprintf(text_a, sizeof(text_a), "%d POINTS", a->points);
		tracked(18.0f * u, x, top + 412.0f * u, AE_ALIGN_LEFT, AE_COLOR_ACCENT, text_a);
		ae_draw_rect(x, top + 462.0f * u, w, u, 0.0f, AE_COLOR_RULE);
		tracked(16.0f * u, x, top + 490.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, "ALL ACHIEVEMENTS");
		for (each = 0; each < d->ach_count; each++)
			if (d->ach[each].group == AE_PVEC_GROUP_SKULLS)
			{
				skull_total++;
				skull_earned += d->ach[each].earned;
			}
		snprintf(text_a, sizeof(text_a), "%d OF %d", d->ach_earned, d->ach_count);
		grid_cell(u, x, top + 529.0f * u, top + 560.0f * u, "EARNED", text_a);
		snprintf(text_a, sizeof(text_a), "%d", d->ach_points);
		grid_cell(u, col2, top + 529.0f * u, top + 560.0f * u, "POINTS", text_a);
		snprintf(text_a, sizeof(text_a), "%d OF %d", skull_earned, skull_total);
		grid_cell(u, col3, top + 529.0f * u, top + 560.0f * u, "SKULLS FOUND", text_a);
		return;
	}
	{
		struct ae_pvec_challenge const *c = &d->chal[row->index];
		int each, today_done = 0, today_total = 0, week_done = 0, week_total = 0;
		long open_xp = 0;
		float fraction = c->target > 0 ? (float)c->progress / (float)c->target : 0.0f;

		snprintf(text_a, sizeof(text_a), "%s \xC2\xB7 FIREFIGHT AND CAMPAIGN", c->weekly ? "THIS WEEK" : "TODAY");
		tracked(16.0f * u, x, top + 282.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, text_a);
		ae_xpp_number(c->xp, grouped, sizeof(grouped));
		snprintf(text_a, sizeof(text_a), "%s XP", grouped);
		tracked(16.0f * u, x + w, top + 282.0f * u, AE_ALIGN_RIGHT, AE_COLOR_ACCENT, text_a);
		text(AE_FONT_ROW, 36.0f * u, x, top + 330.0f * u, AE_ALIGN_LEFT, AE_COLOR_TITLE, c->title);
		wrapped(u, x, top + 376.0f * u, w, 20.0f, AE_COLOR_TEXT, c->description);
		if (fraction > 1.0f)
			fraction = 1.0f;
		ae_draw_rect(x, top + 408.0f * u, w, 8.0f * u, 0.0f, AE_COLOR_RULE);
		ae_draw_rect(x, top + 408.0f * u, w * fraction, 8.0f * u, 0.0f, AE_COLOR_ACCENT);
		ae_pvec_counter_text(c->progress > c->target ? c->target : c->progress, c->target, text_a, sizeof(text_a));
		tracked(18.0f * u, x, top + 440.0f * u, AE_ALIGN_LEFT, AE_COLOR_TEXT, text_a);
		if (c->done)
			snprintf(text_b, sizeof(text_b), "DONE");
		else
		{
			ae_xpp_number(c->target - c->progress, grouped, sizeof(grouped));
			snprintf(text_b, sizeof(text_b), "%s TO GO", grouped);
		}
		tracked(18.0f * u, x + w, top + 440.0f * u, AE_ALIGN_RIGHT, AE_COLOR_MUTED, text_b);
		for (each = 0; each < d->chal_count; each++)
		{
			if (d->chal[each].weekly)
			{
				week_total++;
				week_done += d->chal[each].done;
			}
			else
			{
				today_total++;
				today_done += d->chal[each].done;
			}
			if (!d->chal[each].done)
				open_xp += d->chal[each].xp;
		}
		ae_draw_rect(x, top + 462.0f * u, w, u, 0.0f, AE_COLOR_RULE);
		tracked(16.0f * u, x, top + 490.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, "DONE");
		snprintf(text_a, sizeof(text_a), "%d OF %d", today_done, today_total);
		grid_cell(u, x, top + 529.0f * u, top + 560.0f * u, "TODAY", text_a);
		snprintf(text_a, sizeof(text_a), "%d OF %d", week_done, week_total);
		grid_cell(u, col2, top + 529.0f * u, top + 560.0f * u, "THIS WEEK", text_a);
		ae_xpp_number(open_xp, grouped, sizeof(grouped));
		grid_cell(u, col3, top + 529.0f * u, top + 560.0f * u, "XP STILL TO EARN", grouped);
	}
}

static char const *help_text(void)
{
	switch (pv.section)
	{
	case AE_PVEC_FIREFIGHT:
		return "Service rank: 42 ranks over 11 tours, from campaign, Firefight, multiplayer and challenge XP; never lost. Kept on this PC.";
	case AE_PVEC_CAMPAIGN:
		return "The ten missions: your best score, time and difficulty on each. Kept on this PC.";
	case AE_PVEC_ACHIEVEMENTS:
		return "Achievements are earned on this PC; using a DEV MODE command stops them for that game.";
	default:
		return "New challenges every day and every week, the same for every player; they come from the date, nothing is downloaded.";
	}
}

static void pv_draw(struct ae_screen *screen)
{
	struct ae_flow_screen *flow = &pv.flow;
	float u, fx, fy;
	char crumb[32];

	(void)screen;
	ae_flow_full_density(flow);
	u = flow->frame.unit < 1.0f ? flow->frame.unit : 1.0f;
	/* (designed on 1920 x 1080: a narrower frame scales the content under the title's rule down, anchored at the rule) */
	if (flow->frame.rect.width < 1920.0f * u)
		u = flow->frame.rect.width / 1920.0f;
	fx = flow->frame.rect.x + (flow->frame.rect.width - 1920.0f * u) * 0.5f;
	fy = flow->frame.rect.y + 156.0f * (1.0f - u);
	snprintf(crumb, sizeof(crumb), "PLAYER %d", (int)pv.player + 1);
	ae_flow_title(flow, "PVE CAREER", crumb);
	snprintf(pv.tab_label[2], sizeof(pv.tab_label[2]), "ACHIEVEMENTS %d/%d", pv.data.ach_earned, pv.data.ach_count);
	chips_draw(u, fx, fy);
	if (!pv.data.have_profile)
	{
		text(AE_FONT_ROW, 26.0f * u, fx + 96.0f * u, fy + 330.0f * u, AE_ALIGN_LEFT, AE_COLOR_TITLE, "PLAYING AS A GUEST");
		text(AE_FONT_BODY, 20.0f * u, fx + 96.0f * u, fy + 372.0f * u, AE_ALIGN_LEFT, AE_COLOR_TEXT, "A guest has no PvE career.");
	}
	else
	{
		list_draw(u, fx, fy);
		card_draw(u, fx, fy);
		detail_draw(u, fx, fy);
		if (pv.section == AE_PVEC_FIREFIGHT && !pv.data.maps[0].has_firefight)
		{
			int any = 0, each;

			for (each = 0; each < AE_PVEC_MAPS; each++)
				any |= pv.data.maps[each].has_firefight;
			if (!any)
				text(AE_FONT_BODY, 20.0f * u, fx + 1095.0f * u, fy + 600.0f * u, AE_ALIGN_LEFT, AE_COLOR_MUTED, "No Firefight game yet.");
		}
	}
	ae_draw_rect(fx + 96.0f * u, fy + 902.0f * u, 1728.0f * u, u, 0.0f, AE_COLOR_RULE);
	text(AE_FONT_BODY, 21.0f * u, fx + 96.0f * u, fy + 924.0f * u, AE_ALIGN_LEFT, AE_COLOR_TEXT, help_text());
	flow->prompt_count = 0;
	flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_B, ae_string(AE_STR_BACK), AE_ACTION_BACK);
	flow->prompts[flow->prompt_count] = ae_flow_prompt(AE_BUTTON_LEFT_SHOULDER, "Section", AE_ACTION_TAB_PREVIOUS);
	flow->prompts[flow->prompt_count++].pair = 1;
	flow->prompts[flow->prompt_count] = ae_flow_prompt(AE_BUTTON_LEFT_TRIGGER, pv.section == AE_PVEC_FIREFIGHT || pv.section == AE_PVEC_CAMPAIGN ? "Page" : "Group",
		AE_ACTION_PAGE_UP);
	flow->prompts[flow->prompt_count++].pair = 1;
	ae_flow_draw_prompts(flow);
}

static struct ae_screen_class const pv_class =
{
	.name = "pve_career", .leave = pv_leave, .handle = pv_handle, .draw = pv_draw, .pointer = pv_pointer,
};

int ae_screen_pve_career_open(short local_player, int sample)
{
	int each;

	if (pv.on_stack && ae_ui_holds(&pv))
		return 0;
	memset(&pv, 0, sizeof(pv));
	pv.player = local_player < 0 || local_player > 3 ? 0 : local_player;
	if (sample == 2)
	{
		/* (DEV MODE: a profile with no record: every value a dash) */
		memset(&pv.data, 0, sizeof(pv.data));
		pv.data.sample = 1;
		pv.data.have_profile = 1;
		snprintf(pv.data.name, sizeof(pv.data.name), "Spartan117");
		ae_glue_pve_career_sample(&pv.data);
		memset(pv.data.maps, 0, sizeof(pv.data.maps));
		{
			struct ae_pve_career_data fresh;

			ae_glue_pve_career_sample(&fresh);
			for (each = 0; each < AE_PVEC_MAPS; each++)
			{
				snprintf(pv.data.maps[each].key, sizeof(pv.data.maps[each].key), "%s", fresh.maps[each].key);
				snprintf(pv.data.maps[each].name, sizeof(pv.data.maps[each].name), "%s", fresh.maps[each].name);
			}
		}
		pv.data.ach_earned = pv.data.ach_points = 0;
		for (each = 0; each < pv.data.ach_count; each++)
			pv.data.ach[each].earned = 0;
		pv.data.ff_games = pv.data.ff_kills = pv.data.ff_sets = 0;
		pv.data.service_xp = 0;
		pv.data.chal_count = 0;
	}
	else if (sample)
		ae_glue_pve_career_sample(&pv.data);
	else
		ae_glue_pve_career_read(pv.player, &pv.data);
	for (each = 0; each < AE_PVEC_SECTIONS; each++)
	{
		snprintf(pv.tab_label[each], sizeof(pv.tab_label[each]), "%s", SECTION_NAMES[each]);
	}
	pv.flow.hit_rows = HIT_ROWS;
	pv.flow.hit_prompts = HIT_PROMPTS;
	section_set(open_section >= 0 && open_section < AE_PVEC_SECTIONS ? open_section : 0);
	open_section = 0;
	if (!ae_ui_push(&pv_class, AE_OWNER_ANY, &pv))
		return 0;
	pv.on_stack = 1;
	platform_log("ae pve career: open (player %d, %s)", (int)pv.player + 1, SECTION_NAMES[pv.section]);
	return 1;
}

void ae_screen_pve_career_section(int section)
{
	open_section = section;
}

void ae_screen_pve_career_close(void)
{
	pv.on_stack = 0;
	(void)ae_ui_remove(&pv);
}
