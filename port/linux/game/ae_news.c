/*
AE_NEWS.C

See ae_news.h. The section shown, what each section answers the NEWS window with, the pages that say why a section is
empty, and the lines saying where each section's news comes from.
*/

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "ae_news.h"
#include "ae_changelog_rules.h"
#include "../src/ae_shipped_files.h"
#include "../src/build_identity.h"

/* the window holds this many releases (community.c's NEWS_MAXIMUM_RELEASES) */
#define RELEASES_MAXIMUM 30
#define PAGE_TEXT_MAXIMUM 32768

void platform_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
int community_net_enabled(void);
int ae_community_services_on(void);
long community_build_number(void);
const char *ae_help_expand(const char *text, char *out, size_t size);

static char const SOURCE_CE[] =
	"From Content Evolved's release notes on GitHub (github.com/Watanoge/halo-content-evolved). "
	"Fetched only with COMMUNITY SERVICES on.";
static char const SOURCE_AE[] = "From this game's CHANGELOG and the saved message of the day.";

static char const PAGE_OFF[] =
	"Content Evolved's release notes come from GitHub, with the community services. They are off on this PC.\n\n"
	"To see them: SETTINGS > ARENA EVOLVED > ONLINE > COMMUNITY AND PRIVACY (the same switch as SOCIAL's).\n\n"
	"Asking GitHub sends it this PC's internet address (IP), as any web page would. Nothing else: no account, name "
	"or profile.";
static char const PAGE_ONLINE_OFF[] =
	"Content Evolved's release notes come from GitHub, with the community services. ONLINE DAY AND BOARDS is off on "
	"this PC.\n\n"
	"To see them: press {Y} for SOCIAL, then SETTINGS, and turn ONLINE DAY AND BOARDS on.\n\n"
	"Asking GitHub sends it this PC's internet address (IP), as any web page would. Nothing else: no account, name "
	"or profile.";
static char const PAGE_ASKING[] = "Asking GitHub for the release notes...";
static char const PAGE_FAILED[] =
	"GitHub did not answer.\n\nThe notes are asked for again in a minute, while the main menu shows.";

static int section = AE_NEWS_CE;
static int logged_not_asked;

/* ---------- ARENA EVOLVED's pages: the saved message of the day, then the CHANGELOG.md's releases */

static char changelog[524288];
static int changelog_read, release_count, motd_read, motd_have;
static struct ae_release_entry releases[RELEASES_MAXIMUM];
static char motd_title[96], motd_text[2048], motd_day[16];
static char page_name[160], page_date[16];
static char page_text[PAGE_TEXT_MAXIMUM + 1];
static int page_cached = -1;

static void arena_read(void)
{
	long length;

	if (!changelog_read)
	{
		changelog_read = 1;
		changelog[0] = 0;
		release_count = 0;
		length = ae_shipped_file_read("CHANGELOG.md", changelog, (long)sizeof(changelog));
		if (length > 0)
		{
			/* (a read that filled the buffer was cut: whole releases only) */
			if (length >= (long)sizeof(changelog) - 1)
				ae_changelog_trim_partial(changelog);
			release_count = ae_changelog_releases(changelog, releases, RELEASES_MAXIMUM);
		}
	}
	if (!motd_read)
	{
		motd_read = 1;
		motd_have = ae_screen_motd_saved(motd_title, (int)sizeof(motd_title), motd_text, (int)sizeof(motd_text),
			motd_day, (int)sizeof(motd_day));
	}
}

static int arena_pages(void)
{
	int pages;

	arena_read();
	pages = release_count + (motd_have ? 1 : 0);
	return pages > RELEASES_MAXIMUM ? RELEASES_MAXIMUM : pages;
}

/* the release behind an AE page, NULL for the message of the day */
static struct ae_release_entry const *arena_release(short index)
{
	int release = index - (motd_have ? 1 : 0);

	if (release < 0 || release >= release_count)
		return NULL;
	return &releases[release];
}

static int arena_index_ok(short index)
{
	return index >= 0 && index < arena_pages();
}

/* ---------- CONTENT EVOLVED's pages that say why there are no notes */

static char const *ce_page(void)
{
	if (!community_net_enabled())
	{
		static char expanded[sizeof(PAGE_ONLINE_OFF) + 16];

		return ae_community_services_on() ? ae_help_expand(PAGE_ONLINE_OFF, expanded, sizeof(expanded)) : PAGE_OFF;
	}
	return ce_news_progress() == 2 ? PAGE_FAILED : PAGE_ASKING;
}

static int ce_shows_page(void)
{
	return ce_news_count() <= 0;
}

/* ---------- the section */

int ae_news_section(void)
{
	return section;
}

void ae_news_section_set(int which)
{
	section = which == AE_NEWS_AE ? AE_NEWS_AE : AE_NEWS_CE;
	page_cached = -1;
}

int ae_news_has_arena_section(void)
{
	return arena_pages() > 0;
}

void ae_news_section_flip(void)
{
	ae_news_section_set(section == AE_NEWS_CE && ae_news_has_arena_section() ? AE_NEWS_AE : AE_NEWS_CE);
}

