#include <stdio.h>
#include "ae_layout_numbers.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	int layout;

	/* the Xbox's five and BUMPER JUMPER stay */
	for (layout = 0; layout <= 5; layout++)
		CHECK(ae_layout_number_from_04x(layout) == layout);
	/* 0.4.x's RECON (the Master Chief Collection's) to 8; its HERO is OpenCE's RECON, 7 */
	CHECK(ae_layout_number_from_04x(6) == 8);
	CHECK(ae_layout_number_from_04x(7) == 7);
	/* THE DUKE 8 .. GREEN FINGERS 13 one on; CUSTOM 14 to 15 */
	CHECK(ae_layout_number_from_04x(8) == 9);
	CHECK(ae_layout_number_from_04x(13) == 14);
	CHECK(ae_layout_number_from_04x(14) == 15);
	/* nothing lands on FISHSTICKS (6), which 0.4.x had not */
	for (layout = 0; layout <= 14; layout++)
		CHECK(ae_layout_number_from_04x(layout) != 6);
	/* Content Evolved's build-152 profile: its own layouts to the CE ones (16 .. 19), FISHSTICKS and RECON to ours */
	for (layout = 0; layout <= 4; layout++)
		CHECK(ae_layout_number_from_ce152(layout) == layout);
	CHECK(ae_layout_number_from_ce152(5) == 16);
	CHECK(ae_layout_number_from_ce152(6) == 17);
	CHECK(ae_layout_number_from_ce152(7) == 18);
	CHECK(ae_layout_number_from_ce152(8) == 19);
	CHECK(ae_layout_number_from_ce152(9) == 6);
	CHECK(ae_layout_number_from_ce152(10) == 7);
	CHECK(ae_layout_number_from_ce152(11) == 11);
	/* an unmarked folder: OpenCE's (no proof) keeps BUMPER JUMPER 5, FISHSTICKS 6, RECON 7; Content Evolved's (proof) moves;
	proof is a layout 8 .. 10 */
	for (layout = 0; layout <= 7; layout++)
		CHECK(ae_layout_number_for_unmarked(layout, 0) == layout && !ae_layout_is_ce152_only(layout));
	CHECK(ae_layout_is_ce152_only(8) && ae_layout_is_ce152_only(9) && ae_layout_is_ce152_only(10) && !ae_layout_is_ce152_only(11));
	CHECK(ae_layout_number_for_unmarked(5, 1) == 16 && ae_layout_number_for_unmarked(9, 1) == 6 &&
		ae_layout_number_for_unmarked(10, 1) == 7);
	/* a marked (rc10) folder never calls it: ae_profiles_layouts_move returns at the mark (checked in test_controller_layout.py) */
	if (failures)
	{
		printf("ae_layout_numbers_test: %d failed\n", failures);
		return 1;
	}
	printf("ae_layout_numbers_test: ok\n");
	return 0;
}
