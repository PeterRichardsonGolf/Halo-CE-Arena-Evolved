/*
AE_WIDGETS.H

The AE menus' widget core (ae_widgets.c, spec 4.1-4.3): the pointer's hit
rectangles, text fitted and wrapped, the separator dot and dashed outlines,
the row, the group header, and the list with its scrollbar. Each widget is one
call taking a rectangle, its state and a density (ae_style.h), drawing through
ae_draw.h in the current view's units and recording its hit rectangles. Sizes
and colours come from ae_style.h and the spec; this file and ae_widgets.c are
the only place they are applied. Pure: no engine includes (unit tests:
port/linux/tests/ae_widgets_test.c with the recording ae_draw stub).
*/

#ifndef __AE_WIDGETS_H
#define __AE_WIDGETS_H

#include <stddef.h>
#include "ae_style.h"
#include "ae_list.h"
#include "ae_ui.h"
#include "ae_motion.h"

/* hits: what the pointer can act on, recorded as widgets draw, in layout units of the whole frame */
enum { AE_HITS_MAXIMUM = 512 };
enum { AE_PART_ROW, AE_PART_ARROW_LEFT, AE_PART_ARROW_RIGHT, AE_PART_VALUE, AE_PART_TRACK, AE_PART_THUMB,
	AE_PART_TAB, AE_PART_DOT, AE_PART_PROMPT, AE_PART_CHIP, AE_PART_ITEM, AE_PART_KEY, AE_PART_CHOICE,
	AE_PART_FIELD, AE_PART_CARD, AE_PART_OUTSIDE,
	AE_PART_BASE /* (0.9.3) a changed row's struck base value */ };
struct ae_hit { struct ae_rect rect; short id, part, index, layer; };
void ae_hits_clear(void);                      /* before ae_ui_draw each frame (ae_hooks) */
void ae_hits_layer(short layer);               /* the screen index drawing now (before_draw) */
/* nonzero when a hit found the AE_HITS_MAXIMUM full since the last clear (it was dropped: ae_hooks logs it) */
int ae_hits_overflowed(void);
/* x, y, width, height in the current ae_draw view's units (stored in layout units via ae_draw_current_view) */
void ae_hit_add(float x, float y, float width, float height, short id, short part, short index);
/* the last added hit under a layout point at layer >= minimum_layer; 0 when none */
int ae_hit_at(float x, float y, short minimum_layer, struct ae_hit *hit);
/* text fitted to width with "…" (U+2026); 1 when cut; never splits a UTF-8 sequence */
int ae_fit_text(int font, float size, const char *text, float width, char *out, int out_size);
/* text wrapped at spaces into at most maximum lines of width (a word wider than the width is cut with "…", and
so is the last line when more text is left); returns the line count */
int ae_wrap_text(int font, float size, const char *text, float width, char lines[][160], int maximum);
/* the separator: a drawn dot (never U+00B7) of diameter u, centred on x, y */
void ae_widget_separator(struct ae_density const *density, float x, float center_y, float diameter_u,
	unsigned int rgba);
/* a dashed outline (chips, preview area, open card): dash_u on, dash_u off */
void ae_widget_dashed(float x, float y, float width, float height, float thickness, float dash, unsigned int rgba);

