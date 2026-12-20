/*
AE_SCREEN_SETTINGS.H

The 0.3.7 menus' SETTINGS (ae_screen_settings.c; the approved design, the model ae_settings_rows.h): the top level (the nine groups, whose each is, the focused group's panel) and a group's
screen (its sections' rail, one list, the help, the prompts). Each change is in use at once; B with changes asks KEEP /
UNDO; Y RESTORE DEFAULTS (asks, CANCEL first); X switches player while 2+ players are joined. CONTROLS, VIEW and HUD
are each player's own (ae_glue_player_settings.h; the profile's ten through ae_glue_profiles.h); the other groups are
listed and arrive with phase B. Debug screens: debug.ae_test_screen 34 (the top level), 35 (a group:
$HALO_AE_TEST_SETTINGS_GROUP, 0-9).

Its log: "ae settings: open player N", "group <NAME> player N rows R", "focus <LABEL>", "section <NAME>", "set <LABEL>
<value>", "player N", "keep", "undo (N rows)", "defaults (N rows)", "closed <NAME> (N changed)".
*/

#ifndef __AE_SCREEN_SETTINGS_H
#define __AE_SCREEN_SETTINGS_H

/* SETTINGS' top level over the stack, for this local player (0-3; the one whose pad or keyboard opened it); 0 when
the stack is full */
int ae_screen_settings_open(short local_player);
/* a group's screen over the stack (ae_settings_rows.h's AE_SETTINGS_*), for this local player; 0 when it is not
built yet or the stack is full */
int ae_screen_settings_open_group(short group, short local_player);
/* a group's screen opened on one row of it (its key, as ae_settings_rows.h has it), the focus on the row, for this local player; B comes
back to where it was opened from. 0 when there is no such row, it is not built or the stack is full */
int ae_screen_settings_open_row(const char *key, short local_player);
/* (the DEV `pad open` command) SETTINGS (level 0), its CONTROLS page (1) or the back buttons screen (2); 0 and the text when it cannot open */
int ae_screen_settings_dev_open(short local_player, int level, const char *focus, char *text, int size);

/* (debug.ae_test_screen 34 / 35) player 1 (and players 2 to `players`) on a test profile of their own (made when
missing), then the top level, or the group's screen; closes upstream's menus */
int ae_screen_settings_test_open(int group_screen, int group_number, int players);

/* (0.9.3, DEV MODE's `menu settings find <text>`) SETTINGS' top level for a local player over the stack (the group's
screen on it, if any, closed; an open top level is kept as it is, its player too) with text in FIND A SETTING's field: the field has the focus, no keyboard open. text is a short sentence of what
it did, with how many settings were found; 0 when SETTINGS could not open */
int ae_screen_settings_dev_find(short local_player, const char *query, char *text, int size);
/* whether SETTINGS' top level is on the stack */
int ae_screen_settings_is_open(void);

#endif
