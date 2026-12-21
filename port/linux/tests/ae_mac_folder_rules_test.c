/* ae_mac_folder_rules.c: the macOS application's own folder, ChupathingyCE's beside it, the first start's copy */
#include <stdio.h>
#include <string.h>

#include "ae_mac_folder_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	char own[256], chupa[256];
	const char *rest = NULL;

	/* the two folders are siblings, and Arena Evolved's is not ChupathingyCE's */
	CHECK(ae_mac_folder_paths("/Users/a", own, sizeof(own), chupa, sizeof(chupa)));
	CHECK(!strcmp(own, "/Users/a/Library/Application Support/Arena Evolved"));
	CHECK(!strcmp(chupa, "/Users/a/Library/Application Support/ChupathingyCE"));
	CHECK(strcmp(own, chupa));
	CHECK(!ae_mac_folder_paths("", own, sizeof(own), chupa, sizeof(chupa)));
	CHECK(!own[0] && !chupa[0]);
	CHECK(!ae_mac_folder_paths(NULL, own, sizeof(own), chupa, sizeof(chupa)));
	{
		char small[20];

		CHECK(!ae_mac_folder_paths("/Users/a", small, sizeof(small), chupa, sizeof(chupa)));
		CHECK(!small[0] && !chupa[0]);
	}

	/* a config.toml Arena Evolved wrote (its rows, commented out or not) against ChupathingyCE's */
	CHECK(ae_mac_config_written_by_ae("[display]\n# arena_menus = true\n"));
	CHECK(ae_mac_config_written_by_ae("config_version = 2\n[display]\narena_menus = false\n"));
	CHECK(ae_mac_config_written_by_ae("[game]\n  #firefight_pack= false\n"));
	CHECK(!ae_mac_config_written_by_ae("[display]\n# fullscreen = true\n# fov = 90\n"));
	/* (a name that only starts with one of them is another setting; a mention in a comment is not a row) */
	CHECK(!ae_mac_config_written_by_ae("# arena_menus_other = 1\n"));
	CHECK(!ae_mac_config_written_by_ae("# the arena_menus row is Arena Evolved's\n"));
	CHECK(ae_mac_config_written_by_ae("# arena_menus_scale = 100\n"));
	CHECK(!ae_mac_config_written_by_ae(""));
	CHECK(!ae_mac_config_written_by_ae(NULL));

	/* the copy: only into a folder with no config of its own, from one Arena Evolved wrote */
	CHECK(ae_mac_migration_wanted(0, 1, 1));
	CHECK(!ae_mac_migration_wanted(1, 1, 1));  /* its own config stays */
	CHECK(!ae_mac_migration_wanted(0, 1, 0));  /* a ChupathingyCE player's file is theirs alone */
	CHECK(!ae_mac_migration_wanted(0, 0, 0));
	CHECK(!ae_mac_migration_wanted(0, 0, 1));

	/* what is copied */
	CHECK(AE_MAC_MIGRATED_COUNT == 2);
	CHECK(!strcmp(ae_mac_migrated_entries[0], "config.toml"));
	CHECK(!strcmp(ae_mac_migrated_entries[1], "saves"));

	/* the stock maps of ChupathingyCE's folder stand in only when there are none of our own */
	CHECK(ae_mac_chupa_maps_wanted(0, 1));
	CHECK(!ae_mac_chupa_maps_wanted(1, 1));
	CHECK(!ae_mac_chupa_maps_wanted(0, 0));
	CHECK(!ae_mac_chupa_maps_wanted(1, 0));

	/* the names read from ChupathingyCE's folder */
	CHECK(!strcmp(ae_mac_chupa_read_name("chupa_custom_maps\\a.map", &rest), "custom_maps"));
	CHECK(!strcmp(rest, "\\a.map"));
	CHECK(!strcmp(ae_mac_chupa_read_name("\\chupa_maps_ce/b.map", &rest), "maps_ce"));
	CHECK(!strcmp(rest, "/b.map"));
	CHECK(!strcmp(ae_mac_chupa_read_name("chupa_maps_md", &rest), "maps_md"));
	CHECK(!strcmp(rest, ""));
	CHECK(!strcmp(ae_mac_chupa_read_name("chupa_maps_pc\\", &rest), "maps_pc"));
	CHECK(!ae_mac_chupa_read_name("chupa_custom_maps2\\a.map", &rest));
	CHECK(!ae_mac_chupa_read_name("custom_maps\\a.map", &rest));
	CHECK(!ae_mac_chupa_read_name("maps\\ui.map", &rest));
	CHECK(!ae_mac_chupa_read_name(NULL, &rest));

	if (failures)
		return 1;
	printf("ae_mac_folder_rules: all checks passed\n");
	return 0;
}
