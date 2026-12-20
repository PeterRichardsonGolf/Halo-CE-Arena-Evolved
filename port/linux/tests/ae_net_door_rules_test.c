/* ae_net_door_rules_test.c: the addresses a host's door takes as a local network's, and a game with a password's refusals */
#include <stdio.h>

#include "../game/ae_net_door_rules.h"
#include "../include/halo_port_limits.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)
#define ADDRESS(a, b, c, d) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(c) << 8 | (uint32_t)(d))

/* each kind of join, as the host sees its address */
static const struct
{
	const char *kind;
	uint32_t address;
	int from_internet;
} joins[] =
{
	{ "the host's own machine", ADDRESS(127, 0, 0, 1), 0 },
	{ "a copy on a loopback alias", ADDRESS(127, 0, 0, 3), 0 },
	{ "system link on a home network", ADDRESS(192, 168, 1, 20), 0 },
	{ "system link on an office network", ADDRESS(10, 1, 2, 3), 0 },
	{ "system link on a 172.16/12 network", ADDRESS(172, 20, 0, 5), 0 },
	{ "system link over link-local", ADDRESS(169, 254, 3, 4), 0 },
	{ "internet play (its peer's stand-in)", ADDRESS(100, 64, 18, 77), 0 },
	{ "a Tailscale network's", ADDRESS(100, 100, 1, 2), 0 },
	{ "a join by address from the internet", ADDRESS(203, 0, 113, 7), 1 },
	{ "a rejoin by address from the internet", ADDRESS(198, 51, 100, 2), 1 },
	{ "just past 100.64/10", ADDRESS(100, 128, 0, 1), 1 },
	{ "just below 100.64/10", ADDRESS(100, 63, 255, 255), 1 },
};

int main(void)
{
	unsigned index;

	CHECK(ae_net_door_address_is_local(0) && ae_net_door_address_is_local(ADDRESS(127, 0, 0, 3)));
	CHECK(ae_net_door_address_is_local(ADDRESS(172, 31, 255, 254)) && !ae_net_door_address_is_local(ADDRESS(172, 32, 0, 0)));
	CHECK(!ae_net_door_address_is_local(ADDRESS(172, 15, 255, 255)) && !ae_net_door_address_is_local(ADDRESS(192, 169, 1, 1)));
	CHECK(!ae_net_door_address_is_local(ADDRESS(169, 253, 0, 1)) && !ae_net_door_address_is_local(ADDRESS(11, 0, 0, 1)));
	CHECK(!ae_net_door_address_is_local(ADDRESS(100, 64, 0, 1)) && ae_net_door_address_joins_as_lan(ADDRESS(100, 127, 255, 254)));
	CHECK(!ae_net_door_address_joins_as_lan(ADDRESS(100, 128, 0, 0)) && !ae_net_door_address_joins_as_lan(ADDRESS(8, 8, 8, 8)));
	CHECK(!ae_net_door_address_joins_as_lan(ADDRESS(255, 255, 255, 255)));
	for (index = 0; index < sizeof(joins) / sizeof(joins[0]); index++)
	{
		/* a game without a password: every join as ever; with one: only the internet's, straight to the port */
		if (ae_net_door_join_password_refused(joins[index].address, 0, 0, 0, 0))
		{
			printf("FAIL: %s refused without a password\n", joins[index].kind);
			failures++;
		}
		if (ae_net_door_join_password_refused(joins[index].address, 0, 0, 1, 0) != joins[index].from_internet)
		{
			printf("FAIL: %s wrong with a password\n", joins[index].kind);
			failures++;
		}
	}
	CHECK(ae_net_door_join_password_refused(ADDRESS(203, 0, 113, 7), 0, 0, 2, 0) &&
		!ae_net_door_join_password_refused(0, 0, 0, 1, 0));
	/* a correct password is admitted on every path */
	for (index = 0; index < sizeof(joins) / sizeof(joins[0]); index++)
		CHECK(!ae_net_door_join_password_refused(joins[index].address, 0, 0, 1, 1) &&
			!ae_net_door_join_password_refused(joins[index].address, 1, 0, 1, 1));
	/* a connection from a tunnel agent (every player comes from it): the real address decides, whatever the agent's own
	address is; unknown, it is the internet's */
	CHECK(ae_net_door_join_password_refused(ADDRESS(127, 0, 0, 1), 1, ADDRESS(203, 0, 113, 7), 1, 0));
	CHECK(ae_net_door_join_password_refused(ADDRESS(198, 51, 100, 9), 1, ADDRESS(203, 0, 113, 7), 1, 0));
	CHECK(!ae_net_door_join_password_refused(ADDRESS(198, 51, 100, 9), 1, ADDRESS(192, 168, 1, 20), 1, 0));
	CHECK(!ae_net_door_join_password_refused(ADDRESS(127, 0, 0, 1), 1, ADDRESS(10, 1, 2, 3), 1, 0));
	CHECK(ae_net_door_join_password_refused(ADDRESS(127, 0, 0, 1), 1, 0, 1, 0));
	CHECK(ae_net_door_join_password_refused(ADDRESS(198, 51, 100, 9), 1, 0, 1, 0));
	CHECK(!ae_net_door_join_password_refused(ADDRESS(127, 0, 0, 1), 1, 0, 0, 0));
	/* the network version a game takes: 43 where the map is not MCC's, 44 always, an unknown one taken, 42 never */
	CHECK(!ae_net_door_version_refused(43, 0) && ae_net_door_version_refused(43, 1));
	CHECK(!ae_net_door_version_refused(44, 0) && !ae_net_door_version_refused(44, 1));
	CHECK(!ae_net_door_version_refused(0, 1) && !ae_net_door_version_refused(45, 1));
	CHECK(ae_net_door_version_refused(42, 0) && ae_net_door_version_refused(42, 1));
	if (failures)
		return 1;
	printf("ae_net_door_rules_test: ok\n");
	return 0;
}
