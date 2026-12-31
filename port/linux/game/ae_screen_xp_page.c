/*
AE_SCREEN_XP_PAGE.C

See ae_screen_xp_page.h. Layout (the approved mockups 20-26, u = 1 layout unit at 1080, UI SCALE up to 100 %): the page's flat
background, the column at 154 .. 914 (title, game line, player, the XP lines, the total), the panel at 1100 .. 1740 from y 274.
*/

#include <stdio.h>
#include <string.h>

#include "cseries.h"
#include "../src/ae_draw.h"
#include "../src/ae_layout.h"
#include "ae_career_draw.h"
#include "ae_career_view_rules.h"
#include "ae_hooks.h"
#include "ae_pve_art.h"
#include "ae_screen_career.h"
#include "ae_screen_pve_career.h"
#include "ae_screen_xp_page.h"
#include "ae_sound.h"
#include "ae_style.h"
#include "ae_test_hooks.h"
#include "ae_ui.h"
#include "ae_widgets.h"
#include "ae_xp_page.h"

void platform_log(char const *format, ...);

enum
{
	XP_PAGE_HIT = 0x77A0,
	HIT_PROMPTS = XP_PAGE_HIT + 1,
	PANEL_INSET = 29,
	INPUT_WAIT_MS = 250
};

#define PAGE_BACKDROP 0x04070AFFu
#define PAGE_ROW 0x131921FFu
#define PANEL_TRACK 0x394047FFu
#define NAVY 0x0F171EFFu

/* one seat's page: its data, its place on the ladders, its count and beat, its prompts and the pane it was last drawn in */
struct xp_seat
{
	struct ae_xp_page_data data;
	struct ae_xp_ladder before, end;
	int promoted, tour_up;
	/* A pressed while counting: the end state at once; continued: this seat's A after the count */
	int skipped, continued;
	int beat_played;
	unsigned long beat_ms;
	/* DEV MODE: the beat held at this many ms in (0: it runs) */
	unsigned long beat_hold_ms;
	struct ae_prompt prompts[3];
	short prompt_count;
	struct ae_rect pane;
};

enum { SEATS = 4 };

static struct
{
	struct xp_seat seat[SEATS];
	int seats;
	unsigned long open_ms;
	void (*on_continue)(void);
	struct ae_density density;
	int on_stack;
} page;

static struct ae_screen_class const page_class;
/* DEV MODE: the next page opens in its end state (the count over, the beat played) */
static int settled_next, settled_in_beat;

static unsigned int with_alpha(unsigned int rgba, float alpha)
{
	unsigned int a = (unsigned int)((float)(rgba & 0xFF) * (alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha) + 0.5f);

	return (rgba & 0xFFFFFF00u) | a;
}

static float cap_top(int font, float size, float center)
{
	return center - ae_draw_cap_height(font, size) * 0.5f;
}

static int reduced(void)
{
	return ae_settings_reduce_motion() ? 1 : 0;
}

static void count_now(struct xp_seat const *q, struct ae_xpp_count *count)
{
	long xp[AE_XPP_ROWS];
	int each;

	for (each = 0; each < q->data.row_count; each++)
		xp[each] = q->data.rows[each].xp;
	ae_xpp_count_at(xp, q->data.row_count, ae_motion_now() - page.open_ms, q->skipped || reduced(), count);
}

/* the seat of a local player's input: a page of one seat takes anyone's; several take each their own (-1: none) */
static int seat_of_player(short player)
{
	int each;

	if (page.seats == 1)
		return 0;
	for (each = 0; each < page.seats; each++)
		if (page.seat[each].data.local == player)
			return each;
	return -1;
}

/* ---------- input */

static void go_continue(void)
{
	void (*next)(void) = page.on_continue;

	platform_log("ae xp page: continue");
	ae_sound_request(AE_SOUND_FORWARD, 0);
	page.on_stack = 0;
	ae_ui_remove(&page);
	if (next)
		next();
}

static int page_handle(struct ae_screen *screen, struct ae_event const *event)
{
	struct ae_xpp_count count;
	struct xp_seat *q;
	int index = seat_of_player(event->player), each, all;

	(void)screen;
	if (index < 0)
		return 1;
	q = &page.seat[index];
	/* (the press that opened the page is not its first: input waits 250 ms) */
	if (ae_motion_now() - page.open_ms < INPUT_WAIT_MS)
		return 1;
	count_now(q, &count);
	switch (event->action)
	{
	case AE_ACTION_ACCEPT:
	case AE_ACTION_START:
		if (q->continued)
			return 1;
		if (ae_xpp_press(!count.finished) == AE_XPP_PRESS_SKIP)
		{
			q->skipped = 1;
			ae_sound_request(AE_SOUND_CURSOR, 0);
			platform_log("ae xp page: skipped");
			return 1;
		}
		q->continued = 1;
		/* (the page goes when every seat has gone on) */
		for (each = 0, all = 1; each < page.seats; each++)
			all &= page.seat[each].continued;
		if (all)
			go_continue();
		else
			ae_sound_request(AE_SOUND_FORWARD, 0);
		return 1;
	case AE_ACTION_Y:
		if (!count.finished || q->continued)
			return 1;
		if (q->data.kind == AE_XP_PAGE_PVE ? ae_screen_pve_career_open(q->data.local, 0) : ae_screen_career_open(NULL, q->data.local, NULL))
			ae_sound_request(AE_SOUND_FORWARD, 0);
		return 1;
	default:
		/* (B and the rest do nothing here: the page is a step, not a dialog) */
		return 1;
	}
}

