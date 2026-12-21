/* The community services' opt-in (ae_community_rules.c): the setting's states, who is asked (a new install, an
upgrade from 0.3.4, never a headless run or the Xbox's menus), what each answer writes, and the input guard */
#include <stdio.h>
#include <string.h>
#include "ae_community_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static struct ae_community_context context(int state)
{
	struct ae_community_context c;

	c.state = state;
	c.pc_menus = 1;
	c.renderer = 1;
	c.headless = 0;
	return c;
}

static void states(void)
{
	CHECK(ae_community_state_of("yes") == AE_COMMUNITY_YES);
	CHECK(ae_community_state_of("YES") == AE_COMMUNITY_YES);
	CHECK(ae_community_state_of("no") == AE_COMMUNITY_NO);
	CHECK(ae_community_state_of("No") == AE_COMMUNITY_NO);
	CHECK(ae_community_state_of("ask") == AE_COMMUNITY_ASK);
	/* (a 0.3.4 config.toml has no line: the default, or nothing read at all) */
	CHECK(ae_community_state_of("") == AE_COMMUNITY_ASK);
	CHECK(ae_community_state_of(NULL) == AE_COMMUNITY_ASK);
	/* (a typo is not a yes) */
	CHECK(ae_community_state_of("yess") == AE_COMMUNITY_ASK);
	CHECK(ae_community_state_of("y") == AE_COMMUNITY_ASK);
	CHECK(ae_community_state_of("true") == AE_COMMUNITY_ASK);
	CHECK(ae_community_state_of("nope") == AE_COMMUNITY_ASK);

	/* only a yes uses them */
	CHECK(ae_community_on(AE_COMMUNITY_YES));
	CHECK(!ae_community_on(AE_COMMUNITY_ASK));
	CHECK(!ae_community_on(AE_COMMUNITY_NO));
}

static void who_is_asked(void)
{
	struct ae_community_context c;

	/* a first boot, and a 0.3.4 upgrade (no line in config.toml: "ask"), on the PC menus */
	c = context(ae_community_state_of(NULL));
	CHECK(ae_community_should_ask(&c));
	c = context(ae_community_state_of("ask"));
	CHECK(ae_community_should_ask(&c));
	/* answered: never again, either way */
	c = context(ae_community_state_of("yes"));
	CHECK(!ae_community_should_ask(&c));
	c = context(ae_community_state_of("no"));
	CHECK(!ae_community_should_ask(&c));
	/* the Xbox's menus: not asked (they stay off) */
	c = context(AE_COMMUNITY_ASK);
	c.pc_menus = 0;
	CHECK(!ae_community_should_ask(&c));
	/* nothing to draw with, or nobody there */
	c = context(AE_COMMUNITY_ASK);
	c.renderer = 0;
	CHECK(!ae_community_should_ask(&c));
	c = context(AE_COMMUNITY_ASK);
	c.headless = 1;
	CHECK(!ae_community_should_ask(&c));
	CHECK(!ae_community_should_ask(NULL));
}

static void answers(void)
{
	struct ae_community_writes w;

	/* USE with the row at rest (OFF): the services and both stats, no listing */
	memset(&w, 0, sizeof(w));
	ae_community_answer(1, 0, &w);
	CHECK(!strcmp(w.services, "yes"));
	CHECK(!w.list_hosted_games);
	CHECK(w.report_joined_games);
	CHECK(w.report_events);
	/* USE with the row turned ON: listing too */
	ae_community_answer(1, 1, &w);
	CHECK(!strcmp(w.services, "yes"));
	CHECK(w.list_hosted_games);
	CHECK(w.report_joined_games);
	CHECK(w.report_events);
	/* NOT NOW: everything off */
	ae_community_answer(0, 0, &w);
	CHECK(!strcmp(w.services, "no"));
	CHECK(!w.list_hosted_games);
	CHECK(!w.report_joined_games);
	CHECK(!w.report_events);
	/* NOT NOW with the row turned ON: still off (listing needs the list's server) */
	ae_community_answer(0, 1, &w);
	CHECK(!strcmp(w.services, "no"));
	CHECK(!w.list_hosted_games);
	CHECK(!w.report_joined_games);
	CHECK(!w.report_events);
	/* the answer is then never asked again */
	{
		struct ae_community_context c = context(ae_community_state_of(w.services));

		CHECK(!ae_community_should_ask(&c));
		ae_community_answer(1, 0, &w);
		c = context(ae_community_state_of(w.services));
		CHECK(!ae_community_should_ask(&c));
		CHECK(ae_community_on(c.state));
	}
}

