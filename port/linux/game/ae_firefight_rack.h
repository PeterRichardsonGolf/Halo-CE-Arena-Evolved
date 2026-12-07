/*
AE_FIREFIGHT_RACK.H

The resupply rack of Firefight's ordnance drops, as DEV MODE stages it and as the log tells it (ae_firefight_rack.c). firefight_spawner.c asks
and tells through these three calls, one line each.
*/

#ifndef __AE_FIREFIGHT_RACK_H
#define __AE_FIREFIGHT_RACK_H

#include "math/real_math.h"

/* TRUE while DEV MODE's firefight_spawn_ordnance_drop_rack runs a drop: the drop's first rack, even the game's first drop */
boolean ae_firefight_dev_rack_wanted(void);

/* an ordnance drop's roll said (the rack comes only after the game's first drop, by chance: a drop with none says why) */
void ae_firefight_ordnance_drop_log(long drops_made, int pods, boolean rack_rolled, boolean rack_loaded, boolean first_drop,
	boolean one_weapon_drop, char const *rack_tag);

/* a pod of the drop that is a resupply rack: where it stands, or why it does not */
void ae_firefight_rack_pod_log(short pod, boolean stands, boolean tag_missing, boolean capsule, real_point3d const *position,
	char const *rack_tag);

#endif