static void page_pointer(struct ae_screen *screen, struct ae_pointer const *pointer)
{
	struct ae_event event;
	int each;

	for (each = 0; each < page.seats; each++)
	{
		struct xp_seat *q = &page.seat[each];

		if (ae_prompts_pointer(q->prompts, q->prompt_count, pointer, (short)(HIT_PROMPTS + 4 * each), &event))
		{
			event.player = page.seats == 1 ? event.player : q->data.local;
			page_handle(screen, &event);
			return;
		}
	}
	if (pointer->left_clicks)
	{
		/* (a click is A: of the seat whose pane it is in, or of the only seat) */
		for (each = 0; each < page.seats; each++)
		{
			struct ae_rect const *r = &page.seat[each].pane;

			if (page.seats == 1 || (pointer->x >= r->x && pointer->x < r->x + r->width && pointer->y >= r->y && pointer->y < r->y + r->height))
			{
				event.action = AE_ACTION_ACCEPT;
				event.player = page.seat[each].data.local;
				event.repeat = 0;
				page_handle(screen, &event);
				return;
			}
		}
	}
}

static void page_update(struct ae_screen *screen)
{
	int each;

	(void)screen;
	for (each = 0; each < page.seats; each++)
	{
		struct xp_seat *q = &page.seat[each];
		struct ae_xpp_count count;

		count_now(q, &count);
		if (ae_xpp_beat_due(q->promoted, count.finished, &q->beat_played))
		{
			q->beat_ms = ae_motion_now();
			ae_sound_request(AE_SOUND_FORWARD, 0);
			platform_log("ae xp page: rank up beat (seat %d)", (int)q->data.local + 1);
			ae_test_capture("xp_beat", 600);
		}
	}
}

static void page_leave(struct ae_screen *screen)
{
	(void)screen;
	page.on_stack = 0;
	ae_pve_art_forget();
}

/* ---------- drawing */

static void text(int font, float size, float x, float cy, int align, unsigned int color, char const *value)
{
	ae_draw_text(font, size, x, cap_top(font, size, cy), align, color, value);
}

static void tracked(float size, float tracking, float x, float cy, int align, unsigned int color, char const *value)
{
	ae_draw_text_tracked(AE_FONT_BODY, size, tracking, x, cap_top(AE_FONT_BODY, size, cy), align, color, value);
}

/* the number and its XP at the right edge `right`, centred on cy */
static void xp_value(float s, float right, float cy, int font_size, unsigned int color, unsigned int unit_color, float unit_size,
	char const *number)
{
	float unit_w = ae_draw_text_tracked_width(AE_FONT_BODY, unit_size * s, 0.08f, "XP");

	tracked(unit_size * s, 0.08f, right, cy + 3.0f * s, AE_ALIGN_RIGHT, unit_color, "XP");
	text(AE_FONT_ROW, (float)font_size * s, right - unit_w - 8.0f * s, cy, AE_ALIGN_RIGHT, color, number);
}

static void rows_draw(struct xp_seat const *q, float s, float x, float top, struct ae_xpp_count const *count)
{
	int index;

	for (index = 0; index < q->data.row_count; index++)
	{
		struct ae_xp_page_row const *row = &q->data.rows[index];
		float y = top + (float)index * 69.0f * s, cy = y + 31.0f * s, w = 760.0f * s, right = x + w - 24.0f * s, label_w;
		int done = index < count->rows_done, now = index == count->row_now, pending = !done && !now;
		float alpha = pending ? AE_DISABLED_ROW_ALPHA : 1.0f;
		char number[32], grouped[24], extra[32];

		ae_draw_rect(x, y, w, 62.0f * s, 0.0f, with_alpha(PAGE_ROW, pending ? 0.6f : 1.0f));
		if (now)
			ae_draw_rect(x, y, 4.0f * s, 62.0f * s, 0.0f, AE_COLOR_ACCENT);
		text(AE_FONT_ROW, 24.0f * s, x + 24.0f * s, cy, AE_ALIGN_LEFT, pending ? AE_COLOR_MUTED : AE_COLOR_TITLE, row->label);
		label_w = ae_draw_text_width(AE_FONT_ROW, 24.0f * s, row->label);
		if (row->count > 0 && !pending)
		{
			ae_cv_number(row->count, grouped, sizeof(grouped));
			snprintf(extra, sizeof(extra), "\xC3\x97 %s", grouped);
			text(AE_FONT_BODY, 18.0f * s, x + 24.0f * s + label_w + 12.0f * s, cy + 1.0f * s, AE_ALIGN_LEFT, AE_COLOR_MUTED, extra);
		}
		else if (row->challenge && !pending)
			tracked(15.0f * s, 0.1f, x + 24.0f * s + label_w + 12.0f * s, cy + 1.0f * s, AE_ALIGN_LEFT, AE_COLOR_ACCENT, "CHALLENGE DONE");
		if (pending)
		{
			text(AE_FONT_ROW, 30.0f * s, right, cy, AE_ALIGN_RIGHT, AE_COLOR_MUTED, "\xE2\x80\xA6");
			continue;
		}
		{
			long shown = now ? (long)((float)row->xp * count->row_fraction) : row->xp;

			ae_xpp_number(shown, grouped, sizeof(grouped));
			snprintf(number, sizeof(number), "+%s", grouped);
			xp_value(s, right, cy, 30, AE_COLOR_ACCENT, AE_COLOR_MUTED, 16.0f, number);
		}
	}
}

