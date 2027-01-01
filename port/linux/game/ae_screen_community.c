/*
AE_SCREEN_COMMUNITY.C

AE's COMMUNITY SERVICES page (ae_screen_community.h): the title and its crumb, then one column per operator. On the
left ChupathingyCE (halo.milenko.org): SERVER BROWSER with the LIST GAMES I HOST row, and GAME STATS. On the right
Content Evolved by Watanoge (its address, or the custom server's): DAILY CHALLENGE, SOCIAL and NEWS. Under both the IP fact,
then DECLINE / ACCEPT side by side as the primary action's look (the selection bar when focused, a menu blue frame at
rest) and, beside them, what works either way and where the answer is changed (information only: nothing there takes
the focus). One ACCEPT covers both operators.

- Focus: DECLINE first (an opt-in is never answered by a stray A). Up / down between the row and the buttons, left /
  right between the buttons or (on the row) OFF / ON.
- A on the row turns it OFF / ON; A on DECLINE or ACCEPT answers. B, BACK and START are DECLINE. A press in the first
  half second is not taken (the press that closed the screen before it).
- The answer is written at once (ae_community_write_answer: ACCEPT turns the game list, the stats and Content
  Evolved's online day on and lists the games the player hosts as the row says; DECLINE turns everything off; the
  page's version is written with it, so an answer to an older page is asked once more); the page closes and AE's main menu comes.
- Sizes are spec units (body 20, labels 15, never under the 100 % size): the content is drawn at UI SCALE's size, a
  little smaller in 4 % steps only if it does not fit, then the gaps between parts (and the line pitch) grow by one
  factor until the IP line is 40 u over the buttons; the buttons sit 28 u over the hint line.

Its log: "ae community: open", "ae community: answered <accept|decline> (list games I host: on|off)", "closed".
*/

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "cseries.h"
#include "../src/ae_community.h"
#include "../src/ae_draw.h"
#include "../src/community_net.h"
#include "ae_hooks.h"
#include "ae_motion.h"
#include "ae_screen_community.h"
#include "ae_setup_flow.h"
#include "ae_sound.h"
#include "ae_strings.h"
#include "ae_ui.h"
#include "ae_widgets.h"

void platform_log(char const *format, ...);

enum
{
	COMMUNITY_HIT = 0x7660,
	HIT_ROWS = COMMUNITY_HIT + 1, HIT_PROMPTS
};

/* the focusable things, top to bottom, left to right */
enum { FOCUS_LIST, FOCUS_DECLINE, FOCUS_ACCEPT, FOCUS_COUNT };

/* the two operators and their addresses (consent has to say who receives the data) */
#define CHUPA "ChupathingyCE"
#define CHUPA_SITE "halo.milenko.org"
#define CE "Content Evolved"
#define CE_BY "by Watanoge"
#define WHERE "SETTINGS > ONLINE > COMMUNITY SERVICES"

static struct
{
	struct ae_flow_screen flow;
	short focus;
	short hover;
	int list_on;
	unsigned long opened_at;
	/* the room the page was last drawn in */
	struct ae_rect rects[FOCUS_COUNT];
} page;

static struct ae_screen_class const community_class;

/* ---------- the answer */

static int input_open(void)
{
	return ae_community_input_open(page.opened_at, ae_motion_now());
}

static void answer(int use)
{
	if (!input_open())
		return;
	ae_community_write_answer(use, page.list_on);
	platform_log("ae community: answered %s (list games I host: %s)", use ? "accept" : "decline",
		page.list_on ? "on" : "off");
	ae_sound_request(use ? AE_SOUND_FORWARD : AE_SOUND_BACK, 0);
	ae_ui_pop();
}

static void list_toggle(int repeat)
{
	if (!input_open())
		return;
	page.list_on = !page.list_on;
	ae_sound_request(AE_SOUND_CURSOR, repeat);
}

static void focus_set(short focus, int repeat)
{
	if (focus < 0 || focus >= FOCUS_COUNT || focus == page.focus)
		return;
	page.focus = focus;
	ae_sound_request(AE_SOUND_CURSOR, repeat);
}

