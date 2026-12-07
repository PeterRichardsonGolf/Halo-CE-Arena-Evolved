/* ae_restart_rules_test.c: the restart's command line. */
#include <stdio.h>
#include <wchar.h>

#include "ae_restart_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int built(wchar_t const *exe, wchar_t const *current, wchar_t const *want)
{
	wchar_t out[260];

	return ae_restart_command_line(exe, current, out, 260) && !wcscmp(out, want);
}

int main(void)
{
	wchar_t small[12];

	/* (the first word is dropped, quoted or not; the arguments are kept as they were written) */
	CHECK(!wcscmp(ae_restart_arguments(L"\"C:\\Program Files\\halo.exe\" --server \"a b\""), L"--server \"a b\""));
	CHECK(!wcscmp(ae_restart_arguments(L"halo.exe -windowed"), L"-windowed"));
	CHECK(!wcscmp(ae_restart_arguments(L"  halo.exe\t  x"), L"x"));
	CHECK(!wcscmp(ae_restart_arguments(L"halo.exe"), L"") && !wcscmp(ae_restart_arguments(NULL), L""));
	CHECK(!wcscmp(ae_restart_arguments(L"\"halo.exe\""), L""));
	/* (the path is always quoted; no arguments, no trailing space) */
	CHECK(built(L"C:\\Games\\Halo CE\\halo.exe", L"\"C:\\Games\\Halo CE\\halo.exe\" -a 1", L"\"C:\\Games\\Halo CE\\halo.exe\" -a 1"));
	CHECK(built(L"C:\\h.exe", L"h.exe", L"\"C:\\h.exe\""));
	/* (too long: refused, out empty) */
	CHECK(!ae_restart_command_line(L"C:\\a-long-path\\halo.exe", L"x -y", small, 12) && small[0] == 0);
	CHECK(!ae_restart_command_line(NULL, L"x", small, 12));
	if (failures)
		printf("%d failures\n", failures);
	return failures != 0;
}
