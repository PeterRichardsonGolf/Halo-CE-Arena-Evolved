/*
STEAM_DOWNLOADS.H

The Steam Workshop screen's model (Mods > MASTER CHIEF COLLECTION MAPS > STEAM WORKSHOP: tools/port_settings.py's _steam_workshop, menu_functions.c's
"port steam" functions): signing in with Steam (a QR code the Steam mobile
app scans, or the account's name and password; the refresh token kept in
steam/session.txt, sealed with the Android Keystore's key in the app's
private storage on Android: steam_downloads.c; revoked with Steam at LOG OUT),
then a hub of three lists: MANAGE ACCOUNT (the account, LOG OUT), MCC FILE
STATUS (the shared sets, and the Workshop packages in mcc_maps: updated or
removed) and BROWSE WORKSHOP (the Halo 1 Workshop by sort and type, a page
at a time, with each item's preview picture). Downloads go into mcc_maps,
where the MCC loader reads them (docs/mcc_maps.md):

- the shared sets, from Halo: CE Anniversary's depot of MCC (976733):
  halo1/maps/bitmaps.map to mcc_maps/_shared/singleplayer/bitmaps.map,
  halo1/maps/custom_edition/bitmaps.map and sounds.map to
  mcc_maps/_shared/multiplayer/;
- an item, from MCC's Workshop depot, to mcc_maps/<item id>/: its .map files
  (of maps/ or halo1/maps/) at the folder's top, its JSON and PNG files at
  their paths, lowercase, and workshop_id.txt (its id and title), as the
  browser's importer lays a package out. It is made in steam/staging and
  moved into place whole, an older copy of the item replaced.

The account must own MCC and Halo: CE Anniversary: Steam gives the depots'
keys only then. Steam's servers are reached by threads of this module's;
the screen asks for what it shows each frame.
*/

#ifndef STEAM_DOWNLOADS_H
#define STEAM_DOWNLOADS_H

/* Arena Evolved: the game's units call these names, and the Steam client's own units (port/android/host/steam_downloads.c,
built into the desktop game) define others of them with another ABI: here each is answered under a name of its own, by
port/linux/game/ae_ce152_steam.c, from the one Steam client STEAM ACCOUNT uses (one sign-in, one credential store) */
#define steam_downloads_back ae_ce_steam_back
#define steam_downloads_choose ae_ce_steam_choose
#define steam_downloads_chosen ae_ce_steam_chosen
#define steam_downloads_close ae_ce_steam_close
#define steam_downloads_count ae_ce_steam_count
#define steam_downloads_details ae_ce_steam_details
#define steam_downloads_first ae_ce_steam_first
#define steam_downloads_install_progress ae_ce_steam_install_progress
#define steam_downloads_install_start ae_ce_steam_install_start
#define steam_downloads_install_status ae_ce_steam_install_status
#define steam_downloads_install_why ae_ce_steam_install_why
#define steam_downloads_item_info ae_ce_steam_item_info
#define steam_downloads_open ae_ce_steam_open
#define steam_downloads_parse_lists ae_ce_steam_parse_lists
#define steam_downloads_picture ae_ce_steam_picture
#define steam_downloads_poll ae_ce_steam_poll
#define steam_downloads_qr_dark ae_ce_steam_qr_dark
#define steam_downloads_qr_size ae_ce_steam_qr_size
#define steam_downloads_remove_busy ae_ce_steam_remove_busy
#define steam_downloads_remove_item ae_ce_steam_remove_item
#define steam_downloads_row ae_ce_steam_row
#define steam_downloads_shared_fetch ae_ce_steam_shared_fetch
#define steam_downloads_shared_files ae_ce_steam_shared_files
#define steam_downloads_shared_state ae_ce_steam_shared_state
#define steam_downloads_signed_in ae_ce_steam_signed_in
#define steam_downloads_supported ae_ce_steam_supported
#define steam_downloads_take_rescan ae_ce_steam_take_rescan
#define steam_downloads_text_caption ae_ce_steam_text_caption
#define steam_downloads_text_typed ae_ce_steam_text_typed
#define steam_downloads_text_wanted ae_ce_steam_text_wanted
#define steam_downloads_view ae_ce_steam_view
#define steam_downloads_want_item ae_ce_steam_want_item


/* the screen opened and closed (a sign-in kept is resumed at the opening) */
void steam_downloads_open(void);
void steam_downloads_close(void);
/* each frame the screen is up: nonzero once when files were put in
mcc_maps (the caller rescans the MCC catalog: mcc_maps_rescan) */
int steam_downloads_poll(void);

