/* ae_widgets_nav.c: Arena Evolved menus, navigation widgets (see ae_widgets.h): tabs, page dots, the prompt footer
with drawn key caps, the in-view panel frame and its help strip. No engine includes.

Spec 4.4 (tabs), 4.10 (prompts), 4.13 (page dots), 6 (the in-view panel). Tabs, page dots and (Task 8) the value
picker step through one helper, step(): wrapping, skipping what can't be chosen. Text is placed by its capitals'
middle; clips allow 2 window pixels of horizontal ink. */

#include <stdio.h>
#include <string.h>

#include "../src/ae_draw.h"
#include "../src/ae_layout.h"
#include "ae_sound.h"
#include "ae_strings.h"
#include "ae_widgets.h"
#include "ae_footer_canon_rules.h"

/* spec units */
#define TAB_GAP_U 40.0f
#define TAB_UNDERLINE_U 4.0f
#define TAB_DOT_U 8.0f
#define TAB_FADE_U 70.0f
#define TAB_FADE_STRIPS 14
#define TAB_END_GAP_U 12.0f
#define TAB_HEIGHT_LINES 2.0f          /* the strip: twice its text size tall */
#define DOT_U 8.0f
#define DOT_GAP_U 11.0f
#define PILL_U 22.0f
#define DOTS_TITLE_GAP_U 12.0f
#define DOTS_END_GAP_U 14.0f
#define PROMPT_GAP_U 32.0f
#define KEY_CAP_CORNER_U 4.0f
#define RULE_U 1.0f
#define PANEL_STRIPE_U 3.0f
#define MINOR_FLOOR_PIXELS 14.0f
#define CLIP_ALLOWANCE_PIXELS 2.0f
/* the key cap (a ruling: the spec gives no dimensions): its text half its height, its sides 0.3 of it, at least as
wide as tall */
#define CAP_TEXT 0.5f
#define CAP_SIDE 0.3f
/* a keyboard prompt's button around its cap and label: 0.2 of the cap above and below, 0.3 at the sides and between */
#define BUTTON_PAD_Y 0.2f
#define BUTTON_PAD_X 0.3f
/* a glyph to its label */
#define GLYPH_GAP 0.3f

/* ---------- small helpers */

static float units(struct ae_density const *density, float spec_units)
{
	return spec_units * density->unit;
}

/* a text size with VIEW's 14 px minor floor */
static float floored_minor(struct ae_density const *density, float spec_units)
{
	return ae_size(density, spec_units, density->kind == AE_DENSITY_VIEW ? MINOR_FLOOR_PIXELS : 0.0f);
}

static unsigned int scaled_alpha(unsigned int rgba, float factor)
{
	float alpha = (float)(rgba & 0xFFu) * factor;

	return (rgba & 0xFFFFFF00u) | (unsigned int)(alpha < 0.0f ? 0.0f : alpha > 255.0f ? 255.0f : alpha + 0.5f);
}

static float text_top(int font, float size, float center_y)
{
	return center_y - ae_draw_cap_height(font, size) * 0.5f;
}

/* a hit cut to [left, right) in x (drawing units): nothing when none of it is left */
static void hit_between(float x, float y, float width, float height, float left, float right, short id, short part,
	short index)
{
	float x0 = x > left ? x : left, x1 = x + width < right ? x + width : right;

	if (x1 > x0)
		ae_hit_add(x0, y, x1 - x0, height, id, part, index);
}

/* the one step through count items (direction -1 / 1): wrapping (or stopping at the ends), passing over what skip
refuses (NULL: none); current when nothing else can be chosen. Tabs, page dots and the value picker's in-place step
go through it (preflight P31) */
static short step(short count, short current, short direction, int wrap,
	int (*skip)(void const *context, short index), void const *context)
{
	short index = current, tries;

	if (count <= 0)
		return current;
	direction = (short)(direction < 0 ? -1 : 1);
	/* (no valid current: the first that can be chosen, from the end the direction starts at) */
	if (index < 0 || index >= count)
	{
		for (tries = 0, index = (short)(direction > 0 ? 0 : count - 1); tries < count; tries++, index = (short)(index + direction))
			if (!skip || !skip(context, index))
				return index;
		return current;
	}
	for (tries = 0; tries < count; tries++)
	{
		/* (no wrapping: an end stays the end) */
		if (!wrap && (index + direction < 0 || index + direction >= count))
			break;
		index = (short)((index + direction + count) % count);
		if (index == current)
			break;
		if (!skip || !skip(context, index))
			return index;
	}
	return current;
}

/* the device prompts show (the last used: ae_ui) as an ae_draw device font; -1 for the keyboard */
static int device_font(int device)
{
	switch (device)
	{
	case AE_DEVICE_PLAYSTATION: return AE_FONT_PLAYSTATION;
	case AE_DEVICE_NINTENDO: return AE_FONT_NINTENDO;
	case AE_DEVICE_UNIVERSAL: return AE_FONT_UNIVERSAL;
	case AE_DEVICE_KEYBOARD_MOUSE: return -1;
	}
	return AE_FONT_XBOX;
}

/* (0.7.6) the button a prompt draws: with the last input's face buttons swapped (ae_ui_prompt_swap: the family names the
pad's south button otherwise than the one that acts), A and B, X and Y change places. Only the device the last input
came from (its swap); the others keep their buttons */
static int prompt_button(int device, int button)
{
	if (device != (int)ae_ui_last_device() || !ae_ui_prompt_swap() || button < AE_BUTTON_A || button > AE_BUTTON_Y)
		return button;
	return button ^ 1;
}

/* ---------- key caps and end glyphs */

/* a cap's height for a nominal one: its words half its height, never below VIEW's 14 px minor floor; when the floor
binds the cap grows to hold them (never clips them) */
static float cap_height(struct ae_density const *density, float height)
{
	float floor = density->kind == AE_DENSITY_VIEW ? MINOR_FLOOR_PIXELS * density->pixel : 0.0f;

	return height * CAP_TEXT < floor ? floor / CAP_TEXT : height;
}

static float key_cap_width(struct ae_density const *density, float height, const char *words)
{
	float cap = cap_height(density, height);
	float width = ae_draw_text_width(AE_FONT_ROW, cap * CAP_TEXT, words ? words : "") + 2.0f * CAP_SIDE * cap;

	return width > cap ? width : cap;
}

float ae_key_cap_width(struct ae_density const *density, float height, const char *words)
{
	return key_cap_width(density, height, words);
}

