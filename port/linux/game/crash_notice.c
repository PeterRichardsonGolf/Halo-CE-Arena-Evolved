/* crash_notice.c

The last session's end (crash_notice.h). The file is one line, "STATE PROCESS
TIME": the process tells a session cut short from another copy of the game
still running on this computer (which is left its file, and this session
keeps none); the time, a host's record of an end from one before it. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cseries/cseries.h"

#include "crash_notice.h"

#define CRASH_NOTICE_PATH "d:\\last_session.txt"

extern void platform_log(char const *format, ...);
extern int halo_server_headless(void);
/* (port/linux/src/session_process.c, port/windows/src/win32_posix.c) */
extern long platform_process_number(void);
extern int platform_process_running(long process);

static struct
{
	boolean pending;
	/* (the file is this session's to write) */
	boolean ours;
	boolean faulted;
	long began;
} crash_notice;

static void crash_notice_write(
	char const *state)
{
	FILE *file = fopen(CRASH_NOTICE_PATH, "wb");

	if (!file)
		return;
	fprintf(file, "%s %ld %ld\n", state, platform_process_number(), crash_notice.began);
	fclose(file);
}

/* the file's state, process and time; FALSE without one */
static boolean crash_notice_read(
	char *state,
	long *process,
	long *began)
{
	FILE *file = fopen(CRASH_NOTICE_PATH, "rb");
	char line[96];
	size_t length;

	state[0] = 0;
	*process = *began = 0;
	if (!file)
		return FALSE;
	length = fread(line, 1, sizeof(line) - 1, file);
	fclose(file);
	line[length] = 0;
	return sscanf(line, "%15s %ld %ld", state, process, began) >= 1;
}

/* whether the file says "fault" already: the host's word, which it writes
itself while the game may go on (a GPU lost) */
static boolean crash_notice_faulted(
	void)
{
	char state[16];
	long process;
	long began;

	return crash_notice.faulted || (crash_notice_read(state, &process, &began) && !strcmp(state, "fault"));
}

void crash_notice_end(
	void)
{
	if (crash_notice.ours && !crash_notice_faulted())
		remove(CRASH_NOTICE_PATH);
	/* (nothing later, a window's focus lost, writes it again) */
	crash_notice.ours = FALSE;
}

void crash_notice_begin(
	void)
{
	char state[16];
	long process;
	long began;

	if (halo_server_headless())
		return;
	if (crash_notice_read(state, &process, &began))
	{
		if (process && platform_process_running(process))
		{
			platform_log("last session: another copy of the game (process %ld) is running; this one keeps no record",
				process);
			return;
		}
		crash_notice.pending = !strcmp(state, "running") || !strcmp(state, "fault");
		platform_log("last session: it was left \"%s\"%s", state, crash_notice.pending ?
			", so it did not end by itself: a report is offered at the main menu" : "");
		remove(CRASH_NOTICE_PATH);
	}
	crash_notice.ours = TRUE;
	crash_notice.began = (long)time(NULL);
#ifndef HALO_WEB
	/* (a browser's tab is closed without the page's knowing: there a fault
	alone is kept) */
	crash_notice_write("running");
#endif
	atexit(crash_notice_end);
}

void crash_notice_fault(
	void)
{
	if (!crash_notice.ours || crash_notice.faulted)
		return;
	crash_notice.faulted = TRUE;
	crash_notice_write("fault");
}

void crash_notice_focus(
	int focused)
{
#if defined(HALO_ANDROID) && !defined(HALO_SWITCH)
	if (crash_notice.ours && !crash_notice_faulted())
		crash_notice_write(focused ? "running" : "away");
#else
	(void)focused;
#endif
}

boolean crash_notice_pending(
	void)
{
	return crash_notice.pending;
}

void crash_notice_answered(
	void)
{
	crash_notice.pending = FALSE;
}