static void panel_draw(struct xp_seat const *q, float s, float x, float top, float bottom, struct ae_xpp_count const *count)
{
	float w = 640.0f * s, inner_x = x + PANEL_INSET * s, inner_w = w - 2.0f * PANEL_INSET * s, right = inner_x + inner_w;
	struct ae_xpp_beat beat;
	struct ae_xp_ladder at;
	long now_xp = q->data.start_xp + count->counted;
	int art = q->end.insignia_image != 0 || q->before.insignia_image != 0, chip = 0, beat_on = 0;
	float cy, bar_y, before_part, gain_part, band = 0.0f, art_alpha = 1.0f, art_scale = 1.0f;
	char tour[24], meta[48], up[96], grouped[24], line[96];
	struct ae_xp_ladder const *ladder;

	ae_xp_ladder_at(q->data.kind, now_xp, &at);
	/* (the picture is drawn for the rank shown now; the end ladder holds the art of the last) */
	ladder = &at;
	memset(&beat, 0, sizeof(beat));
	if (q->promoted && q->beat_played && count->finished)
	{
		if (reduced())
			chip = 1;
		else
		{
			ae_xpp_beat_at(q->beat_hold_ms ? q->beat_hold_ms : ae_motion_now() - q->beat_ms, &beat);
			beat_on = beat.active;
			chip = !beat.active;
			band = beat.band;
			art_alpha = beat.art;
			art_scale = beat.scale;
		}
	}
	ae_draw_rect(x, top, w, bottom - top, 0.0f, PAGE_ROW);
	ae_draw_rect(x, top, w, (4.0f + 52.0f * band) * s, 0.0f, AE_COLOR_ACCENT);
	snprintf(tour, sizeof(tour), "TOUR %d OF %d", ladder->tour, ladder->tour_count);
	if (band > 0.02f)
	{
		float a = band;

		text(AE_FONT_ROW, 26.0f * s, inner_x, top + 28.0f * s, AE_ALIGN_LEFT, with_alpha(NAVY, a), q->tour_up && beat_on ? "TOUR UP" : "RANK UP");
		tracked(18.0f * s, 0.09f, right, top + 28.0f * s, AE_ALIGN_RIGHT, with_alpha(NAVY, a), tour);
	}
	else
	{
		tracked(18.0f * s, 0.09f, inner_x, top + 46.0f * s, AE_ALIGN_LEFT, AE_COLOR_MUTED, ladder->label);
		tracked(18.0f * s, 0.09f, right, top + 46.0f * s, AE_ALIGN_RIGHT, AE_COLOR_MUTED, tour);
	}
	if (art)
	{
		float box_h = 168.0f * s, box_w = 150.0f * s, ax = inner_x, ay = top + 70.0f * s;
		float grow_w = (art_scale - 1.0f) * box_w * 0.5f, grow_h = (art_scale - 1.0f) * box_h * 0.5f;
		float shield = 72.0f * s;

		if (ladder->insignia_index >= 0)
		{
			/* (his insignia, cropped to its ink, in a 150 x 168 box; the shield 72 tall by it, bottom aligned) */
			ae_pve_art_draw_rank(0, ladder->insignia_index, ax - grow_w, ay - grow_h, box_w * art_scale, box_h * art_scale, 0, art_alpha);
			ae_pve_art_draw_rank(1, ladder->tour_index, ax + box_w + 24.0f * s - grow_w, ay + box_h - shield - grow_h, shield * art_scale,
				shield * art_scale, 1, art_alpha);
		}
		else
		{
			if (ladder->insignia_image)
				ae_draw_image(ladder->insignia_image, ax - grow_w, ay - grow_h, box_w * art_scale, box_w * art_scale, with_alpha(0xFFFFFFFFu, art_alpha));
			if (ladder->tour_image)
				ae_draw_image(ladder->tour_image, ax + box_w + 24.0f * s - grow_w, ay + box_w - shield - grow_h - 18.0f * s, shield * art_scale,
					shield * art_scale, with_alpha(0xFFFFFFFFu, art_alpha));
		}
		cy = ay + box_h + 34.0f * s;
	}
	else
		cy = top + 92.0f * s;
	{
		float size = (art ? 40.0f : 52.0f) * s;
		char fitted[48];

		while (size > 20.0f * s && ae_draw_text_width(AE_FONT_ROW, size, ladder->name) > inner_w)
			size -= 2.0f * s;
		ae_fit_text(AE_FONT_ROW, size, ladder->name, inner_w, fitted, sizeof(fitted));
		text(AE_FONT_ROW, size, inner_x, cy, AE_ALIGN_LEFT, AE_COLOR_TITLE, fitted);
	}
	cy += 38.0f * s;
	ae_xpp_meta_text(ladder->grade, ladder->rank, ladder->rank_count, meta, sizeof(meta));
	tracked(18.0f * s, 0.09f, inner_x, cy, AE_ALIGN_LEFT, AE_COLOR_MUTED, meta);
	if (q->promoted)
	{
		char from[64];

		cy += 40.0f * s;
		if (q->before.grade > 0)
			snprintf(from, sizeof(from), "%s (Grade %d)", q->before.name, q->before.grade);
		else
			snprintf(from, sizeof(from), "%s", q->before.name);
		{
			int at_ = 0;

			/* (the name as a title: first letters upper, the rest lower) */
			for (; from[at_]; at_++)
				if (at_ > 0 && from[at_] >= 'A' && from[at_] <= 'Z' && from[at_ - 1] != ' ' && from[at_ - 1] != '(')
					from[at_] = (char)(from[at_] + 32);
		}
		ae_xpp_up_text(ae_xpp_ranks_passed(q->before.index, ladder->index), from, up, sizeof(up));
		if (chip)
		{
			float chip_w = ae_draw_text_tracked_width(AE_FONT_ROW, 15.0f * s, 0.08f, "RANK UP") + 16.0f * s;

			ae_draw_rect(inner_x, cy - 11.0f * s, chip_w, 22.0f * s, 0.0f, AE_COLOR_ACCENT);
			ae_draw_text_tracked(AE_FONT_ROW, 15.0f * s, 0.08f, inner_x + 8.0f * s, cap_top(AE_FONT_ROW, 15.0f * s, cy), AE_ALIGN_LEFT, NAVY, "RANK UP");
			text(AE_FONT_BODY, 17.0f * s, inner_x + chip_w + 12.0f * s, cy, AE_ALIGN_LEFT, AE_COLOR_TEXT, up);
		}
		else if (beat_on)
		{
			char upper[96];
			int at_;

			for (at_ = 0; up[at_] && at_ < (int)sizeof(upper) - 1; at_++)
				upper[at_] = up[at_] >= 'a' && up[at_] <= 'z' ? (char)(up[at_] - 32) : up[at_];
			upper[at_] = 0;
			snprintf(line, sizeof(line), "UP %s", upper);
			tracked(18.0f * s, 0.09f, inner_x, cy, AE_ALIGN_LEFT, AE_COLOR_ACCENT, line);
		}
		bar_y = cy + 30.0f * s;
	}
	else
		bar_y = cy + 22.0f * s;
	/* the bar: the XP before this game (muted) and this game's (accent) */
	ae_xpp_bar_split(q->data.start_xp, count->counted, ladder->rank_start, ladder->rank_cost, &before_part, &gain_part);
	ae_draw_rect(inner_x, bar_y, inner_w, 10.0f * s, 0.0f, PANEL_TRACK);
	ae_draw_rect(inner_x, bar_y, inner_w * before_part, 10.0f * s, 0.0f, AE_COLOR_MUTED);
	ae_draw_rect(inner_x + inner_w * before_part, bar_y, inner_w * gain_part, 10.0f * s, 0.0f, AE_COLOR_ACCENT);
	cy = bar_y + 10.0f * s + 30.0f * s;
	if (ladder->rank_cost > 0)
	{
		long to_go = ladder->rank_start + ladder->rank_cost - now_xp;

		ae_xpp_number(to_go < 0 ? 0 : to_go, grouped, sizeof(grouped));
		snprintf(line, sizeof(line), "%s XP TO GO", grouped);
		tracked(18.0f * s, 0.09f, inner_x, cy, AE_ALIGN_LEFT, AE_COLOR_TEXT, line);
		snprintf(line, sizeof(line), "NEXT: %s", ladder->next);
		tracked(18.0f * s, 0.09f, right, cy, AE_ALIGN_RIGHT, AE_COLOR_MUTED, line);
	}
	else
	{
		tracked(18.0f * s, 0.09f, inner_x, cy, AE_ALIGN_LEFT, AE_COLOR_TEXT, "THE LAST RANK");
		tracked(18.0f * s, 0.09f, right, cy, AE_ALIGN_RIGHT, AE_COLOR_MUTED, "XP KEEPS COUNTING");
	}
	if (before_part > 0.0f && gain_part > 0.0f)
	{
		float lx = inner_x, ly = cy + 35.0f * s;

		ae_draw_rect(lx, ly - 4.5f * s, 15.0f * s, 9.0f * s, 0.0f, AE_COLOR_MUTED);
		tracked(15.0f * s, 0.09f, lx + 24.0f * s, ly, AE_ALIGN_LEFT, AE_COLOR_MUTED, "BEFORE THIS GAME");
		{
			float next_x = lx + 24.0f * s + ae_draw_text_tracked_width(AE_FONT_BODY, 15.0f * s, 0.09f, "BEFORE THIS GAME") + 24.0f * s;

			ae_draw_rect(next_x, ly - 4.5f * s, 15.0f * s, 9.0f * s, 0.0f, AE_COLOR_ACCENT);
			tracked(15.0f * s, 0.09f, next_x + 24.0f * s, ly, AE_ALIGN_LEFT, AE_COLOR_MUTED, "THIS GAME");
		}
	}
	/* the lifetime columns at the foot */
	{
		int col;

		ae_draw_rect(inner_x, bottom - 82.0f * s, inner_w, s, 0.0f, AE_COLOR_RULE);
		for (col = 0; col < 3; col++)
		{
			tracked(15.0f * s, 0.09f, inner_x + (float)col * 200.0f * s, bottom - 60.0f * s, AE_ALIGN_LEFT, AE_COLOR_MUTED, q->data.life_label[col]);
			text(AE_FONT_ROW, 22.0f * s, inner_x + (float)col * 200.0f * s, bottom - 30.0f * s, AE_ALIGN_LEFT, AE_COLOR_TEXT, q->data.life_value[col]);
		}
	}
}