float ae_widget_key_cap(struct ae_density const *density, float x, float y, float height, const char *words)
{
	float cap = cap_height(density, height), width = key_cap_width(density, height, words), size = cap * CAP_TEXT;

	/* (a grown cap keeps the nominal one's middle) */
	y -= (cap - height) * 0.5f;
	height = cap;
	ae_draw_rect(x, y, width, height, units(density, KEY_CAP_CORNER_U), AE_COLOR_KEY_CAP);
	if (words && *words)
		ae_draw_text(AE_FONT_ROW, size, x + width * 0.5f, text_top(AE_FONT_ROW, size, y + height * 0.5f), AE_ALIGN_CENTER,
			AE_COLOR_KEY_CAP_TEXT, words);
	return width;
}

/* a pad's shoulders and triggers as their family names them: drawn caps (Kenney's glyphs for them fill a third of
their square: unreadable, mockups 04, 06, 21); PlayStation's START / BACK are its OPTIONS / CREATE caps; NULL: the
button's glyph */
static const char *pad_cap_words(int device, int button)
{
	int playstation = device == AE_DEVICE_PLAYSTATION, nintendo = device == AE_DEVICE_NINTENDO;
	/* (UNIVERSAL, 0.7.7: the plain words of a pad's configuring screen: L, R, LT, RT, START, SELECT) */
	int universal = device == AE_DEVICE_UNIVERSAL;

	switch (button)
	{
	case AE_BUTTON_LEFT_SHOULDER: return playstation ? "L1" : nintendo || universal ? "L" : "LB";
	case AE_BUTTON_RIGHT_SHOULDER: return playstation ? "R1" : nintendo || universal ? "R" : "RB";
	case AE_BUTTON_LEFT_TRIGGER: return playstation ? "L2" : nintendo ? "ZL" : "LT";
	case AE_BUTTON_RIGHT_TRIGGER: return playstation ? "R2" : nintendo ? "ZR" : "RT";
	case AE_BUTTON_START: return playstation ? ae_string(AE_STR_CAP_OPTIONS) : universal ? "START" : NULL;
	case AE_BUTTON_BACK: return playstation ? ae_string(AE_STR_CAP_CREATE) : universal ? "SELECT" : NULL;
	case AE_MARK_LEFT_STICK: return playstation ? "L3" : "LS";
	case AE_MARK_RIGHT_STICK: return playstation ? "R3" : "RS";
	default: return NULL;
	}
}

/* a button's mark for the device (pads: a glyph or a drawn cap; the keyboard: its key's cap), height tall, centred on
center_y with its left at x; its width (measure only when draw is 0) */
static float button_mark(struct ae_density const *density, int device, int button, const char *key, float x,
	float center_y, float height, int draw)
{
	int font = device_font(device);
	const char *words;

	if (font >= 0)
		button = prompt_button(device, button);
	words = font < 0 ? (key ? key : ae_prompt_key(button)) : pad_cap_words(device, button);

	if (words)
	{
		if (!draw)
			return key_cap_width(density, height, words);
		return ae_widget_key_cap(density, x, center_y - height * 0.5f, height, words);
	}
	if (!draw)
		return ae_draw_button_width(font, button, height);
	/* (its ink centred on center_y, not its line: a face button's ink sits low in the line, and its label's capitals are
	centred there) */
	{
		float top, bottom;

		ae_draw_button_ink(font, button, height, &top, &bottom);
		return ae_draw_button(font, button, height, x, center_y - (top + bottom) * 0.5f, ae_prompt_tint(device, button));
	}
}

float ae_widget_button_mark(struct ae_density const *density, int button, float x, float center_y, float height,
	int on_bar, int draw)
{
	return ae_widget_pad_mark(density, ae_ui_last_device(), button, x, center_y, height, on_bar, draw);
}

float ae_widget_pad_mark(struct ae_density const *density, int device, int button, float x, float center_y,
	float height, int on_bar, int draw)
{
	int font = device_font(device);
	int shown = font >= 0 ? prompt_button(device, button) : button;
	const char *words = font < 0 ? ae_prompt_key(button) : pad_cap_words(device, shown);
	float cap, width, size, top, bottom;

	if (button >= AE_MARK_DPAD_UP && button <= AE_MARK_DPAD_RIGHT)
	{
		if (draw)
			ae_draw_dpad(button - AE_MARK_DPAD_UP, height, x, center_y - height * 0.5f,
				on_bar ? AE_COLOR_SELECTION_TEXT : AE_COLOR_PROMPT_WHITE);
		return height;
	}
	if (!draw || (words && !on_bar))
		return button_mark(density, device, button, NULL, x, center_y, height, draw);
	/* (a glyph: its ink centred on center_y, not its line (the START glyph sits low in it); on the selection bar
	navy) */
	if (!words)
	{
		ae_draw_button_ink(font, shown, height, &top, &bottom);
		return ae_draw_button(font, shown, height, x, center_y - (top + bottom) * 0.5f,
			on_bar ? AE_COLOR_SELECTION_TEXT : ae_prompt_tint(device, shown));
	}
	/* (a cap on the selection bar: inverted, as a key row's cap is there) */
	cap = cap_height(density, height);
	width = key_cap_width(density, height, words);
	size = cap * CAP_TEXT;
	ae_draw_rect(x, center_y - cap * 0.5f, width, cap, units(density, KEY_CAP_CORNER_U), AE_COLOR_KEY_CAP_TEXT);
	ae_draw_text(AE_FONT_ROW, size, x + width * 0.5f, text_top(AE_FONT_ROW, size, center_y), AE_ALIGN_CENTER,
		AE_COLOR_TITLE, words);
	return width;
}

/* the height a mark takes: a cap's grows at VIEW to hold its words */
static float mark_height(struct ae_density const *density, int device, int button, float glyph)
{
	return device_font(device) < 0 || pad_cap_words(device, button) ? cap_height(density, glyph) : glyph;
}

/* an end of a strip (tabs, page dots): LB / RB (Q / E on the keyboard), height tall, centred on center_y with its
left at x; previous: LB / Q; returns its width (measure only when draw is 0) */
static float end_glyph(struct ae_density const *density, float x, float center_y, float height, int previous, int draw)
{
	return button_mark(density, ae_ui_last_device(), previous ? AE_BUTTON_LEFT_SHOULDER : AE_BUTTON_RIGHT_SHOULDER, NULL,
		x, center_y, height, draw);
}

/* the height an end of a strip takes: its cap's (grown at VIEW to hold its words) */
static float end_height(struct ae_density const *density, float glyph)
{
	return mark_height(density, ae_ui_last_device(), AE_BUTTON_LEFT_SHOULDER, glyph);
}

/* ---------- tabs */

static int tab_disabled(void const *context, short index)
{
	struct ae_tabs const *tabs = context;

	return tabs->tabs[index].disabled != 0;
}

