/* Headhunter's HUD rules (port/linux/game/ae_headhunter_rules.c): the host's lines read back, made here with headhunter.c's own
formats (tools/test_ae_units.py checks it still has them), and the strip's events */
#include <stdio.h>
#include <string.h>

#include "ae_headhunter_rules.h"

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static void test_lines(void)
{
	static char const *const names[] = { "bot1", "a b", "x scored 2 skulls (1)", "scored", "earned a", "You have", "(5/25)" };
	char text[96], name[AE_HH_NAME];
	long skulls, i;

	CHECK(ae_hh_line_read("You have 1 skull", name, &skulls) == AE_HH_LINE_CARRIED && skulls == 1);
	CHECK(ae_hh_line_read("You have 12 skulls", name, &skulls) == AE_HH_LINE_CARRIED && skulls == 12);
	CHECK(ae_hh_line_read("Destination moved!", name, &skulls) == AE_HH_LINE_MOVED);
	CHECK(ae_hh_line_read("Headhunter: bring the skulls of the dead to a hill", name, &skulls) == AE_HH_LINE_START);
	for (i = 0; i < (long)(sizeof(names) / sizeof(names[0])); i++)
	{
		snprintf(text, sizeof(text), "%s scored %ld skull%s%s (%s)", names[i], 1L, "", "", "17");
		CHECK(ae_hh_line_read(text, name, &skulls) == AE_HH_LINE_DELIVERY && skulls == 1 && !strcmp(name, names[i]));
		snprintf(text, sizeof(text), "%s scored %ld skull%s%s (%s)", names[i], 14L, "s", " for Blue", "17/50");
		CHECK(ae_hh_line_read(text, name, &skulls) == AE_HH_LINE_DELIVERY && skulls == 14 && !strcmp(name, names[i]));
		snprintf(text, sizeof(text), "%s earned a Skullamanjaro! (%ld at once)", names[i], 12L);
		CHECK(ae_hh_line_read(text, name, &skulls) == AE_HH_LINE_SKULLAMANJARO && skulls == 12 && !strcmp(name, names[i]));
	}
	/* anything else stays in the chat */
	CHECK(ae_hh_line_read("", name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read(NULL, name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read("You have 2 skull", name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read("You have skulls", name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read("bot1 scored 4 skulls (17/25) nice", name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read("bot1 scored 0 skulls (17/25)", name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read("bot1 scored 99999999999999999999 skulls (1)", name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read(" scored 4 skulls (17/25)", name, &skulls) == AE_HH_LINE_OTHER);
	CHECK(ae_hh_line_read("a name far longer than any player's name can be here scored 4 skulls (4)", name, &skulls) ==
		AE_HH_LINE_OTHER && skulls == 0);
	CHECK(ae_hh_line_read("The host kicked bot1", name, &skulls) == AE_HH_LINE_OTHER);
}

static void test_events(void)
{
	struct ae_hh_track t;
	long n, left, tick;

	memset(&t, 0, sizeof(t));
	CHECK(ae_hh_track_event(&t, 0, &n, &left) == AE_HH_NONE);
	/* the start, six seconds; the hills coming in are no move */
	ae_hh_track_step(&t, 10, 5, 0, 1);
	CHECK(ae_hh_track_event(&t, 10, &n, &left) == AE_HH_START && left == AE_HH_START_TICKS);
	ae_hh_track_step(&t, 40, 5, 0, 2);
	CHECK(ae_hh_track_event(&t, 40, &n, &left) == AE_HH_START);
	for (tick = 41; tick < 190; tick++)
		ae_hh_track_step(&t, tick, 5, 0, 2);
	CHECK(ae_hh_track_event(&t, 189, &n, &left) == AE_HH_START && left == 1);
	CHECK(ae_hh_track_event(&t, 190, &n, &left) == AE_HH_NONE);
	/* a move, then a delivery over it, then the move's rest */
	ae_hh_track_step(&t, 200, 5, 0, 3);
	CHECK(ae_hh_track_event(&t, 200, &n, &left) == AE_HH_MOVED && left == AE_HH_MOVED_TICKS);
	ae_hh_track_step(&t, 205, 5, 9, 3);
	CHECK(ae_hh_track_event(&t, 205, &n, &left) == AE_HH_DELIVERED && n == 9 && left == AE_HH_DELIVERED_TICKS);
	CHECK(ae_hh_track_event(&t, 264, &n, &left) == AE_HH_DELIVERED && left == 1);
	CHECK(ae_hh_track_event(&t, 265, &n, &left) == AE_HH_MOVED && n == 0);
	/* another delivery starts its own time */
	ae_hh_track_step(&t, 230, 5, 10, 3);
	CHECK(ae_hh_track_event(&t, 264, &n, &left) == AE_HH_DELIVERED && n == 1 && left == AE_HH_DELIVERED_TICKS - 34);
	/* a score going down is no delivery */
	ae_hh_track_step(&t, 280, 5, 2, 3);
	CHECK(ae_hh_track_event(&t, 300, &n, &left) == AE_HH_NONE);
	/* a gap: what changed in it is not news, and it is no start */
	ae_hh_track_step(&t, 900, 5, 20, 7);
	CHECK(ae_hh_track_event(&t, 900, &n, &left) == AE_HH_NONE);
	/* another player in the view: the same */
	ae_hh_track_step(&t, 901, 6, 40, 7);
	CHECK(ae_hh_track_event(&t, 901, &n, &left) == AE_HH_NONE);
	/* a new game */
	ae_hh_track_step(&t, 3, 6, 0, 1);
	CHECK(ae_hh_track_event(&t, 3, &n, &left) == AE_HH_START);
}

static void test_told(void)
{
	struct ae_hh_track t;
	long n, left, a, b, c, d;

	/* the line first, the score later in two parts: one delivery */
	memset(&t, 0, sizeof(t));
	ae_hh_track_step(&t, 300, 5, 3, 1);
	ae_hh_track_told(&t, 300, 9);
	CHECK(ae_hh_track_event(&t, 300, &n, &left) == AE_HH_DELIVERED && n == 9);
	ae_hh_track_step(&t, 310, 5, 7, 1);
	ae_hh_track_step(&t, 320, 5, 12, 1);
	CHECK(ae_hh_track_event(&t, 320, &n, &left) == AE_HH_DELIVERED && n == 9 && left == AE_HH_DELIVERED_TICKS - 20);
	/* the next one is its own */
	ae_hh_track_step(&t, 330, 5, 14, 1);
	CHECK(ae_hh_track_event(&t, 330, &n, &left) == AE_HH_DELIVERED && n == 2 && left == AE_HH_DELIVERED_TICKS);
	/* the score first, then its line */
	ae_hh_track_told(&t, 332, 2);
	CHECK(ae_hh_track_event(&t, 332, &n, &left) == AE_HH_DELIVERED && n == 2 && left == AE_HH_DELIVERED_TICKS - 2);
	/* a score that never came is not kept against a later one */
	ae_hh_track_told(&t, 380, 4);
	ae_hh_track_step(&t, 384, 5, 14, 1);
	ae_hh_track_step(&t, 440, 5, 14, 1);
	ae_hh_track_step(&t, 445, 5, 17, 1);
	CHECK(ae_hh_track_event(&t, 445, &n, &left) == AE_HH_DELIVERED && n == 3 && left == AE_HH_DELIVERED_TICKS);
	CHECK(ae_hh_line_wins("bot1 scored 4 skulls (26/25)") && ae_hh_line_wins("a (b scored 1 skull (25/25)"));
	CHECK(!ae_hh_line_wins("bot1 scored 4 skulls (17/25)") && !ae_hh_line_wins("bot1 scored 4 skulls (17)"));
	CHECK(!ae_hh_line_wins("") && !ae_hh_line_wins(NULL) && !ae_hh_line_wins("x earned a Skullamanjaro! (12 at once)"));
	/* no two pairs of hills alike */
	for (a = 0; a < 16; a++)
		for (b = a + 1; b < 16; b++)
			for (c = 0; c < 16; c++)
				for (d = c + 1; d < 16; d++)
				{
					long x[2], y[2];

					x[0] = a; x[1] = b; y[0] = c; y[1] = d;
					if ((a != c || b != d) && ae_hh_hills_mark(x, 2) == ae_hh_hills_mark(y, 2))
						CHECK(!"two pairs of hills with one mark");
				}
}

static void test_hills(void)
{
	long a[2] = { 1, 4 }, b[2] = { 4, 1 }, c[2] = { 1, 5 }, d[2] = { 2, 3 };

	CHECK(ae_hh_hills_mark(a, 2) == ae_hh_hills_mark(b, 2));
	CHECK(ae_hh_hills_mark(a, 2) != ae_hh_hills_mark(c, 2) && ae_hh_hills_mark(a, 2) != ae_hh_hills_mark(d, 2));
	CHECK(ae_hh_hills_mark(a, 2) != ae_hh_hills_mark(a, 1) && ae_hh_hills_mark(a, 0) == 0);
}

int main(void)
{
	test_lines();
	test_events();
	test_hills();
	test_told();
	printf("%d checks, %d failures\n", checks, failures);
	return failures != 0;
}
