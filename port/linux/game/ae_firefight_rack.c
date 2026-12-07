/*
AE_FIREFIGHT_RACK.C

DEV MODE's Firefight rack (a drop as the round's own, with one resupply rack in it even as the game's first) and the log lines that say what a
drop rolled and where its rack stands (ae_firefight_rack.h).
*/

#include "cseries.h"
#include "cseries/errors.h"

#include "ae_firefight_rack.h"
#include "halo_firefight.h"

static boolean dev_rack = FALSE;

boolean ae_firefight_dev_rack_wanted(void)
{
	return dev_rack;
}

void firefight_spawn_ordnance_drop_rack(void)
{
	dev_rack = TRUE;
	firefight_spawn_ordnance_drop(FALSE);
	dev_rack = FALSE;
}

void ae_firefight_ordnance_drop_log(long drops_made, int pods, boolean rack_rolled, boolean rack_loaded, boolean first_drop,
	boolean one_weapon_drop, char const *rack_tag)
{
	error(_error_silent, "firefight: ordnance drop %ld: %d pods, %s (the rack %s %s)", drops_made, pods,
		rack_rolled ? "one the resupply rack" : "no resupply rack", rack_loaded ? "is loaded:" : "is not loaded:", rack_tag);
	if (!rack_rolled)
	{
		error(_error_silent, "firefight: no resupply rack in this drop: %s", first_drop ? "the game's first drop has none" :
			one_weapon_drop ? "a drop of one weapon has none" : "its odds did not roll one");
	}
}

void ae_firefight_rack_pod_log(short pod, boolean stands, boolean tag_missing, boolean capsule, real_point3d const *position,
	char const *rack_tag)
{
	if (stands)
		error(_error_silent, "firefight: the resupply rack %s stands at (%.2f, %.2f, %.2f) for pod %d", rack_tag, position->x,
			position->y, position->z, (int)pod);
	else
		error(_error_silent, "firefight: no resupply rack for pod %d: %s (the pod is the %s)", (int)pod,
			tag_missing ? "the rack's tag is not loaded" : "the rack could not be made", capsule ? "capsule" : "crate");
}
