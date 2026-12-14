/* ae_mark_names_rules.c: the word a mark calls an item by (ae_mark_names_rules.h). */

#include <ctype.h>
#include <string.h>
#include <wchar.h>

#include "ae_mark_names_rules.h"

/* the tags whose own names are not what players call them */
static char const *const called[][2] =
{
	{ "gravity rifle", "fuel rod gun" },
	{ "over shield", "overshield" },
	{ "active camouflage", "active camo" },
	{ "full-spectrum vision", "night vision" },
	{ "rwarthog", "rocket warthog" },
	{ "ball", "oddball" },
};

/* whether text starts with prefix, in any case */
static int starts_with(char const *text, char const *prefix)
{
	for (; *prefix; text++, prefix++)
	{
		if (tolower((unsigned char)*text) != tolower((unsigned char)*prefix))
			return 0;
	}
	return 1;
}

static int name_char(int c)
{
	return isalnum(c) || c == ' ' || c == '-' || c == '\'';
}

/* protected_<number>: the name a protected map's tag has when it keeps none */
static int protected_name(char const *text)
{
	char const *at;

	if (strncmp(text, "protected_", 10) || !text[10])
		return 0;
	for (at = text + 10; isdigit((unsigned char)*at); at++)
	{
	}
	return !*at;
}

int ae_mark_name_readable(char const *text)
{
	char const *at;

	if (!text || !text[0] || protected_name(text))
		return 0;
	for (at = text; *at; at++)
	{
		if (!name_char((unsigned char)*at))
			return 0;
	}
	return 1;
}

static void put(wchar_t *out, int size, char const *text)
{
	int length = 0;

	for (; *text && length < size - 1; text++)
		out[length++] = (wchar_t)toupper((unsigned char)*text);
	out[length] = 0;
}

/* the tag's last part as a player calls it, in a buffer: without the multiplayer word, underscores as spaces, the
alternate names applied; capitals are put on by the caller */
static void from_leaf(char const *leaf, char *name, int size)
{
	int length = 0, index;

	if (!strncmp(leaf, "mp_", 3))
		leaf += 3;
	for (index = 0; index < (int)(sizeof(called) / sizeof(called[0])); index++)
	{
		if (!strcmp(leaf, called[index][0]))
		{
			leaf = called[index][1];
			break;
		}
	}
	for (; *leaf && length < size - 1; leaf++)
	{
		if (!strcmp(leaf, "_mp") || !strcmp(leaf, " mp"))
			break;
		name[length++] = *leaf == '_' ? ' ' : *leaf;
	}
	name[length] = 0;
}

/* a word of the message with its article dropped ("a ", "an ", "the "), and the end's full stop or "!" */
static int from_pickup(wchar_t const *pickup, char *name, int size)
{
	char text[128];
	char *words = text;
	int length = 0;
	size_t trim;

	if (!pickup)
		return 0;
	for (; *pickup && length < (int)sizeof(text) - 1; pickup++)
	{
		if (*pickup > 126 || *pickup < 32)
			return 0;
		text[length++] = (char)*pickup;
	}
	text[length] = 0;
	/* ("picked up" in any case; a map's own spelling "piked up" too) */
	if (starts_with(words, "picked up "))
		words += 10;
	else if (starts_with(words, "piked up "))
		words += 9;
	while (*words == ' ')
		words++;
	if (starts_with(words, "an "))
		words += 3;
	else if (starts_with(words, "a "))
		words += 2;
	else if (starts_with(words, "the "))
		words += 4;
	while (*words == ' ')
		words++;
	trim = strlen(words);
	while (trim && (words[trim - 1] == '.' || words[trim - 1] == '!' || words[trim - 1] == ' '))
		words[--trim] = 0;
	if (!ae_mark_name_readable(words) || (int)strlen(words) >= size)
		return 0;
	strcpy(name, words);
	return 1;
}

int ae_mark_name_choose(char const *leaf, wchar_t const *pickup, int kind, wchar_t *out, int size)
{
	char name[128];
	static char const *const kinds[] = { "WEAPON", "VEHICLE", "GRENADES", "POWER UP" };

	if (!out || size < 1)
		return 0;
	if (leaf && leaf[0] && !protected_name(leaf))
	{
		from_leaf(leaf, name, (int)sizeof(name));
		if (ae_mark_name_readable(name))
		{
			put(out, size, name);
			return 1;
		}
	}
	if (from_pickup(pickup, name, (int)sizeof(name)))
	{
		put(out, size, name);
		return 2;
	}
	put(out, size, kinds[kind >= 0 && kind <= AE_MARK_NAME_POWER_UP ? kind : AE_MARK_NAME_WEAPON]);
	return 3;
}