short ae_tabs_step(struct ae_tabs const *tabs, short direction)
{
	return step(tabs->count, tabs->active, direction, 1, tab_disabled, tabs);
}

/* (a horizontal fade: strips of falling alpha, opaque at the cut edge; to_right: the edge is on the left) */
static void fade(struct ae_density const *density, float x, float y, float height, int edge_on_left)
{
	float width = units(density, TAB_FADE_U), strip = width / (float)TAB_FADE_STRIPS;
	int index;

	for (index = 0; index < TAB_FADE_STRIPS; index++)
	{
		float strength = 1.0f - ((float)index + 0.5f) / (float)TAB_FADE_STRIPS;
		float strip_x = edge_on_left ? x + strip * (float)index : x + width - strip * (float)(index + 1);

		ae_draw_rect(strip_x, y, strip, height, 0.0f, scaled_alpha(AE_COLOR_FADE, strength));
	}
}

float ae_widget_tabs(struct ae_density const *density, struct ae_tabs *tabs, float x, float y, float width,
	short hit_id)
{
	float size = floored_minor(density, density->metrics->tab_text), height = size * TAB_HEIGHT_LINES;
	float center_y = y + height * 0.5f, glyph = ae_size_glyph(density), gap = units(density, TAB_GAP_U);
	float end_gap = units(density, TAB_END_GAP_U), allowance = CLIP_ALLOWANCE_PIXELS * density->pixel;
	float left_end, right_end, area_x, area_width, total = 0.0f, offset, target, active_left = 0.0f, active_width = 0.0f;
	float positions[32], widths[32], cap = ae_draw_cap_height(AE_FONT_ROW, size);
	short index, count = tabs->count < 32 ? tabs->count : 32;

	/* the ends, then the strip between them */
	left_end = end_glyph(density, x, center_y, glyph, 1, 0);
	right_end = end_glyph(density, x, center_y, glyph, 0, 0);
	end_glyph(density, x, center_y, glyph, 1, 1);
	end_glyph(density, x + width - right_end, center_y, glyph, 0, 1);
	/* (the ends' hits as tall as what is drawn: a key cap grown at VIEW) */
	ae_hit_add(x, center_y - end_height(density, glyph) * 0.5f, left_end, end_height(density, glyph), hit_id,
		AE_PART_ARROW_LEFT, -1);
	ae_hit_add(x + width - right_end, center_y - end_height(density, glyph) * 0.5f, right_end, end_height(density, glyph),
		hit_id, AE_PART_ARROW_RIGHT, -1);
	area_x = x + left_end + end_gap;
	area_width = width - left_end - right_end - 2.0f * end_gap;
	for (index = 0; index < count; index++)
	{
		positions[index] = total;
		widths[index] = ae_draw_text_width(AE_FONT_ROW, size, tabs->tabs[index].label ? tabs->tabs[index].label : "");
		total += widths[index] + (index + 1 < count ? gap : 0.0f);
		if (index == tabs->active)
		{
			active_left = positions[index];
			active_width = widths[index];
		}
	}
	/* overflow: the strip scrolls (100 ms) to put the active tab in its middle, within its ends, so it is whole and
	clear of the fades */
	target = 0.0f;
	if (total > area_width)
	{
		target = active_left + active_width * 0.5f - area_width * 0.5f;
		if (target < 0.0f)
			target = 0.0f;
		if (target > total - area_width)
			target = total - area_width;
	}
	/* (a strip never drawn, all zero, starts where it belongs: no slide as its screen opens) */
	if (!tabs->drawn)
		tabs->strip.from = tabs->strip.to = target;
	tabs->drawn = 1;
	if (tabs->strip.to != target)
		ae_motion_start(&tabs->strip, tabs->strip.to, target, AE_MOTION_SCROLL_MS);
	offset = ae_motion_value(&tabs->strip);

	ae_draw_clip_push(area_x - allowance, y, area_width + 2.0f * allowance, height);
	for (index = 0; index < count; index++)
	{
		struct ae_tab const *tab = &tabs->tabs[index];
		float label_x = area_x + positions[index] - offset;
		unsigned int color = index == tabs->active ? AE_COLOR_TITLE : index == tabs->hover ? AE_COLOR_TEXT :
			AE_COLOR_MUTED;

		if (tab->disabled)
			color = scaled_alpha(AE_COLOR_MUTED, AE_DISABLED_ROW_ALPHA);
		if (tab->label)
			ae_draw_text(AE_FONT_ROW, size, label_x, text_top(AE_FONT_ROW, size, center_y), AE_ALIGN_LEFT, color,
				tab->label);
		if (index == tabs->active)
			ae_draw_rect(label_x, center_y + cap * 0.5f + units(density, 8.0f), widths[index], units(density, TAB_UNDERLINE_U),
				0.0f, AE_COLOR_ACCENT);
		/* the change dot at the label's top right */
		if (tab->changed)
		{
			float dot = units(density, TAB_DOT_U);

			ae_draw_rect(label_x + widths[index] + units(density, 2.0f), center_y - cap * 0.5f - dot * 0.5f, dot, dot,
				dot * 0.5f, AE_COLOR_ACCENT);
		}
		hit_between(label_x - gap * 0.5f, y, widths[index] + gap, height, area_x, area_x + area_width, hit_id, AE_PART_TAB,
			index);
	}
	ae_draw_clip_pop();
	/* the cut edges: a 70 u fade and ‹ › */
	if (offset > 0.5f)
	{
		fade(density, area_x, y, height, 1);
		ae_draw_text(AE_FONT_ROW, size, area_x, text_top(AE_FONT_ROW, size, center_y), AE_ALIGN_LEFT, AE_COLOR_TEXT,
			"\xE2\x80\xB9");
	}
	if (offset < total - area_width - 0.5f)
	{
		fade(density, area_x + area_width - units(density, TAB_FADE_U), y, height, 0);
		ae_draw_text(AE_FONT_ROW, size, area_x + area_width, text_top(AE_FONT_ROW, size, center_y), AE_ALIGN_RIGHT,
			AE_COLOR_TEXT, "\xE2\x80\xBA");
	}
	return height;
}

/* a switch to another tab: the cursor sound when it changes */
static int tabs_go(struct ae_tabs *tabs, short active)
{
	if (active != tabs->active)
		ae_sound_request(AE_SOUND_CURSOR, 0);
	tabs->active = active;
	return 1;
}

int ae_tabs_event(struct ae_tabs *tabs, struct ae_event const *event)
{
	if (!tabs || !event)
		return 0;
	switch (event->action)
	{
	case AE_ACTION_TAB_PREVIOUS: return tabs_go(tabs, ae_tabs_step(tabs, -1));
	case AE_ACTION_TAB_NEXT: return tabs_go(tabs, ae_tabs_step(tabs, 1));
	}
	return 0;
}

