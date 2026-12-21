/*
HALO_PACKED_MAPS.H

The game's side of the maps packed with zstd on the storage
(port/linux/game/packed_maps.c).
*/

#ifndef __HALO_PACKED_MAPS_H
#define __HALO_PACKED_MAPS_H

/* the Gameplay setting game.pack_maps told to the host when it changes (and
at the start): each frame */
void packed_maps_update(void);
/* a map the game loaded (scenario_tags_load), its file packed if the
setting says so */
void packed_maps_map_loaded(char const *scenario_name);

#endif