enum
{
	AE_ROW_FOCUSED = 1 << 0, AE_ROW_HOVER = 1 << 1, AE_ROW_CHANGED = 1 << 2, AE_ROW_AE = 1 << 3,
	AE_ROW_DISABLED = 1 << 4, AE_ROW_ON_BAR = 1 << 5,   /* drawn on the selection bar (dark text) */
	AE_ROW_BAR_BY_LIST = 1 << 6,                       /* the list draws the moving bar, the row not */
	AE_ROW_HOVER_LEFT = 1 << 7, AE_ROW_HOVER_RIGHT = 1 << 8,
	/* (with AE_ROW_BAR_BY_LIST) the moving bar overlaps the row: the row draws no background either */
	AE_ROW_UNDER_BAR = 1 << 9,
	/* (0.3.7 SETTINGS, spec 3) a slider: the value in a 112 u column, its track (120 u, `slider` filled) left of it; a
	sub-screen: the value a muted summary with a chevron, no arrows; a status: the value muted, read only, no arrows */
	AE_ROW_SLIDER = 1 << 10, AE_ROW_SUBSCREEN = 1 << 11, AE_ROW_STATUS = 1 << 12,
	/* (0.3.7 SETTINGS phase B, spec 3) a link: the value accent at the row's size with a chevron, no arrows (A goes to
	the linked screen); a key: the value in a key cap (KEY_CAP, navy text 15 u, 30 u high, text + 18 u), no arrows */
	AE_ROW_LINK = 1 << 13, AE_ROW_KEY = 1 << 14,
	/* (0.3.9 one lobby) the screen's primary action, a button: the START mark and the label centred; unfocused, the
	row's fill in a 2 u menu blue frame (never a fill: white is the focus's alone); focused, the selection bar as any
	row, the mark inverted (mockups-039/start-game-button A) */
	AE_ROW_PRIMARY = 1 << 15,
	/* (0.4.2 MORE OPTIONS...) a sub-screen's summary wider than its room scrolls sideways through it (marquee_ms into
	the scroll: a pause at each end, there and back) instead of being cut; cut with "…" under REDUCE MOTION */
	AE_ROW_MARQUEE = 1 << 16,
	/* (0.7.5) the value text lit under the mouse (a value that opens a list): the arrow cells' hover colour */
	AE_ROW_HOVER_VALUE = 1 << 17,
	/* (0.7.6 HOST MODERATION) a strong action: its label in the team red's light ink, a red edge when focused;
	_FRAMED: and, unfocused, a red frame round the row (a confirm's yes) */
	AE_ROW_DESTRUCTIVE = 1 << 18, AE_ROW_DESTRUCTIVE_FRAMED = 1 << 19,
	/* (0.9.0) its values' list is open over it: no arrows (they would peek out beside the list) */
	AE_ROW_NO_ARROWS = 1 << 20,
	/* (0.9.3 GAME OPTIONS) the struck base value lit under the mouse (a click on it puts the option back); the value
	of a row that still has its gametype's own muted (accent is for what was changed) */
	AE_ROW_HOVER_BASE = 1 << 21, AE_ROW_VALUE_MUTED = 1 << 22,
	/* (0.9.3 FIND A SETTING) the FOUND badge (outlined, in the accent) first among the badges after the label */
	AE_ROW_FOUND = 1 << 23,
	/* a status row's value in the title colour (a value that is a result, as a played rank) instead of muted */
	AE_ROW_VALUE_TITLE = 1 << 24
};
enum { AE_ROW_BADGES = 2 };
struct ae_row
{
	const char *label;          /* UTF-8 */
	const char *value;          /* NULL: an action row (opens something) */
	const char *base_value;     /* the struck base value, shown when AE_ROW_CHANGED */
	const char *reason;         /* shown instead of the value when AE_ROW_DISABLED */
	unsigned int flags;
	short tick_side;            /* value tick: -1, 1, 0 none */
	struct ae_motion const *tick;
	const char *old_value;      /* during a tick */
	/* (0.3.7) muted outlined badges after the label and the changed dot (RESTART, THIS PC); NULL: none */
	const char *badges[AE_ROW_BADGES];
	float slider;               /* AE_ROW_SLIDER: the value's place on the track, 0 to 1 */
	unsigned long marquee_ms;   /* AE_ROW_MARQUEE: the time since the summary showed (it starts at its left) */
	/* (0.7.0 GAME OPTIONS) the text of the accent badge AE_ROW_AE draws: COMMUNITY, NHE; NULL: AE */
	const char *source_badge;
	/* (0.9.3 FIND A SETTING) the label's letters the search found, from byte match_start for match_len bytes: a 2 u
	underline in the accent (match_len 0: none) */
	short match_start, match_len;
};
/* a row's parts (drawing units, x from the row's left) */
struct ae_row_layout
{
	float height, label_x, label_width, value_x, value_width, base_x, base_width, dot_x, badge_x, badge_width;
	float arrow_left_x, arrow_right_x, arrow_cell;
	int label_cut;
	char label[160];            /* the label as drawn (with "…" when cut) */
	/* (M2) the struck base value as drawn ("…" when short of room, empty when left out), and whether the changed dot
	and the AE badge are drawn (left out only when even an empty label leaves them no room) */
	char base[160];
	int dot, badge;
	/* (0.3.7) the value as drawn (cut with "…" only when the label would be cut otherwise: the label first, spec 3),
	the slider's track, the sub-screen's chevron, the badges after the AE badge */
	char value[160];
	float track_x, track_width, chevron_x;
	float badges_x[AE_ROW_BADGES + 1], badges_width[AE_ROW_BADGES + 1];
	int badge_count;
	/* (AE_ROW_MARQUEE) how much wider than its room (value_width) the summary is, and how far it is scrolled now */
	float value_overflow, value_offset;
};
void ae_row_layout(struct ae_density const *density, float width, struct ae_row const *row,
	struct ae_row_layout *layout);
float ae_widget_row(struct ae_density const *density, float x, float y, float width, struct ae_row const *row,
	short hit_id, short index);                                     /* returns its height */
float ae_widget_group(struct ae_density const *density, float x, float y, float width, const char *label);
/* (0.9.3 FIND A SETTING) a section header of two names with a drawn dot between: "CONTROLS . MOUSE" */
float ae_widget_group_pair(struct ae_density const *density, float x, float y, float width, const char *first,
	const char *second);
/* a marquee's offset ms into it: a pause at the start, over the overflow at speed (units a second), a pause at the
end, and back; 0 when nothing overflows */
float ae_marquee_offset(float overflow, float speed, unsigned long ms);

typedef void (*ae_list_item_draw)(void *context, short item, float x, float y, float width, float height,
	unsigned int flags /* AE_ROW_* */);
struct ae_list_view
{
	struct ae_list list;
	struct ae_motion scroll, bar;   /* first (rows) and the selection bar's row (items; drawn in drawing units), 100 ms */
	short previous_focus;
	short hover;                    /* -1 none */
	int mouse;                      /* the scrollbar's mouse look, after a mouse move, until pad / key input */
	int dragging;
	float drag_grab;                /* where in the thumb it was grabbed */
	/* (as last drawn, layout units: the scrollbar's track and thumb, for the pointer) */
	float track_top, track_height, thumb_height;
	/* (as last drawn, layout units: the list's whole rectangle, the wheel's target; and its hit layer: the wheel
	scrolls it only where nothing of a higher layer, a popover over it, lies under the pointer) */
	struct ae_rect area;
	short layer;
	/* (M2) the "▲ N more" line's room over the rows, 0 -> 1 as items go above (with the scroll, 100 ms) */
	struct ae_motion top;
	/* the fade at a cut edge as a fraction of a row's height (0: a row tall, the default) */
	float edge_fade;
};
/* a list of count items in rows rows: the focus on the first, no motion running, nothing hovered */
void ae_list_view_init(struct ae_list_view *view, short count, short rows);
/* lays out rows of the density's row height and gap in height, draws the visible ones through draw_item (clipped),
the moving selection bar, overflow fades and "▲ / ▼ N more", and the scrollbar; records hits */
void ae_widget_list(struct ae_density const *density, struct ae_list_view *view, float x, float y, float width,
	float height, ae_list_item_draw draw_item, void *context, short hit_id);
