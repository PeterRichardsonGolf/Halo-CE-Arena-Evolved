/*
AE_HORN_RULES.C

The horn's vehicles (ae_horn_rules.h): a Covenant vehicle's tag name holds one of these words.
*/

#include "ae_horn_rules.h"

#include <ctype.h>
#include <string.h>

static int contains_word(char const *text, char const *word)
{
	size_t length = strlen(word);

	for (; *text; text++)
	{
		size_t at;

		for (at = 0; at < length && text[at] && tolower((unsigned char)text[at]) == word[at]; at++)
			;
		if (at == length)
			return 1;
	}
	return 0;
}

int ae_horn_vehicle_honks(char const *tag_name)
{
	static char const *const covenant[] = { "ghost", "banshee", "wraith", "spectre", "shadow" };
	size_t index;

	if (!tag_name || !*tag_name)
		return 0;
	for (index = 0; index < sizeof(covenant) / sizeof(covenant[0]); index++)
	{
		if (contains_word(tag_name, covenant[index]))
			return 0;
	}
	return 1;
}
