/*
AE_FIRST_PAGE_RULES.C

Where the first start page's lines break (ae_first_page.h). No SDL, no game:
port/linux/tests/ae_first_page_rules_test.c builds it alone.
*/

#include "ae_first_page.h"

#include <string.h>

#define PIECE 512

int ae_first_page_line(const char *text, float width, float (*measure)(const char *piece, void *context), void *context)
{
	char piece[PIECE];
	int length = 0, space = 0;

	while (text[length] && text[length] != '\n' && length < PIECE - 1)
	{
		int next = length + 1;

		/* (a UTF-8 character is kept whole) */
		while (((unsigned char)text[next] & 0xc0) == 0x80 && next < PIECE - 1)
			next++;
		memcpy(piece, text, (size_t)next);
		piece[next] = 0;
		if (text[length] != ' ' && measure(piece, context) > width)
			return space ? space : length ? length : next;
		if (text[length] == ' ')
			space = length;
		length = next;
	}
	return length;
}