/* the rows of the list shown, the first shown and the one chosen */
int steam_downloads_count(void);
short *steam_downloads_first(void);
short *steam_downloads_chosen(void);
void steam_downloads_row(int place, char *name, int name_size, char *state, int state_size);
void steam_downloads_details(int place, char *title, int title_size, char *text, int text_size);
/* A on a row: 1 when it opens the browser (BROWSE WORKSHOP: steam_browse_open) */
int steam_downloads_choose(int place);
/* B: nonzero when it was taken (a sign-in under way cancelled, a list left
for the hub, or, at the hub, the screen kept while downloads are under way
or queued: A on a Workshop item while one downloads queues it, A on a
queued one takes it out) */
int steam_downloads_back(void);

/* the list shown: 0 the hub (MANAGE ACCOUNT, MCC FILE STATUS, BROWSE
WORKSHOP, SERVER LISTS; signed out, the two ways to sign in), 1 the account,
2 MCC's files and the installed Workshop items, 3 the servers' curated lists
(the community server's: api-opence's /workshop/lists), 4 one of them, its
maps */
int steam_downloads_view(void);

/* the chosen row's preview picture (a Workshop item's), 256 by 256
0xAARRGGBB pixels copied to pixels (may be NULL): 256, with *key the item's
id, or 0 while there is none */
int steam_downloads_picture(unsigned long long *key, unsigned long *pixels);

/* text the screen is to have typed (the on-screen keyboard: the
account's name, its password, a Steam Guard code): its kind (0: none),
asked for once, with the text to start from and whether it is a secret;
and what was typed (saved: OK pressed, not cancelled) */
int steam_downloads_text_wanted(char *initial, int initial_size, int *secret);
/* the keyboard's caption for a kind of text ("Steam account name"...) */
char const *steam_downloads_text_caption(int kind);
void steam_downloads_text_typed(int kind, char const *text, int saved);

/* the QR code shown while signing in: its side in modules (0: none), and
whether a module is dark; serial changes with the code */
int steam_downloads_qr_size(unsigned *serial);
int steam_downloads_qr_dark(int x, int y);

/* ---------- the browser (BROWSE WORKSHOP: menu_workshop.c, on the Mods
screen, as Community Maps is). The whole Workshop is one list, in Steam's
order, its pages fetched as the places shown need them; steam_downloads_poll
is to be called each frame, as the screen's. All of it memory only */

enum
{
	/* the places copied out at once */
	STEAM_BROWSE_ROWS = 12,
	STEAM_BROWSE_MAXIMUM = 32000,
	STEAM_BROWSE_SEARCH_SIZE = 48,
	STEAM_BROWSE_SORTS = 4,
	STEAM_BROWSE_PICTURE_WIDTH = 512,
	STEAM_BROWSE_PICTURE_HEIGHT = 256
};

/* the kinds, and the sorts (a search has Steam's own order) */
enum { STEAM_BROWSE_ALL, STEAM_BROWSE_MULTIPLAYER, STEAM_BROWSE_CAMPAIGN };
enum { STEAM_BROWSE_TRENDING, STEAM_BROWSE_SUBSCRIBED, STEAM_BROWSE_NEWEST, STEAM_BROWSE_TOP_RATED };

/* (compared whole: cleared before it is filled in) */
struct steam_browse_filter
{
	int type;
	int sort;
	/* the items in mcc_maps alone, by their titles */
	int installed;
	char search[STEAM_BROWSE_SEARCH_SIZE];
};

enum
{
	STEAM_BROWSE_AVAILABLE,
	STEAM_BROWSE_NO_FILES,
	STEAM_BROWSE_QUEUED,
	STEAM_BROWSE_DOWNLOADING,
	STEAM_BROWSE_INSTALLED,
	STEAM_BROWSE_UPDATE
};

struct steam_browse_item
{
	/* (0: none) */
	unsigned long long id;
	/* in bytes; 0 not known */
	unsigned long long size;
	/* seconds since 1970; 0 not known */
	unsigned long updated;
	unsigned long subscriptions;
	int state;
	/* its turn in the download queue, from 1 */
	int queued;
	int campaign, multiplayer;
	char title[96];
	/* "" until Steam has said */
	char author[100];
	char description[600];
};

struct steam_browse_status
{
	/* the list's items, 0 until Steam has answered */
	int count;
	int loading;
	int signed_in, connecting;
	/* the download under way (0 none, -1 MCC's shared files, 1 an item),
	those waiting behind it, and its bytes (size 0: not told yet) */
	int downloading, waiting;
	unsigned long long done, size, speed;
	int removing;
	/* the last download over: a serial that changes with it, its item, and
	how it went (1 installed, 0 failed, -1 cancelled) */
	unsigned finished;
	unsigned long long finished_id;
	int finished_how;
	/* why the list could not be had ("" when it was), and the last thing
	said about a download or a removal */
	char error[160];
	char message[256];
};

