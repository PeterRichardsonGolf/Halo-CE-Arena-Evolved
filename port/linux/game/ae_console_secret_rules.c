/* AE_CONSOLE_SECRET_RULES.C: see ae_console_secret_rules.h */

#include <ctype.h>
#include <string.h>

#include "ae_console_secret_rules.h"
#include "../src/ae_secret_settings.h"

/* the word at the cursor: its start and length, the cursor after it; 0 at the line's end. Words are split by spaces and
tabs, and a word may be quoted or opened by a parenthesis */
static int next_word(char const **cursor, char const **word, int *length)
{
	char const *at = *cursor;

	while (*at == ' ' || *at == '\t' || *at == '(')
		at++;
	if (!*at)
		return 0;
	if (*at == '"')
	{
		*word = ++at;
		while (*at && *at != '"')
			at++;
	}
	else
	{
		*word = at;
		while (*at && *at != ' ' && *at != '\t' && *at != ')')
			at++;
	}
	*length = (int)(at - *word);
	*cursor = *at ? at + 1 : at;
	return 1;
}

static int word_is(char const *word, int length, char const *name)
{
	int index;

	if ((int)strlen(name) != length)
		return 0;
	for (index = 0; index < length; index++)
	{
		if (tolower((unsigned char)word[index]) != name[index])
			return 0;
	}
	return 1;
}

int ae_console_secret_line(char const *line)
{
	char const *cursor = line, *word, *setting;
	int length, setting_length;

	if (!line || !next_word(&cursor, &word, &length))
		return 0;
	/* ("later <command>" of init.txt runs the command after the game starts) */
	if (word_is(word, length, "later") && !next_word(&cursor, &word, &length))
		return 0;
	if (word_is(word, length, "rcon") || word_is(word, length, "sv_password") || word_is(word, length, "sv_rcon_password"))
		return 1;
	if (!word_is(word, length, "sv_set") && !word_is(word, length, "config"))
		return 0;
	return next_word(&cursor, &setting, &setting_length) && ae_setting_is_secret(setting, setting_length);
}