/* ---------- drawing */

/* a line of text with the menus' small drop shadow, its cap height centred on cy (as the mockups place it) */
static void put(struct ae_density const *d, int font, float size, float x, float cy, unsigned int color,
	char const *text, float tracking, int align)
{
	float top = cy - ae_draw_cap_height(font, size) * 0.5f, shadow = 1.5f * d->unit;

	if (tracking > 0.0f)
	{
		ae_draw_text_tracked(font, size, tracking, x + shadow, top + shadow, align, 0x000000AAu, text);
		ae_draw_text_tracked(font, size, tracking, x, top, align, color, text);
	}
	else
	{
		ae_draw_text(font, size, x + shadow, top + shadow, align, 0x000000AAu, text);
		ae_draw_text(font, size, x, top, align, color, text);
	}
}

/* the page measured or drawn at one content size and one gap factor */
struct metrics
{
	struct ae_density const *d;
	int draw;
	/* the gap factor g: every gap between parts is multiplied by it (text sizes never change) */
	float g;
	float x, left_width, right_x, right_width, full_width;
	float y0;
	/* the buttons' top, or a negative number to put them 36 u under the IP line */
	float buttons_top;
	unsigned int const *flags;
	/* results */
	float ip_bottom, bottom;
};

/* a gap of n spec units, stretched by g */
static float gap(struct metrics const *m, float n)
{
	return n * m->d->unit * m->g;
}

/* a paragraph wrapped at width: line k's centre at cy + k * pitch (body size 20 u: pitch 1.55 grown by 0.2 (g - 1),
at most 1.75); returns the last line's centre */
static float paragraph(struct metrics const *m, float x, float cy, float width, float units, unsigned int color,
	char const *text)
{
	char lines[6][160];
	float size = units * m->d->unit, pitch = size * fminf(1.75f, 1.55f + 0.2f * (m->g - 1.0f));
	int count = ae_wrap_text(AE_FONT_BODY, size, text, width, lines, 6), index;

	for (index = 0; index < count; index++)
	{
		if (m->draw)
			put(m->d, AE_FONT_BODY, size, x, cy + (float)index * pitch, color, lines[index], 0.0f, AE_ALIGN_LEFT);
	}
	return cy + (float)(count > 0 ? count - 1 : 0) * pitch;
}

/* a section's label: body 15 u capitals, tracked .14, muted */
static void label(struct metrics const *m, float x, float cy, char const *text)
{
	if (m->draw)
		put(m->d, AE_FONT_BODY, m->d->unit * 15.0f, x, cy, AE_COLOR_MUTED, text, 0.14f, AE_ALIGN_LEFT);
}

/* an operator's head from cy: its name (row font 30 u, tracked .03, the strongest line after the title), its
by-line and address (body 18 u, TEXT: an address is not a link), what it is (body 17 u, muted), a 1 u rule 20 u under
that; returns the rule's y */
static float group(struct metrics const *m, float x, float width, float cy, char const *name, char const *by,
	char const *site, char const *about)
{
	float unit = m->d->unit, next, room;
	char shown[96];
	float last;

	if (m->draw)
	{
		next = x + ae_draw_text_tracked_width(AE_FONT_ROW, unit * 30.0f, 0.03f, name) + unit * 14.0f;
		put(m->d, AE_FONT_ROW, unit * 30.0f, x, cy, AE_COLOR_TITLE, name, 0.03f, AE_ALIGN_LEFT);
		snprintf(shown, sizeof(shown), "%s", site);
		if (by[0])
		{
			room = x + width - next - unit * 14.0f - ae_draw_text_tracked_width(AE_FONT_BODY, unit * 18.0f, 0.02f, shown);
			if (room >= ae_draw_text_width(AE_FONT_BODY, unit * 18.0f, by))
			{
				put(m->d, AE_FONT_BODY, unit * 18.0f, next, cy + unit * 3.0f, AE_COLOR_TEXT, by, 0.0f, AE_ALIGN_LEFT);
				next += ae_draw_text_width(AE_FONT_BODY, unit * 18.0f, by) + unit * 14.0f;
			}
		}
		/* (a long custom server address is cut to the column's edge) */
		while (strlen(shown) > 4 && next + ae_draw_text_tracked_width(AE_FONT_BODY, unit * 18.0f, 0.02f, shown) >
			x + width)
			shown[strlen(shown) - 1] = 0;
		put(m->d, AE_FONT_BODY, unit * 18.0f, next, cy + unit * 3.0f, AE_COLOR_TEXT, shown, 0.02f, AE_ALIGN_LEFT);
	}
	last = paragraph(m, x, cy + unit * 38.0f, width, 17.0f, AE_COLOR_MUTED, about);
	if (m->draw)
		ae_draw_rect(x, last + unit * 20.0f, width, fmaxf(1.0f, unit), 0.0f, AE_COLOR_RULE);
	return last + unit * 20.0f;
}