int ae_tabs_pointer(struct ae_tabs *tabs, struct ae_pointer const *pointer, short hit_id)
{
	struct ae_hit hit;
	int over;

	if (!tabs || !pointer)
		return 0;
	over = ae_hit_at(pointer->x, pointer->y, 0, &hit) && hit.id == hit_id;
	if (pointer->moved)
		tabs->hover = over && hit.part == AE_PART_TAB ? hit.index : -1;
	if (!pointer->left_clicks || !over)
		return 0;
	if (hit.part == AE_PART_ARROW_LEFT)
		return tabs_go(tabs, ae_tabs_step(tabs, -1));
	if (hit.part == AE_PART_ARROW_RIGHT)
		return tabs_go(tabs, ae_tabs_step(tabs, 1));
	if (hit.part != AE_PART_TAB || hit.index < 0 || hit.index >= tabs->count)
		return 0;
	/* (a disabled tab: the screen shows why) */
	if (tabs->tabs[hit.index].disabled)
	{
		ae_sound_request(AE_SOUND_FAILURE, 0);
		return 2;
	}
	return tabs_go(tabs, hit.index);
}

/* ---------- page dots */

short ae_page_step(short count, short current, short direction)
{
	return step(count, current, direction, 1, NULL, NULL);
}

short ae_choice_step(short count, short current, short direction)
{
	return step(count, current, direction, 0, NULL, NULL);
}

short ae_value_step_by(short count, short current, short direction, int repeat, int (*skip)(void const *context, short index),
	void const *context)
{
	/* (round past the ends on a fresh press, as MCC's: owner 2026-10-23; a held direction's repeat stops at the end, so a
	slider does not cycle loud and quiet and a live row does not run round its whole list) */
	return step(count, current, direction, repeat == 0, skip, context);
}

short ae_value_step(short count, short current, short direction)
{
	return ae_value_step_by(count, current, direction, ae_ui_event_repeat(), NULL, NULL);
}

short ae_value_step_skip(short count, short current, short direction, int (*skip)(void const *context, short index),
	void const *context)
{
	return ae_value_step_by(count, current, direction, ae_ui_event_repeat(), skip, context);
}

/* the dots' row's height (its ends included), for the panel's layout */
static float dots_row_height(struct ae_density const *density)
{
	float glyph = ae_size_glyph(density), cap = cap_height(density, glyph);

	/* (as tall as the taller of a glyph and a grown cap: the device can change between frames) */
	return cap > glyph ? cap : glyph;
}

/* page dots within max_width (0: no limit). Short of room the gaps shrink, down to DOTS_GAP_MINIMUM_U; shorter still,
the dots give way to a "3 / 12" counter in the current page's colour (spec 4.13 has no word on many pages: a ruling) */
#define DOTS_GAP_MINIMUM_U 4.0f
static void page_dots(struct ae_density const *density, float center_x, float y, const char *page_title,
	short count, short current, unsigned int current_color, short hit_id, float max_width)
{
	float dot = units(density, DOT_U), dot_gap = units(density, DOT_GAP_U), pill = units(density, PILL_U);
	float glyph = ae_size_glyph(density), title = floored_minor(density, density->metrics->tab_text);
	float row_center, width, dot_x, end_gap = units(density, DOTS_END_GAP_U), left_end, right_end, ends;
	short index;
	int counter = 0;
	char text[32];

	if (page_title && *page_title)
	{
		ae_draw_text(AE_FONT_ROW, title, center_x, y, AE_ALIGN_CENTER, AE_COLOR_TITLE, page_title);
		y += ae_draw_cap_height(AE_FONT_ROW, title) + units(density, DOTS_TITLE_GAP_U);
	}
	/* (the row's middle half the taller end down: a grown key cap stays inside the row) */
	row_center = y + (end_height(density, glyph) > glyph ? end_height(density, glyph) : glyph) * 0.5f;
	left_end = end_glyph(density, 0, row_center, glyph, 1, 0);
	right_end = end_glyph(density, 0, row_center, glyph, 0, 0);
	ends = left_end + right_end + 2.0f * end_gap;
	width = count > 0 ? (float)(count - 1) * (dot + dot_gap) + (current >= 0 && current < count ? pill : dot) : 0.0f;
	if (max_width > 0.0f && width + ends > max_width && count > 1)
	{
		/* (the gaps shrink first) */
		dot_gap = (max_width - ends - (float)(count - 1) * dot - pill) / (float)(count - 1);
		if (dot_gap < units(density, DOTS_GAP_MINIMUM_U))
		{
			counter = 1;
			snprintf(text, sizeof(text), ae_string(AE_STR_COUNT), current + 1, count);
			width = ae_draw_text_width(AE_FONT_ROW, floored_minor(density, density->metrics->minor), text);
		}
		else
			width = (float)(count - 1) * (dot + dot_gap) + pill;
	}
	dot_x = center_x - width * 0.5f;
	if (counter)
	{
		float size = floored_minor(density, density->metrics->minor);

		ae_draw_text(AE_FONT_ROW, size, center_x, text_top(AE_FONT_ROW, size, row_center), AE_ALIGN_CENTER, current_color,
			text);
	}
	else
	{
		for (index = 0; index < count; index++)
		{
			float item = index == current ? pill : dot;

			ae_draw_rect(dot_x, row_center - dot * 0.5f, item, dot, dot * 0.5f, index == current ? current_color :
				AE_COLOR_DOT);
			/* (clickable: a hit as tall as the row, over the dot and half the gaps; none without a hit id) */
			if (hit_id >= 0)
				ae_hit_add(dot_x - dot_gap * 0.5f, row_center - glyph * 0.5f, item + dot_gap, glyph, hit_id, AE_PART_DOT,
					index);
			dot_x += item + dot_gap;
		}
	}
	/* LB / RB (Q / E) at the ends */
	end_glyph(density, center_x - width * 0.5f - end_gap - left_end, row_center, glyph, 1, 1);
	end_glyph(density, center_x + width * 0.5f + end_gap, row_center, glyph, 0, 1);
	if (hit_id >= 0)
	{
		float end = end_height(density, glyph);

		ae_hit_add(center_x - width * 0.5f - end_gap - left_end, row_center - end * 0.5f, left_end, end, hit_id,
			AE_PART_ARROW_LEFT, -1);
		ae_hit_add(center_x + width * 0.5f + end_gap, row_center - end * 0.5f, right_end, end, hit_id,
			AE_PART_ARROW_RIGHT, -1);
	}
}

