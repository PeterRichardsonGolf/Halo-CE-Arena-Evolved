#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ae_news.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

/* ---- stand-ins for the game's side */
static int ce_count, ce_progress, net_enabled, consent_on, motd_saved, logs, not_asked_logs;
static char const *changelog_text;
static char last_log[200];

short ce_news_count(void) { return (short)ce_count; }
char const *ce_news_name(short i) { (void)i; return "Hotfix 0.9.1b - Forge updates"; }
char const *ce_news_date(short i) { (void)i; return "2026-12-06"; }
long ce_news_build(short i) { (void)i; return 154; }
char const *ce_news_text(short i) { (void)i; return "his notes"; }
long ce_news_latest_build(void) { return ce_count ? 154 : -1; }
int ce_news_progress(void) { return ce_progress; }
void ce_news_plain(char const *markdown, char *text) { strcpy(text, markdown); }
int community_net_enabled(void) { return net_enabled; }
int ae_community_services_on(void) { return consent_on; }
char const *build_identity_version(void) { return "1.0.0-rc12"; }
long community_build_number(void) { return 154; }
const char *ae_help_expand(const char *text, char *out, size_t size) { (void)out; (void)size; return text; }
long ae_shipped_file_read(char const *name, char *text, long size)
{
	if (strcmp(name, "CHANGELOG.md") || !changelog_text || (long)strlen(changelog_text) >= size)
		return -1;
	strcpy(text, changelog_text);
	return (long)strlen(text);
}
int ae_screen_motd_saved(char *title, int ts, char *text, int xs, char *day, int ds)
{
	(void)ts; (void)xs; (void)ds;
	if (!motd_saved)
		return 0;
	strcpy(title, "Servers update tonight");
	strcpy(text, "Back at nine.");
	strcpy(day, "2026-12-10");
	return 1;
}
void platform_log(char const *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(last_log, sizeof(last_log), format, arguments);
	va_end(arguments);
	logs++;
	if (strstr(last_log, "not asked"))
		not_asked_logs++;
}

static char const log_two[] =
	"# Changelog\n\n## Unreleased\n\n- next\n\n"
	"## 1.0.0-rc12 - 2026-12-12\n\n### Added\n- NEWS\n\n"
	"## 1.0.0-rc11.2 - 2026-12-07\n\n### Fixed\n- a map\n";

static void setup(int count, int progress, int net, int consent, char const *log, int motd)
{
	ce_count = count; ce_progress = progress; net_enabled = net; consent_on = consent;
	changelog_text = log; motd_saved = motd; logs = not_asked_logs = 0;
	ae_news_reset();
}