void steam_browse_open(void);
void steam_browse_close(void);
/* what is listed; the list starts over when it is not as before */
void steam_browse_filter(struct steam_browse_filter const *filter);
/* the places in sight, for the next polls: the first, how many, the one
chosen, and whether every one shows its picture (else the chosen one alone) */
void steam_browse_show(int first, int rows, int chosen, int pictures);
struct steam_browse_status const *steam_browse_status(void);
/* the item at a place in sight, NULL while it is loading */
struct steam_browse_item const *steam_browse_item(int place);
/* an item's preview, once it is here: 1 with its RGBA pixels (room for the
largest), 0 not yet, -1 it has none */
int steam_browse_picture(unsigned long long id, unsigned char *rgba, int *width, int *height);
/* queued (an update, or the same again, alike): 0 refused, the status'
message says why; and taken out of the queue or stopped. Its removal is
steam_downloads_remove_item */
int steam_browse_download(unsigned long long id);
void steam_browse_cancel(unsigned long long id);

/* the Workshop item (its decimal id; title for the messages, may be "") a
host's game is on that this machine lacks (mcc_share.c's DOWNLOAD WITH
STEAM): asked of Steam and queued as soon as an account is signed in (now,
or when the screen next signs in) */
void steam_downloads_want_item(char const *id, char const *title);
/* whether this build can reach Steam (not the web build's) */
int steam_downloads_supported(void);

/* ---------- a joiner's MCC package from the Workshop (mcc_share.c: a
signed-in player joining a game on a Workshop item it lacks installs it from
Steam, then checks it against the host's identity, instead of waiting on the
host's upload). Each call's only memory, but the asks' few file looks */

/* MCC's shared sets (the base resources no host sends), queued when
missing: 0 here already, 1 queued, -1 no Steam sign-in to fetch them with */
int steam_downloads_shared_fetch(void);
/* the same, without queueing: 1 while being fetched, -1 when they could not
be, else 0 */
int steam_downloads_shared_state(void);
/* which of MCC's shared files mcc_maps has (a few file looks, no Steam):
how many there are in all, each one's present[] (3 at most) and, when
names is given, its path in mcc_maps (_shared/singleplayer/bitmaps.map...) */
int steam_downloads_shared_files(int *present, char const **names, int maximum);

enum
{
	STEAM_INSTALL_FAILED = -1,
	STEAM_INSTALL_UNDER_WAY = 0,
	STEAM_INSTALL_DONE = 1
};
/* a whole Workshop item installed in mcc_maps/<id> for a joiner, first in
the download queue: 1 begun, 0 when there is no Steam sign-in */
int steam_downloads_install_start(unsigned long long id);
/* how it is going: STEAM_INSTALL_* */
int steam_downloads_install_status(void);
/* whether a Steam sign-in is kept (one the screen made: no screen needed) */
int steam_downloads_signed_in(void);
/* a Workshop item installed in mcc_maps removed (a Tag Injector profile
made again from it, its maps not kept): 0 while another removal is waiting */
int steam_downloads_remove_item(unsigned long long id);
/* whether a removal is waiting or under way (its files not yet gone) */
int steam_downloads_remove_busy(void);
/* its progress, in KB: done, of all (0 not yet known), and a second (0 not
yet measured) */
void steam_downloads_install_progress(unsigned long progress[3]);
/* why the last install failed (Steam's words), for its caller to show */
void steam_downloads_install_why(char *text, int size);
/* a Workshop item's size in bytes and title, asked of Steam (signed in; a
Tag Injector profile's items, to download the lightest first): 1 known, 0
being asked, -1 not to be had (no such item, or no Steam sign-in) */
int steam_downloads_item_info(unsigned long long id, unsigned long long *size, char *title, int title_size);
/* nonzero once when files were put in mcc_maps since the last ask (the
screen's downloads, a joiner's install, the shared sets): the caller
rescans the MCC catalog (mcc_maps_rescan), the screen open or not */
int steam_downloads_take_rescan(void);

/* (for the tests) the community server's lists' text (cut up) read into
MAXIMUM_LISTS-like arrays of the model's own: the lists' count, -1 when it
is not that text */
int steam_downloads_parse_lists(char *text, void *lists, int list_maximum, void *items, int item_maximum,
	int *item_count);

#endif
