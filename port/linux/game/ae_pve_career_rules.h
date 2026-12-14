/*
AE_PVE_CAREER_RULES.H

PVE CAREER's and CAREER's pure rules: the sections LB / RB step through, the list's window and group jumps, and the texts of a record.
Pure code (no engine headers): port/linux/tests/ae_xp_page_rules_test.c runs it.
*/

#ifndef AE_PVE_CAREER_RULES_H
#define AE_PVE_CAREER_RULES_H

enum
{
	/* PVE CAREER's sections, in the order of its chips */
	AE_PVEC_FIREFIGHT = 0,
	AE_PVEC_CAMPAIGN,
	AE_PVEC_ACHIEVEMENTS,
	AE_PVEC_CHALLENGES,
	AE_PVEC_SECTIONS,
	/* the rows shown at once */
	AE_PVEC_SHOWN = 10,
	/* CAREER's sections: the career itself and its CHALLENGES */
	AE_CAREER_SECTION_CAREER = 0,
	AE_CAREER_SECTION_CHALLENGES,
	AE_CAREER_SECTIONS
};

/* the section after (direction 1) or before (-1) current of count sections, wrapping; a lone section, or a current out of range,
   gives the nearest valid one */
int ae_section_step(int current, int count, int direction);

/* the first row of the window of `shown` rows that keeps focus in view (first as it was) */
int ae_pvec_window(int first, int focus, int count, int shown);
/* the row a page up (-1) or down (1) from focus lands on, held to 0 .. count - 1 */
int ae_pvec_page(int focus, int count, int direction, int shown);
/* the focus after a jump to the next (1) or previous (-1) group: starts[i] is the row a group's first item sits at, groups ascending;
   the focus when there is no group that way */
int ae_pvec_group_jump(int focus, int const *starts, int groups, int direction);

/* "31:42", or "1:05:09" from an hour; "-" for a time of 0 or less is the caller's dash */
void ae_pvec_time_text(long seconds, char *out, int size);
/* a Firefight difficulty's name (0 .. 3), "" out of range */
char const *ae_pvec_difficulty_name(int difficulty);
/* "2 · 3 · 1" (under the label SET · ROUND · WAVE) for a record's set, round and wave as his record keeps them (his own card prints them as they are) */
void ae_pvec_reached_text(int set, int round, int wave, char *out, int size);
/* whether a map record of his is a Firefight game's: his campaign end and his Firefight end write the same record, and only a
   Firefight game reaches a set above 0 or a wave above 0 */
int ae_pvec_record_is_firefight(int best_set, int best_wave);
/* "37 OF 50" style counter */
void ae_pvec_counter_text(long progress, long target, char *out, int size);

#endif