void ae_widget_page_dots(struct ae_density const *density, float center_x, float y, const char *page_title,
	short count, short current, unsigned int current_color, short hit_id)
{
	page_dots(density, center_x, y, page_title, count, current, current_color, hit_id, 0.0f);
}

/* ---------- prompts */

static int muted_action = -1;

void ae_prompts_mute_action(int action)
{
	muted_action = action;
}

const char *ae_prompt_key(int button)
{
	switch (button)
	{
	case AE_BUTTON_A: return ae_string(AE_STR_KEY_ENTER);
	case AE_BUTTON_B: return ae_string(AE_STR_KEY_ESC);
	case AE_BUTTON_X: return ae_string(AE_STR_KEY_F);
	case AE_BUTTON_Y: return ae_string(AE_STR_KEY_R);
	case AE_BUTTON_LEFT_SHOULDER: return ae_string(AE_STR_KEY_Q);
	case AE_BUTTON_RIGHT_SHOULDER: return ae_string(AE_STR_KEY_E);
	case AE_BUTTON_LEFT_TRIGGER: return ae_string(AE_STR_KEY_PAGE_UP);
	case AE_BUTTON_RIGHT_TRIGGER: return ae_string(AE_STR_KEY_PAGE_DOWN);
	/* (0.9.4: the keyboard has a START of its own, F2 (the main menu and the TAB menu also take Tab: their footers say so), and
	F1 is SELECT) */
	case AE_BUTTON_START: return "F2";
	case AE_BUTTON_BACK: return "F1";
	/* (a pair's: the arrow keys) */
	case AE_BUTTON_DPAD_LEFT: return "Left";
	case AE_BUTTON_DPAD_RIGHT: return "Right";
	/* (0.7.5, the right stick pressed in: a switch's key, as the SERVER BROWSER names it) */
	case AE_MARK_RIGHT_STICK: return "G";
	}
	return NULL;
}

/* the plain word a help line uses for a button on a device ("{X}" in a help line): the footer's key cap on the
keyboard, a family's own name on a pad; Nintendo's face buttons by position (its A is the east button: AE's B) */
const char *ae_help_button_word(int device, int button)
{
	static const char *const xbox_words[4] = { "A", "B", "X", "Y" };
	static const char *const playstation_words[4] = { "Cross", "Circle", "Square", "Triangle" };
	static const char *const nintendo_words[4] = { "B", "A", "Y", "X" };
	const char *words;

	if (device == AE_DEVICE_KEYBOARD_MOUSE)
		return ae_prompt_key(button);
	if (button >= AE_BUTTON_A && button <= AE_BUTTON_Y)
		return (device == AE_DEVICE_PLAYSTATION ? playstation_words : device == AE_DEVICE_NINTENDO ? nintendo_words :
			xbox_words)[button - AE_BUTTON_A];
	words = pad_cap_words(device, button);
	return words ? words : device == AE_DEVICE_NINTENDO ? "+" : "Start";
}

const char *ae_pad_button_word(int device, int button)
{
	return ae_help_button_word(device == AE_DEVICE_KEYBOARD_MOUSE ? AE_DEVICE_XBOX : device, button);
}

const char *ae_help_expand_for(int device, const char *text, char *out, size_t size)
{
	static const struct { const char *token; int button; } tokens[] =
	{
		{ "{A}", AE_BUTTON_A }, { "{B}", AE_BUTTON_B }, { "{X}", AE_BUTTON_X }, { "{Y}", AE_BUTTON_Y },
		{ "{LB}", AE_BUTTON_LEFT_SHOULDER }, { "{RB}", AE_BUTTON_RIGHT_SHOULDER },
		{ "{LT}", AE_BUTTON_LEFT_TRIGGER }, { "{RT}", AE_BUTTON_RIGHT_TRIGGER },
		/* (0.7.8: the right stick's press: LS / RS, L3 / R3, G on the keyboard) */
		{ "{RS}", AE_MARK_RIGHT_STICK },
	};
	size_t used = 0;
	int index;

	if (!out || !size)
		return text;
	if (!text)
		text = "";
	while (*text && used + 1 < size)
	{
		const char *word = NULL;

		if (*text == '{')
			for (index = 0; index < (int)(sizeof(tokens) / sizeof(tokens[0])); index++)
				if (!strncmp(text, tokens[index].token, strlen(tokens[index].token)))
				{
					word = ae_help_button_word(device, tokens[index].button);
					text += strlen(tokens[index].token);
					break;
				}
		if (word)
		{
			size_t length = word ? strlen(word) : 0;

			if (length > size - 1 - used)
				length = size - 1 - used;
			memcpy(out + used, word, length);
			used += length;
		}
		else
			out[used++] = *text++;
	}
	out[used] = 0;
	return out;
}

const char *ae_help_expand(const char *text, char *out, size_t size)
{
	return ae_help_expand_for(ae_ui_last_device(), text, out, size);
}

unsigned int ae_prompt_tint(int device, int button)
{
	/* (one white set: the face buttons' colours of 0.7.3 are gone, the same glyph colour on every pad and button) */
	(void)device;
	(void)button;
	return AE_COLOR_PROMPT_WHITE;
}

/* the prompt under the pointer after its last move, per footer (hit id): the hover wash */
static short prompt_hover_id = -1, prompt_hover_index = -1;

/* a prompt's parts (drawing units): its mark (glyph or cap) and label widths, its label as drawn */
struct prompt_parts
{
	float mark, label_width, width;
	const char *key;
	/* (a pair's second mark: its width, its key's words) */
	float second;
	const char *second_key;
	char label[160];
};

/* a pad mark to its label: GLYPH_GAP of the glyph, never under 8 px (VIEW's 24 u glyph gave 7.2: the settings spec 13,
the clearance rule) */
static float glyph_gap(struct ae_density const *density, float glyph)
{
	float gap = glyph * GLYPH_GAP, floor = 8.0f * density->pixel;

	return gap > floor ? gap : floor;
}

/* the room between a pair's two marks: a glyph's GLYPH_GAP (9 px at 1080p: the clearance rule's 8) */
#define PAIR_GAP 0.3f

