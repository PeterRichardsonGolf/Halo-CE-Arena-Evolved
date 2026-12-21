/* debug_report.h

A problem report: this machine's debug.txt, then its halo.log (the last
session's and this one's) when there is one, sent to the community server
with the player's words of what went wrong (Social > MY ACCOUNT > REPORT A
PROBLEM, the chat's /bug, or the main menu's question after a session cut
short, crash_notice.h). The server keeps them in the account's folder, the last of each, and every
report's words with when it came (api-opence's database/halo_reports.js). */

#ifndef __DEBUG_REPORT_H
#define __DEBUG_REPORT_H

#include "cseries/cseries.h"

/* the popup's (social_menu.c's): what it shows */
enum
{
	_debug_report_none,
	_debug_report_working,
	_debug_report_done,
	_debug_report_failed
};

/* the files sent with `reason` (UTF-8, at most DEBUG_REPORT_REASON_MAXIMUM
characters kept): FALSE, and why in `why`, when they cannot be (no
log at all, offline, one being sent) */
#define DEBUG_REPORT_REASON_MAXIMUM 160
boolean debug_report_send(
	char const *reason,
	char *why,
	long why_size);

/* each frame (social_chat_update's) */
void debug_report_tick(
	void);

/* the report stopped (the popup's B) */
void debug_report_cancel(
	void);

/* its end's popup closed (A or B on it) */
void debug_report_dismiss(
	void);

/* a line of how it goes (or how it ended, till it is dismissed or a while
after), and how far (0-1; below 0: not known, the bar runs): its
_debug_report_* */
short debug_report_status(
	char *line,
	long line_size,
	real *done);

/* each frame (social_update's): the account's reports the developers
reviewed, said in the chat once it is signed in (signed_in) */
void debug_report_updates_tick(
	boolean signed_in);

#endif