short ae_list_view_rows(struct ae_density const *density, float height);
/* the width of a list's rows, inside its scrollbar's strip */
float ae_list_view_rows_width(struct ae_density const *density, float width);
/* the list's "N more" line: its height, and "▲ N more" (up) / "▼ N more" centred on center_x in a line from top
(for row screens that scroll without a list: ae_setup_flow.c) */
float ae_widget_more_line(struct ae_density const *density);
void ae_widget_more(struct ae_density const *density, float center_x, float top, int up, int count);
/* where a list drawn at y has its rows' top now: under the "▲ N more" line's room as it is (its motion's) */
float ae_list_view_rows_top(struct ae_density const *density, struct ae_list_view const *view, float y);
/* the thumb, in the list's own coordinates (the track from 0 to track_height): never from view or frame offsets
(the M1 right-hand-view bug) */
void ae_scrollbar_thumb(short count, short rows, float first, float track_height, float minimum,
	float *thumb_y, float *thumb_height);
/* the first row for a thumb dragged to thumb_y (same coordinates) */
short ae_scrollbar_first(short count, short rows, float track_height, float thumb_height, float thumb_y);
/* events: up/down move (cursor sound), triggers / PgUp / PgDn page by the visible rows minus one, wrap off;
returns 1 when handled */
int ae_list_view_event(struct ae_list_view *view, struct ae_event const *event);
/* pointer: hover focuses only when pointer->moved; the wheel scrolls 3 rows and never moves the focus unless it
leaves the window; track click pages; thumb drags; returns the item clicked or -1 */
short ae_list_view_pointer(struct ae_list_view *view, struct ae_pointer const *pointer, short hit_id);

/* ---------- navigation (ae_widgets_nav.c, spec 4.4, 4.10, 4.13, 6) */

struct ae_tab { const char *label; int changed; int disabled; const char *disabled_reason; };
struct ae_tabs { struct ae_tab const *tabs; short count, active, hover; struct ae_motion strip;
	int drawn;   /* (M2) set at the first draw: a strip starts where it belongs, later changes slide */ };
/* draws the strip (LB / RB glyphs or Q / E caps at its ends), records hits; returns its height */
float ae_widget_tabs(struct ae_density const *density, struct ae_tabs *tabs, float x, float y, float width,
	short hit_id);
/* the next enabled tab in direction (wraps; skips disabled), or the same when none */
short ae_tabs_step(struct ae_tabs const *tabs, short direction);
/* LB / RB / Q / E / clicks: 1 handled; a click on a disabled tab returns 2 (the screen shows why) */
int ae_tabs_event(struct ae_tabs *tabs, struct ae_event const *event);
int ae_tabs_pointer(struct ae_tabs *tabs, struct ae_pointer const *pointer, short hit_id);

void ae_widget_page_dots(struct ae_density const *density, float center_x, float y, const char *page_title,
	short count, short current, unsigned int current_color, short hit_id);
short ae_page_step(short count, short current, short direction);   /* wraps */
/* in place (left / right on a row): the new index, round past the ends (the last's right is the first); the caller
starts the value tick */
short ae_value_step(short count, short current, short direction);
/* the one value step: wraps past the ends on a fresh press (repeat 0), stops at the end on a held direction's repeat;
skip (NULL: none) refuses values that cannot be chosen; current when nothing else can. ae_value_step and
ae_value_step_skip read repeat from the event being handled (ae_ui_event_repeat) */
short ae_value_step_by(short count, short current, short direction, int repeat, int (*skip)(void const *context, short index),
	void const *context);
short ae_value_step_skip(short count, short current, short direction, int (*skip)(void const *context, short index),
	void const *context);
/* a dialog's choices (up / down): the new index, an end stays the end */
short ae_choice_step(short count, short current, short direction);

/* pair: the next button's mark too, before the one label ("LB RB Filter", "LT RT Folder", d-pad left / right): a click
on that second mark sends the next action (TAB_PREVIOUS / TAB_NEXT, PAGE_UP / PAGE_DOWN, LEFT / RIGHT) */
struct ae_prompt { int button; const char *label; const char *key; /* NULL: ae_prompt_key(button) */ int action;
	int pair; };
/* the prompts of this action are drawn with a MUTED label until it is set to -1 again: the action is there but will not work now
(SERVER BROWSER's Save while SAVED is full); set before drawing a footer, cleared after */
void ae_prompts_mute_action(int action);
const char *ae_prompt_key(int button);      /* A Enter, B Esc, X Ctrl+F, Y R, LB Q, RB E, LT PgUp, RT PgDn,
                                               START F2, BACK (SELECT) F1, d-pad Left / Right */
