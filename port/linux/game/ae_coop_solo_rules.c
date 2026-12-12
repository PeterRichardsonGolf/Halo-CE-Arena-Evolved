#include "ae_coop_solo_rules.h"

int ae_coop_solo_remote_humans(int count, const int *local, const int *bot)
{
	int index, remote = 0;

	for (index = 0; index < count; index++)
	{
		if (!local[index] && !bot[index])
			remote++;
	}
	return remote;
}

int ae_coop_solo_session(int is_network_coop, int local_humans, int remote_humans)
{
	return is_network_coop && local_humans > 0 && remote_humans == 0;
}