void ae_news_open_on(void)
{
	ae_news_section_set(ce_news_count() <= 0 && ae_news_has_arena_section() ? AE_NEWS_AE : AE_NEWS_CE);
}

int ae_news_hint_shown(void)
{
	return ce_news_count() > 0 || ae_news_has_arena_section();
}

char const *ae_news_source_line(int which)
{
	return which == AE_NEWS_AE ? SOURCE_AE : SOURCE_CE;
}

void ae_news_not_asked(void)
{
	if (logged_not_asked)
		return;
	logged_not_asked = 1;
	platform_log("community: news: not asked (community services off)");
}

void ae_news_reset(void)
{
	changelog_read = motd_read = 0;
	release_count = motd_have = 0;
	page_cached = -1;
	logged_not_asked = 0;
	section = AE_NEWS_CE;
}

/* ---------- what the window asks */

short community_news_count(void)
{
	if (section == AE_NEWS_AE)
		return (short)arena_pages();
	return ce_shows_page() ? 1 : ce_news_count();
}

char const *community_news_name(short index)
{
	struct ae_release_entry const *release;

	if (section == AE_NEWS_CE)
		return ce_shows_page() ? "Content Evolved" : ce_news_name(index);
	if (!arena_index_ok(index))
		return "";
	release = arena_release(index);
	if (!release)
		return "Message of the day";
	snprintf(page_name, sizeof(page_name), "Arena Evolved %s", release->version);
	return page_name;
}

char const *community_news_date(short index)
{
	struct ae_release_entry const *release;

	if (section == AE_NEWS_CE)
		return ce_shows_page() ? "" : ce_news_date(index);
	if (!arena_index_ok(index))
		return "";
	release = arena_release(index);
	snprintf(page_date, sizeof(page_date), "%s", release ? release->date : motd_day);
	return page_date;
}

long community_news_build(short index)
{
	if (section == AE_NEWS_CE)
		return ce_shows_page() ? -1 : ce_news_build(index);
	return -1;
}

long community_news_latest_build(void)
{
	if (section == AE_NEWS_CE)
		return ce_shows_page() ? -1 : ce_news_latest_build();
	return -1;
}

/* a line's first character after its indent, and whether that starts a list item or a heading */
static int ae_news_line_starts_item(char const *line)
{
	while (*line == ' ' || *line == '\t')
		line++;
	return *line == '-' || *line == '*' || *line == '#' || *line == '\n' || !*line;
}

void ae_news_unwrap(char *markdown)
{
	char *read = markdown, *write = markdown;
	int heading = 0, line_start = 1;

	while (*read)
	{
		if (line_start)
		{
			heading = *read == '#';
			line_start = 0;
		}
		if (*read == '\n')
		{
			/* the next line goes on with this one: indented, this line not blank, not a new item or heading */
			if ((read[1] == ' ' || read[1] == '\t') && write > markdown && write[-1] != '\n'
				&& !heading && !ae_news_line_starts_item(read + 1))
			{
				read++;
				while (*read == ' ' || *read == '\t')
					read++;
				*write++ = ' ';
				continue;
			}
			line_start = 1;
			*write++ = *read++;
			continue;
		}
		*write++ = heading ? (char)toupper((unsigned char)*read) : *read;
		read++;
	}
	*write = 0;
}

char const *community_news_text(short index)
{
	struct ae_release_entry const *release;
	static char markdown[PAGE_TEXT_MAXIMUM + 1];
	size_t length;

	if (section == AE_NEWS_CE)
		return ce_shows_page() ? ce_page() : ce_news_text(index);
	if (!arena_index_ok(index))
		return "";
	if (page_cached == index)
		return page_text;
	release = arena_release(index);
	if (!release)
		snprintf(markdown, sizeof(markdown), "%s\n\n%s", motd_title, motd_text);
	else
	{
		length = release->end - release->start;
		if (length > PAGE_TEXT_MAXIMUM)
			length = PAGE_TEXT_MAXIMUM;
		memcpy(markdown, changelog + release->start, length);
		markdown[length] = 0;
	}
	if (release)
		ae_news_unwrap(markdown);
	ce_news_plain(markdown, page_text);
	page_cached = index;
	return page_text;
}

void ae_news_subtitle(short index, char *text, int size)
{
	struct ae_release_entry const *release;

	if (section == AE_NEWS_CE)
	{
		if (ce_shows_page())
			snprintf(text, (size_t)size, "Release notes from GitHub");
		return;
	}
	if (!arena_index_ok(index))
		return;
	release = arena_release(index);
	if (!release)
		snprintf(text, (size_t)size, "%s", motd_day);
	else if (!strcmp(release->version, build_identity_version()))
		snprintf(text, (size_t)size, "Released %s - This version", release->date);
	else
		snprintf(text, (size_t)size, "Released %s", release->date);
}

void ae_news_build_line(char *text, int size)
{
	if (section == AE_NEWS_AE)
		snprintf(text, (size_t)size, "This is %s", build_identity_version());
}