static void seat_draw(struct xp_seat *q, int index, struct ae_rect const *pane, float layout_height, float scale)
{
	struct ae_xpp_count count;
	float s = scale < 1.0f ? scale : 1.0f, fx, fy, foot;
	float rows_top, rows_end, panel_top, panel_bottom, total_rule, cy;
	char grouped[24], number[32];
	int art;

	/* (the page is designed on 1920 x 1080: a smaller pane scales it down whole, centred in it) */
	if (pane->width < 1920.0f * s)
		s = pane->width / 1920.0f;
	if (pane->height < 1080.0f * s)
		s = pane->height / 1080.0f;
	fx = pane->x + (pane->width - 1920.0f * s) * 0.5f;
	fy = pane->y + (pane->height - 1080.0f * s) * 0.5f;
	q->pane = *pane;
	foot = fy + 984.0f * s;
	count_now(q, &count);
	/* the title, the game, the player */
	text(AE_FONT_TITLE, 72.0f * s, fx + 154.0f * s, fy + 127.0f * s, AE_ALIGN_LEFT, AE_COLOR_TITLE, q->data.title);
	tracked(18.0f * s, 0.09f, fx + 154.0f * s, fy + 180.0f * s, AE_ALIGN_LEFT, AE_COLOR_MUTED, q->data.subtitle);
	if (q->data.have_emblem)
	{
		int image = ae_pve_art_emblem_image(&q->data.emblem);

		if (image)
			ae_draw_image(image, fx + 154.0f * s, fy + 210.0f * s, 32.0f * s, 32.0f * s, 0xFFFFFFFFu);
	}
	text(AE_FONT_ROW, 24.0f * s, fx + (q->data.have_emblem ? 154.0f + 44.0f : 154.0f) * s, fy + 226.0f * s, AE_ALIGN_LEFT, AE_COLOR_TITLE, q->data.name);
	ae_draw_rect(fx + 154.0f * s, fy + 259.0f * s, 760.0f * s, s, 0.0f, AE_COLOR_RULE);
	rows_top = fy + 274.0f * s;
	rows_draw(q, s, fx + 154.0f * s, rows_top, &count);
	rows_end = rows_top + (float)q->data.row_count * 69.0f * s - 7.0f * s;
	art = q->end.insignia_image != 0 || q->before.insignia_image != 0;
	panel_top = rows_top;
	/* (without the rank pictures the panel is as tall as its text: the name, the rank, RANK UP's line, the bar and its two
	lines, then the lifetime columns: panel_draw) */
	panel_bottom = art ? fy + 884.0f * s : panel_top + (q->promoted ? 384.0f : 336.0f) * s;
	if (panel_bottom < rows_end + 80.0f * s)
		panel_bottom = rows_end + 80.0f * s;
	/* the total: anchored to the panel's foot */
	total_rule = panel_bottom - 72.0f * s;
	ae_draw_rect(fx + 154.0f * s, total_rule, 760.0f * s, s, 0.0f, AE_COLOR_RULE);
	cy = total_rule + 36.0f * s;
	tracked(18.0f * s, 0.09f, fx + 178.0f * s, cy, AE_ALIGN_LEFT, AE_COLOR_MUTED, "XP EARNED");
	ae_xpp_number(count.counted, grouped, sizeof(grouped));
	snprintf(number, sizeof(number), "+%s", grouped);
	xp_value(s, fx + 890.0f * s, cy, 44, AE_COLOR_TITLE, AE_COLOR_MUTED, 18.0f, number);
	if (q->data.also_service_xp > 0 && count.finished)
	{
		char line[120];

		ae_xpp_number(q->data.also_service_xp, grouped, sizeof(grouped));
		snprintf(line, sizeof(line), "Also +%s SERVICE XP (the campaign and Firefight rank): see PvE career.", grouped);
		text(AE_FONT_BODY, 16.0f * s, fx + 178.0f * s, panel_bottom + 22.0f * s, AE_ALIGN_LEFT, AE_COLOR_MUTED, line);
	}
	panel_draw(q, s, fx + 1100.0f * s, panel_top, panel_bottom, &count);
	/* the prompts (a seat that has gone on waits for the others) */
	q->prompt_count = 0;
	if (q->continued)
	{
		text(AE_FONT_BODY, 18.0f * s, fx + 154.0f * s, foot, AE_ALIGN_LEFT, AE_COLOR_MUTED, "Waiting for the other players");
		return;
	}
	q->prompts[q->prompt_count].button = AE_BUTTON_A;
	q->prompts[q->prompt_count].label = count.finished ? "Continue" : "Skip";
	q->prompts[q->prompt_count].key = NULL;
	q->prompts[q->prompt_count].pair = 0;
	q->prompts[q->prompt_count++].action = AE_ACTION_ACCEPT;
	if (count.finished)
	{
		q->prompts[q->prompt_count].button = AE_BUTTON_Y;
		q->prompts[q->prompt_count].label = q->data.kind == AE_XP_PAGE_PVE ? "PvE career" : "Career";
		q->prompts[q->prompt_count].key = NULL;
		q->prompts[q->prompt_count].pair = 0;
		q->prompts[q->prompt_count++].action = AE_ACTION_Y;
	}
	ae_widget_prompts(&page.density, fx + 154.0f * s, foot, q->prompts, q->prompt_count, NULL, fx + 1754.0f * s, -1,
		(short)(HIT_PROMPTS + 4 * index));
	(void)layout_height;
}

