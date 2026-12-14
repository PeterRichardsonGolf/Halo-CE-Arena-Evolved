/*
AE_MAC_FOLDER.H

The macOS application's folder in Application Support and ChupathingyCE's beside it (ae_mac_folder_rules.h). Files of
ChupathingyCE's folder are read, never written; the first start of a Mac that used Arena Evolved in that folder copies
what is Arena Evolved's into its own.
*/

#ifndef __AE_MAC_FOLDER_H
#define __AE_MAC_FOLDER_H

/* the application's folder, made, for platform_app_folder (a Mac with the application's data in Application Support): its
path in path, and the first start's copy done; 0 when there is no home */
int ae_mac_app_folder(char *path, unsigned long size);

/* the folders for the player's home: 1 when they fit */
int ae_mac_folders(char *own, unsigned long own_size, char *chupa, unsigned long chupa_size);

/* the first start's copy (ae_mac_migration_wanted): config.toml and the saves folder of ChupathingyCE's folder, into
own's, where own has none (never moved: ChupathingyCE keeps its own). Done once a run; the number of files copied */
int ae_mac_folder_migrate(const char *own, const char *chupa);

/* ChupathingyCE's folder, when this Mac has one and Arena Evolved's has no maps folder of its own: its stock maps stand
in (ae_mac_chupa_maps_wanted); the folder to read them from, else NULL */
const char *ae_mac_chupa_maps_folder(void);

/* the folder of ChupathingyCE's a data-root path names ("chupa_custom_maps\..."), with what follows the name in rest;
NULL on anything but a Mac that has the folder */
const char *ae_mac_chupa_read_folder(const char *cursor, char *path, unsigned long size, const char **rest);

#endif
