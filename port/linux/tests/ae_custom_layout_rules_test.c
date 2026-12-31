/* CUSTOM LAYOUT's rules: the rows, what counts as changed, the longest layout's text, the wait for a press. */

#include <stdio.h>
#include <string.h>

#include "ae_custom_layout_rules.h"

static int failures;

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			failures++; \
		} \
	} while (0)

#define BIT(button) (1UL << (button))

static void test_rows(void)
{
	int row, other;

	for (row = 0; row < AE_CUSTOM_LAYOUT_ROWS; row++)
	{
		CHECK(ae_custom_layout_actions[row] == AE_CUSTOM_LAYOUT_MARK || controller_layout_movable_action(ae_custom_layout_actions[row]));
		for (other = 0; other < row; other++)
			CHECK(ae_custom_layout_actions[row] != ae_custom_layout_actions[other]);
	}
}

/* no button twice, none lost, and the text reads back as the same layout */
static void check_whole(struct ae_custom_layout const *layout)
{
	struct ae_custom_layout read;
	char text[AE_CUSTOM_LAYOUT_TEXT];
	int action, other;

	for (action = 0; action < CONTROLLER_ACTION_COUNT; action++)
	{
		CHECK(layout->buttons[action] < CONTROLLER_BUTTON_COUNT && layout->buttons[action] != layout->mark);
		for (other = 0; other < action; other++)
			CHECK(layout->buttons[action] != layout->buttons[other]);
	}
	ae_custom_layout_write(layout, text, sizeof(text));
	CHECK(strlen(text) < AE_CUSTOM_LAYOUT_TEXT - 1);
	ae_custom_layout_read(text, &read);
	CHECK(!memcmp(layout->buttons, read.buttons, sizeof(read.buttons)) && layout->mark == read.mark);
}

static void test_changes(void)
{
	struct ae_custom_layout layout;

	ae_custom_layout_read("", &layout);
	CHECK(ae_custom_layout_changes(&layout) == 0);
	/* (a swap moves two) */
	CHECK(ae_custom_layout_assign(&layout, CONTROLLER_ACTION_MELEE, CONTROLLER_BUTTON_A) == CONTROLLER_ACTION_JUMP);
	CHECK(ae_custom_layout_changes(&layout) == 2);
	/* (and back: none, whatever it was when the page opened) */
	ae_custom_layout_assign(&layout, CONTROLLER_ACTION_MELEE, CONTROLLER_BUTTON_B);
	CHECK(ae_custom_layout_changes(&layout) == 0);
}

static void test_mark(void)
{
	struct ae_custom_layout layout;

	/* the default has the flashlight on the left bumper: no button for MARK */
	ae_custom_layout_read("", &layout);
	CHECK(layout.mark == -1);
	/* a layout saved before MARK had a row, with the bumper free: MARK's */
	ae_custom_layout_read("jump=A, switch_grenade=RB, action=X, switch_weapon=Y, melee=B, flashlight=Up, throw_grenade=LT, "
		"fire=RT, crouch=LS, zoom=RS", &layout);
	CHECK(layout.mark == CONTROLLER_BUTTON_WHITE && ae_custom_layout_changes(&layout) == 1);
	/* MARK put on the flashlight's bumper: the flashlight goes to a free D-pad direction */
	ae_custom_layout_read("", &layout);
	CHECK(ae_custom_layout_assign(&layout, AE_CUSTOM_LAYOUT_MARK, CONTROLLER_BUTTON_WHITE) == CONTROLLER_ACTION_FLASHLIGHT);
	CHECK(layout.mark == CONTROLLER_BUTTON_WHITE && layout.buttons[CONTROLLER_ACTION_FLASHLIGHT] == CONTROLLER_BUTTON_DPAD_UP);
	check_whole(&layout);
	/* another action onto MARK's button, and MARK onto another's: they trade */
	CHECK(ae_custom_layout_assign(&layout, CONTROLLER_ACTION_MELEE, CONTROLLER_BUTTON_WHITE) == AE_CUSTOM_LAYOUT_MARK);
	CHECK(layout.mark == CONTROLLER_BUTTON_B);
	CHECK(ae_custom_layout_assign(&layout, AE_CUSTOM_LAYOUT_MARK, CONTROLLER_BUTTON_Y) == CONTROLLER_ACTION_SWITCH_WEAPON);
	CHECK(layout.mark == CONTROLLER_BUTTON_Y && layout.buttons[CONTROLLER_ACTION_SWITCH_WEAPON] == CONTROLLER_BUTTON_B);
	check_whole(&layout);
	/* back alone: the bumper is melee's now, so none */
	ae_custom_layout_restore(&layout, AE_CUSTOM_LAYOUT_MARK);
	CHECK(layout.mark == -1);
	/* a free button; START and BACK never */
	ae_custom_layout_read("", &layout);
	CHECK(ae_custom_layout_assign(&layout, AE_CUSTOM_LAYOUT_MARK, CONTROLLER_BUTTON_DPAD_LEFT) == -1);
	CHECK(layout.mark == CONTROLLER_BUTTON_DPAD_LEFT && ae_custom_layout_changes(&layout) == 1);
	check_whole(&layout);
	ae_custom_layout_assign(&layout, AE_CUSTOM_LAYOUT_MARK, CONTROLLER_BUTTON_BACK);
	CHECK(layout.mark == CONTROLLER_BUTTON_DPAD_LEFT);
	/* a text by hand that puts MARK on a button in use, or names none */
	ae_custom_layout_read("mark=A", &layout);
	CHECK(layout.mark == -1 && layout.buttons[CONTROLLER_ACTION_JUMP] == CONTROLLER_BUTTON_A);
	ae_custom_layout_read("mark=Bogus, jump=A", &layout);
	CHECK(layout.mark == -1);
}

