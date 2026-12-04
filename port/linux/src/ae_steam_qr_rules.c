/*
AE_STEAM_QR_RULES.C

ae_steam_qr_rules.h. No Steam, no clock of its own, no network: the transport has all of those.
*/

#include "ae_steam_qr_rules.h"

#include <string.h>

char const *ae_steam_qr_reason_text(int reason)
{
	switch (reason)
	{
	case AE_STEAM_QR_REASON_CANCELLED: return "Signing in was cancelled.";
	case AE_STEAM_QR_REASON_TIMEOUT: return "The code was not scanned in time: choose QR sign-in to try again.";
	case AE_STEAM_QR_REASON_EXPIRED: return "The code ran out too many times: choose QR sign-in to try again.";
	case AE_STEAM_QR_REASON_BAD_URL: return "Steam gave a code that cannot be shown: choose QR sign-in to try again.";
	case AE_STEAM_QR_REASON_NOT_BEGUN: return "Steam did not begin the sign-in: try again in a moment.";
	case AE_STEAM_QR_REASON_BUSY: return "Steam is busy: try again in a few minutes.";
	case AE_STEAM_QR_REASON_POLL_FAILED: return "Steam stopped answering the sign-in: choose QR sign-in to try again.";
	case AE_STEAM_QR_REASON_LOST: return "The connection to Steam was lost: choose QR sign-in to try again.";
	default: return "";
	}
}

int ae_steam_qr_url_ok(char const *url)
{
	static char const prefix[] = "https://s.team/";
	size_t length, index;

	if (!url)
		return 0;
	length = strlen(url);
	if (length > AE_STEAM_QR_URL_MAX || length <= sizeof(prefix) - 1 || strncmp(url, prefix, sizeof(prefix) - 1))
		return 0;
	for (index = sizeof(prefix) - 1; index < length; index++)
	{
		unsigned char c = (unsigned char)url[index];

		/* (graphic ASCII only; "?", "#", "@" and ":" would make it another address than the path's) */
		if (c <= 32 || c >= 127 || c == '?' || c == '#' || c == '@' || c == ':' || c == '\\')
			return 0;
	}
	return 1;
}

static unsigned long clamp_interval(unsigned long milliseconds)
{
	if (milliseconds < AE_STEAM_QR_INTERVAL_MIN_MS)
		return AE_STEAM_QR_INTERVAL_MIN_MS;
	return milliseconds > AE_STEAM_QR_INTERVAL_MAX_MS ? AE_STEAM_QR_INTERVAL_MAX_MS : milliseconds;
}

static int finish(struct ae_steam_qr_transport const *transport, struct ae_steam_qr_result *result, int state, int reason)
{
	result->state = state;
	result->reason = reason;
	transport->show(transport->context, state, "", ae_steam_qr_reason_text(reason));
	return state;
}

/* waits for milliseconds in slices: 0 done, else the reason it ended (the stop, or the whole sign-in's time) */
static int wait_for(struct ae_steam_qr_transport const *transport, unsigned long started, unsigned long milliseconds)
{
	unsigned long waited = 0;

	while (waited < milliseconds)
	{
		unsigned long slice = milliseconds - waited < AE_STEAM_QR_SLICE_MS ? milliseconds - waited : AE_STEAM_QR_SLICE_MS;

		if (transport->stopped(transport->context))
			return AE_STEAM_QR_REASON_CANCELLED;
		if (transport->now(transport->context) - started >= AE_STEAM_QR_TOTAL_MS)
			return AE_STEAM_QR_REASON_TIMEOUT;
		transport->pause(transport->context, slice);
		waited += slice;
	}
	return AE_STEAM_QR_REASON_NONE;
}

