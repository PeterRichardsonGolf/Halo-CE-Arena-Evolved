/*
SESSION_PROCESS.C

This process's number, and whether another still runs: how a session cut
short is told from a second copy of the game open on the same computer
(port/linux/game/crash_notice.c). Windows has its own
(port/windows/src/win32_posix.c); the phones, the consoles and the browser,
which run one copy, have no number (0).
*/

#ifndef _WIN32

#include <errno.h>
#include <signal.h>
#include <unistd.h>

long platform_process_number(void)
{
#if defined(HALO_ANDROID) || defined(HALO_PS5) || defined(HALO_WEB)
	return 0;
#else
	return (long)getpid();
#endif
}

int platform_process_running(long process)
{
#if defined(HALO_ANDROID) || defined(HALO_PS5) || defined(HALO_WEB)
	(void)process;
	return 0;
#else
	/* (its own number: the last session's, in a container that gives the
	same ones out again) */
	if (process <= 0 || process == (long)getpid())
		return 0;
	return kill((pid_t)process, 0) == 0 || errno == EPERM;
#endif
}

#endif