/* the page from the top: draws (or measures) both columns, the IP line and the buttons; sets ip_bottom and bottom */
static void run(struct metrics *m, char const *ce_site)
{
	struct ae_density const *d = m->d;
	float unit = d->unit, cy, top, left, right, row_height = ae_size_row(d);
	float button_width = (m->left_width - unit * 10.0f) * 0.5f, bottom;
	struct ae_row row;
	char news[160];
	short index;

	cy = m->y0 + unit * 10.0f;
	cy = paragraph(m, m->x, cy, m->full_width, 20.0f, AE_COLOR_TEXT,
		"Five online services from two community teams, not from Arena Evolved. Nothing is sent until you ACCEPT.") +
		gap(m, 56.0f);
	top = cy;
	/* ChupathingyCE's column */
	cy = group(m, m->x, m->left_width, top, "CHUPATHINGYCE", "", CHUPA_SITE,
		"The ChupathingyCE project, one of the Halo CE ports Arena Evolved is built on.") + gap(m, 34.0f);
	label(m, m->x, cy, "SERVER BROWSER");
	cy += gap(m, 30.0f);
	cy = paragraph(m, m->x, cy, m->left_width, 20.0f, AE_COLOR_TEXT,
		"Public internet games show up in SERVER BROWSER, and games you host can be listed there.") + gap(m, 24.0f);
	page.rects[FOCUS_LIST].x = m->x;
	page.rects[FOCUS_LIST].y = cy;
	page.rects[FOCUS_LIST].width = m->left_width;
	page.rects[FOCUS_LIST].height = row_height;
	if (m->draw)
	{
		memset(&row, 0, sizeof(row));
		row.label = "LIST GAMES I HOST";
		row.value = page.list_on ? "ON" : "OFF";
		row.flags = m->flags[FOCUS_LIST];
		ae_widget_row(d, m->x, cy, m->left_width, &row, HIT_ROWS, FOCUS_LIST);
	}
	cy += row_height + gap(m, 22.0f);
	cy = paragraph(m, m->x, cy, m->left_width, 17.0f, AE_COLOR_MUTED,
		"ON: your hosted games are listed publicly and anyone can find and join them. Needs ACCEPT.") + gap(m, 42.0f);
	label(m, m->x, cy, "GAME STATS");
	cy += gap(m, 30.0f);
	left = paragraph(m, m->x, cy, m->left_width, 20.0f, AE_COLOR_TEXT,
		"Games you host or join send their stats to the public match pages on halo.milenko.org: player names, scores, "
		"kills, medals, where players moved, the map, the time and an ID made for this PC. A host who accepted reports "
		"everyone in its games by name, players who declined too.");
	/* Content Evolved's column */
	cy = group(m, m->right_x, m->right_width, top, "CONTENT EVOLVED", CE_BY, ce_site,
		"The Content Evolved project, whose campaign, Firefight and Forge you play in Arena Evolved.") + gap(m, 34.0f);
	label(m, m->right_x, cy, "DAILY CHALLENGE");
	cy += gap(m, 30.0f);
	cy = paragraph(m, m->right_x, cy, m->right_width, 20.0f, AE_COLOR_TEXT,
		"Today's daily challenge and its leaderboards, which show your profile's name. Each run you finish sends your "
		"profile's name, score, time, difficulty, skulls, medals, kills and deaths.") + gap(m, 42.0f);
	label(m, m->right_x, cy, "SOCIAL");
	cy += gap(m, 30.0f);
	cy = paragraph(m, m->right_x, cy, m->right_width, 20.0f, AE_COLOR_TEXT,
		"Friends, who is online, and chat. An account for this PC is made with no sign-up, tied to a random key made for "
		"this PC. It gets your profile's name, emblem, service XP and rank, Firefight totals, what you are doing (in a "
		"menu or a game, the map, game, gametype, players, whether you host, and the invite when friends may join), "
		"each chat line you send with who it goes to, and some of your social settings.") + gap(m, 42.0f);
	label(m, m->right_x, cy, "NEWS");
	cy += gap(m, 30.0f);
	right = paragraph(m, m->right_x, cy, m->right_width, 20.0f, AE_COLOR_TEXT,
		ae_help_expand("The release notes on the main menu's {X} NEWS, read from GitHub (github.com), which sees your IP address.",
		news, sizeof(news)));
	/* under both: the IP fact at body size, then the answer */
	cy = fmaxf(left, right) + gap(m, 52.0f);
	cy = paragraph(m, m->x, cy, m->full_width, 20.0f, AE_COLOR_TEXT,
		"Every one of these servers sees your IP address. Arena Evolved does not run them, so it cannot promise they "
		"are safe, private or always online.");
	m->ip_bottom = cy + unit * 20.0f * 0.4f;
	if (m->buttons_top >= 0.0f)
		cy = m->buttons_top;
	else
		cy += gap(m, 36.0f);
	bottom = cy;
	for (index = FOCUS_DECLINE; index <= FOCUS_ACCEPT; index++)
	{
		page.rects[index].x = m->x + (float)(index - FOCUS_DECLINE) * (button_width + unit * 10.0f);
		page.rects[index].y = bottom;
		page.rects[index].width = button_width;
		page.rects[index].height = row_height;
		if (m->draw)
		{
			memset(&row, 0, sizeof(row));
			row.label = index == FOCUS_DECLINE ? "DECLINE" : "ACCEPT";
			row.flags = m->flags[index] | AE_ROW_PRIMARY;
			ae_widget_row(d, page.rects[index].x, bottom, button_width, &row, HIT_ROWS, index);
		}
	}
	m->bottom = bottom + row_height;
	/* beside the buttons, information only: where it works anyway, where the answer is changed */
	if (m->draw)
	{
		put(d, AE_FONT_BODY, unit * 15.0f, m->right_x, bottom + unit * 10.0f, AE_COLOR_MUTED, "WORKS EITHER WAY", 0.14f,
			AE_ALIGN_LEFT);
		put(d, AE_FONT_BODY, unit * 17.0f, m->right_x + unit * 230.0f, bottom + unit * 10.0f, AE_COLOR_TEXT,
			"LAN games, invites, JOIN BY ADDRESS, the campaign, Firefight.", 0.0f, AE_ALIGN_LEFT);
		put(d, AE_FONT_BODY, unit * 15.0f, m->right_x, bottom + unit * 40.0f, AE_COLOR_MUTED, "CHANGE IT LATER", 0.14f,
			AE_ALIGN_LEFT);
		put(d, AE_FONT_ROW, unit * 17.0f, m->right_x + unit * 230.0f, bottom + unit * 40.0f, AE_COLOR_TITLE, WHERE, 0.0f,
			AE_ALIGN_LEFT);
	}
}

