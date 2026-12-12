/* ae_steam_qr_rules.c: the QR sign-in's state machine on a made-up transport (no network, no Steam, a clock of its own) */
#include <stdio.h>
#include <string.h>

#include "ae_steam_qr_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

enum { SCRIPT = 64 };

struct fake
{
	unsigned long clock;
	/* the begins: the address and interval each gives, and whether it fails */
	char const *urls[SCRIPT];
	unsigned long intervals[SCRIPT];
	int begin_fail, begin_busy;
	int begins;
	/* the session that is live: a poll of an older one is a bug of the machine */
	int live;
	int polled_dead;
	/* the polls' answers in order (the last one repeats), and the url one gives */
	int answers[SCRIPT];
	char const *poll_urls[SCRIPT];
	int answer_count;
	int polls;
	unsigned long poll_at[SCRIPT];
	/* a poll answer asked for by session: EXPIRED for every poll until the session is renewed */
	int expire_sessions;
	/* the stop comes at this poll (0: never) */
	int stop_at_poll;
	/* what was shown */
	int shown;
	int states[SCRIPT];
	char urls_shown[SCRIPT][AE_STEAM_QR_URL_SIZE];
	char last_reason[AE_STEAM_QR_REASON_SIZE];
	int wrong_url_shown;
};

static int fake_begin(void *context, struct ae_steam_qr_challenge *out)
{
	struct fake *fake = context;
	char const *url = fake->urls[fake->begins < SCRIPT ? fake->begins : 0];

	fake->begins++;
	if (fake->begin_fail)
	{
		snprintf(out->error, sizeof(out->error), "no");
		out->busy = fake->begin_busy;
		return 0;
	}
	fake->live = fake->begins;
	if (url)
		memcpy(out->url, url, strlen(url) + 1);
	else
		memset(out->url, 'a', sizeof(out->url));
	out->interval_ms = fake->intervals[fake->begins - 1];
	return 1;
}

static void fake_poll(void *context, struct ae_steam_qr_poll *out)
{
	struct fake *fake = context;
	int index = fake->polls < fake->answer_count ? fake->polls : fake->answer_count - 1;

	if (fake->polls < SCRIPT)
		fake->poll_at[fake->polls] = fake->clock;
	fake->polls++;
	if (fake->expire_sessions && fake->live <= fake->expire_sessions)
	{
		out->kind = AE_STEAM_QR_POLL_EXPIRED;
		return;
	}
	out->kind = fake->answers[index];
	if (fake->poll_urls[index])
		memcpy(out->url, fake->poll_urls[index], strlen(fake->poll_urls[index]) + 1);
}

static unsigned long fake_now(void *context) { return ((struct fake *)context)->clock; }
static int fake_stopped(void *context)
{
	struct fake *fake = context;

	return fake->stop_at_poll && fake->polls >= fake->stop_at_poll;
}
static void fake_pause(void *context, unsigned long milliseconds) { ((struct fake *)context)->clock += milliseconds; }
static void fake_show(void *context, int state, char const *url, char const *reason)
{
	struct fake *fake = context;

	if (fake->shown < SCRIPT)
	{
		fake->states[fake->shown] = state;
		snprintf(fake->urls_shown[fake->shown], sizeof(fake->urls_shown[0]), "%s", url);
	}
	fake->shown++;
	if (url[0] && !ae_steam_qr_url_ok(url))
		fake->wrong_url_shown = 1;
	snprintf(fake->last_reason, sizeof(fake->last_reason), "%s", reason);
}

static int run(struct fake *fake, struct ae_steam_qr_result *result)
{
	struct ae_steam_qr_transport transport;

	memset(&transport, 0, sizeof(transport));
	transport.context = fake;
	transport.begin = fake_begin;
	transport.poll = fake_poll;
	transport.now = fake_now;
	transport.stopped = fake_stopped;
	transport.pause = fake_pause;
	transport.show = fake_show;
	return ae_steam_qr_run(&transport, result);
}

static void init(struct fake *fake)
{
	int i;

	memset(fake, 0, sizeof(*fake));
	for (i = 0; i < SCRIPT; i++)
	{
		fake->urls[i] = "https://s.team/q/1/1234567890";
		fake->intervals[i] = 5000;
	}
	fake->answers[0] = AE_STEAM_QR_POLL_WAITING;
	fake->answer_count = 1;
}