/* ---------- the compact pane of a split screen (no per-line breakdown; every text 15 u or more, a quarter pane is 960 x 540) */

/* the beat of a seat that is over the count: whether the chip stands, the beat is on, the band's growth and the new picture's opacity and scale */
static void beat_state(struct xp_seat const *q, struct ae_xpp_count const *count, int *chip, int *beat_on, float *band, float *alpha, float *scale)
{
	struct ae_xpp_beat beat;

	*chip = *beat_on = 0;
	*band = 0.0f;
	*alpha = *scale = 1.0f;
	if (!q->promoted || !q->beat_played || !count->finished)
		return;
	if (reduced())
	{
		*chip = 1;
		return;
	}
	ae_xpp_beat_at(q->beat_hold_ms ? q->beat_hold_ms : ae_motion_now() - q->beat_ms, &beat);
	*beat_on = beat.active;
	*chip = !beat.active;
	*band = beat.band;
	*alpha = beat.art;
	*scale = beat.scale;
}

static void seat_draw_compact(struct xp_seat *q, int index, struct ae_rect const *pane, float scale)
{
	struct ae_xpp_count count;
	struct ae_xp_ladder at;
	float cw = (pane->width < 960.0f ? pane->width : 960.0f) - 16.0f, x0 = pane->x + (pane->width - cw) * 0.5f, y0 = pane->y, in = 24.0f;
	float left = x0 + in, right = x0 + cw - in, inner = right - left, band, alpha, art_scale, before_part, gain_part, cy, text_x, bar_y;
	long now_xp;
	int chip, beat_on, art, art_w = 0;
	char grouped[24], line[120], number[32], meta[48], up[96], fitted[64];

	(void)scale;
	q->pane = *pane;
	count_now(q, &count);
	now_xp = q->data.start_xp + count.counted;
	ae_xp_ladder_at(q->data.kind, now_xp, &at);
	beat_state(q, &count, &chip, &beat_on, &band, &alpha, &art_scale);
	art = q->end.insignia_image != 0 || q->before.insignia_image != 0;
	/* the top rule, a band on the beat */
	ae_draw_rect(x0, y0 + 6.0f, cw, 4.0f + 40.0f * band, 0.0f, AE_COLOR_ACCENT);
	if (band > 0.05f)
	{
		char tour[24];

		snprintf(tour, sizeof(tour), "TOUR %d OF %d", at.tour, at.tour_count);
		text(AE_FONT_ROW, 22.0f, left, y0 + 6.0f + (4.0f + 40.0f * band) * 0.5f, AE_ALIGN_LEFT, with_alpha(NAVY, band), q->tour_up && beat_on ? "TOUR UP" : "RANK UP");
		tracked(15.0f, 0.09f, right, y0 + 6.0f + (4.0f + 40.0f * band) * 0.5f, AE_ALIGN_RIGHT, with_alpha(NAVY, band), tour);
	}
	/* the player and the ladder's name */
	if (q->data.have_emblem)
	{
		int image = ae_pve_art_emblem_image(&q->data.emblem);

		if (image)
			ae_draw_image(image, left, y0 + 52.0f, 32.0f, 32.0f, 0xFFFFFFFFu);
	}
	text(AE_FONT_ROW, 24.0f, left + (q->data.have_emblem ? 44.0f : 0.0f), y0 + 68.0f, AE_ALIGN_LEFT, AE_COLOR_TITLE, q->data.name);
	tracked(15.0f, 0.09f, right, y0 + 68.0f, AE_ALIGN_RIGHT, AE_COLOR_MUTED, at.label);
	/* the XP of this game */
	tracked(15.0f, 0.09f, left, y0 + 108.0f, AE_ALIGN_LEFT, AE_COLOR_MUTED, "XP EARNED");
	ae_xpp_number(count.counted, grouped, sizeof(grouped));
	snprintf(number, sizeof(number), "+%s", grouped);
	text(AE_FONT_ROW, 56.0f, left, y0 + 152.0f, AE_ALIGN_LEFT, AE_COLOR_TITLE, number);
	text(AE_FONT_BODY, 20.0f, left + ae_draw_text_width(AE_FONT_ROW, 56.0f, number) + 10.0f, y0 + 160.0f, AE_ALIGN_LEFT, AE_COLOR_MUTED, "XP");
	/* the rank: its picture (his insignia and tour shield, or MCC's) beside its name */
	cy = y0 + 224.0f;
	if (art)
	{
		float ax = left, ay = y0 + 196.0f, shield = 44.0f;

		art_w = 150;
		if (at.insignia_index >= 0)
		{
			float g = (art_scale - 1.0f) * 48.0f;

			ae_pve_art_draw_rank(0, at.insignia_index, ax - g, ay - g, 84.0f * art_scale, 96.0f * art_scale, 0, alpha);
			ae_pve_art_draw_rank(1, at.tour_index, ax + 92.0f, ay + 96.0f - shield, shield, shield, 1, alpha);
		}
		else if (at.insignia_image)
		{
			ae_draw_image(at.insignia_image, ax, ay, 96.0f * art_scale, 96.0f * art_scale, with_alpha(0xFFFFFFFFu, alpha));
			if (at.tour_image)
				ae_draw_image(at.tour_image, ax + 100.0f, ay + 52.0f, 44.0f, 44.0f, with_alpha(0xFFFFFFFFu, alpha));
		}
	}
	text_x = left + (float)art_w;
	ae_fit_text(AE_FONT_ROW, 32.0f, at.name, right - text_x, fitted, sizeof(fitted));
	text(AE_FONT_ROW, 32.0f, text_x, cy, AE_ALIGN_LEFT, AE_COLOR_TITLE, fitted);
	ae_xpp_meta_text(at.grade, at.rank, at.rank_count, meta, sizeof(meta));
	tracked(15.0f, 0.09f, text_x, cy + 34.0f, AE_ALIGN_LEFT, AE_COLOR_MUTED, meta);
	if (q->promoted)
	{
		char from[64];
		int k;

		if (q->before.grade > 0)
			snprintf(from, sizeof(from), "%s (Grade %d)", q->before.name, q->before.grade);
		else
			snprintf(from, sizeof(from), "%s", q->before.name);
		for (k = 1; from[k]; k++)
			if (from[k] >= 'A' && from[k] <= 'Z' && from[k - 1] != ' ' && from[k - 1] != '(')
				from[k] = (char)(from[k] + 32);
		ae_xpp_up_text(ae_xpp_ranks_passed(q->before.index, at.index), from, up, sizeof(up));
		if (chip)
		{
			float chip_w = ae_draw_text_tracked_width(AE_FONT_ROW, 15.0f, 0.08f, "RANK UP") + 16.0f;

			ae_draw_rect(text_x, cy + 58.0f - 12.0f, chip_w, 24.0f, 0.0f, AE_COLOR_ACCENT);
			ae_draw_text_tracked(AE_FONT_ROW, 15.0f, 0.08f, text_x + 8.0f, cap_top(AE_FONT_ROW, 15.0f, cy + 58.0f), AE_ALIGN_LEFT, NAVY, "RANK UP");
			text(AE_FONT_BODY, 17.0f, text_x + chip_w + 10.0f, cy + 58.0f, AE_ALIGN_LEFT, AE_COLOR_TEXT, up);
		}
		else if (beat_on)
		{
			int k2;

			for (k2 = 0; up[k2]; k2++)
				if (up[k2] >= 'a' && up[k2] <= 'z')
					up[k2] = (char)(up[k2] - 32);
			snprintf(line, sizeof(line), "UP %s", up);
			tracked(15.0f, 0.09f, text_x, cy + 58.0f, AE_ALIGN_LEFT, AE_COLOR_ACCENT, line);
		}
	}
	/* the bar: before this game (muted) and this game's (accent), what is to go and the next rank */
	bar_y = y0 + 334.0f;
	ae_xpp_bar_split(q->data.start_xp, count.counted, at.rank_start, at.rank_cost, &before_part, &gain_part);
	ae_draw_rect(left, bar_y, inner, 10.0f, 0.0f, PANEL_TRACK);
	ae_draw_rect(left, bar_y, inner * before_part, 10.0f, 0.0f, AE_COLOR_MUTED);
	ae_draw_rect(left + inner * before_part, bar_y, inner * gain_part, 10.0f, 0.0f, AE_COLOR_ACCENT);
	if (at.rank_cost > 0)
	{
		long to_go = at.rank_start + at.rank_cost - now_xp;

		ae_xpp_number(to_go < 0 ? 0 : to_go, grouped, sizeof(grouped));
		snprintf(line, sizeof(line), "%s XP TO GO", grouped);
		tracked(16.0f, 0.06f, left, bar_y + 34.0f, AE_ALIGN_LEFT, AE_COLOR_TEXT, line);
		snprintf(line, sizeof(line), "NEXT: %s", at.next);
		ae_fit_text(AE_FONT_BODY, 15.0f, line, inner * 0.62f, fitted, sizeof(fitted));
		tracked(15.0f, 0.06f, right, bar_y + 34.0f, AE_ALIGN_RIGHT, AE_COLOR_MUTED, fitted);
	}
	else
		tracked(16.0f, 0.06f, left, bar_y + 34.0f, AE_ALIGN_LEFT, AE_COLOR_TEXT, "THE LAST RANK");
	if (before_part > 0.0f && gain_part > 0.0f)
	{
		float next_x = left + 24.0f + ae_draw_text_tracked_width(AE_FONT_BODY, 15.0f, 0.09f, "BEFORE THIS GAME") + 24.0f;

		ae_draw_rect(left, bar_y + 62.0f - 4.5f, 15.0f, 9.0f, 0.0f, AE_COLOR_MUTED);
		tracked(15.0f, 0.09f, left + 24.0f, bar_y + 62.0f, AE_ALIGN_LEFT, AE_COLOR_MUTED, "BEFORE THIS GAME");
		ae_draw_rect(next_x, bar_y + 62.0f - 4.5f, 15.0f, 9.0f, 0.0f, AE_COLOR_ACCENT);
		tracked(15.0f, 0.09f, next_x + 24.0f, bar_y + 62.0f, AE_ALIGN_LEFT, AE_COLOR_MUTED, "THIS GAME");
	}
	/* his service XP the game also paid (once the count is over) */
	if (q->data.also_service_xp > 0 && count.finished)
	{
		ae_xpp_number(q->data.also_service_xp, grouped, sizeof(grouped));
		snprintf(line, sizeof(line), "Also +%s SERVICE XP: see PvE career.", grouped);
		ae_fit_text(AE_FONT_BODY, 16.0f, line, inner, fitted, sizeof(fitted));
		text(AE_FONT_BODY, 16.0f, left, bar_y + 94.0f, AE_ALIGN_LEFT, AE_COLOR_MUTED, fitted);
	}
	/* the prompts at the pane's foot (a seat that has gone on waits for the others) */
	q->prompt_count = 0;
	if (q->continued)
	{
		text(AE_FONT_BODY, 18.0f, left, y0 + pane->height - 44.0f, AE_ALIGN_LEFT, AE_COLOR_MUTED, "Waiting for the other players");
		return;
	}
	q->prompts[q->prompt_count].button = AE_BUTTON_A;
	q->prompts[q->prompt_count].label = count.finished ? "Continue" : "Skip";
	q->prompts[q->prompt_count].key = NULL;
	q->prompts[q->prompt_count].pair = 0;
	q->prompts[q->prompt_count++].action = AE_ACTION_ACCEPT;
	if (count.finished)
	{
		q->prompts[q->prompt_count].button = AE_BUTTON_Y;
		q->prompts[q->prompt_count].label = q->data.kind == AE_XP_PAGE_PVE ? "PvE career" : "Career";
		q->prompts[q->prompt_count].key = NULL;
		q->prompts[q->prompt_count].pair = 0;
		q->prompts[q->prompt_count++].action = AE_ACTION_Y;
	}
	ae_widget_prompts(&page.density, left, y0 + pane->height - 44.0f, q->prompts, q->prompt_count, NULL, right, -1, (short)(HIT_PROMPTS + 4 * index));
}