/* an answer given to the old page (version 0, no marker) is asked once more; the new page's answer stands */
static void reask(void)
{
	struct ae_community_writes w;
	struct ae_community_context c;
	int state;

	/* old page: a yes and a no with no marker are "ask" again */
	CHECK(ae_community_state_versioned("yes", 0, AE_COMMUNITY_PAGE_VERSION) == AE_COMMUNITY_ASK);
	CHECK(ae_community_state_versioned("no", 0, AE_COMMUNITY_PAGE_VERSION) == AE_COMMUNITY_ASK);
	CHECK(ae_community_state_versioned("yes", 1, AE_COMMUNITY_PAGE_VERSION) == AE_COMMUNITY_ASK);
	/* an old yes is off until answered (nothing goes to either operator) */
	CHECK(!ae_community_on(ae_community_state_versioned("yes", 0, AE_COMMUNITY_PAGE_VERSION)));
	c = context(ae_community_state_versioned("yes", 0, AE_COMMUNITY_PAGE_VERSION));
	CHECK(ae_community_should_ask(&c));
	/* the answer written now carries the page's version, so it is not asked again, yes or no */
	ae_community_answer(1, 0, &w);
	CHECK(w.page_version == AE_COMMUNITY_PAGE_VERSION);
	state = ae_community_state_versioned(w.services, w.page_version, AE_COMMUNITY_PAGE_VERSION);
	CHECK(state == AE_COMMUNITY_YES);
	c = context(state);
	CHECK(!ae_community_should_ask(&c));
	ae_community_answer(0, 0, &w);
	CHECK(w.page_version == AE_COMMUNITY_PAGE_VERSION);
	state = ae_community_state_versioned(w.services, w.page_version, AE_COMMUNITY_PAGE_VERSION);
	CHECK(state == AE_COMMUNITY_NO);
	c = context(state);
	CHECK(!ae_community_should_ask(&c));
	/* a fresh install (ask) is asked, the marker or not; a newer marker than the page is kept */
	CHECK(ae_community_state_versioned("ask", 0, AE_COMMUNITY_PAGE_VERSION) == AE_COMMUNITY_ASK);
	CHECK(ae_community_state_versioned("yes", AE_COMMUNITY_PAGE_VERSION + 1, AE_COMMUNITY_PAGE_VERSION) == AE_COMMUNITY_YES);
	/* ACCEPT turns Content Evolved's online day on; DECLINE leaves it (the consent gates it) */
	ae_community_answer(1, 0, &w);
	CHECK(w.write_community_enabled);
	ae_community_answer(0, 1, &w);
	CHECK(!w.write_community_enabled);
}

static void guard(void)
{
	CHECK(!ae_community_input_open(1000, 1000));
	CHECK(!ae_community_input_open(1000, 1499));
	CHECK(ae_community_input_open(1000, 1500));
	CHECK(ae_community_input_open(1000, 60000));
	/* (the millisecond clock wrapping under it) */
	CHECK(!ae_community_input_open((unsigned long)-200, 100));
	CHECK(ae_community_input_open((unsigned long)-200, 300));
}

static void first_profile(void)
{
	/* none, or one with the default name: asked */
	CHECK(ae_first_profile_asks(0, 0, 0, 0));
	CHECK(ae_first_profile_asks(0, 0, 0, 1));
	CHECK(ae_first_profile_asks(0, 0, 1, 1));
	/* one with a name of its own, or more than one: not */
	CHECK(!ae_first_profile_asks(0, 0, 1, 0));
	CHECK(!ae_first_profile_asks(0, 0, 2, 0));
	CHECK(!ae_first_profile_asks(0, 0, 2, 1));
	/* answered, or headless: never */
	CHECK(!ae_first_profile_asks(1, 0, 0, 0));
	CHECK(!ae_first_profile_asks(0, 1, 0, 0));
	CHECK(!ae_first_profile_asks(1, 1, 1, 1));

	CHECK(ae_profile_name_is_default("Player"));
	CHECK(ae_profile_name_is_default(" player "));
	CHECK(ae_profile_name_is_default("PLAYER"));
	CHECK(!ae_profile_name_is_default("Player1"));
	CHECK(!ae_profile_name_is_default("Players"));
	CHECK(!ae_profile_name_is_default(""));
	CHECK(!ae_profile_name_is_default("   "));
	CHECK(!ae_profile_name_is_default("Pl ayer"));
	CHECK(!ae_profile_name_is_default(NULL));
}

