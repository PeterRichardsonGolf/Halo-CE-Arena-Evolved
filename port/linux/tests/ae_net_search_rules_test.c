/* ae_net_search_rules_test.c: how often a host answers a game search from one address */
#include <stdio.h>
#include <string.h>

#include "../game/ae_net_search_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)
#define ADDRESS(a, b, c, d) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(c) << 8 | (uint32_t)(d))

static struct ae_net_search_replies replies;

static int place_of(uint32_t address)
{
	return (int)((address * 2654435761u) >> 24);
}

static void test_replies(void)
{
	uint32_t first = ADDRESS(203, 0, 113, 7), second = first + 1;
	int answered = 0, query, index;
	int turns[2] = { 0, 0 };

	/* one address in one second: six answers, then none; the next second starts again */
	for (query = 0; query < 40; query++)
		answered += ae_net_search_reply_allowed(&replies, first, 1000);
	CHECK(answered == AE_NET_SEARCH_REPLIES_PER_ADDRESS);
	CHECK(ae_net_search_reply_allowed(&replies, first, 1001) == 1);
	/* a local network's and internet play's address: always answered */
	for (query = 0; query < 500; query++)
		CHECK(ae_net_search_reply_allowed(&replies, ADDRESS(192, 168, 1, 20), 1002) &&
			ae_net_search_reply_allowed(&replies, ADDRESS(100, 64, 3, 4), 1002));
	/* two addresses in one place, taking turns: between them no more than one address's answers */
	while (place_of(second) != place_of(first))
		second++;
	memset(&replies, 0, sizeof(replies));
	for (query = 0; query < 40; query++)
		turns[query % 2] += ae_net_search_reply_allowed(&replies, query % 2 ? second : first, 2000);
	CHECK(turns[0] + turns[1] == AE_NET_SEARCH_REPLIES_PER_ADDRESS);
	/* many addresses, each once: the overall limit holds */
	memset(&replies, 0, sizeof(replies));
	answered = 0;
	for (index = 0; index < 1000; index++)
		answered += ae_net_search_reply_allowed(&replies, ADDRESS(8, 8, index / 256, index % 256), 3000);
	CHECK(answered == AE_NET_SEARCH_REPLIES_PER_SECOND);
	/* (a mutation check: with the limit's count not kept, the first test's answers would all go) */
}

int main(void)
{
	test_replies();
	if (failures)
		return 1;
	printf("ae_net_search_rules_test: ok\n");
	return 0;
}