/* a prompt's hit index for a pair's second mark: the prompt's index with this bit */
enum { AE_PROMPT_PAIR_HIT = 0x100 };
/* help lines name buttons as tokens: {A} {B} {X} {Y} {LB} {RB} {LT} {RT} {RS}; expanded into out (a stack buffer) for the
device last used (the footer's words: Enter / Esc / Ctrl+F ...; Xbox A B X Y; PlayStation Cross Circle Square
Triangle L1 ...; Nintendo by position). Returns out; call it on every draw */
const char *ae_help_button_word(int device, int button);
/* (0.9.4) a button's word on a pad you are not holding yet ("press START on a free controller"): the last pad's family,
Xbox's when the last device was the keyboard (it has no pad family) */
const char *ae_pad_button_word(int device, int button);
const char *ae_help_expand_for(int device, const char *text, char *out, size_t size);
const char *ae_help_expand(const char *text, char *out, size_t size);
unsigned int ae_prompt_tint(int device, int button);   /* AE_COLOR_PROMPT_WHITE, whatever the device and button */
/* the footer: a row whose centre is center_y; 32 u between prompts; status right-aligned at right_x (muted);
pressed: the prompt index the pointer holds down (-1) */
/* (0.9.4 button canon) the footer band: a soft dark band (#070A10) across the current view's bottom, ending at bottom_y, 125 u
tall (spec units, scaled with the density), fading in over its top 40 u (power 1.6) to 0.80 alpha: a screen draws it just
before its footer's prompts, over its background art and panels, under the prompts. Nothing is hit */
void ae_widget_footer_band(struct ae_density const *density, float bottom_y);
void ae_widget_prompts(struct ae_density const *density, float x, float center_y, struct ae_prompt const *prompts,
	short count, const char *status, float right_x, short pressed, short hit_id);
/* a click on a prompt: its action as an event of player 0 from the keyboard; 1 when sent. (A pointer move over the
prompts also sets which one shows the hover wash at the next draw) */
int ae_prompts_pointer(struct ae_prompt const *prompts, short count, struct ae_pointer const *pointer,
	short hit_id, struct ae_event *event);
/* (0.7.6) the text-field contract: 1 = a footer prompt was clicked (event filled), 2 = a click outside the field's
well (keep the text), 0 = nothing; well may be NULL */
int ae_typing_pointer(struct ae_prompt const *prompts, short count, struct ae_pointer const *pointer,
	short hit_id, struct ae_rect const *well, struct ae_event *event);
/* a drawn key cap with words (keyboard prompts, PlayStation OPTIONS / CREATE); returns its width */
float ae_widget_key_cap(struct ae_density const *density, float x, float y, float height, const char *words);
float ae_key_cap_width(struct ae_density const *density, float height, const char *words);   /* (M2) */
/* (0.3.9) a button's mark as the footer draws it for the device last used (a pad's glyph or cap, the keyboard's key
cap), height tall, its left at x, centred on center_y; on_bar: the colours for the selection bar (a navy glyph, a navy
cap with light words); a glyph's ink centred on center_y; returns its width (measure only when draw is 0) */
float ae_widget_button_mark(struct ae_density const *density, int button, float x, float center_y, float height,
	int on_bar, int draw);
/* (0.7.1) the same for a pad's device, whichever device was used last (a keyboard's prompts name keys, this a pad's
buttons); button may also be a stick's click, a drawn cap as the shoulders' */
enum { AE_MARK_LEFT_STICK = 0x40, AE_MARK_RIGHT_STICK,
	/* (a D-pad direction: the drawn cross with that arm filled, on every pad; ae_draw_dpad's order) */
	AE_MARK_DPAD_UP, AE_MARK_DPAD_DOWN, AE_MARK_DPAD_LEFT, AE_MARK_DPAD_RIGHT };
float ae_widget_pad_mark(struct ae_density const *density, int device, int button, float x, float center_y,
	float height, int on_bar, int draw);

/* the in-view panel (§6) in a view of view_width x view_height pixels, drawn in an ae_draw view of that view:
view-panel fill, a 3 u top stripe in the player colour, header (emblem with the slot number, "PLAYER n", page name),
page dots under it in the player colour; *content gets the rectangle left for the page (drawing units), above the
help strip and prompts */
void ae_widget_view_panel(struct ae_density const *density, float view_width, float view_height, short player,
	unsigned int player_color, const char *page_name, short page, short page_count, struct ae_rect *content);
/* (M2) where the panel's footer goes, drawing units: the help strip's top and the prompts row's centre (under the
content ae_widget_view_panel leaves, a rule between them and the prompts) */
void ae_view_panel_footer(struct ae_density const *density, float view_width, float view_height, float *help_y,
	float *prompts_center_y);
/* VIEW's help: two lines (Overpass 750 body, minor floor) above the prompts, the second cut with "…" */
void ae_widget_help_strip(struct ae_density const *density, float x, float y, float width, const char *text);
/* the same in a colour of its own (AE_COLOR_WARNING for a value the menus warn about) */
void ae_widget_help_strip_colored(struct ae_density const *density, float x, float y, float width, const char *text,
	unsigned int color);

/* ---------- picking (ae_widgets_pick.c, spec 4.5-4.7) */

/* the open list's width: the longest value (Overpass 900 22 u) + 76 u, at least 240 u (drawing units) */
float ae_picker_width(struct ae_density const *density, const char *const *values, short count);
/* the open list's placement: width = the longest value + 76 u (at least 240 u), items item_height, at most 8
visible; the current item over the row; upward when it would leave the bounds below; never outside bounds (the
frame, or the VIEW panel) */
void ae_picker_place(struct ae_rect const *row, struct ae_rect const *bounds, short count, short current,
	float item_height, float width, struct ae_rect *popover, short *first_visible);