/* the prompts' parts for a device, labels shortened to label_room each (0: whole); their total width with the gaps */
static float prompt_parts(struct ae_density const *density, int device, struct ae_prompt const *prompts, short count,
	float label_room, struct prompt_parts *parts)
{
	int font = device_font(device);
	float glyph = ae_size_glyph(density), label_size = floored_minor(density, density->metrics->footer);
	float gap = units(density, PROMPT_GAP_U), total = 0.0f;
	short index;

	for (index = 0; index < count; index++)
	{
		struct ae_prompt const *prompt = &prompts[index];
		struct prompt_parts *part = &parts[index];

		/* (label_room < 0: no labels, the marks alone) */
		if (label_room < 0.0f)
			part->label[0] = 0;
		else if (label_room > 0.0f)
			ae_fit_text(AE_FONT_BODY, label_size, prompt->label ? prompt->label : "", label_room, part->label,
				sizeof(part->label));
		else
			snprintf(part->label, sizeof(part->label), "%s", prompt->label ? prompt->label : "");
		part->label_width = part->label[0] ? ae_draw_text_width(AE_FONT_BODY, label_size, part->label) : 0.0f;
		part->key = NULL;
		part->second_key = NULL;
		part->second = 0.0f;
		if (font < 0)
		{
			float cap = cap_height(density, glyph), pad_x = cap * BUTTON_PAD_X;

			part->key = prompt->key ? prompt->key : ae_prompt_key(prompt->button);
			part->mark = part->key ? key_cap_width(density, glyph, part->key) : 0.0f;
			if (prompt->pair)
			{
				part->second_key = ae_prompt_key(prompt->button + 1);
				part->second = part->second_key ? key_cap_width(density, glyph, part->second_key) : 0.0f;
			}
			part->width = pad_x + (part->key ? part->mark + pad_x : 0.0f) + (part->second_key ? part->second + pad_x : 0.0f) +
				part->label_width + pad_x;
		}
		else
		{
			part->mark = button_mark(density, device, prompt->button, NULL, 0.0f, 0.0f, glyph, 0);
			if (prompt->pair)
				part->second = button_mark(density, device, prompt->button + 1, NULL, 0.0f, 0.0f, glyph, 0);
			part->width = part->mark + (prompt->pair ? glyph * PAIR_GAP + part->second : 0.0f) +
				(part->label[0] ? glyph_gap(density, glyph) + part->label_width : 0.0f);
		}
		total += part->width + (index + 1 < count ? gap : 0.0f);
	}
	return total;
}

/* a prompt's priority when the row is short (0 the highest; ties: the earlier is higher): the confirming one (A / Enter,
START), then the cancelling one (B / Esc), then the rest in the order given, the last given going first. A prompt is
always whole (its cap and its label) or not shown at all. The priority reads the prompt's action: callers must set it
(AE_ACTION_ACCEPT / START for the confirming one, AE_ACTION_BACK for the cancelling one), or the prompt ranks as "the
rest" */
static short prompt_rank(struct ae_prompt const *prompt, short index)
{
	if (prompt->action == AE_ACTION_ACCEPT || prompt->action == AE_ACTION_START)
		return 0;
	if (prompt->action == AE_ACTION_BACK)
		return 1;
	return (short)(2 + index);
}

void ae_widget_footer_band(struct ae_density const *density, float bottom_y)
{
	enum { STEPS = 10 };
	float height = units(density, AE_FOOTER_BAND_HEIGHT), ramp = units(density, AE_FOOTER_BAND_RAMP), width = ae_draw_view_width();
	float top = bottom_y - height;
	unsigned int rgb = AE_FOOTER_BAND_RGB << 8, previous, next;
	int step;

	if (width <= 0.0f || height <= 0.0f)
		return;
	/* (the fade-in: STEPS linear pieces of the power curve; then the band's full alpha to the bottom) */
	previous = rgb;
	for (step = 0; step < STEPS; step++)
	{
		float from = (float)step / (float)STEPS, to = (float)(step + 1) / (float)STEPS;

		next = rgb | (unsigned int)(ae_footer_band_alpha(to * AE_FOOTER_BAND_RAMP) * 255.0f + 0.5f);
		if (step)
			previous = rgb | (unsigned int)(ae_footer_band_alpha(from * AE_FOOTER_BAND_RAMP) * 255.0f + 0.5f);
		ae_draw_gradient(0.0f, top + ramp * from, width, ramp * (to - from), 0.0f, previous, next);
	}
	ae_draw_rect(0.0f, top + ramp, width, height - ramp, 0.0f,
		rgb | (unsigned int)(AE_FOOTER_BAND_ALPHA * 255.0f + 0.5f));
}

