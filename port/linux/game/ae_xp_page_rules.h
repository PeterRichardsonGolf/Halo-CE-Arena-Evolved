/*
AE_XP_PAGE_RULES.H

The post-game XP page's rules (ae_screen_xp_page.h): the count's timing, the bar's two parts, the RANK UP beat and when it plays,
what a press does, and the rank's words. Pure code (no engine headers): port/linux/tests/ae_xp_page_rules_test.c runs it.

The count: 600 ms of hold, then each XP line counts up 400 ms (ease out), one after another. A rank up plays one beat at the
count's end, however many ranks the game gave: the panel's rule grows to a band for 200 ms, holds 1.2 s and shrinks back for 200 ms,
the new picture fading in over the first 250 ms.
*/

#ifndef AE_XP_PAGE_RULES_H
#define AE_XP_PAGE_RULES_H

enum
{
	AE_XPP_ROWS = 10,
	AE_XPP_HOLD_MS = 600,
	AE_XPP_ROW_MS = 400,
	AE_XPP_BEAT_GROW_MS = 200,
	AE_XPP_BEAT_ART_MS = 250,
	AE_XPP_BEAT_HOLD_MS = 1200,
	AE_XPP_BEAT_SHRINK_MS = 200,
	AE_XPP_PRESS_SKIP = 1,
	AE_XPP_PRESS_CONTINUE = 2
};

/* ease out cubic of t held to 0 .. 1 */
float ae_xpp_ease_out(float t);
/* the count's length for this many lines: the hold, then 400 ms a line; 0 for no lines */
unsigned long ae_xpp_count_ms(int rows);

struct ae_xpp_count
{
	/* the lines wholly counted, the line counting now (-1: none: before the first or after the last), how far it is (eased, 0 .. 1) */
	int rows_done, row_now;
	float row_fraction;
	/* the XP counted so far (the done lines and the eased part of the one counting) */
	long counted;
	int finished;
};
/* the count at t ms from the page opening; end: the end state at once (A pressed, or REDUCE MOTION) */
void ae_xpp_count_at(long const *xp, int rows, unsigned long t, int end, struct ae_xpp_count *out);

/* the bar's two parts as fractions of the rank's width (0 .. 1 each, their sum at most 1): the XP the player had before this game
   (muted) and what this game added (accent). rank_start / rank_cost: the XP the rank now shown begins at and its width; start_xp the
   XP before the game; counted what has counted. A rank the game passed shows none of the before part: the whole fill is this game's */
void ae_xpp_bar_split(long start_xp, long counted, long rank_start, long rank_cost, float *before, float *gain);

/* the RANK UP beat at ms since it began */
struct ae_xpp_beat
{
	int active;
	/* the top rule's growth: 0 the 4 u rule, 1 the full band */
	float band;
	/* the new picture's opacity and scale */
	float art, scale;
};
unsigned long ae_xpp_beat_ms(void);
void ae_xpp_beat_at(unsigned long since, struct ae_xpp_beat *out);
/* whether the beat starts now: the game gave a rank (promoted), the count is over, and it has not played; sets *played, so that it
   answers 1 once only */
int ae_xpp_beat_due(int promoted, int count_finished, int *played);

/* what A does: counting skips to the end, else continues */
int ae_xpp_press(int counting);

/* a rank's name split at " (Grade n)": base is the name without it, the grade n (0: none) */
void ae_xpp_split_grade(char const *name, char *base, int size, int *grade);
/* how many ranks apart two places on a ladder are (0 when not up) */
int ae_xpp_ranks_passed(int before_index, int after_index);
/* "3 ranks, from Sergeant (Grade 2)" ("1 rank, ..."); empty when passed is 0 */
void ae_xpp_up_text(int passed, char const *from, char *out, int size);
/* "GRADE 2 · RANK 12 OF 42" (the grade part only when there is one) with the dot as the two bytes UTF-8 middle dot */
void ae_xpp_meta_text(int grade, int rank, int rank_count, char *out, int size);
/* "8,530" */
void ae_xpp_number(long value, char *out, int size);

#endif
