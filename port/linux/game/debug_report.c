/* debug_report.c

A problem report (debug_report.h): debug.txt (its last DEBUG_REPORT_BYTES
when longer: the newest lines are what a report is about) POSTed as text to
the community server's /reports/debug, with the player's words, this
platform and build in its address; then halo.log, when there is one, to
/reports/log, beside it in the account's folder on the server. The
platforms' HTTPS layers send text alone, so the files' NUL bytes are left
out. Cancelled (the popup's B), the request waited on is let go. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cseries/cseries.h"

#include "../src/community_net.h"
#include "../src/ae_community_rules.h" /* AE hook */
#include "community.h"
#include "debug_report.h"
#include "social.h"

/* (the most of a file sent: the server takes 8 MB of text) */
#define DEBUG_REPORT_BYTES (4L * 1024L * 1024L)
#define DEBUG_REPORT_PATH "d:\\debug.txt"
#define DEBUG_REPORT_LOG_PATH "d:\\halo.log"
/* (the end said on the popup this long, unless dismissed) */
#define DEBUG_REPORT_ENDED_SHOWN 6000UL

extern void platform_log(char const *format, ...);
extern unsigned long system_milliseconds(void);

enum
{
	_report_idle,
	_report_debug,
	_report_log,
};

static struct
{
	short state;
	int ticket;
	char answer[1024];
	/* (the popup's: what is sent, since when, and how it ended) */
	long size;
	long log_size;
	unsigned long began;
	unsigned long ended_at;
	boolean failed;
	boolean dismissed;
	char said[160];
} debug_report;

