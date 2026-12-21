/* debug_report.c

A problem report (debug_report.h): debug.txt (its last DEBUG_REPORT_BYTES
when longer: the newest lines are what a report is about) POSTed as text to
the community server's /reports/debug, with the player's words, this
platform and build in its address; then halo.log, when there is one, to
/reports/log, beside it in the account's folder on the server: the last
session's first (halo.old.log, kept by the platform as it begins a new one),
as a crash is reported by the session after it, then this one's. The
platforms' HTTPS layers send text alone, so the files' NUL bytes are left
out. Cancelled (the popup's B), the request waited on is let go.

Reports reviewed: once the account is signed in (and again every
REPORT_UPDATES_EVERY), the server's /reports/updates is asked for this
account's reports marked checked or fixed on its management page that were
not told yet; each is said in the chat (a notice: what was reported, and
whether its fix comes in the next version, with the developers' reply), and
/reports/updates/seen told, so they are not said again. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cseries/cseries.h"

#include "../src/community_net.h"
#include "../src/ae_community_rules.h" /* AE hook */
#include "../src/server_json.h"
#include "community.h"
#include "debug_report.h"
#include "social.h"
#include "social_chat.h"

/* (the most of a file sent: the server takes 8 MB of text) */
#define DEBUG_REPORT_BYTES (4L * 1024L * 1024L)
#define DEBUG_REPORT_PATH "d:\\debug.txt"
#define DEBUG_REPORT_LOG_PATH "d:\\halo.log"
#define DEBUG_REPORT_OLD_LOG_PATH "d:\\halo.old.log"
/* (of each session's halo.log: both in the server's 8 MB) */
#define DEBUG_REPORT_LOG_BYTES (3L * 1024L * 1024L)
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

