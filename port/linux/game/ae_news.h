/*
AE_NEWS.H

The classic main menu's NEWS window in two sections (tools/port_settings.py's _news_screen, menu_functions.c's news
window): CONTENT EVOLVED (the release notes community.c asks GitHub for, only while the community services are on) and
ARENA EVOLVED (the CHANGELOG.md shipped beside the game, and the saved message of the day). The window asks community_news_* for its
releases; this file answers them for the section shown (ae_news_rename.h renames Content Evolved's own to ce_news_*).
A section with nothing to show gives one page that says why. Each section ends with a line saying where its news comes
from. Unit test: port/linux/tests/ae_news_test.c.
*/

#ifndef __AE_NEWS_H
#define __AE_NEWS_H

enum { AE_NEWS_CE = 0, AE_NEWS_AE = 1 };

/* Content Evolved's own (community.c), whose public names ae_news_rename.h changed */
short ce_news_count(void);
char const *ce_news_name(short index);
char const *ce_news_date(short index);
long ce_news_build(short index);
char const *ce_news_text(short index);
long ce_news_latest_build(void);
/* 0 the notes came, 1 they are being asked for (or not yet), 2 nothing came: asked, no answer */
int ce_news_progress(void);
/* the notes (Markdown) as the menus' plain text, text as long as markdown at most */
void ce_news_plain(char const *markdown, char *text);

/* what the window asks (community.h's, answered here) */
short community_news_count(void);
char const *community_news_name(short index);
char const *community_news_date(short index);
long community_news_build(short index);
char const *community_news_text(short index);
long community_news_latest_build(void);

/* the saved message of the day (ae_screen_motd.c): 1 with its title, text and day (YYYY-MM-DD) in the buffers */
int ae_screen_motd_saved(char *title, int title_size, char *text, int text_size, char *day, int day_size);

int ae_news_section(void);
void ae_news_section_set(int section);
/* the other section; its first page */
void ae_news_section_flip(void);
/* X opens on CONTENT EVOLVED when its notes came, else on ARENA EVOLVED (CONTENT EVOLVED when ARENA EVOLVED has no
releases either) */
void ae_news_open_on(void);
/* a CHANGELOG release's markdown made ready for the window, in place: a line that goes on with the item above it (indented,
not a list item or a heading) joins that line with one space, and a heading's words are upper case */
void ae_news_unwrap(char *markdown);
/* whether the main menu's X NEWS hint shows: the notes came, or ARENA EVOLVED has releases */
int ae_news_hint_shown(void);
/* whether the section row shows ARENA EVOLVED (the CHANGELOG.md has releases) */
int ae_news_has_arena_section(void);

/* the line saying where a section's news comes from */
char const *ae_news_source_line(int section);

/* the window's subtitle and build line for the section shown, text left as it is when the window's own are right */
void ae_news_subtitle(short index, char *text, int size);
void ae_news_build_line(char *text, int size);

/* the log line, once, that the notes were not asked for (the community services are off) */
void ae_news_not_asked(void);

/* a test's: forget what was read */
void ae_news_reset(void);

#endif