/* a pane in layout units, as the game lays the views of a split screen out (the post-game's own: one column of two views, else two
columns; three views: the first spans both) */
static void pane_of(short view, short views, short spans, struct ae_layout const *layout, struct ae_rect *rect)
{
	short columns = views <= 2 ? 1 : 2, rows = views <= 1 ? 1 : 2, slot = view;

	if (views == 3 && view > 0)
		slot = (short)(view + 1);
	rect->width = layout->width / (float)columns * (spans ? 2.0f : 1.0f);
	rect->height = layout->height / (float)rows;
	rect->x = (float)(slot % columns) * (layout->width / (float)columns);
	rect->y = (float)(slot / columns) * (layout->height / (float)rows);
}

static void page_draw(struct ae_screen *screen)
{
	struct ae_layout layout;
	struct ae_frame frame;
	float scale = ae_settings_ui_scale();
	int each;

	(void)screen;
	ae_draw_current_layout(&layout);
	ae_frame_compute(layout.width, scale, &frame);
	ae_draw_rect(0.0f, 0.0f, layout.width, layout.height, 0.0f, PAGE_BACKDROP);
	ae_density_full(layout.height * layout.scale, scale, &page.density);
	if (page.seats == 1)
	{
		ae_widget_footer_band(&page.density, layout.height);
		seat_draw(&page.seat[0], 0, &frame.rect, layout.height, scale);
		return;
	}
	/* split screen: each seat's own page in its own pane, with its own prompts at the pane's foot */
	for (each = 0; each < page.seats; each++)
	{
		struct xp_seat *q = &page.seat[each];
		struct ae_rect pane;

		pane_of(q->data.view, q->data.views, q->data.spans, &layout, &pane);
		if (each > 0)
			ae_draw_rect(pane.x, pane.y, pane.width, 2.0f, 0.0f, 0x000000FFu);
		ae_draw_clip_push(pane.x, pane.y, pane.width, pane.height);
		ae_widget_footer_band(&page.density, pane.y + pane.height);
		seat_draw_compact(q, each, &pane, scale);
		ae_draw_clip_pop();
	}
}

