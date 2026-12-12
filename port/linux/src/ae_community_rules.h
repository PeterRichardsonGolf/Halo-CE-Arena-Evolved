/*
AE_COMMUNITY_RULES.H

Arena Evolved: the community services' opt-in (0.3.5), its rules. The ChupathingyCE team runs a game list and match
stats at network.browser_url (halo.milenko.org): System Link's list of internet games, LIST HOSTED GAMES, SHARE GAME
STATS and SHARE HOSTED STATS. network.community_services says whether this copy uses them: "yes", "no", or "ask"
(the default: a new install, and an upgrade from 0.3.4, whose config.toml has no such line). Nothing goes to that
server unless it is "yes". "ask" is asked once, by the COMMUNITY SERVICES screen in front of the PC menus' first main
menu (port/linux/game/ae_community_screen.c); the answer is written at once.

Plain C: no SDL, no game headers (tools/test_ae_units.py builds it with port/linux/tests/ae_community_rules_test.c).
ae_community.c reads the settings and calls these.
*/

#ifndef __AE_COMMUNITY_RULES_H
#define __AE_COMMUNITY_RULES_H

enum ae_community_state
{
	AE_COMMUNITY_ASK,
	AE_COMMUNITY_YES,
	AE_COMMUNITY_NO
};

/* the input guard: a press in the screen's first half second is not an answer (the press that closed the screen
before it, a child mashing A) */
#define AE_COMMUNITY_INPUT_GUARD_MS 500UL

/* what the screen and the network settings say when the services are off and a player asks for one of them (Link
Profile, the profile page) */
#define AE_COMMUNITY_OFF_TEXT "Community services are off: Settings > Network Setup."

/* the version of the COMMUNITY SERVICES page an answer was given to (network.community_page): 0 is no marker, the answer
of a page that named only ChupathingyCE; 2 is the page that names both operators. An answer given to an older page is
"ask" again, once (consent was given to a narrower list); the answer written now carries this number */
#define AE_COMMUNITY_PAGE_VERSION 2
#define AE_COMMUNITY_PAGE_STRING_(number) #number
#define AE_COMMUNITY_PAGE_STRING(number) AE_COMMUNITY_PAGE_STRING_(number)
/* (the version as config text: network.community_page's value) */
#define AE_COMMUNITY_PAGE_TEXT AE_COMMUNITY_PAGE_STRING(AE_COMMUNITY_PAGE_VERSION)

/* network.community_services's value as a state: "yes" and "no" (any case), and anything else, an empty or missing
value too (a 0.3.4 config.toml has no line: the setting's default), "ask" */
int ae_community_state_of(char const *value);

/* the state of the answer given to page version answered_version: value's state, but "ask" when it is a yes or a no
given to a page older than page_version (asked once more); an ask stays an ask */
int ae_community_state_versioned(char const *value, long answered_version, long page_version);

/* whether the services may be used: only when the answer is yes ("ask" is off until it is answered) */
int ae_community_on(int state);

/* where the game is when its main menu shows */
struct ae_community_context
{
	/* network.community_services's state */
	int state;
	/* the PC menus are the menus (display.menus = "pc" and they built); the Xbox's menus never ask: their players
	keep "ask", which is off, and change it in config.toml or the PC menus' Network Setup */
	int pc_menus;
	/* AE's renderer can draw (a window, GL, the game browser built in) */
	int renderer;
	/* nobody to ask: a dedicated server, a hidden window, a run with debug.exit_after, a network test, a screen
	opened by debug.menu_open */
	int headless;
};

/* whether the COMMUNITY SERVICES screen opens in front of the main menu */
int ae_community_should_ask(struct ae_community_context const *context);

/* what an answer writes */
struct ae_community_writes
{
	/* network.community_page: AE_COMMUNITY_PAGE_VERSION, the page this answer was given to */
	long page_version;
	/* community.enabled (Content Evolved's online day, boards and social): on with a yes; a no leaves the setting as
	it is, as the consent gates it (community_net_enabled) */
	int write_community_enabled;
	/* network.community_services: "yes" or "no" */
	char const *services;
	/* network.list_hosted_games, network.report_joined_games, network.report_events */
	int list_hosted_games;
	int report_joined_games;
	int report_events;
};

/* the answer: use (USE COMMUNITY SERVICES) or not (NOT NOW, B, Esc), with the screen's LIST HOSTED GAMES row's value
(list_row_on). USE turns the services and both stats on, and listing as the row says (it is off unless the player
turned it on); NOT NOW turns everything off, the row's value whatever it is (listing needs the list's server) */
void ae_community_answer(int use, int list_row_on, struct ae_community_writes *writes);

/* whether a press at now (milliseconds) is taken, on a screen opened at opened_at (the same clock): not before
AE_COMMUNITY_INPUT_GUARD_MS (the clock wrapping is allowed for) */
int ae_community_input_open(unsigned long opened_at, unsigned long now);

/* the first start's profile step: asked once, never headless, when no profile has a name of its own (none, or the one
profile is called by the default name) */
int ae_first_profile_asks(int asked, int headless, int profile_count, int only_profile_is_default);

/* "Player" (the name a player with no profile gets in games), spaces around it and the case ignored */
int ae_profile_name_is_default(const char *name);

/* a list of files a server offers (a tag profile's, the Share tab's download): each file at most AE_COMMUNITY_FILE_MAX bytes
and all of them together at most AE_COMMUNITY_FILES_TOTAL_MAX. Whether a file of this size (a number the server wrote: negative,
not a number and past the bounds are refused) with total bytes counted with it is taken */
#define AE_COMMUNITY_FILE_MAX 1073741824.0
#define AE_COMMUNITY_FILES_TOTAL_MAX 4294967296.0
int ae_community_files_entry_ok(double size, double total);

/* a log's text made fit to send to the community server: in place, the text only shrinks. The player's home folder
(home, either slash) becomes "~"; the account name (user, three letters or more, as a whole word) becomes "*"; an IPv4
address (loopback and 0.0.0.0 kept) becomes "x.x.x.x" and an IPv6 address "[ip]". A NULL or short home / user is not
looked for. Returns the new size; text[size] is NUL */
long ae_community_redact_report(char *text, long size, char const *home, char const *user);

/* the same with this process's HOME, USERPROFILE, USER and USERNAME as home and user (ae_community.c) */
long ae_community_redact_report_environment(char *text, long size);

#endif
