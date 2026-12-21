/* AE_NET_DOOR_RULES.C: see ae_net_door_rules.h */

#include "ae_net_door_rules.h"
#include "../include/halo_port_limits.h"

int ae_net_door_address_is_local(uint32_t address)
{
	return address == 0 ||
		(address & 0xFF000000u) == 0x7F000000u ||
		(address & 0xFF000000u) == 0x0A000000u ||
		(address & 0xFFF00000u) == 0xAC100000u ||
		(address & 0xFFFF0000u) == 0xC0A80000u ||
		(address & 0xFFFF0000u) == 0xA9FE0000u;
}

int ae_net_door_address_joins_as_lan(uint32_t address)
{
	return ae_net_door_address_is_local(address) || (address & 0xFFC00000u) == 0x64400000u;
}

int ae_net_door_join_password_refused(uint32_t address, int tunnel, uint32_t real, int has_password, int proven)
{
	if (!has_password || proven)
		return 0;
	if (tunnel)
		return real == 0 || !ae_net_door_address_joins_as_lan(real);
	return !ae_net_door_address_joins_as_lan(address);
}

int ae_net_door_version_refused(unsigned int version, int mcc)
{
	return version != 0 && version < (unsigned int)(mcc ? HALO_PORT_NETWORK_VERSION_OLDEST_MCC :
		HALO_PORT_NETWORK_VERSION_OLDEST);
}