void ae_widget_prompts(struct ae_density const *density, float x, float center_y, struct ae_prompt const *prompts,
	short count, const char *status, float right_x, short pressed, short hit_id)
{
	static struct prompt_parts parts[16];
	static unsigned char keep[16];
	int device = ae_ui_last_device(), font = device_font(device);
	float glyph = ae_size_glyph(density), label_size = floored_minor(density, density->metrics->footer);
	float gap = units(density, PROMPT_GAP_U), rule = units(density, RULE_U), pen = x, total, room = right_x - x;
	float status_width = status && *status ? ae_draw_text_width(AE_FONT_BODY, label_size, status) : 0.0f;
	float widths[16];
	short ranks[16];
	short index, kept;

	if (count > 16)
		count = 16;
	/* room: right_x is the row's right end (the status's too). Short of it the status goes first, then the prompts by
	priority (prompt_rank) until the rest fit whole inside the row; one that is left alone and still too wide has its
	label cut with "…" (a cap is never shown without its label, nor past the row) */
	total = prompt_parts(density, device, prompts, count, 0.0f, parts);
	if (status_width > 0.0f && total + gap + status_width > room)
		status_width = 0.0f;
	for (index = 0; index < count; index++)
	{
		widths[index] = parts[index].width;
		ranks[index] = prompt_rank(&prompts[index], index);
	}
	kept = ae_prompts_fit(widths, ranks, count, gap, room, keep);
	if (kept == 0 && count > 0)
	{
		short best = 0;
		float label_room;

		for (index = 1; index < count; index++)
			if (ranks[index] < ranks[best])
				best = index;
		label_room = room - (parts[best].width - parts[best].label_width);
		if (label_room > label_size * 2.0f)
		{
			prompt_parts(density, device, &prompts[best], 1, label_room, &parts[best]);
			/* (a label cut to nothing but the ellipsis is no label: the prompt is left out) */
			keep[best] = (unsigned char)(strcmp(parts[best].label, "\xE2\x80\xA6") != 0 && parts[best].label[0] != 0);
		}
	}
	for (index = 0; index < count; index++)
	{
		struct ae_prompt const *prompt = &prompts[index];
		struct prompt_parts const *part = &parts[index];

		if (!keep[index])
			continue;
		if (font < 0)
		{
			/* the keyboard: one button, a rule outline around a drawn key cap and the label */
			float cap = cap_height(density, glyph), pad_x = cap * BUTTON_PAD_X;
			float height = cap * (1.0f + 2.0f * BUTTON_PAD_Y), top = center_y - height * 0.5f;

			if (index == pressed)
				ae_draw_rect(pen, top, part->width, height, 0.0f, AE_COLOR_PRESSED);
			else if (hit_id == prompt_hover_id && index == prompt_hover_index)
				ae_draw_rect(pen, top, part->width, height, 0.0f, AE_COLOR_HOVER);
			ae_draw_outline(pen, top, part->width, height, 0.0f, rule, index == pressed ? AE_COLOR_ACCENT : AE_COLOR_RULE);
			float second_x = pen + pad_x + (part->key ? part->mark + pad_x : 0.0f);

			if (part->key)
				ae_widget_key_cap(density, pen + pad_x, center_y - glyph * 0.5f, glyph, part->key);
			if (part->second_key)
				ae_widget_key_cap(density, second_x, center_y - glyph * 0.5f, glyph, part->second_key);
			if (part->label[0])
				ae_draw_text(AE_FONT_BODY, label_size, second_x + (part->second_key ? part->second + pad_x : 0.0f),
					text_top(AE_FONT_BODY, label_size, center_y), AE_ALIGN_LEFT, prompt->action == muted_action ? AE_COLOR_MUTED : AE_COLOR_TEXT, part->label);
			ae_hit_add(pen, top, part->width, height, hit_id, AE_PART_PROMPT, index);
			/* (a pair's second cap: the next action; added last, so it wins under the pointer) */
			if (part->second_key)
				ae_hit_add(second_x - pad_x * 0.5f, top, part->second + pad_x, height, hit_id, AE_PART_PROMPT,
					(short)(index | AE_PROMPT_PAIR_HIT));
		}
		else
		{
			/* a pad: its glyph (face buttons tinted), or a drawn cap (shoulders, triggers, PlayStation's OPTIONS /
			CREATE) */
			float marks = part->mark + (prompt->pair ? glyph * PAIR_GAP + part->second : 0.0f);

			button_mark(density, device, prompt->button, NULL, pen, center_y, glyph, 1);
			if (prompt->pair)
				button_mark(density, device, prompt->button + 1, NULL, pen + part->mark + glyph * PAIR_GAP, center_y, glyph,
					1);
			if (part->label[0])
				ae_draw_text(AE_FONT_BODY, label_size, pen + marks + glyph_gap(density, glyph), text_top(AE_FONT_BODY, label_size,
					center_y), AE_ALIGN_LEFT, prompt->action == muted_action ? AE_COLOR_MUTED : AE_COLOR_TEXT, part->label);
			ae_hit_add(pen, center_y - glyph * 0.5f, part->width, glyph, hit_id, AE_PART_PROMPT, index);
			if (prompt->pair)
				ae_hit_add(pen + part->mark + glyph * PAIR_GAP * 0.5f, center_y - glyph * 0.5f,
					part->second + glyph * PAIR_GAP * 0.5f, glyph, hit_id, AE_PART_PROMPT, (short)(index | AE_PROMPT_PAIR_HIT));
		}
		pen += part->width + gap;
	}
	if (status_width > 0.0f)
		ae_draw_text(AE_FONT_BODY, label_size, right_x, text_top(AE_FONT_BODY, label_size, center_y), AE_ALIGN_RIGHT,
			AE_COLOR_MUTED, status);
	else if (font < 0 && count > 0)
	{
		/* (0.7.8: a keyboard or mouse user's hint to the keys no prompt names: the wheel, Tab, the right click; right-
		aligned in what the prompts leave, and only whole) */
		int back = 0, tab_is_a_prompt = 0;
		const char *hint;
		float hint_width;


		for (index = 0; index < count; index++)
		{
			back |= prompts[index].action == AE_ACTION_BACK;
			/* (the main menu's footer names Tab as its menu key: Tab does not move there) */
			tab_is_a_prompt |= prompts[index].key && !strcmp(prompts[index].key, "Tab");
		}
		if (tab_is_a_prompt)
			hint = back ? "Wheel scroll   Arrows move   Right-click back" : "Wheel scroll   Arrows move";
		else
			hint = back ? "Wheel scroll   Tab / Shift+Tab move   Right-click back" : "Wheel scroll   Tab / Shift+Tab move";
		hint_width = ae_draw_text_width(AE_FONT_BODY, label_size, hint);
		if (pen + gap + hint_width <= right_x)
			ae_draw_text(AE_FONT_BODY, label_size, right_x, text_top(AE_FONT_BODY, label_size, center_y), AE_ALIGN_RIGHT,
				AE_COLOR_MUTED, hint);
	}
}

int ae_prompts_pointer(struct ae_prompt const *prompts, short count, struct ae_pointer const *pointer,
	short hit_id, struct ae_event *event)
{
	struct ae_hit hit;
	int over;

	if (!prompts || !pointer || !event)
		return 0;
	over = ae_hit_at(pointer->x, pointer->y, 0, &hit) && hit.id == hit_id && hit.part == AE_PART_PROMPT &&
		hit.index >= 0 && (hit.index & ~AE_PROMPT_PAIR_HIT) < count;
	/* (the hover is this footer's only while over it: another footer's move never clears it) */
	if (pointer->moved)
	{
		if (over)
		{
			prompt_hover_id = hit_id;
			prompt_hover_index = (short)(hit.index & ~AE_PROMPT_PAIR_HIT);
		}
		else if (prompt_hover_id == hit_id)
			prompt_hover_id = prompt_hover_index = -1;
	}
	if (!pointer->left_clicks || !over)
		return 0;
	event->player = 0;
	event->action = (unsigned char)(prompts[hit.index & ~AE_PROMPT_PAIR_HIT].action +
		((hit.index & AE_PROMPT_PAIR_HIT) && prompts[hit.index & ~AE_PROMPT_PAIR_HIT].pair ? 1 : 0));
	event->device = AE_DEVICE_KEYBOARD_MOUSE;
	event->repeat = 0;
	return 1;
}

/* (0.7.6) the text-field contract in one place: a click on a footer prompt acts as that prompt (return 1, event
filled: KEEP, CANCEL); a left click anywhere but the field's well keeps the text (return 2); anything else 0.
The well may be NULL (any click outside the prompts keeps). Esc / right click / B reach the screen as BACK. */
int ae_typing_pointer(struct ae_prompt const *prompts, short count, struct ae_pointer const *pointer,
	short hit_id, struct ae_rect const *well, struct ae_event *event)
{
	if (ae_prompts_pointer(prompts, count, pointer, hit_id, event))
		return 1;
	if (!pointer || !pointer->left_clicks)
		return 0;
	if (well && well->width > 0.0f && pointer->x >= well->x && pointer->x <= well->x + well->width &&
		pointer->y >= well->y && pointer->y <= well->y + well->height)
		return 0;
	return 2;
}

/* ---------- the in-view panel (spec 6) */

