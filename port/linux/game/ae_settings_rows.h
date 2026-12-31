/*
AE_SETTINGS_ROWS.H

The 0.3.7 menus' SETTINGS model (ae_settings_rows.c; the design: the mockups' SPEC.md and rows.md): the ten groups,
every row of every group (CONTROLS, VIEW, HUD: each player's own; VIDEO, SPLIT SCREEN (0.9.0), AUDIO, ONLINE, CHAT AND
STREAMING, SYSTEM: this PC's; ACCESSIBILITY: both), what each shows and when, which rows grey out and why, its values
(as shown and as the setting's text), the sections, and the texts of the KEEP / UNDO and RESTORE DEFAULTS dialogs.
The screens (ae_screen_settings.c) read and write the values through the glue. Pure: no engine includes (unit test:
port/linux/tests/ae_settings_rows_test.c).

A row's key is a config.toml setting ("display.fov") or one of the profile's own ten ("profile.button_preset"); its
values' texts are that setting's ("toggle", "0.25", "true"; a profile row's numbers as text).
*/

#ifndef __AE_SETTINGS_ROWS_H
#define __AE_SETTINGS_ROWS_H

#include <stddef.h>

enum
{
	/* (0.9.0) SPLIT SCREEN right after VIDEO */
	AE_SETTINGS_CONTROLS, AE_SETTINGS_VIDEO, AE_SETTINGS_SPLIT, AE_SETTINGS_VIEW, AE_SETTINGS_AUDIO, AE_SETTINGS_HUD, AE_SETTINGS_CHAT,
	AE_SETTINGS_ONLINE, AE_SETTINGS_ACCESSIBILITY,
	/* (rc8) the campaign's rules, before SYSTEM */
	AE_SETTINGS_CAMPAIGN, AE_SETTINGS_SYSTEM, AE_SETTINGS_GROUPS
};
/* (0.7.7) HUD > RETICLE's own pages, reached from its rows and not listed in SETTINGS: the CROSSHAIR editor and the
per-weapon list (CROSSHAIR WEAPONS); B goes back to HUD */
enum { AE_SETTINGS_CROSSHAIR = AE_SETTINGS_GROUPS, AE_SETTINGS_CROSSHAIR_WEAPONS, AE_SETTINGS_PAGES };
/* whose a group's settings are: each player's own, this PC's, or both (ACCESSIBILITY, CHAT AND STREAMING) */
enum { AE_SETTINGS_PLAYER, AE_SETTINGS_PC, AE_SETTINGS_MIXED };
struct ae_settings_group_info
{
	const char *name;
	const char *line;          /* the top level's line, the panel's text and the help */
	short whose;
	int built;                 /* its rows are here (0: listed only, "COMING SOON") */
};
struct ae_settings_group_info const *ae_settings_group(short group);

/* (phase B) LINK: the same setting as another group's row (A goes there, left / right step it here too); KEY: a key
cap, read only for now (PUSH TO TALK: KEY BINDINGS sets it) */
enum { AE_SETTINGS_SPINNER, AE_SETTINGS_TOGGLE, AE_SETTINGS_SLIDER, AE_SETTINGS_SUBSCREEN, AE_SETTINGS_LINK,
	AE_SETTINGS_KEY };
