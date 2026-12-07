/* ae_restart.c: ae_restart.h. */

#include "ae_restart.h"

void platform_request_quit(void);
void platform_log(char const *format, ...);

#ifdef _WIN32
#include <windows.h>
#include "../game/ae_restart_rules.h"

int ae_restart_other(void)
{
	wchar_t exe[1024], command[8192];
	STARTUPINFOW startup;
	PROCESS_INFORMATION process;
	DWORD length = GetModuleFileNameW(NULL, exe, (DWORD)(sizeof(exe) / sizeof(exe[0])));

	if (!length || length >= sizeof(exe) / sizeof(exe[0]) ||
		!ae_restart_command_line(exe, GetCommandLineW(), command, (int)(sizeof(command) / sizeof(command[0]))))
	{
		platform_log("restart: no command line to start again with");
		return 0;
	}
	/* (the game started again does not join an invite its command line still holds: p2p.c command_line_invite) */
	SetEnvironmentVariableW(L"HALO_RESTARTED", L"1");
	ZeroMemory(&startup, sizeof(startup));
	startup.cb = sizeof(startup);
	ZeroMemory(&process, sizeof(process));
	if (!CreateProcessW(exe, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process))
	{
		platform_log("restart: the game could not be started again (error %lu)", (unsigned long)GetLastError());
		return 0;
	}
	CloseHandle(process.hThread);
	CloseHandle(process.hProcess);
	platform_log("restart: the game started again; this one quits");
	platform_request_quit();
	return 1;
}
#else
int ae_restart_other(void)
{
	/* (no restart here: the game quits and the choice applies at the next start) */
	platform_log("restart: this platform cannot start the game again: it quits, the choice applies at the next start");
	platform_request_quit();
	return 1;
}
#endif