/* `text` as an address's query value (letters, digits and -_.~ as they are) */
static void url_encode(
	char const *text,
	char *encoded,
	size_t size)
{
	static char const digits[] = "0123456789ABCDEF";
	size_t length = 0;

	for (; text && *text && length + 4 < size; text++)
	{
		unsigned char character = (unsigned char)*text;

		if ((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
			(character >= '0' && character <= '9') || character == '-' || character == '_' || character == '.' ||
			character == '~')
		{
			encoded[length++] = (char)character;
		}
		else
		{
			encoded[length++] = '%';
			encoded[length++] = digits[character >> 4];
			encoded[length++] = digits[character & 15];
		}
	}
	encoded[length] = 0;
}

/* a file's last DEBUG_REPORT_BYTES, its NUL bytes left out (malloc'd: the
caller frees it), NULL when there is none */
static char *debug_report_read(
	char const *path,
	long *size)
{
	FILE *file = fopen(path, "rb");
	long length;
	long start;
	char *text;
	long kept = 0;
	long index;

	*size = 0;
	if (!file)
		return NULL;
	fseek(file, 0, SEEK_END);
	length = ftell(file);
	start = length > DEBUG_REPORT_BYTES ? length - DEBUG_REPORT_BYTES : 0;
	fseek(file, start, SEEK_SET);
	text = length - start > 0 ? (char *)malloc((size_t)(length - start) + 1) : NULL;
	if (!text)
	{
		fclose(file);
		return NULL;
	}
	length = (long)fread(text, 1, (size_t)(length - start), file);
	fclose(file);
	for (index = 0; index < length; index++)
	{
		if (text[index])
			text[kept++] = text[index];
	}
	text[kept] = 0;
	kept = ae_community_redact_report_environment(text, kept); /* AE hook */
	*size = kept;
	if (!kept)
	{
		free(text);
		return NULL;
	}
	return text;
}

static void debug_report_end(
	boolean failed,
	char const *said)
{
	if (debug_report.ticket)
		community_net_forget(debug_report.ticket);
	debug_report.ticket = 0;
	debug_report.state = _report_idle;
	debug_report.ended_at = system_milliseconds() | 1;
	debug_report.failed = failed;
	debug_report.dismissed = FALSE;
	snprintf(debug_report.said, sizeof(debug_report.said), "%s", said);
	platform_log("debug report: %s", said);
}

boolean debug_report_send(
	char const *reason,
	char *why,
	long why_size)
{
	char clipped[DEBUG_REPORT_REASON_MAXIMUM + 1];
	char encoded[DEBUG_REPORT_REASON_MAXIMUM * 3 + 1];
	char path[768];
	char *text;
	long size;

	why[0] = 0;
	if (debug_report.state != _report_idle)
	{
		snprintf(why, (size_t)why_size, "A report is being sent already.");
		return FALSE;
	}
	if (!social_enabled() || !community_net_enabled())
	{
		snprintf(why, (size_t)why_size, "The community server is not reached.");
		return FALSE;
	}
	if (!reason || !reason[0])
	{
		snprintf(why, (size_t)why_size, "Say what went wrong first.");
		return FALSE;
	}
	text = debug_report_read(DEBUG_REPORT_PATH, &size);
	if (!text)
	{
		snprintf(why, (size_t)why_size, "There is no debug.txt: turn on Write debug.txt in the overlay, play until it "
			"happens again, then report.");
		return FALSE;
	}
	snprintf(clipped, sizeof(clipped), "%s", reason);
	url_encode(clipped, encoded, sizeof(encoded));
	snprintf(path, sizeof(path), "/reports/debug?reason=%s&platform=%s&build=%ld", encoded,
		community_net_platform(), community_build_number());
	debug_report.ticket = community_net_send_text(path, text, "text/plain", NULL);
	free(text);
	if (!debug_report.ticket)
	{
		snprintf(why, (size_t)why_size, "The report could not be sent (too many requests at once): try again.");
		return FALSE;
	}
	platform_log("debug report: sending %ld bytes of debug.txt", size);
	debug_report.state = _report_debug;
	debug_report.size = size;
	debug_report.log_size = 0;
	debug_report.began = system_milliseconds();
	debug_report.ended_at = 0;
	debug_report.dismissed = FALSE;
	return TRUE;
}

void debug_report_tick(
	void)
{
	int status = 0;
	int result;

	if (debug_report.state == _report_idle)
		return;
	result = community_net_poll(debug_report.ticket, &status, debug_report.answer, sizeof(debug_report.answer));
	if (result == _community_net_waiting)
		return;
	debug_report.ticket = 0;
	if (debug_report.state == _report_log)
	{
		/* (debug.txt is there: a halo.log not taken is said, not a failure) */
		debug_report_end(FALSE, result == _community_net_answered && status == 200 ?
			"Files sent" : "debug.txt sent (halo.log failed)");
		return;
	}
	if (result != _community_net_answered || status != 200)
	{
		debug_report_end(TRUE, result != _community_net_answered ? "Server did not answer" :
			status == 429 ? "File sent recently: wait a minute" : "Server refused it");
		return;
	}
	/* (then halo.log, beside it, when there is one) */
	{
		char *text = debug_report_read(DEBUG_REPORT_LOG_PATH, &debug_report.log_size);

		debug_report.ticket = text ? community_net_send_text("/reports/log", text, "text/plain", NULL) : 0;
		if (text)
			free(text);
		if (!debug_report.ticket)
		{
			debug_report_end(FALSE, "debug.txt sent (no halo.log)");
			return;
		}
		debug_report.state = _report_log;
	}
}

void debug_report_cancel(
	void)
{
	if (debug_report.state == _report_idle)
		return;
	debug_report_end(TRUE, debug_report.state == _report_log ? "Cancelled (debug.txt was sent)" : "Cancelled");
}

void debug_report_dismiss(
	void)
{
	debug_report.dismissed = TRUE;
}

short debug_report_status(
	char *line,
	long line_size,
	real *done)
{
	unsigned long now = system_milliseconds();

	if (debug_report.state != _report_idle)
	{
		/* (a request: how far it is is not known, so the bar runs) */
		*done = -1.0f;
		if (debug_report.state == _report_debug)
			snprintf(line, (size_t)line_size, "debug.txt, %ld KB", (debug_report.size + 1023) / 1024);
		else
			snprintf(line, (size_t)line_size, "halo.log, %ld KB", (debug_report.log_size + 1023) / 1024);
		return _debug_report_working;
	}
	if (!debug_report.ended_at || debug_report.dismissed || now - debug_report.ended_at > DEBUG_REPORT_ENDED_SHOWN)
		return _debug_report_none;
	*done = debug_report.failed ? 0.0f : 1.0f;
	snprintf(line, (size_t)line_size, "%s", debug_report.said);
	return debug_report.failed ? _debug_report_failed : _debug_report_done;
}