/* a file's last `maximum` bytes, its NUL bytes left out (malloc'd: the
caller frees it), NULL when there is none */
static char *debug_report_read(
	char const *path,
	long maximum,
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
	start = length > maximum ? length - maximum : 0;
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

/* the two sessions' halo.log, each under a line that says whose (malloc'd:
the caller frees it), NULL when there is neither */
static char *debug_report_read_logs(
	long *size)
{
	static char const last_heading[] = "\n========== the last session's halo.log\n";
	static char const this_heading[] = "\n========== this session's halo.log\n";
	long last_size;
	long this_size;
	char *last = debug_report_read(DEBUG_REPORT_OLD_LOG_PATH, DEBUG_REPORT_LOG_BYTES, &last_size);
	char *current = debug_report_read(DEBUG_REPORT_LOG_PATH, DEBUG_REPORT_LOG_BYTES, &this_size);
	char *text = NULL;
	long length = 0;

	*size = 0;
	if (last || current)
		text = (char *)malloc((size_t)(last_size + this_size) + sizeof(last_heading) + sizeof(this_heading));
	if (text && last)
	{
		memcpy(text, last_heading, sizeof(last_heading) - 1);
		memcpy(text + sizeof(last_heading) - 1, last, (size_t)last_size);
		length = (long)sizeof(last_heading) - 1 + last_size;
	}
	if (text && current)
	{
		memcpy(text + length, this_heading, sizeof(this_heading) - 1);
		memcpy(text + length + sizeof(this_heading) - 1, current, (size_t)this_size);
		length += (long)sizeof(this_heading) - 1 + this_size;
	}
	if (last)
		free(last);
	if (current)
		free(current);
	if (text)
	{
		text[length] = 0;
		*size = length;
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
	text = debug_report_read(DEBUG_REPORT_PATH, DEBUG_REPORT_BYTES, &size);
	if (!text)
	{
		long log_size;
		char *log = debug_report_read_logs(&log_size);

		/* (halo.log alone: the server takes the player's words with a
		debug.txt, so one that says there is none goes) */
		if (log)
		{
			static char const none[] = "(no debug.txt: debug.log_files is off)\n";

			free(log);
			text = (char *)malloc(sizeof(none));
			if (text)
				memcpy(text, none, sizeof(none));
			size = (long)sizeof(none) - 1;
		}
	}
	if (!text)
	{
		snprintf(why, (size_t)why_size, "No debug.txt: turn on Write debug.txt in the overlay first.");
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
		snprintf(why, (size_t)why_size, "Too many requests at once: try again.");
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
	/* (then halo.log, beside it, when there is one: the last session's and
	this one's) */
	{
		char *text = debug_report_read_logs(&debug_report.log_size);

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

/* ---------- reports reviewed (the server's /reports/updates) */

/* (asked again this long after, while the game runs; a failed ask sooner) */
#define REPORT_UPDATES_EVERY (30UL * 60UL * 1000UL)
#define REPORT_UPDATES_RETRY (60UL * 1000UL)
#define REPORT_UPDATES_MAXIMUM 10
/* (a report's words said in its notice at most this long) */
#define REPORT_UPDATES_REASON_SHOWN 70

static struct
{
	int ticket;
	int seen_ticket;
	boolean asked;
	unsigned long due_at;
	char answer[8192];
} report_updates;

/* `text` cut to `maximum` characters (UTF-8 kept whole), "..." after when cut */
static void report_updates_clip(
	char const *text,
	char *clipped,
	size_t size,
	size_t maximum)
{
	size_t length = strlen(text);

	if (length <= maximum)
	{
		snprintf(clipped, size, "%s", text);
		return;
	}
	while (maximum > 0 && ((unsigned char)text[maximum] & 0xC0) == 0x80)
		maximum--;
	snprintf(clipped, size, "%.*s...", (int)maximum, text);
}

/* the answer's reports said in the chat; their times kept in `seen` */
static void report_updates_tell(
	char const *answer)
{
	struct server_json_document document;
	struct server_json seen;
	int list;
	int index;
	int told = 0;

	if (!server_json_parse(&document, answer, (int)strlen(answer), 16))
		return;
	list = server_json_member(&document, 0, "data");
	list = list >= 0 ? server_json_member(&document, list, "updates") : -1;
	server_json_begin(&seen);
	server_json_object_begin(&seen, NULL);
	server_json_array_begin(&seen, "at");
	for (index = 0; list >= 0 && index < REPORT_UPDATES_MAXIMUM; index++)
	{
		int item = server_json_element(&document, list, index);
		char at[40];
		char status[16];
		char reason[320];
		char reply[220];
		char fixed_in[32];
		char clipped[REPORT_UPDATES_REASON_SHOWN + 8];
		char line[256];
		int token;

		if (item < 0)
			break;
		at[0] = status[0] = reason[0] = reply[0] = fixed_in[0] = 0;
		if ((token = server_json_member(&document, item, "at")) >= 0)
			server_json_get_string(&document, token, at, sizeof(at));
		if ((token = server_json_member(&document, item, "status")) >= 0)
			server_json_get_string(&document, token, status, sizeof(status));
		if ((token = server_json_member(&document, item, "reason")) >= 0)
			server_json_get_string(&document, token, reason, sizeof(reason));
		if ((token = server_json_member(&document, item, "reply")) >= 0 && !server_json_is_null(&document, token))
			server_json_get_string(&document, token, reply, sizeof(reply));
		if ((token = server_json_member(&document, item, "fixedIn")) >= 0 && !server_json_is_null(&document, token))
			server_json_get_string(&document, token, fixed_in, sizeof(fixed_in));
		if (!at[0])
			continue;
		report_updates_clip(reason, clipped, sizeof(clipped), REPORT_UPDATES_REASON_SHOWN);
		if (!strcmp(status, "fixed"))
		{
			if (fixed_in[0])
				snprintf(line, sizeof(line), "Your report \"%s\" was fixed in build %s.", clipped, fixed_in);
			else
				snprintf(line, sizeof(line), "Your report \"%s\" was fixed: the fix comes in the next version.", clipped);
		}
		else
		{
			snprintf(line, sizeof(line), "Your report \"%s\" was checked by the developers.", clipped);
		}
		social_chat_notice_text(line);
		if (reply[0])
		{
			snprintf(line, sizeof(line), "Developers: %s", reply);
			social_chat_notice_text(line);
		}
		platform_log("debug report: told of the report of %s (%s)", at, status);
		server_json_string(&seen, NULL, at);
		told++;
	}
	server_json_document_free(&document);
	server_json_array_end(&seen);
	server_json_object_end(&seen);
	if (told)
	{
		if (report_updates.seen_ticket)
			community_net_forget(report_updates.seen_ticket);
		report_updates.seen_ticket = community_net_send("/reports/updates/seen", server_json_text(&seen), NULL);
	}
	server_json_free(&seen);
}

void debug_report_updates_tick(
	boolean signed_in)
{
	unsigned long now = system_milliseconds();
	int status = 0;

	/* (the server told they were said: nothing to do with its answer) */
	if (report_updates.seen_ticket)
	{
		char ignored[256];

		if (community_net_poll(report_updates.seen_ticket, &status, ignored, sizeof(ignored)) != _community_net_waiting)
			report_updates.seen_ticket = 0;
	}
	if (report_updates.ticket)
	{
		int result = community_net_poll(report_updates.ticket, &status, report_updates.answer,
			sizeof(report_updates.answer));

		if (result == _community_net_waiting)
			return;
		report_updates.ticket = 0;
		if (result == _community_net_answered && status == 200)
			report_updates_tell(report_updates.answer);
		/* (refused, a server without it say: asked again in a while, not
		each minute) */
		report_updates.due_at = now + (result == _community_net_answered ? REPORT_UPDATES_EVERY : REPORT_UPDATES_RETRY);
		return;
	}
	if (!signed_in || !community_net_enabled())
		return;
	if (report_updates.asked && (long)(now - report_updates.due_at) < 0)
		return;
	report_updates.ticket = community_net_send("/reports/updates", NULL, NULL);
	report_updates.asked = TRUE;
	report_updates.due_at = now + REPORT_UPDATES_RETRY;
}