static struct ae_screen_class const page_class =
{
	.name = "xp_page", .leave = page_leave, .handle = page_handle, .draw = page_draw, .pointer = page_pointer, .update = page_update,
	.start_from_anyone = 1,
};

int ae_screen_xp_page_open_seats(struct ae_xp_page_data const *seats, int count, void (*on_continue)(void))
{
	int each;

	if (count < 1 || count > SEATS || page.on_stack || ae_ui_holds(&page))
		return 0;
	memset(&page, 0, sizeof(page));
	page.seats = count;
	page.on_continue = on_continue;
	page.open_ms = ae_motion_now();
	for (each = 0; each < count; each++)
	{
		struct xp_seat *q = &page.seat[each];

		q->data = seats[each];
		ae_xp_ladder_at(q->data.kind, q->data.start_xp, &q->before);
		ae_xp_ladder_at(q->data.kind, q->data.start_xp + q->data.gained, &q->end);
		q->promoted = q->end.index > q->before.index;
		q->tour_up = q->end.tour > q->before.tour;
		/* (REDUCE MOTION: no count and no beat, the end state with the chip at once) */
		if (reduced())
			q->beat_played = 1;
		if (settled_next)
		{
			q->skipped = 1;
			q->beat_played = 1;
			q->beat_ms = ae_motion_now() - (settled_in_beat ? 700 : 2 * ae_xpp_beat_ms());
			q->beat_hold_ms = settled_in_beat ? 700 : 0;
		}
	}
	settled_next = 0;
	if (!ae_ui_push(&page_class, AE_OWNER_ANY, &page))
		return 0;
	page.on_stack = 1;
	for (each = 0; each < count; each++)
		platform_log("ae xp page: open (%s, seat %d of %d, %d lines, +%ld, also service +%ld)",
			seats[each].kind == AE_XP_PAGE_PVE ? "service" : "career", (int)seats[each].local + 1, count, seats[each].row_count,
			seats[each].gained, seats[each].also_service_xp);
	ae_test_capture("xp_counting", AE_XPP_HOLD_MS + AE_XPP_ROW_MS * 2 + 200);
	ae_test_capture("xp_settled", (int)ae_xpp_count_ms(seats[0].row_count) + 2400);
	return 1;
}

int ae_screen_xp_page_open(struct ae_xp_page_data const *data, void (*on_continue)(void))
{
	return ae_screen_xp_page_open_seats(data, 1, on_continue);
}

int ae_screen_xp_page_up(void)
{
	return page.on_stack && ae_ui_holds(&page);
}

void ae_screen_xp_page_stage_settled(int in_beat)
{
	settled_next = 1;
	settled_in_beat = in_beat ? 1 : 0;
}

void ae_screen_xp_page_close(void)
{
	page.on_stack = 0;
	(void)ae_ui_remove(&page);
}