int ae_steam_qr_run(struct ae_steam_qr_transport const *transport, struct ae_steam_qr_result *result)
{
	struct ae_steam_qr_challenge challenge;
	struct ae_steam_qr_poll poll;
	unsigned long started = transport->now(transport->context);
	unsigned long interval = AE_STEAM_QR_INTERVAL_MAX_MS;
	unsigned long retry = 0;
	int errors = 0, begin = 1, reason;

	memset(result, 0, sizeof(*result));
	transport->show(transport->context, AE_STEAM_QR_IDLE, "", "");
	for (;;)
	{
		if (transport->stopped(transport->context))
			return finish(transport, result, AE_STEAM_QR_FAILED, AE_STEAM_QR_REASON_CANCELLED);
		if (transport->now(transport->context) - started >= AE_STEAM_QR_TOTAL_MS)
			return finish(transport, result, AE_STEAM_QR_FAILED, AE_STEAM_QR_REASON_TIMEOUT);
		if (begin)
		{
			memset(&challenge, 0, sizeof(challenge));
			result->begins++;
			if (!transport->begin(transport->context, &challenge))
				return finish(transport, result, AE_STEAM_QR_FAILED,
					challenge.busy ? AE_STEAM_QR_REASON_BUSY : AE_STEAM_QR_REASON_NOT_BEGUN);
			/* (the address is checked before it is shown, and never shown when it fails) */
			challenge.url[AE_STEAM_QR_URL_SIZE - 1] = 0;
			if (!ae_steam_qr_url_ok(challenge.url))
				return finish(transport, result, AE_STEAM_QR_FAILED, AE_STEAM_QR_REASON_BAD_URL);
			interval = clamp_interval(challenge.interval_ms);
			retry = 0;
			errors = 0;
			begin = 0;
			transport->show(transport->context, AE_STEAM_QR_WAITING, challenge.url, "");
		}
		reason = wait_for(transport, started, retry ? retry : interval);
		if (reason)
			return finish(transport, result, AE_STEAM_QR_FAILED, reason);
		memset(&poll, 0, sizeof(poll));
		result->polls++;
		transport->poll(transport->context, &poll);
		poll.url[AE_STEAM_QR_URL_SIZE - 1] = 0;
		switch (poll.kind)
		{
		case AE_STEAM_QR_POLL_APPROVED:
			result->state = AE_STEAM_QR_APPROVED;
			result->reason = AE_STEAM_QR_REASON_NONE;
			transport->show(transport->context, AE_STEAM_QR_APPROVED, "", "");
			return AE_STEAM_QR_APPROVED;
		case AE_STEAM_QR_POLL_WAITING:
			errors = 0;
			retry = 0;
			if (poll.url[0])
			{
				if (!ae_steam_qr_url_ok(poll.url))
					return finish(transport, result, AE_STEAM_QR_FAILED, AE_STEAM_QR_REASON_BAD_URL);
				transport->show(transport->context, AE_STEAM_QR_WAITING, poll.url, "");
			}
			break;
		case AE_STEAM_QR_POLL_EXPIRED:
			if (result->renewals >= AE_STEAM_QR_RENEWALS_MAX)
				return finish(transport, result, AE_STEAM_QR_FAILED, AE_STEAM_QR_REASON_EXPIRED);
			result->renewals++;
			begin = 1;
			/* (the old code is not shown while the new one is asked for) */
			transport->show(transport->context, AE_STEAM_QR_WAITING, "", "");
			break;
		case AE_STEAM_QR_POLL_RETRY:
			if (++errors > AE_STEAM_QR_ERRORS_MAX)
				return finish(transport, result, AE_STEAM_QR_FAILED, AE_STEAM_QR_REASON_POLL_FAILED);
			retry = retry ? retry * 2 : interval * 2;
			if (retry > AE_STEAM_QR_RETRY_MAX_MS)
				retry = AE_STEAM_QR_RETRY_MAX_MS;
			break;
		default:
			return finish(transport, result, AE_STEAM_QR_FAILED, AE_STEAM_QR_REASON_LOST);
		}
	}
}
