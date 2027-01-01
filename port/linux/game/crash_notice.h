/* crash_notice.h

Whether the last session ended by itself or was cut short, so that the main
menu can ask for a problem report (social_menu.c's panel, sent by
debug_report.c).

A file beside debug.txt, last_session.txt, holds how the session stands:
"running" while the game runs, "away" while its window is not in front on a
phone (where the system ends an app that is not used without a word), and
"fault" once something went wrong for good: the halt screen, or the host's
word for a signal or a GPU lost (port/android/host/host_common.c's
host_session_fault, the Switch's host_main.c). The game's own way out
deletes it, but for a "fault". One found at the start saying "running" or
"fault" is a session that did not end well. The hosts that can tell better
settle the file before the game reads it: Android by the system's record of
how the app ended, the PS5 and the Switch, whose HOME button closes a game
without its knowing, by keeping a "fault" alone. */

#ifndef __CRASH_NOTICE_H
#define __CRASH_NOTICE_H

#include "cseries/cseries.h"

/* the last session's end read, and this one's file begun (shell_initialize) */
void crash_notice_begin(
	void);

/* this session went wrong for good (halt_and_catch_fire): the next one asks,
however this one ends */
void crash_notice_fault(
	void);

/* the player quits, or the game starts another copy of itself: the session
ended well, whatever the ways out registered later (the sockets', the
drivers') then make of it. Called right before exit(); exit() alone does it
too, but last of them all */
void crash_notice_end(
	void);

/* the window left, or in front again (sdl_platform.c) */
void crash_notice_focus(
	int focused);

/* whether the player is still to be asked about the last session's end, and
the asking over (answered, or reported) */
boolean crash_notice_pending(
	void);
void crash_notice_answered(
	void);

#endif
