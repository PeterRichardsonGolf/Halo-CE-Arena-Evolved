/*
AE_NET_SEARCH_RULES.H

How often a host answers a game search from one address (pure, no engine includes; unit test:
port/linux/tests/ae_net_search_rules_test.c). Addresses are IPv4 in host byte order, as the host reads them.
*/

#ifndef __AE_NET_SEARCH_RULES_H
#define __AE_NET_SEARCH_RULES_H

#include <stdint.h>

/* A search is a small datagram whose source address can be anyone's, and its answer (the game's advertisement) is many
times its size: answered without a limit, a host could be turned on one address. A search from the internet's
address is answered at most AE_NET_SEARCH_REPLIES_PER_ADDRESS times a second, under AE_NET_SEARCH_REPLIES_PER_SECOND for
all of them. The addresses are kept in AE_NET_SEARCH_REPLY_PLACES places by a hash of the address, and addresses that
share a place in the same second share its count: taking turns with the place never starts it again. A local
network's or internet play's address is answered as ever. */
enum
{
	AE_NET_SEARCH_REPLIES_PER_ADDRESS = 6,
	AE_NET_SEARCH_REPLIES_PER_SECOND = 200,
	AE_NET_SEARCH_REPLY_PLACES = 256
};

struct ae_net_search_replies
{
	unsigned long overall_second;
	int overall;
	struct
	{
		unsigned long second;
		int count;
	} places[AE_NET_SEARCH_REPLY_PLACES];
};

/* whether a search from address (host byte order) in this second (seconds on any steady clock) is answered: 1, counted
against its place and the overall limit, or 0 */
int ae_net_search_reply_allowed(struct ae_net_search_replies *replies, uint32_t address, unsigned long second);

#endif /* __AE_NET_SEARCH_RULES_H */
