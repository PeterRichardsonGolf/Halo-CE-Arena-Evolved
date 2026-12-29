/*
AE_NET_DOOR.C

A host's door by where a machine comes from and which network version it speaks (ae_net_door_rules.h): the engine's
side, called by network_game_server_accept_client_machine_into_game, the join request's handler and the MCC
admission's frame.
*/

#include <stdio.h>

#include "cseries.h"
#include "networking/network_game_protocol.h"
#include "networking/network_messages.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_client_manager.h"
#include "halo_port_limits.h"
#include "ae_net_door_rules.h"
#include "ae_net_flow_rules.h"
#include "../src/port_config.h"

/* port/linux/src/p2p.c's: whether the game hosted has a password */
int p2p_hosting_has_password(void);
int halo_server_mode(void);
/* port/linux/game/ae_net_flow.c's: whether an address is a tunnel agent's (server.tunnel_addresses) */
int ae_net_flow_address_is_tunnel(unsigned long address);
/* port/linux/game/mcc_cache.c's, network_server_manager.c's */
boolean mcc_level_name(char const *name);
boolean network_game_server_drop_machine(long machine_index, short rejection_code);

/* whether a machine at this address (host byte order) is refused for the game's password, with the rejection code to
send it (_rejection_code_bad_password): the game has one and the machine came from the internet straight to the
game's port, not through the invite. real_address is the machine's real address where the connection's is a
tunnel agent's (0: not known). The refusal is logged */
int ae_net_door_password_refused(unsigned long address, unsigned long real_address, short *code)
{
	int tunnel = ae_net_flow_address_is_tunnel(address);

	if (!ae_net_door_join_password_refused((uint32_t)address, tunnel, (uint32_t)real_address,
		p2p_hosting_has_password(), 0))
	{
		return 0;
	}
	network_event("refusing a machine @ %lu.%lu.%lu.%lu: the game has a password, and the machine did not come through its "
		"invite", (address >> 24) & 0xFF, (address >> 16) & 0xFF, (address >> 8) & 0xFF, address & 0xFF);
	/* (a tunnel agent's join on a server whose setting is "auto": the advice, once a run; an explicit list said it at start) */
	if (tunnel && halo_server_mode() && ae_flow_tunnel_setting_is_auto(config_string("server.tunnel_addresses")) &&
		config_string("server.password")[0])
	{
		static int advised;

		if (!advised)
		{
			advised = 1;
			network_event("server.password with server.tunnel_addresses: players through the tunnel cannot prove the "
				"password and are refused; give passworded servers a direct port.");
		}
	}
	*code = _rejection_code_bad_password;
	return 1;
}

/* the version a join request says (halo_port_join_version_to_say), or the one debug.net_join_version names, for a
test of a host's door with a machine of another version */
unsigned int ae_net_door_join_version(unsigned int advertised)
{
	long chosen = config_integer("debug.net_join_version");

	return chosen > 0 && chosen <= 0xFFFF ? (unsigned int)chosen :
		halo_port_join_version_to_say(advertised, global_network_game_server_get() != NULL);
}

/* the network version each machine's join request said (0: not told), by machine index */
static unsigned short machine_versions[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
/* the version of the join request being handled, for the accept that follows it */
static unsigned short pending_version;

/* the version machine_index's join request said (0: not told, or the host's own machine): ae_net_kinds.c */
unsigned int ae_net_door_machine_version(long machine_index)
{
	return machine_index >= 0 && machine_index < HALO_PORT_MAXIMUM_NETWORK_MACHINES ? machine_versions[machine_index] : 0;
}

void ae_net_door_version_heard(unsigned int version)
{
	pending_version = (unsigned short)version;
}

/* whether the machine being accepted at this index speaks a version the game on the host's map takes (an MCC map: 44
and up): the refusal is the rejection code that says to update, and is logged. Keeps the version for the machine */
int ae_net_door_version_refused_now(long machine_index, short *code)
{
	struct network_game const *game = network_game_get_game();
	int mcc = game && mcc_level_name(game->map.name);
	unsigned short version = pending_version;

	pending_version = 0;
	if (machine_index >= 0 && machine_index < HALO_PORT_MAXIMUM_NETWORK_MACHINES)
		machine_versions[machine_index] = 0;
	if (ae_net_door_version_refused(version, mcc))
	{
		network_event("refusing a machine: its network version is %u, and %s takes %u and up", (unsigned)version,
			mcc ? "a game on an MCC map" : "this game",
			(unsigned)(mcc ? HALO_PORT_NETWORK_VERSION_OLDEST_MCC : HALO_PORT_NETWORK_VERSION_OLDEST));
		*code = _rejection_code_version_too_old;
		return 1;
	}
	if (machine_index >= 0 && machine_index < HALO_PORT_MAXIMUM_NETWORK_MACHINES)
		machine_versions[machine_index] = version;
	return 0;
}

/* each frame while the host's map is an MCC map: a machine that joined at a version below the MCC minimum (the game was
not on an MCC map then) is dropped with the rejection code that says to update, and the reason logged */
void ae_net_door_versions_frame(void)
{
	long index;

	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_MACHINES; index++)
	{
		if (ae_net_door_version_refused(machine_versions[index], 1))
		{
			unsigned short version = machine_versions[index];

			machine_versions[index] = 0;
			/* (the host's own machine is never dropped: the engine says so) */
			if (network_game_server_drop_machine(index, _rejection_code_version_too_old))
				network_event("dropping machine #%ld: its network version is %u, and a game on an MCC map takes %u and up",
					index, (unsigned)version, (unsigned)HALO_PORT_NETWORK_VERSION_OLDEST_MCC);
		}
	}
}
