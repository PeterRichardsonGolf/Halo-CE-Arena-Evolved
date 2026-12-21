/*
AE_NET_SEARCH.C

How often the host answers a game search from one address (ae_net_search_rules.h): the engine's side, called by
network_game_server_handle_message_client_broadcast_game_search.
*/

#include "cseries.h"
#include "ae_net_search_rules.h"

unsigned long system_milliseconds(void);

static struct ae_net_search_replies search_replies;

/* whether a game search from this address (host byte order) that is answered directly is answered now: at most a few
times a second each address, under a limit for all of them (ae_net_search_rules.h) */
int ae_net_search_answered(unsigned long address)
{
	return ae_net_search_reply_allowed(&search_replies, (uint32_t)address, system_milliseconds() / 1000);
}