/* every action moved, and any run of moves after: whole, and the text fits */
static void test_moves(void)
{
	struct ae_custom_layout layout;
	unsigned long seed = 7;
	int step;

	ae_custom_layout_read("", &layout);
	for (step = 0; step < 20000; step++)
	{
		int action, button;

		seed = (seed * 1103515245UL + 12345UL) & 0x7FFFFFFFUL;
		action = ae_custom_layout_actions[(seed >> 8) % AE_CUSTOM_LAYOUT_ROWS];
		button = (int)((seed >> 16) % CONTROLLER_BUTTON_COUNT);
		ae_custom_layout_assign(&layout, action, button);
		if (controller_layout_movable_button(button))
			CHECK(ae_custom_layout_button(&layout, action) == button);
		check_whole(&layout);
	}
}

static void test_wait(void)
{
	struct ae_custom_layout_wait wait;
	int button = -1;

	/* the press that opened it is let go first, and is no bind */
	ae_custom_layout_wait_begin(&wait, 1000);
	CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(CONTROLLER_BUTTON_A), CONTROLLER_BUTTON_B, 1010, &button) ==
		AE_CUSTOM_LAYOUT_WAITING);
	CHECK(ae_custom_layout_wait_step(&wait, 1, 0, CONTROLLER_BUTTON_B, 1020, &button) == AE_CUSTOM_LAYOUT_WAITING);
	CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(CONTROLLER_BUTTON_A), CONTROLLER_BUTTON_B, 1030, &button) ==
		AE_CUSTOM_LAYOUT_BOUND && button == CONTROLLER_BUTTON_A);

	/* every movable button binds */
	{
		static int const movable[] = { CONTROLLER_BUTTON_X, CONTROLLER_BUTTON_Y, CONTROLLER_BUTTON_WHITE,
			CONTROLLER_BUTTON_BLACK, CONTROLLER_BUTTON_LEFT_TRIGGER, CONTROLLER_BUTTON_RIGHT_TRIGGER,
			CONTROLLER_BUTTON_LEFT_STICK, CONTROLLER_BUTTON_RIGHT_STICK, CONTROLLER_BUTTON_DPAD_UP,
			CONTROLLER_BUTTON_DPAD_DOWN, CONTROLLER_BUTTON_DPAD_LEFT, CONTROLLER_BUTTON_DPAD_RIGHT };
		size_t index;

		for (index = 0; index < sizeof(movable) / sizeof(movable[0]); index++)
		{
			ae_custom_layout_wait_begin(&wait, 0);
			ae_custom_layout_wait_step(&wait, 1, 0, CONTROLLER_BUTTON_A, 1, &button);
			CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(movable[index]), CONTROLLER_BUTTON_A, 2, &button) ==
				AE_CUSTOM_LAYOUT_BOUND && button == movable[index]);
		}
	}

	/* the button it has already */
	ae_custom_layout_wait_begin(&wait, 0);
	ae_custom_layout_wait_step(&wait, 1, 0, CONTROLLER_BUTTON_B, 1, &button);
	CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(CONTROLLER_BUTTON_B), CONTROLLER_BUTTON_B, 2, &button) ==
		AE_CUSTOM_LAYOUT_SAME);

	/* START and BACK cancel */
	ae_custom_layout_wait_begin(&wait, 0);
	ae_custom_layout_wait_step(&wait, 1, 0, CONTROLLER_BUTTON_B, 1, &button);
	CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(CONTROLLER_BUTTON_START), CONTROLLER_BUTTON_B, 2, &button) ==
		AE_CUSTOM_LAYOUT_CANCELLED);
	CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(CONTROLLER_BUTTON_BACK), CONTROLLER_BUTTON_B, 3, &button) ==
		AE_CUSTOM_LAYOUT_CANCELLED);

	/* the time: 8 s, even with the opening press still held */
	ae_custom_layout_wait_begin(&wait, 100);
	CHECK(ae_custom_layout_wait_seconds(&wait, 100) == 8);
	CHECK(ae_custom_layout_wait_seconds(&wait, 2100) == 6);
	CHECK(ae_custom_layout_wait_seconds(&wait, 8099) == 1);
	CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(CONTROLLER_BUTTON_A), CONTROLLER_BUTTON_B, 8099, &button) ==
		AE_CUSTOM_LAYOUT_WAITING);
	CHECK(ae_custom_layout_wait_step(&wait, 1, BIT(CONTROLLER_BUTTON_A), CONTROLLER_BUTTON_B, 8100, &button) ==
		AE_CUSTOM_LAYOUT_TIMED_OUT);

	/* unplugged */
	ae_custom_layout_wait_begin(&wait, 0);
	CHECK(ae_custom_layout_wait_step(&wait, 0, 0, CONTROLLER_BUTTON_B, 1, &button) == AE_CUSTOM_LAYOUT_UNPLUGGED);
}

int main(void)
{
	test_rows();
	test_changes();
	test_mark();
	test_moves();
	test_wait();
	if (failures)
	{
		printf("%d failed\n", failures);
		return 1;
	}
	printf("ok\n");
	return 0;
}
