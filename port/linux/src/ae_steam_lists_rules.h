/*
AE_STEAM_LISTS_RULES.H

The community server's Workshop lists (SERVER LISTS on the Steam pages) as text read with no network and no Steam: its
lines of tab separated fields ("L" a list, "I" an item of the list before it) kept in tables of fixed size. The text is
the network's: every count, length and number is bounded before it is kept, and a line that does not fit is left out,
never cut into another meaning. What is kept is shown to the player and is never connected to.
*/

#ifndef AE_STEAM_LISTS_RULES_H
#define AE_STEAM_LISTS_RULES_H

#include <stddef.h>
#include <stdint.h>

enum
{
	/* the most of an answer taken, NUL not counted: a longer one is refused whole */
	AE_STEAM_LISTS_ANSWER_MAX = 512 * 1024,
	/* the lists kept, and their items, all lists' together; more are left out */
	AE_STEAM_LISTS_MAX = 64,
	AE_STEAM_LIST_ITEMS_MAX = 1024,
	/* the longest line read, newline not counted; a longer one is skipped */
	AE_STEAM_LISTS_LINE_MAX = 2048,
	AE_STEAM_LIST_URL_SIZE = 256
};

/* what ae_steam_lists_parse returns when there is nothing to read */
enum
{
	AE_STEAM_LISTS_NOT_LISTS = -1,
	AE_STEAM_LISTS_TOO_LARGE = -2
};

/* the state of the client's lists as the menus read it (ae_steam_client_lists_read): the community services are off, the lists
are being asked for, the asking failed, or the lists (maybe none) are here */
enum
{
	AE_STEAM_LISTS_STATE_OFF,
	AE_STEAM_LISTS_STATE_LOADING,
	AE_STEAM_LISTS_STATE_FAILED,
	AE_STEAM_LISTS_STATE_OK
};

/* a list: its items are items[first] on, count of them */
struct ae_steam_list
{
	char id[80];
	char server[64];
	char name[96];
	char description[320];
	int first;
	int count;
};

/* an item of a list as the community server told of it: no manifest (Steam is asked for it when the item is downloaded) */
struct ae_steam_list_item
{
	uint64_t id;
	uint64_t size;
	uint32_t updated;
	uint32_t subscriptions;
	char title[96];
	char preview_url[AE_STEAM_LIST_URL_SIZE];
};

/* the lists of the text ("OPENCE-WORKSHOP-LISTS" first line), at most list_max of them into lists and item_max items into
items: how many lists were read, with the items kept in *item_count; AE_STEAM_LISTS_NOT_LISTS when the text is of another
format, AE_STEAM_LISTS_TOO_LARGE when it is longer than AE_STEAM_LISTS_ANSWER_MAX. Fields are printable ASCII (other bytes
become '?') and cut to their table's width; an item with no number, and an item's numbers that are not plain digits or do
not fit, are left out or read as 0 (an item's size above 1 TB too); a picture address is kept only when
ae_steam_lists_preview_ok. text is cut up */
int ae_steam_lists_parse(char *text, struct ae_steam_list *lists, int list_max, struct ae_steam_list_item *items,
	int item_max, int *item_count);

/* whether a list item's picture address may be fetched: https:// and a name of Steam's picture hosts (steamusercontent.com,
steamstatic.com, akamaihd.net, steamcommunity.com, steampowered.com and their subdomains), no user name or port, no space or
control character */
int ae_steam_lists_preview_ok(char const *url);

#endif