/* opens the picker as a popover screen owned by owner; picked(index, context) on A / Enter / click; B / Esc / a
click outside close it unchanged and call closed(context), when set; focus returns to the opening row (focus memory). Every rect of a popover spec is in
layout units of the whole frame; view is the player's view it draws in (preflight P12: empty for FULL), so a VIEW
popover draws in that view, inside its panel */
struct ae_picker_spec
{
	const char *const *values; short count, current;
	struct ae_rect row;          /* layout units */
	struct ae_rect bounds;       /* layout units */
	struct ae_density density;
	void (*picked)(short index, void *context); void *context;
	/* called when B / Esc or a click outside closes it without a pick */
	void (*closed)(void *context);
	struct ae_rect view;         /* (M2, P12) layout units; zero size: the whole frame */
	/* (0.4.2) the row's name on a muted line over the values (NULL: none) */
	const char *title;
	/* (0.7.5) the list rows behind the popover (layout units; pitch 0: none): the title band's top edge, if it would
	cut a row's words, goes out to the middle of that row's gap (as the folder menu's edge rule; the band grows) */
	float pitch, row_height, rows_top;
	/* (0.7.7) a GRID of tiles instead of a list (the crosshair SHAPE picker): the popover fills bounds; the entries sit in
	rows of as many tiles as fit, each header (AE_PICKER_HEADER) on a line of its own; Left / Right / Up / Down move over
	the tiles, LT / RT (PAGE_UP / PAGE_DOWN) to the previous / next header's first entry. tile draws an entry's picture
	centred at (center_x, center_y), at most half from the middle (drawing units), in ink; its name is drawn under it.
	note: muted words on the title band's right ("37 SHAPES"). x_pressed: X (a screen's own switch while it is open) */
	void (*tile)(short index, float center_x, float center_y, float half, unsigned int ink, void *context);
	const char *note;
	void (*x_pressed)(void *context);
	/* (0.9.0) entries shown greyed (bit i: entry i, the first 32): drawn muted, with the current value's check when it is
	one, never focused or picked (GRAPHICS PRESET's CUSTOM); 0: none */
	unsigned long greyed;
	/* (0.9.3 GAME OPTIONS) a small outlined tag at the right of one entry (the gametype's own value: GAME TYPE'S); NULL:
	none. The list is made wide enough for it */
	const char *tag;
	short tag_index;
};
/* (0.7.7) a grid picker's layout (pure: ae_widgets_pick_test.c): the entries in rows of columns, a header (row -1) starting
a new row; rows counts the tile rows. AE_PICKER_GRID_MAXIMUM entries at most */
enum { AE_PICKER_GRID_MAXIMUM = 96 };
struct ae_picker_grid
{
	short count, columns, rows;
	short row_of[AE_PICKER_GRID_MAXIMUM], column_of[AE_PICKER_GRID_MAXIMUM];
};
void ae_picker_grid_layout(const char *const *values, short count, short columns, struct ae_picker_grid *grid);
/* where a move from focus goes: dx -1 / +1 (Left / Right, reading order), dy -1 / +1 (Up / Down: the row above / below,
the same column or that row's last), family -1 / +1 (the first entry of this header's group when not on it, else of the
previous group; the next group's first). wrap: past the ends goes round (a fresh press); else it stays. A header is
never the answer */
short ae_picker_grid_move(struct ae_picker_grid const *grid, const char *const *values, short focus, int dx, int dy,
	int family, int wrap);
/* The spec is copied, but `values` and its strings are NOT: they are read by every draw of the open picker and by
its close ghost for up to 100 ms after the pick, so they must outlive both (static or screen data, never a stack
buffer). */
int ae_picker_open(struct ae_picker_spec const *spec, short owner);
/* (0.7.6) a value starting with this character is a section's header (the rest is its name): shown small and muted,
never focused, picked or found by the type-ahead. ae_picker_focus: the focused entry of the owner's open picker, -1 when none */
#define AE_PICKER_HEADER '\x1f'
short ae_picker_focus(short owner);
/* (0.7.6) a picker's type-ahead: letters and digits jump to the next value that starts with them (the same letter again
cycles through those that do; letters typed within a second go on from each other). The source gives the characters (A-Z,
0-9) typed since its last call; the game side installs the platform's (ae_glue_text_install). Up and Down go round the
ends on a fresh press and stop on a held repeat; Home and End go to the first and last value */
void ae_picker_set_typeahead(int (*take)(char *chars, int maximum));
/* the first value from start on (round the list) whose text begins with prefix, case aside; -1 for none */
short ae_picker_find_prefix(const char *const *values, short count, short start, const char *prefix);
/* (M2) the open list drawn as a picture, not a screen (the gallery's open-state sample): placed for row in bounds
(drawing units of the current view), the current value checked, the focus on focus */
void ae_widget_picker_sample(struct ae_density const *density, struct ae_rect const *row, struct ae_rect const *bounds,
	const char *const *values, short count, short current, short focus, short hit_id);

enum { AE_CHIP_ON = 1, AE_CHIP_FOCUSED = 2, AE_CHIP_HOVER = 4, AE_CHIP_UNSUPPORTED = 8, AE_CHIP_DISABLED = 16,
	/* (0.7.5) a switch: an outline chip with a box before its label, checked while AE_CHIP_ON (the chip itself is not
	filled: ON here is the box) */
	AE_CHIP_CHECK = 32 };
struct ae_chip { const char *label; short count; /* -1 none */ unsigned int flags; };
/* lays chips out wrapping in width: rects (drawing units, relative to x, y; room for count of them); returns the
height (ae_widget_chips draws at most 32) */
float ae_chips_layout(struct ae_density const *density, float width, struct ae_chip const *chips, short count,
	struct ae_rect *rects);
