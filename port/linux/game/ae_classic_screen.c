/*
AE_CLASSIC_SCREEN.C

A screen of the PC menus opened by name (ae_classic_screen.h): the menus' root is set to it for one load of the main
screen shell (menu_tags.c's pc_menus_root_name, which also begins the profile's edit for a settings screen), then
the usual root again.
*/

#include <stdio.h>
#include <string.h>

#include "cseries.h"
#include "cseries/cseries_windows.h"
#include "interface/ui_widget.h"
#include "interface/ui_widget_definitions.h"
#include "tag_files/tag_groups.h"

#include "ae_classic_screen.h"
#include "ae_menus_swap.h"
#include "ae_hooks.h"
#include "ae_news.h"

void platform_log(char const *format, ...);

#define PROFILE_EDIT "main_menu/settings_select/player_setup/player_profile_edit"

static char asked[300];

/* the screens whose widget path is longer than a DEV MODE word: a short name for each */
static struct
{
	char const *name;
	char const *path;
} const named_screens[] =
{
	{ "multiplayer_color", PROFILE_EDIT "/color_edit/color_select_screen" },
	{ "network_setup", PROFILE_EDIT "/network_setup/network_settings_screen" },
	{ "mcc_download", PROFILE_EDIT "/network_setup/mcc_download/screen" },
	{ "mcc_packages", PROFILE_EDIT "/network_setup/mcc_packages/mcc_packages_screen" },
	{ "steam_workshop", PROFILE_EDIT "/network_setup/steam_workshop/steam_workshop_screen" },
	{ "join_game", "main_menu/multiplayer_type_select/join_game/join_game_screen" },
	{ "menus_restart", "main_menu/menus_select/menus_screen" },
	/* the main menu's NEWS window: "news" on the section X opens on, "news_ce" and "news_ae" on that section */
	{ "news", "main_menu/news/news_screen" },
	{ "news_ce", "main_menu/news/news_screen" },
	{ "news_ae", "main_menu/news/news_screen" },
};

char const *ae_classic_screen_root(
	char const *configured)
{
	return asked[0] ? asked : configured;
}

/* whether the PC menus have a widget with the path (as port/assets/menus names it) */
static boolean widget_exists(char const *path)
{
	char name[320];
	long index;

	snprintf(name, sizeof(name), "pc\\%s", path);
	for (index = 0; name[index]; index++)
	{
		if (name[index] == '/')
			name[index] = '\\';
	}
	return tag_loaded(UI_WIDGET_DEFINITION_TAG, name) != NONE;
}

static boolean named_screen_path(char const *page, char *path, size_t size)
{
	size_t index;

	for (index = 0; index < sizeof(named_screens) / sizeof(named_screens[0]); index++)
	{
		if (!strcmp(page, named_screens[index].name))
		{
			snprintf(path, size, "%s", named_screens[index].path);
			return TRUE;
		}
	}
	return FALSE;
}

boolean ae_classic_screen_open(
	char const *page)
{
	static char const *const screens[] = { "ae_settings_page_screen", "ae_settings_group_screen", "ae_settings_screen" };
	char path[300];
	short index;
	boolean found = FALSE;

	if (!page || !page[0])
		return FALSE;
	if (!strcmp(page, "main_menu"))
	{
		path[0] = 0;
		found = TRUE;
	}
	else if (!strcmp(page, "profile"))
	{
		snprintf(path, sizeof(path), PROFILE_EDIT "/player_profile_edit_screen");
		found = widget_exists(path);
	}
	else if (named_screen_path(page, path, sizeof(path)))
		found = widget_exists(path);
	else if (!strncmp(page, "main_menu/", 10))
	{
		snprintf(path, sizeof(path), "%s", page);
		found = widget_exists(path);
	}
	else
	{
		for (index = 0; !found && index < (short)(sizeof(screens) / sizeof(screens[0])); index++)
		{
			snprintf(path, sizeof(path), PROFILE_EDIT "/%s/%s", page, screens[index]);
			found = widget_exists(path);
		}
	}
	if (!found)
	{
		platform_log("classic screen: no screen \"%s\"", page);
		return FALSE;
	}
	if (!strcmp(page, "news"))
		ae_news_open_on();
	else if (!strcmp(page, "news_ce"))
		ae_news_section_set(AE_NEWS_CE);
	else if (!strcmp(page, "news_ae"))
		ae_news_section_set(AE_NEWS_AE);
	/* (AE's screens closed and its main menu kept away, as for a test screen) */
	ae_ui_classic_prepare();
	if (!strcmp(page, "menus_restart"))
		ae_menus_swap_stage_restart();
	snprintf(asked, sizeof(asked), "%s", path);
	/* (pc_menus_root_name reads it as it does debug.menu_open) */
	main_screen_shell_load();
	asked[0] = 0;
	platform_log("classic screen: %s open", page);
	return TRUE;
}