/* when a row shows (rows.md's "shown when") */
enum
{
	AE_SETTINGS_ALWAYS, AE_SETTINGS_WHEN_DUALSENSE, AE_SETTINGS_WHEN_KEYBOARD, AE_SETTINGS_WHEN_MOUSE_CLASSIC,
	AE_SETTINGS_WHEN_MOUSE_MCC, AE_SETTINGS_WHEN_ZOOM_BOTH, AE_SETTINGS_WHEN_MOUSE_ZOOM_BOTH, AE_SETTINGS_WHEN_CLOCK,
	AE_SETTINGS_WHEN_GLOW, AE_SETTINGS_WHEN_PANEL, AE_SETTINGS_WHEN_CALLOUTS,
	/* (phase B) */
	AE_SETTINGS_WHEN_WINDOWED, AE_SETTINGS_WHEN_NOT_WINDOWED, AE_SETTINGS_WHEN_PERFORMANCE, AE_SETTINGS_WHEN_OVERLAY_LINE,
	/* (0.7.6) a Nintendo pad is this player's: A/B SWAP */
	/* (HIDDEN: a setting config.toml still takes, with no row: the HDR ones, withdrawn as upstream's are) */
	AE_SETTINGS_WHEN_NINTENDO, AE_SETTINGS_HIDDEN,
	 AE_SETTINGS_WHEN_VOICE, AE_SETTINGS_WHEN_PUSH_TO_TALK, AE_SETTINGS_WHEN_MAP_DOWNLOAD,
	AE_SETTINGS_WHEN_MAP_SEED, AE_SETTINGS_WHEN_DISCORD, AE_SETTINGS_WHEN_STREAMER,
	AE_SETTINGS_WHEN_GYRO,
	/* (rc4) the right trackpad aims (input.trackpad_aim): its sensitivity shows */
	AE_SETTINGS_WHEN_TRACKPAD,
	/* MEDALS is on (display.medals): MEDAL STYLE shows */
	AE_SETTINGS_WHEN_MEDALS,
	/* MARK PROMPT is on (display.mark_prompt): its LOOK and PLACE show */
	AE_SETTINGS_WHEN_MARK_PROMPT,
	/* HUD STYLE is not AE (display.hud_style): AE's style draws Kenney's glyphs whatever BUTTON STYLE says; CLASSIC's pictures are the ones it chooses */
	AE_SETTINGS_WHEN_NOT_AE_HUD,
	/* HUD STYLE is AE (display.hud_style): CUSTOM HUD changes AE's HUD, so it applies (the greyed rows' condition) */
	AE_SETTINGS_WHEN_AE_HUD,
	/* HUD STYLE is AE and CUSTOM HUD is not HYBRID: the rows that change AE's whole HUD apply (HYBRID draws the game's own HUD
	with AE's strip and timers only) */
	AE_SETTINGS_WHEN_AE_HUD_FULL,
	/* (TEST RUN) DEV MODE is on (system.dev_mode): the TEST RUN row */
	AE_SETTINGS_DEV_MODE,
	/* the DEV MODE switch: shown unless this is a release build, or DEV MODE is already on (so a release player who set it
	in config.toml can turn it off) */
	AE_SETTINGS_WHEN_DEV_SWITCH,
	/* AIM CONTROL is MODERN (input.aim_control): LOOK ACCELERATION shows */
	AE_SETTINGS_WHEN_AIM_MODERN,
	/* (0.9.0, the greyed rows' conditions: ae_settings_row_greyed) RESOLUTION SCALING is NATIVE
	(display.resolution_scaling); two players play TOP AND BOTTOM (display.split_two_players, AUTO by the screen's
	shape) */
	AE_SETTINGS_WHEN_SCALING_NATIVE, AE_SETTINGS_WHEN_TOP_AND_BOTTOM,
	/* (0.9.0, LOW LATENCY's) V-SYNC is on (display.vsync); SMOOTH MOTION is on (display.interpolation) */
	AE_SETTINGS_WHEN_VSYNC, AE_SETTINGS_WHEN_SMOOTH_MOTION,
	/* (rc6) the player's pad is a Steam Controller, read directly or behind Steam Input (the TRACKPAD section); and with
	TRACKPAD AIM on; the greyed conditions: Steam Input is not driving the pad; GYRO AIMING answers (not Steam's pad
	without a gyroscope) */
	AE_SETTINGS_WHEN_TRACKPAD_PAD, AE_SETTINGS_WHEN_TRACKPAD_PAD_AIM, AE_SETTINGS_WHEN_STEAM_INPUT_OFF,
	AE_SETTINGS_WHEN_GYRO_LIVE, AE_SETTINGS_WHEN_GYRO_PAD,
	/* (rc8, CAMPAIGN) GO CRAZY is on (game.randomizer_crazy): its four rows show; SCORING is on (game.campaign_score): the rows
	that need it (the greyed rows' condition) */
	AE_SETTINGS_WHEN_CRAZY, AE_SETTINGS_WHEN_CAMPAIGN_SCORE,
	/* (rc8, DAILY CHALLENGE) COMMUNITY SERVICES is on (network.community_services "yes"): ONLINE DAY AND BOARDS applies; ONLINE DAY AND BOARDS
	is on as well: the online rows under it apply */
	AE_SETTINGS_WHEN_COMMUNITY_SERVICES, AE_SETTINGS_WHEN_DAILY_ONLINE,
	/* greyed conditions: V-SYNC off; SOUND on; HOSTED GAME STATS on; a stick layout AIM CONTROL: MODERN acts for; RETICLE
	SCALING FOLLOWS FOV */
	AE_SETTINGS_WHEN_VSYNC_OFF, AE_SETTINGS_WHEN_SOUND, AE_SETTINGS_WHEN_HOSTED_STATS, AE_SETTINGS_WHEN_LISTED, AE_SETTINGS_WHEN_MODERN_STICKS,
	AE_SETTINGS_WHEN_RETICLE_FOLLOWS_FOV,
	/* RANDOMIZER, ALLY RETICLE, REVERB on; FORCE HIGHEST MODEL DETAIL off; VIEWMODELS on; PLAYER NAMES not NONE; TEXT
	CHAT shown; network.map_share true */
	AE_SETTINGS_WHEN_RANDOMIZER, AE_SETTINGS_WHEN_ALLY_RETICLE, AE_SETTINGS_WHEN_REVERB,
	AE_SETTINGS_WHEN_NOT_FULL_DETAIL, AE_SETTINGS_WHEN_VIEWMODELS, AE_SETTINGS_WHEN_NAMES, AE_SETTINGS_WHEN_TEXT_CHAT,
	AE_SETTINGS_WHEN_MAP_SHARE
};
struct ae_settings_row
{
	short group;
	const char *section;
	const char *label;
	short kind;
	const char *key;
	const char *const *texts;  /* as shown */
	const char *const *values; /* as the setting has them */
	short count;               /* 0: the values are set at run time (ae_settings_set_values: CALLOUT VOICE, RESOLUTION,
	                              WINDOW SIZE, OUTPUT DEVICE, INPUT DEVICE) */
	short when;
	const char *help;
	/* AE_SETTINGS_RESTART: needs a restart (its RESTART badge; leaving SETTINGS asks); AE_SETTINGS_THIS_PC: a PC row in
	a player's group (its THIS PC badge while 2+ players are joined) */
	short flags;
};
/* AE_SETTINGS_PILL_ALWAYS: its THIS PC badge shows with one player too (DEV MODE's) */
enum { AE_SETTINGS_RESTART = 1, AE_SETTINGS_THIS_PC = 2, AE_SETTINGS_PILL_ALWAYS = 4 };
short ae_settings_row_count(void);
struct ae_settings_row const *ae_settings_row(short index);
/* the row of a key, -1 */
short ae_settings_row_of(const char *key);
/* whether a value written to a key needs the loading screen itself on (display.loading_screen): a least time over 0 */
int ae_settings_row_wants_loading_screen(const char *key, const char *value);
/* (0.9.3 FIND A SETTING) words a player would type that the row's label lacks ("FOV" for FIELD OF VIEW, "TEARING" for
V-SYNC): about forty rows have them; "" for the rest */
const char *ae_settings_row_keywords(struct ae_settings_row const *row);
/* whether a value about to be set is the switch to the classic menus (display.arena_menus "true" -> "false"): the one
edit that asks first */
int ae_settings_menus_warning_wanted(const char *key, const char *before, const char *value);
/* the HUD STYLE a switch to the classic menus sets ("classic"); saved gets the style it replaces ("" when that was
classic already) */
const char *ae_settings_hud_style_on_switch(const char *style, char *saved, int size);
/* when the Arena Evolved menus are back: the HUD STYLE to write (the saved one) when the player's is still "classic",
else NULL */
const char *ae_settings_hud_style_restore(int arena_menus, const char *style, const char *saved);
/* a row's values (a run-time row's as set) */
short ae_settings_value_count(struct ae_settings_row const *row);
const char *ae_settings_value_text(struct ae_settings_row const *row, short index);
const char *ae_settings_value_of(struct ae_settings_row const *row, short index);
/* CALLOUT VOICE's values: the voices' folder names (shown upper-cased); copied, up to 32 */
void ae_settings_set_voices(const char *const *names, short count);
/* a run-time row's values (its key's): as shown and as the setting has them, copied (up to 64, 63 characters each);
texts NULL: the values upper-cased. 0 when the key is not a run-time row's */
int ae_settings_set_values(const char *key, const char *const *texts, const char *const *values, short count);
/* a row whose values include the empty text (LANGUAGE's English): "" is a value of its own there */
int ae_settings_row_takes_empty(struct ae_settings_row const *row);