float ae_widget_chips(struct ae_density const *density, float x, float y, float width, struct ae_chip const *chips,
	short count, short hit_id);
/* the LB / RB mark at either end of a row of chips (device_font: the glyph font of the device the prompts show), its ink
centred on center_y; returns its width */
float ae_widget_chip_key(int device_font, int button, float size, float x, float center_y);

struct ae_help
{
	const char *title, *body;
	const char *const *values; short value_count, current;   /* value chips; value_count 0: none */
	const char *default_value;                               /* NULL: no "Default:" line */
	const char *changed_from;                                /* NULL: unchanged */
	int preview;                                             /* reserve the preview area */
};
/* the help / preview panel in rect; *preview gets the preview area (or zero size); never takes focus. Its hits: the
value chips (AE_PART_CHIP, the value's index) and the reset (AE_PART_PROMPT, index -1) */
void ae_widget_help(struct ae_density const *density, struct ae_rect const *rect, struct ae_help const *help,
	short hit_id, struct ae_rect *preview);

/* ---------- text (ae_widgets_text.c, spec 4.8-4.9; the glue: ae_glue_text.c) */

#include "ae_text_edit.h"

/* a key typed while a field is being edited (the game's input_get_key: the platform's typing mode) */
enum { AE_TEXT_KEY_CHAR, AE_TEXT_KEY_BACKSPACE, AE_TEXT_KEY_DELETE, AE_TEXT_KEY_HOME, AE_TEXT_KEY_END,
	AE_TEXT_KEY_SELECT_ALL, AE_TEXT_KEY_COPY, AE_TEXT_KEY_PASTE };
struct ae_text_key { short kind; short shift; char character; };
/* the engine contact the pure widgets use (preflight P13): ae_glue_text_install puts the game's in (the hooks call it
when the menus are on), a test its own; with none, each does nothing (and reads nothing) */
struct ae_host
{
	void (*write_log)(const char *text);
	void (*text_begin)(int secret);
	void (*text_end)(void);
	int (*text_keys)(struct ae_text_key *keys, int maximum);
	int (*clipboard_get)(char *text, int size);
	void (*clipboard_set)(const char *text);
};
void ae_host_set(struct ae_host const *host);
void ae_host_log(const char *text);
void ae_host_text_begin(int secret);   /* secret: a password (the platform keeps its keyboard / IME from learning it) */
void ae_host_text_end(void);
int ae_host_text_keys(struct ae_text_key *keys, int maximum);
int ae_host_clipboard_get(char *text, int size);
void ae_host_clipboard_set(const char *text);
/* (ae_glue_text.c, game side) the platform's typing mode and keys, the clipboard */
void ae_glue_text_begin(int secret);   /* platform_text_field(TRUE, secret); drains input_get_key (as text_field_begin does) */
void ae_glue_text_end(void);     /* platform_text_field(FALSE) */
int ae_glue_text_keys(struct ae_text_key *keys, int maximum);   /* this frame's (input_get_key) */
int ae_glue_clipboard_get(char *text, int size);
void ae_glue_clipboard_set(const char *text);
/* (M2) the glue as the host; whether a field is being typed into (AE's own keys then stand aside: ae_input.c) */
void ae_glue_text_install(void);
int ae_glue_text_typing(void);

/* (1.0 AE_FIELD_SECRET) one * a character, no n / max count; the text's own `secret` refuses Ctrl+C */
enum { AE_FIELD_FOCUSED = 1, AE_FIELD_EDITING = 2, AE_FIELD_HOVER = 4, AE_FIELD_DISABLED = 8, AE_FIELD_ERROR = 16,
	AE_FIELD_SECRET = 32 };
struct ae_field { const char *label; const char *placeholder; struct ae_text *text; unsigned int flags;
	const char *error; unsigned long caret_since; };
float ae_widget_field(struct ae_density const *density, float x, float y, float width, struct ae_field const *field,
	short hit_id);   /* returns its height incl. label and error line */
/* (M2) where ae_widget_field puts the field's well (its box, under the label), drawing units */
void ae_field_well(struct ae_density const *density, float x, float y, float width, struct ae_field const *field,
	struct ae_rect *well);
/* (M2) typing into a field (keyboard and mouse: Enter or a click on it starts editing, preflight P17; a pad's A opens
AE's keyboard instead): begin keeps the text to restore on cancel and starts the platform's typing mode (the host);
keys applies this frame's typed keys; end keeps the text or restores it. ae_field_type applies keys to a text (pure):
typing, Backspace, Delete, Home, End, Ctrl+A / C / V; 0 when something was refused (the limit, a character fields
don't take): the caller plays failure once */
/* One physical keyboard: one typing OWNER at a time (an edit), never two fields receiving keys. A begin from another
edit commits the owner's (keeps its text, as Enter would; its done(1)) and takes the keys; only the owner's end turns
typing mode off. An edit whose screen is gone (holder no longer on the stack: ae_field_edit_guard, once a frame),
a reset stack (ae_ui_reset) or menus going away (ae_field_edit_abort) is cancelled (its text restored, done(0)) and
typing mode ends. done (optional) hears an end it didn't call itself; holder (optional) is its screen's data */
struct ae_field_edit { struct ae_text *text; struct ae_text before; int active;
	void (*done)(int keep, void *context); void *context; void const *holder; };
