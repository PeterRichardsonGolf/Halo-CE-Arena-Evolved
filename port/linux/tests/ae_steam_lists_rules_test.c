/* ae_steam_lists_rules.c: the community server's Workshop lists read from text that is the network's: good lists, a cut
list, oversized fields, counts over the bounds, numbers that are not numbers */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ae_steam_lists_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static struct ae_steam_list lists[AE_STEAM_LISTS_MAX + 4];
static struct ae_steam_list_item items[AE_STEAM_LIST_ITEMS_MAX + 4];

static char *copy(char const *text)
{
	char *made = malloc(strlen(text) + 1);

	memcpy(made, text, strlen(text) + 1);
	return made;
}

int main(void)
{
	int count, item_count;
	char *text;
	size_t size, used;
	int i;

	/* a good list */
	text = copy("OPENCE-WORKSHOP-LISTS 1\r\n"
		"L\tguven/playtest\tGuven's Server\tMCC Workshop Playtest\tWhat we play\t2\n"
		"I\t2906110850\t0\t1740782978\t7508\tAerial\thttps://images.steamusercontent.com/ugc/1/2/?imw=5000\n"
		"I\t0\t0\t0\t0\tno id\t\n"
		"I\t3021510694\t1048576\t1\t2\tMercury Rising\thttp://not-https\n"
		"L\tother/one\tOther\tOne\t\t1\n"
		"I\t1\t0\t0\t0\tFirst\t\n");
	count = ae_steam_lists_parse(text, lists, 8, items, 8, &item_count);
	CHECK(count == 2 && item_count == 3);
	CHECK(!strcmp(lists[0].id, "guven/playtest") && !strcmp(lists[0].server, "Guven's Server"));
	CHECK(!strcmp(lists[0].name, "MCC Workshop Playtest") && !strcmp(lists[0].description, "What we play"));
	CHECK(lists[0].first == 0 && lists[0].count == 2);
	CHECK(items[0].id == 2906110850ull && items[0].subscriptions == 7508 && !strcmp(items[0].title, "Aerial"));
	CHECK(!strcmp(items[0].preview_url, "https://images.steamusercontent.com/ugc/1/2/?imw=5000"));
	CHECK(items[1].id == 3021510694ull && items[1].size == 1048576 && !items[1].preview_url[0]);
	CHECK(lists[1].first == 2 && lists[1].count == 1 && items[2].id == 1);
	free(text);

	/* another format, no text, an empty list */
	text = copy("<html>");
	CHECK(ae_steam_lists_parse(text, lists, 8, items, 8, &item_count) == AE_STEAM_LISTS_NOT_LISTS && !item_count);
	free(text);
	text = copy("");
	CHECK(ae_steam_lists_parse(text, lists, 8, items, 8, &item_count) == AE_STEAM_LISTS_NOT_LISTS);
	free(text);
	text = copy("OPENCE-WORKSHOP-LISTS 1\n");
	CHECK(ae_steam_lists_parse(text, lists, 8, items, 8, &item_count) == 0 && item_count == 0);
	free(text);

	/* truncated: the last line cut in the middle of its fields is not an item; a cut list line is not a list */
	text = copy("OPENCE-WORKSHOP-LISTS 1\nL\ta\tb\tc\td\t1\nI\t5\t0\t0");
	count = ae_steam_lists_parse(text, lists, 8, items, 8, &item_count);
	CHECK(count == 1 && item_count == 0 && lists[0].count == 0);
	free(text);
	text = copy("OPENCE-WORKSHOP-LISTS 1\nL\ta\tb\nI\t5\t0\t0\t0\tx\n");
	CHECK(ae_steam_lists_parse(text, lists, 8, items, 8, &item_count) == 0 && item_count == 0);
	free(text);

	/* counts over the bounds: lists past list_max and items past item_max are left out, and the items of a list not taken are
	not given to the one before it */
	text = copy("OPENCE-WORKSHOP-LISTS 1\nL\ta\tA\tA\t\t1\nI\t1\t0\t0\t0\tx\nI\t2\t0\t0\t0\ty\nI\t3\t0\t0\t0\tz\n"
		"L\tb\tB\tB\t\t1\nI\t4\t0\t0\t0\tw\nL\tc\tC\tC\t\t1\nI\t5\t0\t0\t0\tv\n");
	count = ae_steam_lists_parse(text, lists, 2, items, 3, &item_count);
	CHECK(count == 2 && item_count == 3 && lists[0].count == 3 && lists[1].count == 0 && lists[1].first == 3);
	free(text);
	text = copy("OPENCE-WORKSHOP-LISTS 1\nL\ta\tA\tA\t\t1\nI\t1\t0\t0\t0\tx\nL\tb\tB\tB\t\t1\nI\t2\t0\t0\t0\ty\n");
	count = ae_steam_lists_parse(text, lists, 1, items, 8, &item_count);
	CHECK(count == 1 && item_count == 1 && lists[0].count == 1 && items[0].id == 1);
	free(text);
	/* an item before any list belongs to none */
	text = copy("OPENCE-WORKSHOP-LISTS 1\nI\t1\t0\t0\t0\tx\nL\ta\tA\tA\t\t1\nI\t2\t0\t0\t0\ty\n");
	count = ae_steam_lists_parse(text, lists, 8, items, 8, &item_count);
	CHECK(count == 1 && item_count == 1 && items[0].id == 2);
	free(text);

	/* the tables' own sizes: more lists and items than the module keeps */
	size = 64 + (size_t)(AE_STEAM_LISTS_MAX + 10) * 40 + (size_t)(AE_STEAM_LIST_ITEMS_MAX + 100) * 40;
	text = malloc(size);
	used = (size_t)sprintf(text, "OPENCE-WORKSHOP-LISTS 1\n");
	for (i = 0; i < AE_STEAM_LISTS_MAX + 10; i++)
		used += (size_t)sprintf(text + used, "L\tl%d\ts\tn\td\t1\n", i);
	for (i = 0; i < AE_STEAM_LIST_ITEMS_MAX + 100; i++)
		used += (size_t)sprintf(text + used, "I\t%d\t1\t1\t1\tt\n", i + 1);
	count = ae_steam_lists_parse(text, lists, AE_STEAM_LISTS_MAX, items, AE_STEAM_LIST_ITEMS_MAX, &item_count);
	/* (the items follow the last list: they go to it) */
	CHECK(count == AE_STEAM_LISTS_MAX && item_count == 0);
	free(text);
	size = 64 + (size_t)(AE_STEAM_LIST_ITEMS_MAX + 100) * 40;
	text = malloc(size);
	used = (size_t)sprintf(text, "OPENCE-WORKSHOP-LISTS 1\nL\tl\ts\tn\td\t1\n");
	for (i = 0; i < AE_STEAM_LIST_ITEMS_MAX + 100; i++)
		used += (size_t)sprintf(text + used, "I\t%d\t1\t1\t1\tt\n", i + 1);
	count = ae_steam_lists_parse(text, lists, AE_STEAM_LISTS_MAX, items, AE_STEAM_LIST_ITEMS_MAX, &item_count);
	CHECK(count == 1 && item_count == AE_STEAM_LIST_ITEMS_MAX && lists[0].count == AE_STEAM_LIST_ITEMS_MAX);
	CHECK(items[AE_STEAM_LIST_ITEMS_MAX - 1].id == (uint64_t)AE_STEAM_LIST_ITEMS_MAX);
	free(text);

	/* a body over the answer limit is refused whole, and one exactly at it is read */
	size = (size_t)AE_STEAM_LISTS_ANSWER_MAX + 2;
	text = malloc(size);
	memset(text, 'x', size);
	memcpy(text, "OPENCE-WORKSHOP-LISTS 1\n", 24);
	text[size - 1] = 0;
	CHECK(ae_steam_lists_parse(text, lists, 8, items, 8, &item_count) == AE_STEAM_LISTS_TOO_LARGE && item_count == 0);
	text[size - 2] = 0;
	CHECK(ae_steam_lists_parse(text, lists, 8, items, 8, &item_count) == 0);
	free(text);

	/* fields: cut to the table's width, other bytes become '?', a very long line is skipped */
	{
		static char big[AE_STEAM_LISTS_LINE_MAX + 4096];

		used = (size_t)sprintf(big, "OPENCE-WORKSHOP-LISTS 1\nL\ta\tB\tN\t\t1\nI\t7\t0\t0\t0\t");
		memset(big + used, 'q', 4000);
		used += 4000;
		used += (size_t)sprintf(big + used, "\nI\t8\t0\t0\t0\tok\xc3\xa9\x01z\n");
		count = ae_steam_lists_parse(big, lists, 8, items, 8, &item_count);
		CHECK(count == 1 && item_count == 1 && items[0].id == 8);
		CHECK(!strcmp(items[0].title, "ok???z"));
	}
	text = copy("OPENCE-WORKSHOP-LISTS 1\nL\ta\tB\tN\t\t1\n"
		"I\t9\t0\t0\t0\t0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789\n");
	count = ae_steam_lists_parse(text, lists, 8, items, 8, &item_count);
	CHECK(count == 1 && strlen(items[0].title) == sizeof(items[0].title) - 1);
	free(text);

	/* numbers: plain digits only; one that does not fit or is not a number is 0 (an item with no number is left out) */
	text = copy("OPENCE-WORKSHOP-LISTS 1\nL\ta\tB\tN\t\t1\n"
		"I\t12x\t5\t5\t5\tbad id\t\n"
		"I\t-4\t5\t5\t5\tnegative id\t\n"
		"I\t99999999999999999999\t5\t5\t5\ttoo long id\t\n"
		"I\t 6\t5\t5\t5\tspace id\t\n"
		"I\t10\t99999999999999999999\t4294967296\t-1\tbig numbers\t\n"
		"I\t11\t1099511627776\t4294967295\t0x10\tedge\t\n"
		"I\t12\t1099511627777\t7\t8\tover a terabyte\t\n");
	count = ae_steam_lists_parse(text, lists, 8, items, 8, &item_count);
	CHECK(count == 1 && item_count == 3);
	CHECK(items[0].id == 10 && items[0].size == 0 && items[0].updated == 0 && items[0].subscriptions == 0);
	CHECK(items[1].id == 11 && items[1].size == 1099511627776ull && items[1].updated == 4294967295u && items[1].subscriptions == 0);
	CHECK(items[2].id == 12 && items[2].size == 0 && items[2].updated == 7 && items[2].subscriptions == 8);
	free(text);

	/* picture addresses: Steam's picture hosts over https only */
	CHECK(ae_steam_lists_preview_ok("https://images.steamusercontent.com/ugc/1/2/"));
	CHECK(ae_steam_lists_preview_ok("https://steamusercontent.com/x"));
	CHECK(ae_steam_lists_preview_ok("https://cdn.akamaihd.net/x?y=1"));
	CHECK(ae_steam_lists_preview_ok("https://steamcdn-a.akamaihd.net/steamcommunity/public/images/x.jpg"));
	CHECK(ae_steam_lists_preview_ok("https://Community.Steamstatic.com/x"));
	CHECK(!ae_steam_lists_preview_ok(NULL));
	CHECK(!ae_steam_lists_preview_ok(""));
	CHECK(!ae_steam_lists_preview_ok("http://images.steamusercontent.com/x"));
	CHECK(!ae_steam_lists_preview_ok("https://evil.example/x"));
	CHECK(!ae_steam_lists_preview_ok("https://evilsteamusercontent.com/x"));
	CHECK(!ae_steam_lists_preview_ok("https://steamusercontent.com.evil.example/x"));
	CHECK(!ae_steam_lists_preview_ok("https://evil.example/steamusercontent.com"));
	CHECK(!ae_steam_lists_preview_ok("https://steamusercontent.com@evil.example/x"));
	CHECK(!ae_steam_lists_preview_ok("https://steamusercontent.com:8443/x"));
	CHECK(!ae_steam_lists_preview_ok("https://127.0.0.1/x"));
	CHECK(!ae_steam_lists_preview_ok("https://a.steamusercontent.com/x y"));
	CHECK(!ae_steam_lists_preview_ok("https:///x"));
	CHECK(!ae_steam_lists_preview_ok("https://"));
	{
		char url[AE_STEAM_LIST_URL_SIZE + 8];

		memset(url, 'a', sizeof(url));
		memcpy(url, "https://a.steamusercontent.com/", 31);
		url[AE_STEAM_LIST_URL_SIZE - 1] = 0;
		CHECK(ae_steam_lists_preview_ok(url));
		url[AE_STEAM_LIST_URL_SIZE] = 0;
		url[AE_STEAM_LIST_URL_SIZE - 1] = 'a';
		CHECK(!ae_steam_lists_preview_ok(url));
	}
	if (failures)
		return 1;
	printf("ok\n");
	return 0;
}