/* what the rows' "shown when" reads: the player's devices, and a setting's text as the player has it now */
struct ae_settings_facts
{
	int keyboard;              /* this player plays with the keyboard and mouse */
	int dualsense;             /* a DualSense is this player's pad */
	const char *(*value)(void *context, const char *key);
	void *context;
	int hdr_display;           /* (phase B) the display reports HDR */
	int release_build;         /* this is a release build (build_identity_channel() is "release") */
	int nintendo;              /* (0.7.6) a Nintendo pad is this player's */
	long screen_width, screen_height;  /* (0.9.0) the window's pixels (TWO PLAYERS' AUTO); 0: not known, 16:9 */
	/* (rc6) the player's pad as a Steam Controller: 0 none, 1 the game reads it, 2 Steam Input drives it (its virtual
	pad, known to be a Steam Controller behind it), 3 Linux has not given the game access to one and no other pad has a
	gyroscope (the GYRO section hides); pad_gyro: the pad reports a gyroscope */
	int steam_pad;
	int pad_gyro;
};
int ae_settings_row_shown(struct ae_settings_row const *row, struct ae_settings_facts const *facts);

/* (rc6) a row's label and help for the player's pad: a Steam Controller's EXTRA BUTTONS where other pads have BACK PADDLES
(its help names L4, R4, L5, R5 and the buttons on its front); every other row's own */
const char *ae_settings_row_label(struct ae_settings_row const *row, struct ae_settings_facts const *facts);
const char *ae_settings_row_help(struct ae_settings_row const *row, struct ae_settings_facts const *facts);