void ae_field_edit_begin(struct ae_field_edit *edit, struct ae_text *text);
int ae_field_edit_keys(struct ae_field_edit *edit);
void ae_field_edit_end(struct ae_field_edit *edit, int keep);
int ae_field_type(struct ae_text *text, struct ae_text_key const *keys, int count);
/* (M2) the owner's safety nets: guard ends an edit whose holder left the stack; abort ends any; live: an edit owns
the keys now */
void ae_field_edit_guard(void);
void ae_field_edit_abort(void);
/* (M2) AE's screens not shown this frame: abort only when the stack is empty (the server browser over them or no
renderer: an open edit is kept) */
void ae_field_edit_screens_hidden(void);
int ae_field_edit_live(void);
/* opens AE's keyboard (a popover) for a field: only after a pad's A on the field; a keyboard types into the field
whenever it is editing, keyboard shown or not. Its rects are layout units, view the player's view it draws in
(preflight P12: zero size for the whole frame); one per owner at a time (0 when the owner's is open) */
struct ae_keyboard_spec { struct ae_text *text; struct ae_rect field; struct ae_rect bounds; struct ae_density density;
	void (*done)(int keep, void *context); void *context;
	struct ae_rect view;         /* (M2, P12) */
	/* (M2) the field's edit: a printable key typed on a physical keyboard while this keyboard is open closes it (kept)
	and goes on typing into the field through it, the first key inserted; NULL: the key is inserted, typing ends */
	struct ae_field_edit *edit;
	/* (0.4.2) beside the field: its bottom on the field's bottom (the pickers' folder names), not its top on its top,
	when that keeps it in the bounds */
	int bottom_on_field;
	/* (0.7.0) an address field: the letters page's ' key types a colon (host:port) */
	int address; };
int ae_keyboard_open(struct ae_keyboard_spec const *spec, short owner);
/* the keyboard's keys: rects (drawing units, relative to the popover) for a page (0 letters, 1 symbols) */
short ae_keyboard_layout(struct ae_density const *density, float content_width, int page, struct ae_rect *keys,
	const char **labels, short maximum);

/* ---------- (M2, ae_widgets_dialog.c) the dialog and the roster cards (spec 4.11, 4.12) */

/* A dialog: a popover over the scrim (its open motion: ae_motion_dialog; its close is a 100 ms fade out of its ghost, the owner's ruling over preflight P7), a 4 u top
stripe (accent; an error's warning, with a warning title), the title (Overpass 900 32 u), the body (22 u on 32 u
lines), the choices as ordinary rows and its prompts inside it. The first focus is the safe choice; A / Enter picks
the focused choice, B / Esc the cancel choice (0.4.0: an error of one choice, START too); a click outside acts as
B / Esc unless a choice is destructive or it is a timed revert (0.7.8); the opener's focus is untouched (focus memory). A timed revert shows "Reverting in N s" over a 3 u accent bar draining over 10 s (REDUCE MOTION: in whole
seconds) and picks timeout_choice at 0 (ae_dialog_tick: covered by other screens too; a reset stack picks it at
once). An error plays failure as it opens and logs "ae menus: error: <title>: <body>" (the glue's reason text as it
is). Rects are layout units of the whole frame; view is the player's view it draws in (preflight P12: zero size for
FULL). The dialog copies its strings (the caller's need not outlive the call). One per owner at a time (0 when the
owner's is open); an error then is logged and fails at once and waits, shown when the slot frees (a newer error
replaces a waiting one; a reset drops it) */
enum { AE_DIALOG_CONFIRM, AE_DIALOG_TIMED_REVERT, AE_DIALOG_ERROR };
enum { AE_DIALOG_CHOICES = 5, AE_DIALOG_REVERT_MS = 10000, AE_DIALOG_CHIPS = 6 };
struct ae_dialog_spec
{
	short kind;
	const char *title, *body;
	const char *choices[AE_DIALOG_CHOICES]; short choice_count;
	short safe_choice;            /* the first focus (CANCEL on quit, KEEP after a display change, BACK on an error) */
	short cancel_choice;          /* B / Esc picks it when has_cancel (normally the safe choice); (0.7.7) -1: B / Esc closes
	                                 it, picked told -1 */
	short timeout_choice;         /* timed revert: picked at 0 (REVERT); 10 s */
	struct ae_density density;
	struct ae_rect bounds;        /* FULL: the frame; VIEW: the panel or its page (the dialog draws inside it, at its
	                                 width, and hides what is under it there) */
	struct ae_rect dim;           /* (task 17) the panel that goes dim behind it, when that is more than bounds (VIEW: the
	                                 whole panel, header included); zero width: the bounds */
	void (*picked)(short choice, void *context); void *context;
	struct ae_rect view;          /* (P12) */
	int has_cancel;               /* 0 (a zeroed spec): B / Esc does nothing; else B / Esc picks cancel_choice */
	/* (0.7.6) the choices (a bit each) that are strong actions: the team red's ink, framed in red unfocused */
	unsigned int destructive_choices;
	/* (0.7.7) a row of chips between the body and the choices (a ban's lengths, the approved F-4): left and right move the
	chip on (no wrap), its first chip_first; the choice chip_choice reads chip_labels[chip] ("BAN GOAT FOR 1 DAY");
	picked_chip, when set, hears the choice with the chip (picked is then not called). chip_count 0: none */
	const char *chips[AE_DIALOG_CHIPS]; short chip_count, chip_first, chip_choice;
	const char *chip_labels[AE_DIALOG_CHIPS];
	void (*picked_chip)(short choice, short chip, void *context);
};
int ae_dialog_open(struct ae_dialog_spec const *spec, short owner);
/* once a frame (ae_hooks, AE's screens shown or not): timed reverts at 0 pick their timeout choice wherever they are
on the stack; a waiting error opens once its slot is free */
void ae_dialog_tick(void);
/* (rc6) the open dialog whose spec's context is this one (a caller's own address): its body's words replaced while it
is open (laid out again), or it closed with no choice picked (picked not called). 1 done, 0 when none is open */
int ae_dialog_set_body(void const *context, const char *body);
int ae_dialog_close_context(void const *context);
/* (M2) a timed revert is open: the hooks tick it even with AE's menus off */
int ae_dialog_timed_open(void);
/* (M2) the hooks' frame with AE's menus off: an open timed revert counts down (the clock set to now_ms) and reverts
at 10 s; nothing else happens (the clock left alone without one) */
void ae_dialog_menus_off(unsigned long now_ms);
/* the dialog's box (layout units): 720 u wide (the body wrapped in it), up to 840 u for a wide title or choice,
centred in the bounds; under 720 u only when the room forces it: VIEW (preflight P14) at most the bounds' width less
a pad each side */
void ae_dialog_place(struct ae_dialog_spec const *spec, struct ae_rect *box);