/* the line under the content: what the focused thing does */
static char const *help_for(short focus)
{
	if (focus == FOCUS_LIST)
		return page.list_on ? "Anyone can find and join the games you host, once you ACCEPT." :
			"Your games stay off the public list. Turn it on to let anyone find and join them.";
	if (focus == FOCUS_ACCEPT)
		return "Turns on all five. Your games stay off the public list unless LIST GAMES I HOST is ON.";
	return "Keeps all five off. Nothing is sent.";
}

static void community_draw(struct ae_screen *instance)
{
	struct ae_flow_screen *flow = &page.flow;
	struct ae_layout layout;
	struct ae_density content;
	struct metrics m;
	unsigned int flags[FOCUS_COUNT];
	float scale = ae_settings_ui_scale(), fit, help_cy, buttons_top, grow;
	short index;
	char site[160];

	(void)instance;
	ae_flow_full_density(flow);
	ae_draw_current_layout(&layout);
	ae_flow_title(flow, "COMMUNITY SERVICES", "BEFORE YOU PLAY ONLINE");
	/* (the address data goes to: the default server, or the custom one community.server_mode picked; no scheme) */
	community_net_server_text(site, sizeof(site));
	if (!strncmp(site, "https://", 8))
		memmove(site, site + 8, strlen(site + 8) + 1);
	for (index = 0; index < FOCUS_COUNT; index++)
		flags[index] = 0;
	memset(&m, 0, sizeof(m));
	m.d = &content;
	m.flags = flags;
	m.x = ae_flow_left_x(flow);
	m.left_width = flow->frame.rect.width * AE_FLOW_ROWS_WIDTH;
	m.right_x = flow->frame.rect.x + flow->frame.rect.width * (1040.0f / 1920.0f);
	m.right_width = ae_flow_right_x(flow) - m.right_x;
	m.full_width = ae_flow_right_x(flow) - m.x;
	m.y0 = ae_frame_y(&flow->frame, 200.0f / 1080.0f);
	/* the content's size: UI SCALE's, smaller in 4 % steps only until it fits at g = 1, never under the 100 % size; above
	100 % it is the 100 % size (spec: body 20 px, labels 15 px) */
	for (fit = scale > 1.0f ? 1.0f / scale : 1.0f;; fit -= 0.04f)
	{
		if (scale * fit < 1.0f)
			fit = 1.0f / scale;
		ae_density_full(layout.height * layout.scale, scale * fit, &content);
		/* (the help line's place: a baseline 44 content-size u over the footer's room, as the cap-centred line's
		centre; at the content's size so it never stands lower than the text it helps) */
		help_cy = ae_flow_content_bottom(flow) - content.unit * 44.0f -
			ae_draw_cap_height(AE_FONT_BODY, content.unit * 21.0f) * 0.5f;
		buttons_top = help_cy - ae_draw_cap_height(AE_FONT_BODY, content.unit * 21.0f) - content.unit * 28.0f -
			ae_size_row(&content);
		m.draw = 0;
		m.g = 1.0f;
		m.buttons_top = buttons_top;
		run(&m, site);
		if (m.ip_bottom + content.unit * 30.0f <= buttons_top || scale * fit <= 1.0f)
			break;
	}
	/* the gaps: stretched (steps of .05, at most 2.2) while the IP line stays 40 u over the buttons */
	grow = 1.0f;
	while (grow < 2.2f)
	{
		m.g = grow + 0.05f;
		run(&m, site);
		if (m.ip_bottom + content.unit * 40.0f > buttons_top)
			break;
		grow += 0.05f;
	}
	m.g = grow;
	for (index = 0; index < FOCUS_COUNT; index++)
	{
		flags[index] = 0;
		if (page.focus == index)
			flags[index] |= AE_ROW_FOCUSED;
		if (page.hover == index)
			flags[index] |= AE_ROW_HOVER;
	}
	m.draw = 1;
	/* a dark panel behind the content (navy, alpha 180) so the text keeps its contrast over the bright scene: x 80..1840,
	from y 190 to a little under the hint */
	ae_draw_rect(ae_frame_x(&flow->frame, 80.0f / 1920.0f), ae_frame_y(&flow->frame, 190.0f / 1080.0f),
		flow->frame.rect.width * (1760.0f / 1920.0f),
		help_cy + content.unit * 17.0f - ae_frame_y(&flow->frame, 190.0f / 1080.0f), 0.0f, 0x10161CB4u);
	run(&m, site);
	put(&content, AE_FONT_BODY, content.unit * 21.0f, m.x, help_cy, AE_COLOR_TITLE, help_for(page.focus), 0.0f,
		AE_ALIGN_LEFT);
	flow->prompt_count = 0;
	flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_A, "Select", AE_ACTION_ACCEPT);
	flow->prompts[flow->prompt_count++] = ae_flow_prompt(AE_BUTTON_B, "Decline", AE_ACTION_BACK);
	ae_flow_draw_prompts(flow);
}