/* the A prompt of a row whose A does not list its values: "Open" (a sub-screen; CROSSHAIR's editor), "Change key" (a
KEY row), "Go to <GROUP>" (a LINK row); else NULL */
const char *ae_settings_row_accept_label(struct ae_settings_row const *row);

/* (0.9.0) a greyed row: shown, but it cannot apply now (style A: its reason in the value's place, it takes the focus,
left / right do nothing, A goes to the row it needs). A row greys while its condition (an AE_SETTINGS_WHEN_*) does not
hold. reason: "Needs <ROW>: <VALUE>", the row and value names as shown; needs: the key of the row that would make it
apply; help: the help line while greyed, a full sentence naming the condition, then "A goes to <ROW>." */
struct ae_settings_grey { const char *reason, *needs, *help; };
/* (needs NULL: nothing to go to: Steam Input sets the row, so A fails, left / right do nothing, and the prompts drop
ALL VALUES and Change) */
/* nonzero when the row is greyed now (grey, if not NULL, says why); 0 when it applies */
int ae_settings_row_greyed(struct ae_settings_row const *row, struct ae_settings_facts const *facts,
	struct ae_settings_grey *grey);
/* whether input of any kind (a pad's arrows, a mouse's click on the arrows or the track, the wheel with Ctrl, a typed value, A) may
change or open the row now: not while it is greyed. The one test every input path of a row asks */
int ae_settings_row_accepts_input(struct ae_settings_row const *row, struct ae_settings_facts const *facts);
/* the row whose key is "video.graphics_preset" is VIDEO's GRAPHICS PRESET: no setting of its own, its value is
ae_graphics_preset.h's reading of four other rows */
#define AE_SETTINGS_PRESET_KEY "video.graphics_preset"

/* a group's list: its shown rows (their indices) under their sections' headers (AE_SETTINGS_HEADER | the section's
first row); returns the entries */
enum { AE_SETTINGS_HEADER = 0x4000, AE_SETTINGS_ENTRIES = 128, AE_SETTINGS_SECTIONS = 8 };
short ae_settings_entries(short group, struct ae_settings_facts const *facts, short *entries, short maximum);
int ae_settings_entry_is_header(short entry);
/* the section name of an entry (a header's, or its row's) */
const char *ae_settings_entry_section(short entry);
/* the sections of a list: the header's place, the rows under it */
struct ae_settings_section { const char *name; short header, rows; };
short ae_settings_sections(short const *entries, short count, struct ae_settings_section *sections, short maximum);
/* the section of an entry's place, -1 */
short ae_settings_section_at(struct ae_settings_section const *sections, short count, short place);
/* past headers, from place in direction (1, -1): the next row's place, else place */
short ae_settings_row_step(short const *entries, short count, short place, short direction);

/* the value index of a setting's text: the exact text, else (a number) the nearest; -1 when none fits */
short ae_settings_value_index(struct ae_settings_row const *row, const char *text);
/* a slider's place, 0 to 1 */
float ae_settings_slider(struct ae_settings_row const *row, short index);