enum { AE_CARD_FOCUSED = 1, AE_CARD_EDITING = 2, AE_CARD_AWAY = 4, AE_CARD_GUEST = 8, AE_CARD_HOST = 16,
	AE_CARD_TEAM = 32, AE_CARD_HOVER = 64, AE_CARD_ARROWS = 128 };
struct ae_roster_card
{
	const char *name; short slot; unsigned int color;          /* emblem: the colour WITH the slot number */
	const char *sub_line;                                     /* input, where, state */
	const char *team_name; unsigned int team_color;           /* AE_CARD_TEAM */
	const char *reason;                                       /* away / disconnected */
	unsigned int flags;
};
/* a roster card (66 u, VIEW 52): the emblem (42 u, VIEW 32) with the slot number, the name, one sub-line (a guest's
says "guest (not saved)", an away one's its reason), the team stripe and name, the HOST badge; focus a white bar,
editing a 2 u outline in the player's colour, away 43 %. AE_CARD_ARROWS (with the team): "<" and ">" round the team's name,
the focused card's way to change it (hits AE_PART_ARROW_LEFT / AE_PART_ARROW_RIGHT, index). Hit AE_PART_CARD, index;
returns its height */
float ae_widget_roster_card(struct ae_density const *density, float x, float y, float width,
	struct ae_roster_card const *card, short hit_id, short index);
/* the open card, always last: a dashed rule, "Press [START] to add a player (split screen)"; keyboard_only ->
"Connect a controller and press START" (hit AE_PART_CARD, index -1) */
float ae_widget_open_card(struct ae_density const *density, float x, float y, float width, int keyboard_only,
	short hit_id);
/* (0.4.2) MY PARTY, the party's list over the screen's backdrop (no panel box): a dark head "MY PARTY", a sub-head
indented AE_PARTY_INDENT_U (where the party is on the left, its count on the right), section labels, and rows: a
person's (50 u: filled with their colour, the team's in a team game, the emblem a shade darker with the slot number,
the name and a sub-line in the ink that reads on it), a bot's (36 u: a dark row, the team's stripe and emblem), an
action's (36 u: a label and an accent value) or a dashed one; 6 u between rows. The focus is a white bar (a person's
or bot's colour on a 5 u stripe, an action's an accent notch); AE_CARD_ARROWS: "< team >" on the right (hits
AE_PART_ARROW_LEFT / RIGHT, index); a badge outlined. Every row hits AE_PART_CARD, index; each returns its height and
the gap under it */
enum { AE_PARTY_PERSON, AE_PARTY_BOT, AE_PARTY_ACTION, AE_PARTY_DASHED,
	AE_PARTY_SELF, AE_PARTY_MEMBER };   /* (LOBBY's 36 u rows: this PC's person filled, another's a 15 % tint) */
#define AE_PARTY_INDENT_U 40.0f
struct ae_party_row
{
	short kind;
	const char *name;              /* a person's or bot's name; an action's label */
	const char *sub_line;          /* a person's */
	const char *value;             /* an action's, in accent */
	short slot; unsigned int color;
	const char *team_name;         /* with AE_CARD_ARROWS */
	const char *badge;             /* "HOST" */
	float right_room;              /* drawing units kept free on the right (the caller's own hint) */
	unsigned int flags;            /* AE_CARD_FOCUSED, AE_CARD_HOVER, AE_CARD_ARROWS */
};
float ae_party_row_height(struct ae_density const *density, short kind);
/* (0.7.5) the head with a tag outlined in the team red 12 u left of the count ("VPN ON"); tag NULL: as ae_widget_party_head */
float ae_widget_party_head_tag(struct ae_density const *density, float x, float y, float width, const char *where,
	const char *count, short hit_id, const char *tag);
float ae_widget_party_head(struct ae_density const *density, float x, float y, float width, const char *where,
	const char *count, short hit_id);
float ae_widget_party_section(struct ae_density const *density, float x, float y, float width, const char *label);
float ae_widget_party_row(struct ae_density const *density, float x, float y, float width,
	struct ae_party_row const *row, short hit_id, short index);
/* (ruling) the slot number's colour on an emblem: AE_COLOR_SELECTION_TEXT or AE_COLOR_TITLE, whichever contrasts
more with the emblem's colour (WCAG contrast ratio) */
unsigned int ae_emblem_number_color(unsigned int emblem_rgba);

#endif
