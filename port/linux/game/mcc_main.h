#ifndef MCC_MAIN_H
#define MCC_MAIN_H
boolean mcc_main_load_failed(char const *name);
boolean mcc_main_network_load_failed(char const *name);
int mcc_main_test_load_fail(char const *name);
/* The same for a Custom Edition map (custom_edition_level_name). */
boolean custom_edition_main_load_failed(char const *name);
boolean custom_edition_main_network_load_failed(char const *name);
boolean mcc_main_map_completed(void);
/* Resolve a script's map_name within the current MCC package. */
boolean mcc_main_script_level_resolve(char const *current, char const *requested, char *next, size_t size);
/* requested: the mission the level's own scripts named with map_name
 * (main_script_map_name), which needs no campaign manifest; NULL for none. */
boolean mcc_main_campaign_won(char const *requested);
#endif