/* (0.3.9) a number row: a slider whose value may be any number of its range to 0.01, stepped 0.01 at a time (Shift
with the arrows, Ctrl with the wheel) or typed, besides its steps. 0.3.9: the MOUSE sensitivities; 0.4.0's PC pass
adds the other sliders to the table (ae_settings_rows.c numbers[]). special: a value of its own outside the range
(VERTICAL SENSITIVITY's 0, SAME) */
struct ae_settings_number { double minimum, maximum, special; int has_special; };
/* 0 when the row is not a number row */
int ae_settings_row_number(struct ae_settings_row const *row, struct ae_settings_number *number);
/* a number as its setting's text: rounded to 0.01, one decimal unless the hundredths are not 0 ("1.37", "1.4", "10.0") */
void ae_settings_number_text(double value, char *text, size_t size);
/* a number row's value as shown: its step's text when it is a step's value ("1.0", "SAME"), else the number */
void ae_settings_number_shown(struct ae_settings_row const *row, const char *value, char *text, size_t size);
/* whether a text may stand in a number row's field as it is typed: digits and one '.', at most two decimals, at most
AE_SETTINGS_NUMBER_TYPED characters (empty too) */
enum { AE_SETTINGS_NUMBER_TYPED = 5 };
int ae_settings_number_typing_ok(const char *typed);
/* a typed text's value, as the setting's text: clamped to the range (the special exactly as typed: "0" is SAME) and
rounded to 0.01. 0 when it has no number (empty, ".") */
int ae_settings_number_typed(struct ae_settings_row const *row, const char *typed, char *text, size_t size);
/* a step from the value now (direction 1, -1). fine: 0.01, held at the range's ends (0 there; from the special, the
range's end on that side); else the next step's value past it (an off-step 1.37 goes to 1.5 and 1.25), round past the
ends as every row. wrap: a fresh press (the fine step too goes round to the other end); 0 on a held repeat: it stops at
the end (0 returned). text: the setting's text */
int ae_settings_number_step(struct ae_settings_row const *row, const char *now, short direction, int fine, int wrap, char *text,
	size_t size);
/* (0.7.0) a whole-number row: a spinner whose list (AUTO, 30 ... 360, NONE) holds some values, any whole number of its
range typed besides (FRAME RATE LIMIT: 30 to 1000). 0 when the row is not one */
struct ae_settings_whole { long minimum, maximum; const char *suffix; };
int ae_settings_row_whole(struct ae_settings_row const *row, struct ae_settings_whole *whole);
/* the value as shown: a list value's text, else the number itself ("237") */
void ae_settings_whole_shown(struct ae_settings_row const *row, const char *value, char *text, size_t size);
/* the TARGET FRAMERATE rows (one player's and split screen's) show only a value their list has: a value it lacks shows as
its own text in capitals ("75"), not as a nearby entry. 1 when the row is one of them and the text was written */
int ae_settings_exact_shown(struct ae_settings_row const *row, const char *value, char *text, size_t size);
/* whether a text may stand in the field as it is typed: digits, at most AE_SETTINGS_WHOLE_TYPED of them (empty too) */
enum { AE_SETTINGS_WHOLE_TYPED = 4 };
int ae_settings_whole_typing_ok(const char *typed);
/* a typed text's value as the setting's text: held to the range ("20" is 30, "5000" is 1000); 0 when empty */
int ae_settings_whole_typed(struct ae_settings_row const *row, const char *typed, char *text, size_t size);
/* a step from the value now (direction 1, -1) to the list's neighbour in that direction (237: 200 and 240; AUTO is
before the numbers and NONE after them); at the ends wrap (a fresh press) goes round (AUTO <-> NONE), else 0 (a held
repeat stops). text: the setting's value */
int ae_settings_whole_step(struct ae_settings_row const *row, const char *now, short direction, int wrap, char *text,
	size_t size);
/* ALL VALUES' entries: the list's, the value now in its place when no list entry has it, and last "TYPE A NUMBER..."
(typed 2, no value); returns the entries (at most maximum) */
struct ae_settings_whole_value { char text[24], value[24]; int typed; };
short ae_settings_whole_values(struct ae_settings_row const *row, const char *now, struct ae_settings_whole_value *values,
	short maximum);
/* a slider's place, 0 to 1, for any value of its row: between its steps' places for a value between them */
float ae_settings_slider_at(struct ae_settings_row const *row, const char *text);

/* B on a screen with changes: "3 CONTROLS settings changed for Chief: LOOK SENSITIVITY, ZOOM and VIBRATION. They are
in use already." (who NULL: "on this PC"); more than 3: the first 3 and "N more" */
void ae_settings_keep_body(const char *group, const char *who, const char *const *labels, short count, char *text,
	size_t size);
/* Y: "Every CONTROLS setting for Chief goes back to its default: 4 settings change. Other players and this PC's
settings stay as they are. You can still undo it as you leave." (who NULL: this PC's text); 0 changes: "CONTROLS is
already at its defaults." Returns the changes */
short ae_settings_restore_body(const char *group, const char *who, short changes, char *text, size_t size);

#endif
