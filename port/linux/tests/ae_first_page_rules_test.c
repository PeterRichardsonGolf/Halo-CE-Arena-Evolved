#include <stdio.h>
#include <string.h>
#include "../src/ae_first_page.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

/* every character is one wide (a UTF-8 one counts once) */
static float characters(const char *piece, void *context)
{
	int count = 0;

	(void)context;
	for (; *piece; piece++)
		count += ((unsigned char)*piece & 0xc0) != 0x80;
	return (float)count;
}

static int line(const char *text, int width)
{
	return ae_first_page_line(text, (float)width, characters, NULL);
}

int main(void)
{
	char big[2000];

	CHECK(line("", 10) == 0);
	CHECK(line("\nnext", 10) == 0);
	CHECK(line("short", 10) == 5);
	CHECK(line("short\nnext", 10) == 5);
	/* breaks at the last space that fits, and a line that just fits is whole */
	CHECK(line("one two three", 8) == 7);
	CHECK(line("one two three", 7) == 7);
	CHECK(line("one two three", 6) == 3);
	CHECK(line("one two", 7) == 7);
	/* a path longer than the line: cut at the width, never nothing */
	CHECK(line("/a/very/long/path", 6) == 6);
	CHECK(line("word", 0) == 1);
	/* a UTF-8 character is never cut */
	CHECK(line("\xc3\xa9\xc3\xa9\xc3\xa9", 2) == 4);
	CHECK(line("\xc3\xa9", 0) == 2);
	/* a text longer than the piece buffer still moves on */
	memset(big, 'x', sizeof(big) - 1);
	big[sizeof(big) - 1] = 0;
	CHECK(line(big, 5000) > 0 && line(big, 5000) < 600);
	memset(big, 0x80, sizeof(big) - 1);
	CHECK(line(big, 5000) > 0 && line(big, 5000) < 600);
	if (!failures)
		printf("ok\n");
	return failures != 0;
}