/* ---------- input */

static int community_handle(struct ae_screen *instance, struct ae_event const *event)
{
	(void)instance;
	switch (event->action)
	{
	case AE_ACTION_BACK:
	case AE_ACTION_START:
		/* (B, Esc and START are DECLINE) */
		answer(0);
		return 1;
	case AE_ACTION_ACCEPT:
		if (page.focus == FOCUS_LIST)
			list_toggle(0);
		else
			answer(page.focus == FOCUS_ACCEPT);
		return 1;
	case AE_ACTION_UP:
		if (page.focus != FOCUS_LIST)
			focus_set(FOCUS_LIST, event->repeat);
		return 1;
	case AE_ACTION_DOWN:
		if (page.focus == FOCUS_LIST)
			focus_set(FOCUS_DECLINE, event->repeat);
		return 1;
	case AE_ACTION_LEFT:
	case AE_ACTION_RIGHT:
		if (page.focus == FOCUS_LIST)
			list_toggle(event->repeat);
		else
			focus_set(event->action == AE_ACTION_LEFT ? FOCUS_DECLINE : FOCUS_ACCEPT, event->repeat);
		return 1;
	default:
		return 1;
	}
}

static void community_pointer(struct ae_screen *instance, struct ae_pointer const *pointer)
{
	struct ae_event event;
	struct ae_hit hit;
	int over;

	if (ae_prompts_pointer(page.flow.prompts, page.flow.prompt_count, pointer, HIT_PROMPTS, &event))
	{
		event.device = AE_DEVICE_KEYBOARD_MOUSE;
		community_handle(instance, &event);
		return;
	}
	over = ae_hit_at(pointer->x, pointer->y, 0, &hit) && hit.id == HIT_ROWS && hit.index >= 0 &&
		hit.index < FOCUS_COUNT;
	if (pointer->moved)
	{
		page.hover = over ? hit.index : -1;
		if (over)
			focus_set(hit.index, 0);
	}
	if (!over || !pointer->left_clicks)
		return;
	page.focus = hit.index;
	if (hit.index == FOCUS_LIST)
		list_toggle(0);
	else
		answer(hit.index == FOCUS_ACCEPT);
}

static void community_leave(struct ae_screen *instance)
{
	(void)instance;
	platform_log("ae community: closed");
}

static struct ae_screen_class const community_class =
{
	.name = "community services", .leave = community_leave, .handle = community_handle, .draw = community_draw,
	.pointer = community_pointer,
};

int ae_screen_community_open(void)
{
	if (ae_ui_depth())
		return 0;
	memset(&page, 0, sizeof(page));
	page.flow.hit_rows = HIT_ROWS;
	page.flow.hit_prompts = HIT_PROMPTS;
	page.focus = FOCUS_DECLINE;
	page.hover = -1;
	page.opened_at = ae_motion_now();
	if (!ae_ui_push(&community_class, AE_OWNER_ANY, &page))
		return 0;
	/* (owner 11-11: opened in the main menu's place at the first start, the game's own menus drew through it: hidden
	here as AE's main menu hides them) */
	ae_ui_replace_menus();
	platform_log("ae community: open");
	(void)ae_settings_ui_scale();
	return 1;
}
