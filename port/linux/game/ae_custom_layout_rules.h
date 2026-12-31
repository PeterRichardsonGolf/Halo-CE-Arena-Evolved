/*
AE_CUSTOM_LAYOUT_RULES.H

CUSTOM LAYOUT's rules (ae_custom_layout_rules.c), pure C with no engine includes so the unit tests build them alone
(port/linux/tests/ae_custom_layout_rules_test.c): the rows' order, what counts as changed, and the wait for a press.
*/

#ifndef __AE_CUSTOM_LAYOUT_RULES_H
#define __AE_CUSTOM_LAYOUT_RULES_H

#include "../src/controller_layout.h"

enum
{
	AE_CUSTOM_LAYOUT_ROWS = 11,
	/* the MARK row's action: not one of the game's own, so it is kept beside the layout, not in it */
	AE_CUSTOM_LAYOUT_MARK = CONTROLLER_ACTION_COUNT,
	/* how long a row waits for a press */
	AE_CUSTOM_LAYOUT_WAIT_MS = 8000,
	/* room for the longest layout's text, its end too (the test checks it; AE_PLAYER_SETTINGS_VALUE holds as much) */
	AE_CUSTOM_LAYOUT_TEXT = 160
};

/* the actions that move, in the order they are played with */
extern const int ae_custom_layout_actions[AE_CUSTOM_LAYOUT_ROWS];

/* a layout and the button of its own that MARK has (a tap marks, a hold opens the wheel); -1 none: a tap of the flashlight's
button marks, and there is no wheel. MARK takes the left bumper whenever no action is on it */
struct ae_custom_layout
{
	unsigned char buttons[CONTROLLER_ACTION_COUNT];
	int mark;
};
/* the text read (controls.controller_layout: controller_layout.h's entries and "mark=LB"), and written */
void ae_custom_layout_read(char const *text, struct ae_custom_layout *layout);
void ae_custom_layout_write(struct ae_custom_layout const *layout, char *text, unsigned int size);
/* the button of an action (AE_CUSTOM_LAYOUT_MARK's too), -1 none */
int ae_custom_layout_button(struct ae_custom_layout const *layout, int action);
/* the action moved to the button. The action that was there takes the old one; with none to take (MARK had none), the first
D-pad direction free. Returns the action that moved off, -1 none */
int ae_custom_layout_assign(struct ae_custom_layout *layout, int action, int button);
/* the action back on its DEFAULT button (MARK's: the left bumper when free, else none) */
void ae_custom_layout_restore(struct ae_custom_layout *layout, int action);
int ae_custom_layout_changed(struct ae_custom_layout const *layout, int action);
/* how many actions are not on their DEFAULT button */
int ae_custom_layout_changes(struct ae_custom_layout const *layout);

/* the wait for a press: begun with the press that opened it possibly still down, which must be let go first */
struct ae_custom_layout_wait
{
	unsigned long started_ms;
	int released;
};
enum ae_custom_layout_wait_result
{
	AE_CUSTOM_LAYOUT_WAITING,
	AE_CUSTOM_LAYOUT_BOUND,      /* *button is the action's new button */
	AE_CUSTOM_LAYOUT_SAME,       /* the button the action already has: nothing changes */
	AE_CUSTOM_LAYOUT_CANCELLED,  /* START or BACK */
	AE_CUSTOM_LAYOUT_TIMED_OUT,
	AE_CUSTOM_LAYOUT_UNPLUGGED
};
void ae_custom_layout_wait_begin(struct ae_custom_layout_wait *wait, unsigned long now_ms);
/* a frame of the wait. buttons: the pad's buttons down, a bit for each CONTROLLER_BUTTON_* */
enum ae_custom_layout_wait_result ae_custom_layout_wait_step(struct ae_custom_layout_wait *wait, int has_pad,
	unsigned long buttons, int current_button, unsigned long now_ms, int *button);
/* the whole seconds left, rounded up (8 at the start, 1 at the end) */
int ae_custom_layout_wait_seconds(struct ae_custom_layout_wait const *wait, unsigned long now_ms);

#endif