/* the text with the folder, name and addresses redacted, as a string (made-up names) */
static int redacted(char const *in, char const *home, char const *user, char const *expect)
{
	char text[512];
	long size;

	snprintf(text, sizeof(text), "%s", in);
	size = ae_community_redact_report(text, (long)strlen(text), home, user);
	return size == (long)strlen(text) && !strcmp(text, expect);
}

static void files_list_bounds(void)
{
	double not_a_number = 0.0;

	not_a_number = not_a_number / not_a_number;
	CHECK(ae_community_files_entry_ok(0.0, 0.0));
	CHECK(ae_community_files_entry_ok(1073741824.0, 1073741824.0));
	CHECK(ae_community_files_entry_ok(1000.0, 4294967296.0));
	CHECK(!ae_community_files_entry_ok(1073741825.0, 1073741825.0));
	CHECK(!ae_community_files_entry_ok(1000.0, 4294967297.0));
	CHECK(!ae_community_files_entry_ok(-1.0, 5.0));
	CHECK(!ae_community_files_entry_ok(not_a_number, 5.0));
	CHECK(!ae_community_files_entry_ok(5.0, not_a_number));
	CHECK(!ae_community_files_entry_ok(1e300, 1e300));
}

static void report_redaction(void)
{
	/* (the home folder, either slash, whole path parts only) */
	CHECK(redacted("open /var/zed/.local/x", "/var/zed", NULL, "open ~/.local/x"));
	CHECK(redacted("open C:\\Users\\Zed\\data", "C:/Users/Zed", NULL, "open ~\\data"));
	CHECK(redacted("/var/zedd/x", "/var/zed", NULL, "/var/zedd/x"));
	CHECK(redacted("/var/zed", "/var/zed", NULL, "~"));
	/* (the account name: a whole word of three letters or more) */
	CHECK(redacted("user zed2 and zed2's and xzed2", NULL, "zed2", "user * and *'s and xzed2"));
	CHECK(redacted("zed ok", NULL, "zed", "* ok"));
	CHECK(redacted("zed ok", NULL, "ze", "zed ok"));
	/* (addresses: a peer's, with its port; loopback, a time and a version kept) */
	CHECK(redacted("peer 203.0.113.9:5150 joined", NULL, NULL, "peer x.x.x.x:5150 joined"));
	CHECK(redacted("a 10.0.0.1, b 192.168.1.20.", NULL, NULL, "a x.x.x.x, b x.x.x.x."));
	CHECK(redacted("lo 127.0.0.1 any 0.0.0.0", NULL, NULL, "lo 127.0.0.1 any 0.0.0.0"));
	CHECK(redacted("at 12:34:56 build 1.2.3 map 1.2.3.4.5", NULL, NULL, "at 12:34:56 build 1.2.3 map 1.2.3.4.5"));
	CHECK(redacted("999.1.1.1 and 1.2.3.400", NULL, NULL, "999.1.1.1 and 1.2.3.400"));
	CHECK(redacted("v6 2001:db8::7 and fe80::1 end", NULL, NULL, "v6 [ip] and [ip] end"));
	CHECK(redacted("full 2001:db8:0:0:0:0:0:1.", NULL, NULL, "full [ip]."));
	CHECK(redacted("loop ::1 std::string a::b", NULL, NULL, "loop ::1 std::string a::b"));
	/* (nothing to find, empty and NULL home) */
	CHECK(redacted("plain text", "", "", "plain text"));
	CHECK(ae_community_redact_report(NULL, 4, "/h", "abc") == 0);
}

int main(void)
{
	report_redaction();
	files_list_bounds();
	states();
	who_is_asked();
	answers();
	reask();
	guard();
	first_profile();
	if (failures)
	{
		printf("%d failures\n", failures);
		return 1;
	}
	printf("ae_community_rules: all passed\n");
	return 0;
}
