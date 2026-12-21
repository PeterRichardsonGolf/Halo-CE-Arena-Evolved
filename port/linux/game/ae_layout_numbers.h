/*
AE_LAYOUT_NUMBERS.H

The button layouts' numbers a profile keeps (player_profile.h's _button_preset_*), moved once for 0.5.0. 0.4.x
numbered, after BUMPER JUMPER (5): the Master Chief Collection's RECON 6, HERO 7, THE DUKE 8, ANNIVERSARY 9,
RECLAIMER 10, ZOOM & SHOOT 11, BUMP & JUMP 12, GREEN FINGERS 13, CUSTOM 14. 0.5.0 takes OpenCE's FISHSTICKS 6 and
RECON 7 (which is the Master Chief Collection's Hero), and Arena Evolved's own follow from RECON 8 to GREEN FINGERS
14, CUSTOM 15. ae_glue_profiles.c moves every profile of the save folder once (ae_profiles_layouts_move). Pure C,
for the unit test (port/linux/tests/ae_layout_numbers_test.c).
*/

#ifndef AE_LAYOUT_NUMBERS_H
#define AE_LAYOUT_NUMBERS_H

/* a 0.4.x profile's layout number in 0.5.0's numbers (one past the known ones: as it is) */
int ae_layout_number_from_04x(int layout);

/* a Content Evolved profile's layout number (build-152: DEFAULT .. SWAP B R STICK 0 to 4, BOXER 5, GREEN THUMB 6, BUMPER
JUMPER 7, RECLAIMER 8, FISHSTICKS 9, RECON 10) in this build's numbers: BOXER, GREEN THUMB, BUMPER JUMPER and RECLAIMER
become the CE layouts 16 to 19 (their buttons as that build has them), FISHSTICKS 9 is ours 6 and RECON 10 (the
standard buttons with action and reload on the right bumper, the same table) is ours 7, listed here as HERO; a number
past its list stays as it is. Only a folder with no mark file goes through it: an rc10 folder has the mark, so its
numbers are kept. */
int ae_layout_number_from_ce152(int layout);

/* a layout only Content Evolved's build-152 can have saved (RECLAIMER 8, FISHSTICKS 9, RECON 10: OpenCE's list ends at 7):
proof that an unmarked folder is its */
int ae_layout_is_ce152_only(int layout);

/* an unmarked folder's profile layout in this build's numbers: a Content Evolved folder (proof: ae_layout_is_ce152_only on
a profile, or a file only its build writes) is moved as ae_layout_number_from_ce152; any other (OpenCE's: 5 BUMPER JUMPER,
6 FISHSTICKS, 7 RECON, the numbers this build keeps) stays as it is */
int ae_layout_number_for_unmarked(int layout, int ce152_folder);

#endif