int main(void)
{
	{
		char text[] = "### Fixed\n\n- one two\n  three four\n  five\n- six\n  * seven\n\n### Changed\n";
		ae_news_unwrap(text);
		CHECK(!strcmp(text, "### FIXED\n\n- one two three four five\n- six\n  * seven\n\n### CHANGED\n"));
	}
	{
		char text[] = "plain\nline\n";
		ae_news_unwrap(text);
		CHECK(!strcmp(text, "plain\nline\n"));
	}
	/* open_on_ce_when_notes_came: Q1 */
	setup(30, 0, 1, 1, log_two, 0);
	ae_news_open_on();
	CHECK(ae_news_section() == AE_NEWS_CE);
	CHECK(ae_news_hint_shown());
	/* open_on_ae_without_notes: the consent off, the notes not there */
	setup(0, 0, 0, 0, log_two, 0);
	ae_news_open_on();
	CHECK(ae_news_section() == AE_NEWS_AE);
	CHECK(ae_news_hint_shown());
	/* open_on_ae_while_asking or no answer */
	setup(0, 1, 1, 1, log_two, 0);
	ae_news_open_on();
	CHECK(ae_news_section() == AE_NEWS_AE);
	/* no changelog (a dev tree): CE only, hint only once his notes came */
	setup(0, 1, 1, 1, NULL, 0);
	ae_news_open_on();
	CHECK(ae_news_section() == AE_NEWS_CE);
	CHECK(!ae_news_has_arena_section());
	CHECK(!ae_news_hint_shown());
	setup(5, 0, 1, 1, NULL, 0);
	CHECK(ae_news_hint_shown());

	/* dispatch: the CE section passes his releases through */
	setup(30, 0, 1, 1, log_two, 0);
	ae_news_section_set(AE_NEWS_CE);
	CHECK(community_news_count() == 30);
	CHECK(!strcmp(community_news_name(0), "Hotfix 0.9.1b - Forge updates"));
	CHECK(community_news_build(0) == 154 && community_news_latest_build() == 154);
	CHECK(!strcmp(community_news_text(0), "his notes"));
	/* dispatch: the AE section is the changelog's releases, newest first */
	ae_news_section_flip();
	CHECK(ae_news_section() == AE_NEWS_AE);
	CHECK(community_news_count() == 2);
	CHECK(!strcmp(community_news_name(0), "Arena Evolved 1.0.0-rc12"));
	CHECK(!strcmp(community_news_name(1), "Arena Evolved 1.0.0-rc11.2"));
	CHECK(!strcmp(community_news_date(1), "2026-12-07"));
	CHECK(community_news_build(0) == -1 && community_news_latest_build() == -1);
	CHECK(strstr(community_news_text(0), "- NEWS") != NULL);
	CHECK(strstr(community_news_text(1), "- a map") != NULL && !strstr(community_news_text(1), "NEWS"));
	/* the flip back */
	ae_news_section_flip();
	CHECK(ae_news_section() == AE_NEWS_CE);

	/* ae_subtitle: this version, else its day */
	{
		char text[96];

		ae_news_section_set(AE_NEWS_AE);
		strcpy(text, "x");
		ae_news_subtitle(0, text, sizeof(text));
		CHECK(!strcmp(text, "Released 2026-12-12 - This version"));
		ae_news_subtitle(1, text, sizeof(text));
		CHECK(!strcmp(text, "Released 2026-12-07"));
		ae_news_build_line(text, sizeof(text));
		CHECK(!strcmp(text, "This is 1.0.0-rc12"));
		/* CE with his notes: the window's own texts stay */
		ae_news_section_set(AE_NEWS_CE);
		strcpy(text, "keep");
		ae_news_subtitle(0, text, sizeof(text));
		ae_news_build_line(text, sizeof(text));
		CHECK(!strcmp(text, "keep"));
	}

	/* the message of the day is the first page when one is saved */
	setup(0, 0, 0, 0, log_two, 1);
	ae_news_section_set(AE_NEWS_AE);
	CHECK(community_news_count() == 3);
	CHECK(!strcmp(community_news_name(0), "Message of the day"));
	CHECK(!strcmp(community_news_date(0), "2026-12-10"));
	CHECK(strstr(community_news_text(0), "Servers update tonight") && strstr(community_news_text(0), "Back at nine."));
	CHECK(!strcmp(community_news_name(1), "Arena Evolved 1.0.0-rc12"));

	/* empty_states 3.5: services off (the consent "no" or "ask") */
	setup(0, 0, 0, 0, log_two, 0);
	ae_news_section_set(AE_NEWS_CE);
	CHECK(community_news_count() == 1);
	CHECK(!strcmp(community_news_name(0), "Content Evolved"));
	CHECK(strstr(community_news_text(0), "off on this PC"));
	CHECK(strstr(community_news_text(0), "COMMUNITY AND PRIVACY"));
	CHECK(strstr(community_news_text(0), "internet address"));
	{
		char text[96];

		ae_news_subtitle(0, text, sizeof(text));
		CHECK(!strcmp(text, "Release notes from GitHub"));
	}
	/* community.enabled false with the consent on: the other switch */
	setup(0, 0, 0, 1, log_two, 0);
	ae_news_section_set(AE_NEWS_CE);
	CHECK(strstr(community_news_text(0), "ONLINE DAY AND BOARDS"));
	CHECK(!strstr(community_news_text(0), "COMMUNITY AND PRIVACY"));
	/* asking */
	setup(0, 1, 1, 1, log_two, 0);
	ae_news_section_set(AE_NEWS_CE);
	CHECK(community_news_count() == 1);
	CHECK(strstr(community_news_text(0), "Asking GitHub for the release notes..."));
	/* no answer */
	setup(0, 2, 1, 1, log_two, 0);
	ae_news_section_set(AE_NEWS_CE);
	CHECK(strstr(community_news_text(0), "GitHub did not answer."));
	CHECK(strstr(community_news_text(0), "asked for again in a minute"));

	/* the source lines: each section's own, exact */
	CHECK(!strcmp(ae_news_source_line(AE_NEWS_CE),
		"From Content Evolved's release notes on GitHub (github.com/Watanoge/halo-content-evolved). "
		"Fetched only with COMMUNITY SERVICES on."));
	CHECK(!strcmp(ae_news_source_line(AE_NEWS_AE), "From this game's CHANGELOG and the saved message of the day."));

	/* the gate's log line: once */
	setup(0, 0, 0, 0, log_two, 0);
	ae_news_not_asked();
	ae_news_not_asked();
	CHECK(not_asked_logs == 1);
	CHECK(!strcmp(last_log, "community: news: not asked (community services off)"));

	if (!failures)
		printf("ae_news_test: PASS\n");
	return failures ? 1 : 0;
}
