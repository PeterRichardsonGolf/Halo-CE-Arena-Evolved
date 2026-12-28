/*
AE_NET_KINDS.C

Arena Evolved's own distributed message kinds are 200 to 220 (network_distributed.h): OpenCE's network version 46
gives 108 to 112 to its lobby. A machine that joined at a version before 46 (an Arena Evolved build before
1.0.0-rc14) numbers Arena Evolved's kinds from 108 instead: each distributed message to it has its kind moved down,
and each from it up, and a replay recorded before version 46 is read the same way.
*/

#include "cseries.h"
#include "bungie_net/common/message_header.h"
#include "networking/network_game_globals.h"
#include "halo_port_limits.h"
#include "ae_net_kinds.h"

/* (ae_net_door.c: the version a client machine's join request said, 0 for none; network_client_manager.c: the
version this machine's join request said to its host) */
unsigned int ae_net_door_machine_version(long machine_index);
unsigned int ae_network_game_client_join_version(void);

/* (a distributed message's header: the transport's, then the kind) */
struct ae_net_kinds_header
{
	message_header header;
	unsigned char kind;
};

static int replay_legacy = -1;

static int version_legacy(unsigned int version)
{
	return version && HALO_PORT_JOIN_VERSION(version) < AE_NET_KINDS_VERSION;
}

int ae_net_kinds_legacy(long machine_index)
{
	if (machine_index == NONE)
	{
		if (replay_legacy >= 0)
			return replay_legacy;
		/* (a host's own machine numbers as this build does) */
		if (global_network_game_server_get())
			return 0;
		return version_legacy(ae_network_game_client_join_version());
	}
	return version_legacy(ae_net_door_machine_version(machine_index));
}

void ae_net_kinds_message_out(void *message, unsigned short size, int legacy)
{
	struct ae_net_kinds_header *header = (struct ae_net_kinds_header *)message;

	if (!legacy || !message || size < sizeof(*header) || GET_MESSAGE_TYPE(header->header) != 2)
		return;
	header->kind = ae_net_kind_out(header->kind, legacy);
}

void const *ae_net_kinds_message_in(long machine_index, void const *message, unsigned short size, void *buffer,
	unsigned long buffer_size)
{
	struct ae_net_kinds_header const *header = (struct ae_net_kinds_header const *)message;
	unsigned char kind;

	if (!message || size < sizeof(*header) || size > buffer_size)
		return message;
	kind = ae_net_kind_in(header->kind, ae_net_kinds_legacy(machine_index));
	if (kind == header->kind)
		return message;
	csmemcpy(buffer, message, size);
	((struct ae_net_kinds_header *)buffer)->kind = kind;
	return buffer;
}

void ae_net_kinds_replay(int legacy)
{
	replay_legacy = legacy;
}
