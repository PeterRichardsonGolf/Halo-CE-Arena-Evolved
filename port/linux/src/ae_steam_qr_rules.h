/*
AE_STEAM_QR_RULES.H

The Steam client's QR code sign-in as a state machine with no Steam in it (ae_steam_qr_rules.c): a challenge begun, its
address checked before it is shown, Steam polled until the phone's approval, a new challenge when Steam says the old one
ran out, and every limit that ends it. The client (port/android/host/ae_steam_downloads_api.inc) gives it Steam's calls
through a transport; the units give it a made-up one.
*/

#ifndef AE_STEAM_QR_RULES_H
#define AE_STEAM_QR_RULES_H

#include <stddef.h>

enum
{
	/* the longest challenge address shown as a code (Steam's own are about 40 characters; a code of 128 fits the largest QR
	code made, ae_steam_qr_matrix.h), and the room for one with its NUL: a longer one is refused, never cut */
	AE_STEAM_QR_URL_MAX = 128,
	AE_STEAM_QR_URL_SIZE = 256,
	AE_STEAM_QR_REASON_SIZE = 128,
	AE_STEAM_QR_ERROR_SIZE = 160
};

/* the states the menus read (ae_steam_client_qr_state) */
enum
{
	AE_STEAM_QR_IDLE,
	AE_STEAM_QR_WAITING,
	AE_STEAM_QR_APPROVED,
	AE_STEAM_QR_FAILED
};

/* the limits, in milliseconds and counts */
enum
{
	/* the whole sign-in, from the first challenge: then it ends, whatever the polls say */
	AE_STEAM_QR_TOTAL_MS = 300000,
	/* challenges begun anew after Steam said one ran out (the first is not counted) */
	AE_STEAM_QR_RENEWALS_MAX = 3,
	/* polls that failed in a row before it ends; each waits twice as long as the one before, up to AE_STEAM_QR_RETRY_MAX_MS */
	AE_STEAM_QR_ERRORS_MAX = 5,
	AE_STEAM_QR_INTERVAL_MIN_MS = 1000,
	AE_STEAM_QR_INTERVAL_MAX_MS = 10000,
	AE_STEAM_QR_RETRY_MAX_MS = 30000,
	/* the length of a pause the stop is looked at between */
	AE_STEAM_QR_SLICE_MS = 100
};

/* why it ended without an approval */
enum
{
	AE_STEAM_QR_REASON_NONE,
	AE_STEAM_QR_REASON_CANCELLED,
	AE_STEAM_QR_REASON_TIMEOUT,
	AE_STEAM_QR_REASON_EXPIRED,
	AE_STEAM_QR_REASON_BAD_URL,
	AE_STEAM_QR_REASON_NOT_BEGUN,
	AE_STEAM_QR_REASON_BUSY,
	AE_STEAM_QR_REASON_POLL_FAILED,
	AE_STEAM_QR_REASON_LOST
};

/* the player's words for a reason */
char const *ae_steam_qr_reason_text(int reason);

/* whether a challenge address may be shown as a code and scanned: https://s.team/ and a path of printable characters, at
most AE_STEAM_QR_URL_MAX of them in all, no space, no control character, no user name, port, query or fragment */
int ae_steam_qr_url_ok(char const *url);

struct ae_steam_qr_challenge
{
	char url[AE_STEAM_QR_URL_SIZE];
	/* Steam's seconds between polls, in milliseconds (clamped to the limits above) */
	unsigned long interval_ms;
	/* when it was not begun: Steam's words, and whether it is that Steam is limiting sign-ins */
	char error[AE_STEAM_QR_ERROR_SIZE];
	int busy;
};

enum
{
	AE_STEAM_QR_POLL_WAITING,
	AE_STEAM_QR_POLL_APPROVED,
	/* Steam no longer knows the challenge: a new one is begun */
	AE_STEAM_QR_POLL_EXPIRED,
	/* the poll failed and may be asked again (Steam busy, a slow answer) */
	AE_STEAM_QR_POLL_RETRY,
	/* the poll failed for good (the connection is gone) */
	AE_STEAM_QR_POLL_FATAL
};

struct ae_steam_qr_poll
{
	int kind;
	/* a new address for the code when Steam sent one (else empty) */
	char url[AE_STEAM_QR_URL_SIZE];
};

struct ae_steam_qr_transport
{
	void *context;
	/* a challenge begun (any earlier one is no longer polled): 1, or 0 with the error and busy set */
	int (*begin)(void *context, struct ae_steam_qr_challenge *out);
	void (*poll)(void *context, struct ae_steam_qr_poll *out);
	unsigned long (*now)(void *context);
	/* nonzero when the player cancelled or the page closed */
	int (*stopped)(void *context);
	void (*pause)(void *context, unsigned long milliseconds);
	/* what the menus are told: the state, the address to show as a code (empty when none is live), the reason text */
	void (*show)(void *context, int state, char const *url, char const *reason);
};

struct ae_steam_qr_result
{
	int state;
	int reason;
	int begins, polls, renewals;
};

/* runs a sign-in to its end: AE_STEAM_QR_APPROVED or AE_STEAM_QR_FAILED (with the reason) */
int ae_steam_qr_run(struct ae_steam_qr_transport const *transport, struct ae_steam_qr_result *result);

#endif
