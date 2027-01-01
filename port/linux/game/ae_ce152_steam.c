/*
AE_CE152_STEAM.C

The Steam calls of the classic menus' pages (menu_functions.c's "port steam" functions: STEAM WORKSHOP, the MCC hub's
files, the social download screen's SIGN IN TO STEAM, tag_rebuild.c's and mcc_share.c's questions), answered from the one
Steam client STEAM ACCOUNT uses (port/android/host/steam_downloads.c through port/linux/src/steam_screen.c and
ae_steam_client.h): one sign-in and one credential store for both menus; no endpoint of its own. The names are the
classic code's (steam_downloads_*, renamed ae_ce_steam_* by ../src/steam_downloads.h so they do not meet the client
unit's own symbols of the same names).

The sign-in QR code and the server lists are the client's own: the QR code's calls are ae_steam_client_qr_*, and the lists
are rows of the client's page model (views 4 and 5 through steam_screen_*), asked of the community server only with the
community services on.

Not wired, each answering as a build without it: a joiner's Workshop install and the shared files' queueing, an item's size
lookup and removal for a Tag Injector profile (those are the map sharing's calls, which go with it: gated to AE generation 2
and later).
*/

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "cseries/cseries.h"
#include "../src/steam_downloads.h"
#include "../src/steam_screen.h"
#include "../src/ae_steam_client.h"

/* ---------- the screen */

static short first_cache;
static short chosen_cache;
/* what the host had when they were last read: a change by the caller is what is given back */
static short first_pulled;
static short chosen_pulled;

static void push(void)
{
	if (first_cache != first_pulled)
	{
		steam_screen_set_first(first_cache);
		first_pulled = first_cache;
	}
	if (chosen_cache != chosen_pulled)
	{
		steam_screen_set_chosen(chosen_cache);
		chosen_pulled = chosen_cache;
	}
}

void steam_downloads_open(void)
{
	/* (the client STEAM ACCOUNT starts: a kept sign-in resumed once) */
	ae_steam_client_open();
	steam_screen_open();
	first_cache = first_pulled = 0;
	chosen_cache = chosen_pulled = 0;
}

void steam_downloads_close(void)
{
	push();
	steam_screen_close();
}

int steam_downloads_poll(void)
{
	push();
	return steam_screen_poll();
}

int steam_downloads_count(void)
{
	push();
	return steam_screen_count();
}

int steam_downloads_view(void)
{
	push();
	return steam_screen_view();
}

short *steam_downloads_first(void)
{
	push();
	first_cache = first_pulled = (short)steam_screen_first();
	return &first_cache;
}

short *steam_downloads_chosen(void)
{
	push();
	chosen_cache = chosen_pulled = (short)steam_screen_chosen();
	return &chosen_cache;
}

void steam_downloads_row(int place, char *name, int name_size, char *state, int state_size)
{
	push();
	steam_screen_row(place, name, name_size, state, state_size);
}

void steam_downloads_details(int place, char *title, int title_size, char *text, int text_size)
{
	char author[100];

	push();
	steam_screen_details(place, title, title_size, text, text_size, author, (int)sizeof(author));
}

/* (0: the client's own pages, never Content Evolved's Workshop browser) */
int steam_downloads_choose(int place)
{
	push();
	steam_screen_choose(place);
	return 0;
}

int steam_downloads_back(void)
{
	push();
	return steam_screen_back();
}

int steam_downloads_picture(unsigned long long *key, unsigned long *pixels)
{
	/* (the pixels are 0xAARRGGBB, four bytes each, as the menus' textures hold them) */
	return steam_screen_picture(key, (unsigned int *)pixels);
}

int steam_downloads_text_wanted(char *initial, int initial_size, int *secret)
{
	return steam_screen_text_wanted(initial, initial_size, secret);
}

char const *steam_downloads_text_caption(int kind)
{
	static char caption[64];

	caption[0] = 0;
	steam_screen_text_caption(kind, caption, (int)sizeof(caption));
	return caption;
}

void steam_downloads_text_typed(int kind, char const *text, int saved)
{
	char typed[256];

	/* (the client wipes what it is given: the caller's copy is its own to wipe) */
	snprintf(typed, sizeof(typed), "%s", text ? text : "");
	steam_screen_text_typed(kind, typed, saved);
}

/* ---------- the sign-in the pages ask of */

int steam_downloads_supported(void)
{
	return ae_steam_client_built();
}

int steam_downloads_signed_in(void)
{
	/* (a client not opened yet answers from the kept sign-in's file: nothing is asked of the key store or of Steam) */
	return ae_steam_client_built() && ae_steam_client_session_kept();
}

int steam_downloads_take_rescan(void)
{
	return ae_steam_client_take_rescan();
}

int steam_downloads_shared_files(int *present, char const **names, int maximum)
{
	static char const *const shown[3] = { "_shared/singleplayer/bitmaps.map", "_shared/multiplayer/bitmaps.map",
		"_shared/multiplayer/sounds.map" };
	int index;

	for (index = 0; index < 3 && index < maximum; index++)
	{
		char path[128];
		FILE *file;

		snprintf(path, sizeof(path), "mcc_maps/%s", shown[index]);
		file = fopen(path, "rb");
		present[index] = file != NULL;
		if (file)
			fclose(file);
		if (names)
			names[index] = shown[index];
	}
	return 3;
}

/* ---------- the sign-in QR code (the page's SIGN IN WITH QR CODE row begins it, B ends it: the client's row model) */

int steam_downloads_qr_size(unsigned *serial)
{
	return ae_steam_client_qr_size(serial);
}

int steam_downloads_qr_dark(int x, int y)
{
	return ae_steam_client_qr_dark(x, y);
}

/* ---------- a joiner's install and a profile's items: the map sharing's calls, not wired (see the top) */

void steam_downloads_want_item(char const *id, char const *title)
{
	(void)id;
	(void)title;
}

int steam_downloads_shared_fetch(void)
{
	return -1;
}

int steam_downloads_shared_state(void)
{
	return 0;
}

int steam_downloads_install_start(unsigned long long id)
{
	(void)id;
	return 0;
}

int steam_downloads_install_status(void)
{
	return -1;
}

int steam_downloads_remove_item(unsigned long long id)
{
	(void)id;
	return 0;
}

int steam_downloads_remove_busy(void)
{
	return 0;
}

void steam_downloads_install_progress(unsigned long progress[3])
{
	progress[0] = progress[1] = progress[2] = 0;
}

void steam_downloads_install_why(char *text, int size)
{
	if (text && size > 0)
		text[0] = 0;
}

int steam_downloads_item_info(unsigned long long id, unsigned long long *size, char *title, int title_size)
{
	(void)id;
	if (size)
		*size = 0;
	if (title && title_size > 0)
		title[0] = 0;
	return -1;
}

int steam_downloads_parse_lists(char *text, void *lists, int list_maximum, void *items, int item_maximum, int *item_count)
{
	return ae_steam_client_lists_parse(text, lists, list_maximum, items, item_maximum, item_count);
}