int main(void)
{
	struct fake fake;
	struct ae_steam_qr_result result;
	char longest[AE_STEAM_QR_URL_SIZE + 8];
	int i;

	/* the address check */
	CHECK(ae_steam_qr_url_ok("https://s.team/q/1/12345678901234567890"));
	CHECK(!ae_steam_qr_url_ok(NULL));
	CHECK(!ae_steam_qr_url_ok(""));
	CHECK(!ae_steam_qr_url_ok("http://s.team/q/1/1"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/"));
	CHECK(!ae_steam_qr_url_ok("https://s.team"));
	CHECK(!ae_steam_qr_url_ok("https://evil.example/q/1/1"));
	CHECK(!ae_steam_qr_url_ok("https://s.team.evil.example/q/1/1"));
	CHECK(!ae_steam_qr_url_ok("https://s.team@evil.example/q/1/1"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/q/1/1 2"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/q/1/1\n"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/q/1/1\x7f"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/q/1/\xc3\xa9"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/q?x=1"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/q#x"));
	CHECK(!ae_steam_qr_url_ok("https://s.team:8443/q/1"));
	CHECK(!ae_steam_qr_url_ok("https://s.team/q\\x"));
	CHECK(!ae_steam_qr_url_ok("HTTPS://s.team/q/1"));
	memset(longest, 'a', sizeof(longest));
	memcpy(longest, "https://s.team/", 15);
	longest[AE_STEAM_QR_URL_MAX] = 0;
	CHECK(ae_steam_qr_url_ok(longest));
	longest[AE_STEAM_QR_URL_MAX] = 'a';
	longest[AE_STEAM_QR_URL_MAX + 1] = 0;
	CHECK(!ae_steam_qr_url_ok(longest));
	longest[AE_STEAM_QR_URL_SIZE - 1] = 0;
	CHECK(!ae_steam_qr_url_ok(longest));

	/* begun, waiting twice, approved: one challenge, three polls, the address shown, then cleared */
	init(&fake);
	fake.answers[0] = AE_STEAM_QR_POLL_WAITING;
	fake.answers[1] = AE_STEAM_QR_POLL_WAITING;
	fake.answers[2] = AE_STEAM_QR_POLL_APPROVED;
	fake.answer_count = 3;
	CHECK(run(&fake, &result) == AE_STEAM_QR_APPROVED);
	CHECK(result.state == AE_STEAM_QR_APPROVED && result.reason == AE_STEAM_QR_REASON_NONE);
	CHECK(result.begins == 1 && result.polls == 3 && result.renewals == 0);
	CHECK(fake.states[0] == AE_STEAM_QR_IDLE && fake.states[1] == AE_STEAM_QR_WAITING);
	CHECK(!strcmp(fake.urls_shown[1], "https://s.team/q/1/1234567890"));
	CHECK(fake.states[fake.shown - 1] == AE_STEAM_QR_APPROVED && !fake.urls_shown[fake.shown - 1][0]);
	CHECK(!fake.wrong_url_shown);
	CHECK(fake.poll_at[0] == 5000 && fake.poll_at[1] == 10000 && fake.poll_at[2] == 15000);

	/* Steam's interval is clamped: 0 waits one second, a huge one ten */
	init(&fake);
	fake.intervals[0] = 0;
	fake.answers[0] = AE_STEAM_QR_POLL_APPROVED;
	CHECK(run(&fake, &result) == AE_STEAM_QR_APPROVED && fake.poll_at[0] == AE_STEAM_QR_INTERVAL_MIN_MS);
	init(&fake);
	fake.intervals[0] = 999999ul;
	fake.answers[0] = AE_STEAM_QR_POLL_APPROVED;
	CHECK(run(&fake, &result) == AE_STEAM_QR_APPROVED && fake.poll_at[0] == AE_STEAM_QR_INTERVAL_MAX_MS);

	/* the poll gives a new address for the code: shown (and checked first) */
	init(&fake);
	fake.answers[0] = AE_STEAM_QR_POLL_WAITING;
	fake.poll_urls[0] = "https://s.team/q/1/999";
	fake.answers[1] = AE_STEAM_QR_POLL_APPROVED;
	fake.answer_count = 2;
	CHECK(run(&fake, &result) == AE_STEAM_QR_APPROVED);
	CHECK(!strcmp(fake.urls_shown[2], "https://s.team/q/1/999"));
	init(&fake);
	fake.poll_urls[0] = "https://evil.example/q/1/999";
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_BAD_URL);
	CHECK(!fake.wrong_url_shown && !strcmp(fake.last_reason, ae_steam_qr_reason_text(AE_STEAM_QR_REASON_BAD_URL)));

	/* a challenge that ran out is replaced by exactly one new one, and the old one is never polled again */
	init(&fake);
	fake.expire_sessions = 1;
	fake.answers[0] = AE_STEAM_QR_POLL_APPROVED;
	CHECK(run(&fake, &result) == AE_STEAM_QR_APPROVED);
	CHECK(result.begins == 2 && result.renewals == 1 && result.polls == 2 && fake.begins == 2 && fake.live == 2);
	/* (while the new one was asked for, no code was on show) */
	CHECK(fake.states[2] == AE_STEAM_QR_WAITING && !fake.urls_shown[2][0] && !strcmp(fake.urls_shown[3], "https://s.team/q/1/1234567890"));

	/* ... up to AE_STEAM_QR_RENEWALS_MAX times, then it ends */
	init(&fake);
	fake.expire_sessions = 100;
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_EXPIRED);
	CHECK(result.begins == 1 + AE_STEAM_QR_RENEWALS_MAX && result.renewals == AE_STEAM_QR_RENEWALS_MAX);
	CHECK(fake.polls == 1 + AE_STEAM_QR_RENEWALS_MAX);
	CHECK(fake.states[fake.shown - 1] == AE_STEAM_QR_FAILED && !fake.urls_shown[fake.shown - 1][0]);

	/* cancelled: no poll after the stop, no new code */
	init(&fake);
	fake.stop_at_poll = 2;
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_CANCELLED);
	CHECK(fake.polls == 2 && fake.begins == 1);
	/* nobody scans the code: it ends at the total time, with no more polls than the interval allows */
	init(&fake);
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_TIMEOUT);
	CHECK(fake.clock >= AE_STEAM_QR_TOTAL_MS && fake.clock < AE_STEAM_QR_TOTAL_MS + AE_STEAM_QR_INTERVAL_MAX_MS);
	CHECK(result.polls <= AE_STEAM_QR_TOTAL_MS / 5000 && result.polls >= AE_STEAM_QR_TOTAL_MS / 5000 - 1);
	CHECK(result.begins == 1);

	/* an address that is not Steam's is never shown, and nothing is polled */
	init(&fake);
	fake.urls[0] = "http://s.team/q/1/1";
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_BAD_URL);
	CHECK(fake.polls == 0 && !fake.wrong_url_shown);
	for (i = 0; i < fake.shown; i++)
		CHECK(!fake.urls_shown[i][0]);
	init(&fake);
	fake.urls[0] = "https://evil.example/q/1/1";
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_BAD_URL && fake.polls == 0);
	/* a full buffer with no end (the field filled to the last byte): cut, then refused */
	init(&fake);
	fake.urls[0] = NULL;
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_BAD_URL && fake.polls == 0);
	/* the longest address that fits is taken */
	init(&fake);
	{
		static char longest_url[AE_STEAM_QR_URL_SIZE];

		memset(longest_url, 'b', sizeof(longest_url));
		memcpy(longest_url, "https://s.team/", 15);
		longest_url[AE_STEAM_QR_URL_MAX] = 0;
		fake.urls[0] = longest_url;
		fake.answers[0] = AE_STEAM_QR_POLL_APPROVED;
		CHECK(run(&fake, &result) == AE_STEAM_QR_APPROVED);
	}

	/* not begun: Steam's refusal, and a busy Steam */
	init(&fake);
	fake.begin_fail = 1;
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_NOT_BEGUN && fake.polls == 0);
	init(&fake);
	fake.begin_fail = 1;
	fake.begin_busy = 1;
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_BUSY);

	/* polls that fail: asked again after twice the wait each time, up to the cap, then it ends */
	init(&fake);
	fake.answers[0] = AE_STEAM_QR_POLL_RETRY;
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_POLL_FAILED);
	CHECK(result.polls == AE_STEAM_QR_ERRORS_MAX + 1);
	CHECK(fake.poll_at[1] - fake.poll_at[0] == 10000 && fake.poll_at[2] - fake.poll_at[1] == 20000);
	CHECK(fake.poll_at[3] - fake.poll_at[2] == AE_STEAM_QR_RETRY_MAX_MS && fake.poll_at[4] - fake.poll_at[3] == AE_STEAM_QR_RETRY_MAX_MS);
	/* an answer in between forgets the errors */
	init(&fake);
	for (i = 0; i < 3 * AE_STEAM_QR_ERRORS_MAX; i++)
		fake.answers[i] = i % 3 == 2 ? AE_STEAM_QR_POLL_WAITING : AE_STEAM_QR_POLL_RETRY;
	fake.answer_count = 3 * AE_STEAM_QR_ERRORS_MAX;
	fake.answers[fake.answer_count - 1] = AE_STEAM_QR_POLL_APPROVED;
	CHECK(run(&fake, &result) == AE_STEAM_QR_APPROVED);

	/* the connection gone */
	init(&fake);
	fake.answers[0] = AE_STEAM_QR_POLL_FATAL;
	CHECK(run(&fake, &result) == AE_STEAM_QR_FAILED && result.reason == AE_STEAM_QR_REASON_LOST && result.polls == 1);

	/* every reason has words, none has an address in it */
	for (i = AE_STEAM_QR_REASON_CANCELLED; i <= AE_STEAM_QR_REASON_LOST; i++)
		CHECK(ae_steam_qr_reason_text(i)[0] && !strstr(ae_steam_qr_reason_text(i), "http"));
	CHECK(!ae_steam_qr_reason_text(AE_STEAM_QR_REASON_NONE)[0]);

	if (failures)
		return 1;
	printf("ok\n");
	return 0;
}
