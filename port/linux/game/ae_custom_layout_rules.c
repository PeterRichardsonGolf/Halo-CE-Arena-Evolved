/*
AE_CUSTOM_LAYOUT_RULES.C

CUSTOM LAYOUT's rules (ae_custom_layout_rules.h).
*/

#include "ae_custom_layout_rules.h"

#include <stdio.h>
#include <string.h>

const int ae_custom_layout_actions[AE_CUSTOM_LAYOUT_ROWS] = { CONTROLLER_ACTION_JUMP, CONTROLLER_ACTION_FIRE,
	CONTROLLER_ACTION_GRENADE, CONTROLLER_ACTION_MELEE, CONTROLLER_ACTION_ACTION, CONTROLLER_ACTION_SWITCH_WEAPON,
	CONTROLLER_ACTION_SWITCH_GRENADE, CONTROLLER_ACTION_CROUCH, CONTROLLER_ACTION_ZOOM, CONTROLLER_ACTION_FLASHLIGHT,
	AE_CUSTOM_LAYOUT_MARK };

/* MARK's button when it names none, or one an action is on */
static void mark_settle(struct ae_custom_layout *layout)
{
	if (!controller_layout_movable_button(layout->mark) || controller_layout_action_on(layout->buttons, layout->mark) >= 0)
		layout->mark = controller_layout_action_on(layout->buttons, CONTROLLER_BUTTON_WHITE) < 0 ? CONTROLLER_BUTTON_WHITE : -1;
}

/* (a button's name in the text is its name on a pad of no known kind) */
static char const *button_word(int button)
{
	return controller_layout_button_glyph(CONTROLLER_KIND_GENERIC, button);
}

void ae_custom_layout_read(char const *text, struct ae_custom_layout *layout)
{
	char const *entry = text ? strstr(text, "mark=") : NULL;
	int button;

	controller_layout_preset(CONTROLLER_PRESET_CUSTOM, text, layout->buttons);
	layout->mark = -1;
	if (entry)
	{
		size_t length = strcspn(entry + 5, ",; ");

		for (button = 0; button < CONTROLLER_BUTTON_COUNT; button++)
		{
			if (strlen(button_word(button)) == length && !strncmp(entry + 5, button_word(button), length))
				layout->mark = button;
		}
	}
	mark_settle(layout);
}

void ae_custom_layout_write(struct ae_custom_layout const *layout, char *text, unsigned int size)
{
	size_t used;

	controller_layout_format(layout->buttons, text, size);
	used = strlen(text);
	if (layout->mark >= 0 && used < size)
		snprintf(text + used, size - used, ", mark=%s", button_word(layout->mark));
}

int ae_custom_layout_button(struct ae_custom_layout const *layout, int action)
{
	return action == AE_CUSTOM_LAYOUT_MARK ? layout->mark : layout->buttons[action];
}

int ae_custom_layout_assign(struct ae_custom_layout *layout, int action, int button)
{
	static int const spare[] = { CONTROLLER_BUTTON_DPAD_UP, CONTROLLER_BUTTON_DPAD_RIGHT, CONTROLLER_BUTTON_DPAD_DOWN,
		CONTROLLER_BUTTON_DPAD_LEFT };
	int old = ae_custom_layout_button(layout, action), other, index;

	if (!controller_layout_movable_button(button) || old == button)
		return -1;
	if (action != AE_CUSTOM_LAYOUT_MARK)
	{
		if (layout->mark == button)
		{
			layout->mark = -1;
			controller_layout_assign(layout->buttons, action, button);
			layout->mark = old;
			return AE_CUSTOM_LAYOUT_MARK;
		}
		other = controller_layout_assign(layout->buttons, action, button);
		mark_settle(layout);
		return other;
	}
	other = controller_layout_action_on(layout->buttons, button);
	if (other >= 0)
	{
		/* (MARK had no button to give: one of the four is free, MARK and at most three actions being on the others, or
		the action trades with one that is) */
		for (index = 0; old < 0 && index < (int)(sizeof(spare) / sizeof(spare[0])); index++)
		{
			if (spare[index] != button && controller_layout_action_on(layout->buttons, spare[index]) < 0)
				old = spare[index];
		}
		for (index = 0; old < 0 && index < CONTROLLER_BUTTON_COUNT; index++)
		{
			if (controller_layout_movable_button(index) && controller_layout_action_on(layout->buttons, index) < 0)
				old = index;
		}
		controller_layout_assign(layout->buttons, other, old);
	}
	layout->mark = button;
	return other;
}

void ae_custom_layout_restore(struct ae_custom_layout *layout, int action)
{
	unsigned char fresh[CONTROLLER_ACTION_COUNT];

	if (action == AE_CUSTOM_LAYOUT_MARK)
	{
		layout->mark = -1;
		mark_settle(layout);
		return;
	}
	controller_layout_preset(CONTROLLER_PRESET_DEFAULT, NULL, fresh);
	ae_custom_layout_assign(layout, action, fresh[action]);
}

int ae_custom_layout_changed(struct ae_custom_layout const *layout, int action)
{
	unsigned char fresh[CONTROLLER_ACTION_COUNT];

	/* (on the left bumper MARK is where it goes by itself) */
	if (action == AE_CUSTOM_LAYOUT_MARK)
		return layout->mark >= 0 && layout->mark != CONTROLLER_BUTTON_WHITE;
	controller_layout_preset(CONTROLLER_PRESET_DEFAULT, NULL, fresh);
	return layout->buttons[action] != fresh[action];
}

int ae_custom_layout_changes(struct ae_custom_layout const *layout)
{
	int row, count = 0;

	for (row = 0; row < AE_CUSTOM_LAYOUT_ROWS; row++)
		count += ae_custom_layout_changed(layout, ae_custom_layout_actions[row]);
	return count;
}

void ae_custom_layout_wait_begin(struct ae_custom_layout_wait *wait, unsigned long now_ms)
{
	wait->started_ms = now_ms;
	wait->released = 0;
}

enum ae_custom_layout_wait_result ae_custom_layout_wait_step(struct ae_custom_layout_wait *wait, int has_pad,
	unsigned long buttons, int current_button, unsigned long now_ms, int *button)
{
	int each;

	if (!has_pad)
		return AE_CUSTOM_LAYOUT_UNPLUGGED;
	if (now_ms - wait->started_ms >= AE_CUSTOM_LAYOUT_WAIT_MS)
		return AE_CUSTOM_LAYOUT_TIMED_OUT;
	if (!wait->released)
	{
		wait->released = !buttons;
		return AE_CUSTOM_LAYOUT_WAITING;
	}
	if (buttons & ((1UL << CONTROLLER_BUTTON_START) | (1UL << CONTROLLER_BUTTON_BACK)))
		return AE_CUSTOM_LAYOUT_CANCELLED;
	for (each = 0; each < CONTROLLER_BUTTON_COUNT; each++)
	{
		if (!(buttons & (1UL << each)) || !controller_layout_movable_button(each))
			continue;
		*button = each;
		return each == current_button ? AE_CUSTOM_LAYOUT_SAME : AE_CUSTOM_LAYOUT_BOUND;
	}
	return AE_CUSTOM_LAYOUT_WAITING;
}

int ae_custom_layout_wait_seconds(struct ae_custom_layout_wait const *wait, unsigned long now_ms)
{
	unsigned long gone = now_ms - wait->started_ms;

	if (gone >= AE_CUSTOM_LAYOUT_WAIT_MS)
		return 0;
	return (int)((AE_CUSTOM_LAYOUT_WAIT_MS - gone + 999UL) / 1000UL);
}
