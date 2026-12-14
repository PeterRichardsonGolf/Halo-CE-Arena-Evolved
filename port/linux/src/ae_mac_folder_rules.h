/*
AE_MAC_FOLDER_RULES.H

Where the macOS application keeps its files and how it uses ChupathingyCE's folder beside it. The application's own folder
in Application Support is "Arena Evolved" (the application's name in Finder: port/macos/Info.plist). ChupathingyCE's Mac
application keeps its files in "ChupathingyCE" there. Earlier Arena Evolved releases used that folder too, so one
Mac could hold Arena Evolved's config.toml and saves in it. The pure part: no files, no SDL, no game;
port/linux/tests/ae_mac_folder_rules_test.c.
*/

#ifndef __AE_MAC_FOLDER_RULES_H
#define __AE_MAC_FOLDER_RULES_H

#include <stddef.h>

#define AE_MAC_FOLDER_NAME "Arena Evolved"
#define AE_MAC_CHUPA_FOLDER_NAME "ChupathingyCE"

/* the two folders, <home>/Library/Application Support/<name>: 1 when both fit, else 0 (both empty) */
int ae_mac_folder_paths(const char *home, char *own, size_t own_size, char *chupa, size_t chupa_size);

/* whether a config.toml's text was written by Arena Evolved: it holds one of the settings only Arena Evolved has (the
file lists every setting, a default one commented out) */
int ae_mac_config_written_by_ae(const char *text);

/* whether the first start copies ChupathingyCE's folder's files into Arena Evolved's: Arena Evolved's folder has no
config.toml and the other's holds one that Arena Evolved wrote */
int ae_mac_migration_wanted(int own_has_config, int chupa_has_config, int chupa_config_by_ae);

/* what is copied (never moved, never overwritten) from the folder, names under it: config.toml and the saves folder */
#define AE_MAC_MIGRATED_COUNT 2
extern const char *const ae_mac_migrated_entries[AE_MAC_MIGRATED_COUNT];

/* whether ChupathingyCE's maps folder stands in for the stock maps: Arena Evolved's folder has none and the other has
one (no second extraction of the game's files) */
int ae_mac_chupa_maps_wanted(int own_has_maps, int chupa_has_maps);

/* a data-root name read from ChupathingyCE's folder: "chupa_custom_maps\x" (or '/') is ChupathingyCE's custom_maps\x.
cursor is the path under the data root; the folder's real name, and what follows the name in rest, or NULL when the
path names none of them. Nothing is written there: they are places maps are looked for. */
const char *ae_mac_chupa_read_name(const char *cursor, const char **rest);

#endif
