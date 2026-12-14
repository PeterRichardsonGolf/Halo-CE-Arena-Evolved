/* ae_steam_session.c: a kept sign-in is an account and a sealed token in the session file; nothing is opened, so no
socket or key store is touched (the unit links nothing but the file's own code) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ae_steam_session.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int kept_of(char const *text)
{
	char path[512];
	FILE *file;
	int kept;

	snprintf(path, sizeof(path), "%s/ae_steam_session_test.tmp", getenv("AE_TEST_SCRATCH") ? getenv("AE_TEST_SCRATCH") : ".");
	file = fopen(path, "w");
	if (!file)
		return -1;
	fputs(text, file);
	fclose(file);
	kept = ae_steam_session_file_kept(path);
	remove(path);
	return kept;
}

int main(void)
{
	CHECK(kept_of("account=someone\nseed=00112233445566778899aabbccddeeff\nsealed=v1:0a0b0c\n") == 1);
	CHECK(kept_of("sealed=v1:0a0b0c\naccount=someone\n") == 1);
	CHECK(kept_of("account=someone\r\nsealed=v1:0a0b0c\r\n") == 1);
	/* (the sign-in lasts for the run alone where the token could not be sealed: nothing kept) */
	CHECK(kept_of("account=someone\nseed=00112233445566778899aabbccddeeff\n") == 0);
	CHECK(kept_of("account=someone\nsealed=\n") == 0);
	CHECK(kept_of("account=\nsealed=v1:0a0b0c\n") == 0);
	CHECK(kept_of("sealed_not=1\naccount_not=1\n") == 0);
	CHECK(kept_of("") == 0);
	/* (no file, no path) */
	CHECK(ae_steam_session_file_kept("/nonexistent-folder/ae_steam_session_test.absent") == 0);
	CHECK(ae_steam_session_file_kept("") == 0);
	CHECK(ae_steam_session_file_kept(NULL) == 0);
	if (failures)
		return 1;
	puts("ae_steam_session_test: ok");
	return 0;
}
