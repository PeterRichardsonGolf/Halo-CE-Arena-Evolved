/* ae_xp_page_rules_test.c: the XP page's count, bar, beat and presses, and CAREER's / PVE CAREER's sections and list. Each rule has a
check that its opposite fails. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ae_pve_art_rules.h"
#include "ae_pve_career_rules.h"
#include "ae_xp_page_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)
#define NEAR(a, b) (fabsf((float)(a) - (float)(b)) < 0.002f)

int main(void)
{
	long xp[3] = { 1000, 400, 200 };
	struct ae_xpp_count count;
	struct ae_xpp_beat beat;
	float before, gain;
	char text[64], base[48];
	int grade, played = 0, focus;

	/* the count's length: 600 ms, then 400 ms a line (3 lines: 1800 ms); no lines, none */
	CHECK(ae_xpp_count_ms(3) == 1800 && ae_xpp_count_ms(7) == 3400 && ae_xpp_count_ms(0) == 0);
	CHECK(ae_xpp_count_ms(3) != 600 + 3 * 650);
	/* the hold: nothing counted before 600 ms */
	ae_xpp_count_at(xp, 3, 599, 0, &count);
	CHECK(count.counted == 0 && count.row_now == -1 && !count.finished);
	/* the first line counts from 600 to 1000: halfway in time is past halfway in value (ease out) */
	ae_xpp_count_at(xp, 3, 800, 0, &count);
	CHECK(count.row_now == 0 && count.rows_done == 0 && count.counted > 500 && count.counted < 1000);
	/* lines count one after another: at 1000 the first is whole and the second starts */
	ae_xpp_count_at(xp, 3, 1000, 0, &count);
	CHECK(count.rows_done == 1 && count.row_now == 1 && count.counted == 1000);
	ae_xpp_count_at(xp, 3, 1400, 0, &count);
	CHECK(count.rows_done == 2 && count.counted == 1400);
	/* not in parallel: at 1100 the third line has not started */
	ae_xpp_count_at(xp, 3, 1100, 0, &count);
	CHECK(count.row_now == 1 && count.counted < 1400);
	/* the end: at 1800 or when A / REDUCE MOTION asks for the end state */
	ae_xpp_count_at(xp, 3, 1800, 0, &count);
	CHECK(count.finished && count.counted == 1600 && count.rows_done == 3 && count.row_now == -1);
	ae_xpp_count_at(xp, 3, 0, 1, &count);
	CHECK(count.finished && count.counted == 1600);
	ae_xpp_count_at(xp, 3, 0, 0, &count);
	CHECK(!count.finished && count.counted == 0);
	CHECK(NEAR(ae_xpp_ease_out(0.0f), 0.0f) && NEAR(ae_xpp_ease_out(1.0f), 1.0f) && ae_xpp_ease_out(0.5f) > 0.5f);

	/* the bar: before part muted, this game's part accent; a rank passed has no before part */
	ae_xpp_bar_split(1000, 500, 0, 2000, &before, &gain);
	CHECK(NEAR(before, 0.5f) && NEAR(gain, 0.25f));
	ae_xpp_bar_split(1000, 0, 0, 2000, &before, &gain);
	CHECK(NEAR(before, 0.5f) && NEAR(gain, 0.0f));
	ae_xpp_bar_split(1900, 600, 2000, 1000, &before, &gain);
	CHECK(NEAR(before, 0.0f) && NEAR(gain, 0.5f));
	CHECK(!NEAR(before, 0.9f));
	ae_xpp_bar_split(100, 99999, 0, 2000, &before, &gain);
	CHECK(before + gain <= 1.0001f && NEAR(before, 0.05f));

	/* the beat: the band grows 200 ms, holds 1.2 s, shrinks 200 ms; the art fades in over 250 ms and scales 1.08 -> 1.0 */
	CHECK(ae_xpp_beat_ms() == 1600);
	ae_xpp_beat_at(0, &beat);
	CHECK(beat.active && NEAR(beat.band, 0.0f) && NEAR(beat.art, 0.0f) && NEAR(beat.scale, 1.08f));
	ae_xpp_beat_at(200, &beat);
	CHECK(NEAR(beat.band, 1.0f));
	ae_xpp_beat_at(800, &beat);
	CHECK(beat.active && NEAR(beat.band, 1.0f) && NEAR(beat.art, 1.0f) && NEAR(beat.scale, 1.0f));
	ae_xpp_beat_at(1500, &beat);
	CHECK(beat.band > 0.0f && beat.band < 1.0f);
	ae_xpp_beat_at(1600, &beat);
	CHECK(!beat.active && NEAR(beat.band, 0.0f));
	/* once: it is due when a rank was gained and the count is over, and then never again; a game with no rank up never plays it */
	CHECK(!ae_xpp_beat_due(1, 0, &played) && played == 0);
	CHECK(ae_xpp_beat_due(1, 1, &played) && played == 1);
	CHECK(!ae_xpp_beat_due(1, 1, &played));
	played = 0;
	CHECK(!ae_xpp_beat_due(0, 1, &played) && played == 0);

	/* A: skips while counting, continues after */
	CHECK(ae_xpp_press(1) == AE_XPP_PRESS_SKIP && ae_xpp_press(0) == AE_XPP_PRESS_CONTINUE && ae_xpp_press(1) != ae_xpp_press(0));

	/* the rank's words */
	ae_xpp_split_grade("Gunnery Sergeant (Grade 2)", base, sizeof(base), &grade);
	CHECK(!strcmp(base, "Gunnery Sergeant") && grade == 2);
	ae_xpp_split_grade("Master Gunnery Sergeant", base, sizeof(base), &grade);
	CHECK(!strcmp(base, "Master Gunnery Sergeant") && grade == 0);
	CHECK(ae_xpp_ranks_passed(8, 11) == 3 && ae_xpp_ranks_passed(11, 8) == 0 && ae_xpp_ranks_passed(5, 5) == 0);
	ae_xpp_up_text(3, "Sergeant (Grade 2)", text, sizeof(text));
	CHECK(!strcmp(text, "3 ranks, from Sergeant (Grade 2)"));
	ae_xpp_up_text(1, "Recruit", text, sizeof(text));
	CHECK(!strcmp(text, "1 rank, from Recruit"));
	ae_xpp_up_text(0, "x", text, sizeof(text));
	CHECK(text[0] == 0);
	ae_xpp_meta_text(2, 12, 42, text, sizeof(text));
	CHECK(!strcmp(text, "GRADE 2 \xC2\xB7 RANK 12 OF 42"));
	ae_xpp_meta_text(0, 14, 30, text, sizeof(text));
	CHECK(!strcmp(text, "RANK 14 OF 30"));
	ae_xpp_number(8530, text, sizeof(text));
	CHECK(!strcmp(text, "8,530"));
	ae_xpp_number(1234567, text, sizeof(text));
	CHECK(!strcmp(text, "1,234,567"));
	ae_xpp_number(12, text, sizeof(text));
	CHECK(!strcmp(text, "12"));

	/* LB / RB step the sections and wrap; one section stays; a bad current is held in range */
	CHECK(ae_section_step(0, 4, 1) == 1 && ae_section_step(3, 4, 1) == 0 && ae_section_step(0, 4, -1) == 3 && ae_section_step(2, 4, -1) == 1);
	CHECK(ae_section_step(0, 1, 1) == 0 && ae_section_step(5, 4, 1) == 0 && ae_section_step(-3, 4, 1) == 1);
	CHECK(ae_section_step(1, 2, 1) == 0 && ae_section_step(1, 2, -1) == 0 && ae_section_step(2, 4, 1) != 2);
	/* the list's window and pages */
	CHECK(ae_pvec_window(0, 3, 39, 10) == 0 && ae_pvec_window(0, 12, 39, 10) == 3 && ae_pvec_window(20, 5, 39, 10) == 5);
	CHECK(ae_pvec_window(0, 38, 39, 10) == 29 && ae_pvec_window(2, 2, 5, 10) == 0);
	CHECK(ae_pvec_page(3, 39, 1, 10) == 13 && ae_pvec_page(3, 39, -1, 10) == 0 && ae_pvec_page(35, 39, 1, 10) == 38);
	{
		int starts[3] = { 1, 8, 20 };

		focus = ae_pvec_group_jump(3, starts, 3, 1);
		CHECK(focus == 8);
		CHECK(ae_pvec_group_jump(8, starts, 3, -1) == 1 && ae_pvec_group_jump(25, starts, 3, 1) == 25 && ae_pvec_group_jump(1, starts, 3, -1) == 1);
		CHECK(ae_pvec_group_jump(25, starts, 3, -1) == 20 && ae_pvec_group_jump(3, starts, 3, 1) != 20);
	}
	/* a record's texts */
	ae_pvec_time_text(1902, text, sizeof(text));
	CHECK(!strcmp(text, "31:42"));
	ae_pvec_time_text(3909, text, sizeof(text));
	CHECK(!strcmp(text, "1:05:09"));
	CHECK(!strcmp(ae_pvec_difficulty_name(2), "HEROIC") && ae_pvec_difficulty_name(9)[0] == 0);
	ae_pvec_reached_text(2, 3, 1, text, sizeof(text));
	CHECK(!strcmp(text, "2 \xC2\xB7 3 \xC2\xB7 1"));
	/* a campaign-written record (set 0, wave 0) is not a Firefight game's */
	CHECK(ae_pvec_record_is_firefight(2, 0) && ae_pvec_record_is_firefight(0, 1) && !ae_pvec_record_is_firefight(0, 0));
	/* the art's pixels: a transparent over keeps the under, an opaque over wins, half over half blends; bytes come out r, g, b, a */
	{
		unsigned char rgba[4];
		unsigned int mixed;

		CHECK(ae_pve_art_over(0xFF102030u, 0x00FFFFFFu) == 0xFF102030u && ae_pve_art_over(0xFF102030u, 0xFFAABBCCu) == 0xFFAABBCCu);
		CHECK(ae_pve_art_over(0x00000000u, 0x80AABBCCu) == 0x80AABBCCu);
		mixed = ae_pve_art_over(0xFF000000u, 0x80FFFFFFu);
		CHECK((mixed >> 24) == 0xFF && ((mixed >> 16) & 255) > 120 && ((mixed >> 16) & 255) < 136);
		CHECK(ae_pve_art_over(0xFF102030u, 0x00FFFFFFu) != 0xFFFFFFFFu);
		ae_pve_art_to_rgba(0x80112233u, rgba);
		CHECK(rgba[0] == 0x11 && rgba[1] == 0x22 && rgba[2] == 0x33 && rgba[3] == 0x80);
	}
	if (failures)
		printf("%d failures\n", failures);
	return failures != 0;
}
