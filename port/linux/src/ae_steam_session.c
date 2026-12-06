/*
AE_STEAM_SESSION.C

ae_steam_session.h: the kept sign-in's presence, read from the session file's own lines.
*/

#include "ae_steam_session.h"

#include <stdio.h>
#include <string.h>

/* whether the line is "key=" with a value after it */
static int line_has(char const *line, char const *key)
{
	size_t length = strlen(key);

	return !strncmp(line, key, length) && line[length] == '=' && line[length + 1] != '\r' && line[length + 1] != '\n' &&
		line[length + 1] != 0;
}

int ae_steam_session_file_kept(char const *path)
{
	static char line[2 * 4096 + 64];
	FILE *file = path && path[0] ? fopen(path, "r") : NULL;
	int sealed = 0;
	int account = 0;

	while (file && fgets(line, sizeof(line), file))
	{
		if (line_has(line, "sealed"))
			sealed = 1;
		else if (line_has(line, "account"))
			account = 1;
	}
	if (file)
		fclose(file);
	/* (the sealed token was in the buffer: wiped) */
	memset(line, 0, sizeof(line));
	return sealed && account;
}
