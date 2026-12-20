/*
MAP_WIRE_NAMES.H

The names of Halo PC maps (cache version 7: HaloMD's, and retail Halo PC's)
in the game's protocol, the game record's and the advertisement's map name
(map_wire_names.c). This build keeps every Halo PC format map in
custom_maps, as custom_maps\<name>; ChupathingyCE keeps HaloMD's and retail
Halo PC's apart from Custom Edition's and names them maps_md\<name>.md and
maps_pc\<name>.pc in the protocol, a Custom Edition map custom_maps\<name>
(its halo_map_families.h). Ours are sent and read by those names, so the
two builds find each other's maps, and a client that cannot load a version 7
map (OpenCE's) finds none of that name instead of loading one.
*/

#ifndef __MAP_WIRE_NAMES_H
#define __MAP_WIRE_NAMES_H

/* ---------- prototypes/MAP_WIRE_NAMES.C */

/* The protocol's name for the level a host plays, into `wire` (`size`
bytes): custom_maps\<name> of a Halo PC map (`halo_pc_map`: its file is a
version 7 cache) is maps_md\<name>.md, but for one of Halo PC's own maps
(bloodgulch, a10, ...), which stays custom_maps\<name> as ChupathingyCE
names those of either edition; every other level as it is. TRUE if the name
changed. */
boolean map_wire_name_from_level(
	char const *level_name,
	boolean halo_pc_map,
	char *wire,
	long size);

/* The level a protocol name (another machine's: untrusted) names, into
`level_name` (`size` bytes): maps_md\<name>.md and maps_pc\<name>.pc are
custom_maps\<name>, for a plain file name; every other name as it is. TRUE
if the name changed. */
boolean map_wire_name_to_level(
	char const *wire,
	char *level_name,
	long size);

/* A client: the host's game record named its level `wire`, which this
machine plays as `level_name`; what this machine says back about the level
names it as the host did (map_wire_name_for_host). */
void map_wire_name_remember(
	char const *wire,
	char const *level_name);
/* ... the name for the host of a level, into `wire` (`size` bytes): the
host's own, when it is the level remembered, else the level's as it is */
void map_wire_name_for_host(
	char const *level_name,
	char *wire,
	long size);

#endif
