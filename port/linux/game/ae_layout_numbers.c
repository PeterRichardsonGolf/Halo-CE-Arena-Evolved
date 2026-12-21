/*
AE_LAYOUT_NUMBERS.C

ae_layout_numbers.h.
*/

#include "ae_layout_numbers.h"

int ae_layout_number_from_04x(int layout)
{
	/* (DEFAULT to BUMPER JUMPER: the same; RECON 6 to 8; HERO 7 stays, OpenCE's RECON; THE DUKE 8 to CUSTOM 14 one on) */
	if (layout <= 5)
		return layout;
	if (layout == 6)
		return 8;
	if (layout == 7)
		return 7;
	if (layout <= 14)
		return layout + 1;
	return layout;
}

int ae_layout_number_from_ce152(int layout)
{
	switch (layout)
	{
		case 5: return 16;
		case 6: return 17;
		case 7: return 18;
		case 8: return 19;
		case 9: return 6;
		case 10: return 7;
		default: return layout;
	}
}

int ae_layout_is_ce152_only(int layout)
{
	return layout >= 8 && layout <= 10;
}

int ae_layout_number_for_unmarked(int layout, int ce152_folder)
{
	return ce152_folder ? ae_layout_number_from_ce152(layout) : layout;
}
