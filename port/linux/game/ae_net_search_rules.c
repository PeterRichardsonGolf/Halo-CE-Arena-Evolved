/* AE_NET_SEARCH_RULES.C: see ae_net_search_rules.h */

#include "ae_net_search_rules.h"
#include "ae_net_door_rules.h"

int ae_net_search_reply_allowed(struct ae_net_search_replies *replies, uint32_t address, unsigned long second)
{
	uint32_t place;

	if (ae_net_door_address_joins_as_lan(address))
		return 1;
	if (second != replies->overall_second)
	{
		replies->overall_second = second;
		replies->overall = 0;
	}
	if (replies->overall >= AE_NET_SEARCH_REPLIES_PER_SECOND)
		return 0;
	place = (address * 2654435761u) >> 24;
	/* (a new second starts the place again; within one, another address in the place counts against it too) */
	if (replies->places[place].second != second)
	{
		replies->places[place].second = second;
		replies->places[place].count = 0;
	}
	if (replies->places[place].count >= AE_NET_SEARCH_REPLIES_PER_ADDRESS)
		return 0;
	replies->places[place].count++;
	replies->overall++;
	return 1;
}