/* the panel's parts, drawing units of the view: its rectangle, header row, dots row, footer */
struct panel_layout
{
	struct ae_rect rect;
	float pad, header_center, header_size, name_size, emblem, dots_y, content_top, help_y, help_height, rule_y,
		prompts_center;
};

static void panel_layout(struct ae_density const *density, float view_width, float view_height, struct panel_layout *l)
{
	struct ae_rect panel;
	float glyph = ae_size_glyph(density), stripe = units(density, PANEL_STRIPE_U);
	float body = floored_minor(density, density->metrics->body), line = units(density, density->metrics->body_line);
	float prompts_height, button, base_scale = ae_view_scale(view_width, view_height, 1.0f);

	/* (the density's s is the view's scale times UI SCALE: UI SCALE is their ratio; the panel's window pixels from
	the view's top left, to the view's own units) */
	ae_view_panel_rect(view_width, view_height, base_scale > 0.0f ? density->s / base_scale : 1.0f, &panel);
	l->rect.x = panel.x * density->pixel;
	l->rect.y = panel.y * density->pixel;
	l->rect.width = panel.width * density->pixel;
	l->rect.height = panel.height * density->pixel;
	l->pad = units(density, density->metrics->pad);
	l->header_size = ae_size_text(density);
	l->name_size = floored_minor(density, density->metrics->minor);
	l->emblem = l->header_size * 1.3f;
	l->header_center = l->rect.y + stripe + l->pad + l->emblem * 0.5f;
	l->dots_y = l->header_center + l->emblem * 0.5f + l->pad * 0.5f;
	/* (the rows sized by what they really hold: a key cap grown at VIEW, a keyboard prompt's button around one; the
	content gives up the room) */
	l->content_top = l->dots_y + dots_row_height(density) + l->pad * 0.5f;
	/* the footer, from the bottom: the prompts row, a rule over it, the help strip's two lines */
	if (line < body * 1.4f)
		line = body * 1.4f;
	button = cap_height(density, glyph) * (1.0f + 2.0f * BUTTON_PAD_Y);
	prompts_height = (button > glyph ? button : glyph) + 2.0f * units(density, density->metrics->gap);
	l->prompts_center = l->rect.y + l->rect.height - l->pad - prompts_height * 0.5f;
	l->rule_y = l->rect.y + l->rect.height - l->pad - prompts_height;
	l->help_height = 2.0f * line;
	l->help_y = l->rule_y - units(density, density->metrics->gap) - l->help_height;
	/* (a view too small for it all: the footer starts under the dots, never over the header) */
	if (l->help_y < l->content_top)
	{
		l->help_y = l->content_top;
		l->rule_y = l->help_y + l->help_height + units(density, density->metrics->gap);
		l->prompts_center = l->rule_y + prompts_height * 0.5f;
	}
}

void ae_widget_view_panel(struct ae_density const *density, float view_width, float view_height, short player,
	unsigned int player_color, const char *page_name, short page, short page_count, struct ae_rect *content)
{
	struct panel_layout l;
	char text[32];
	float x, cap;

	panel_layout(density, view_width, view_height, &l);
	/* the fill (95 %; no dim over the rest of the view) and the player's stripe */
	ae_draw_rect(l.rect.x, l.rect.y, l.rect.width, l.rect.height, units(density, density->metrics->corner),
		AE_COLOR_VIEW_PANEL);
	ae_draw_rect(l.rect.x, l.rect.y, l.rect.width, units(density, PANEL_STRIPE_U), 0.0f, player_color);
	/* the header: emblem with the slot number, "PLAYER n", the page's name on the right */
	x = l.rect.x + l.pad;
	ae_draw_rect(x, l.header_center - l.emblem * 0.5f, l.emblem, l.emblem, units(density, density->metrics->corner),
		player_color);
	snprintf(text, sizeof(text), "%d", player + 1);
	cap = l.header_size * 0.8f;
	ae_draw_text(AE_FONT_ROW, cap, x + l.emblem * 0.5f, text_top(AE_FONT_ROW, cap, l.header_center), AE_ALIGN_CENTER,
		AE_COLOR_SELECTION_TEXT, text);
	snprintf(text, sizeof(text), ae_string(AE_STR_PLAYER_N), player + 1);
	ae_draw_text(AE_FONT_ROW, l.header_size, x + l.emblem + l.pad * 0.6f, text_top(AE_FONT_ROW, l.header_size,
		l.header_center), AE_ALIGN_LEFT, AE_COLOR_TITLE, text);
	if (page_name && *page_name)
		ae_draw_text(AE_FONT_ROW, l.name_size, l.rect.x + l.rect.width - l.pad, text_top(AE_FONT_ROW, l.name_size,
			l.header_center), AE_ALIGN_RIGHT, AE_COLOR_TEXT, page_name);
	/* the page dots, the current one in the player's colour (always beside "PLAYER n") */
	if (page_count > 0)
		page_dots(density, l.rect.x + l.rect.width * 0.5f, l.dots_y, NULL, page_count, page, player_color, -1,
			l.rect.width - 2.0f * l.pad);
	/* the rule over the prompts */
	ae_draw_rect(l.rect.x + l.pad, l.rule_y, l.rect.width - 2.0f * l.pad, units(density, RULE_U), 0.0f, AE_COLOR_RULE);
	if (content)
	{
		content->x = l.rect.x + l.pad;
		content->y = l.content_top;
		content->width = l.rect.width - 2.0f * l.pad;
		content->height = l.help_y - l.content_top;
		if (content->height < 0.0f)
			content->height = 0.0f;
	}
}

void ae_view_panel_footer(struct ae_density const *density, float view_width, float view_height, float *help_y,
	float *prompts_center_y)
{
	struct panel_layout l;

	panel_layout(density, view_width, view_height, &l);
	*help_y = l.help_y;
	*prompts_center_y = l.prompts_center;
}

void ae_widget_help_strip(struct ae_density const *density, float x, float y, float width, const char *text)
{
	ae_widget_help_strip_colored(density, x, y, width, text, AE_COLOR_MUTED);
}

void ae_widget_help_strip_colored(struct ae_density const *density, float x, float y, float width, const char *text,
	unsigned int color)
{
	char lines[2][160];
	float size = floored_minor(density, density->metrics->body), line = units(density, density->metrics->body_line);
	int count, index;

	if (line < size * 1.4f)
		line = size * 1.4f;
	count = ae_wrap_text(AE_FONT_BODY, size, text, width, lines, 2);
	for (index = 0; index < count; index++)
		ae_draw_text(AE_FONT_BODY, size, x, text_top(AE_FONT_BODY, size, y + line * ((float)index + 0.5f)), AE_ALIGN_LEFT,
			color, lines[index]);
}
