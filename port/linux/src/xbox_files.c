/*
XBOX_FILES.C

Win32 file API for the Linux build, over POSIX descriptors.

Xbox paths are translated below two roots. d:\ is the data root, the
directory holding the game's maps/ folder: paths.data (port_config.c), else the current
directory when it has maps/, else assets/ in the current directory or two
levels above the executable (the repository root for build/linux/halo).
h:\ is the configured or detected Halo Custom Edition install, if any
(its maps folder holds the resource maps Custom Edition maps need, and more
maps).
d:\maps and d:\custom_maps are the folders game.maps.path and
game.custom_maps.path name, when they name one (a relative one under the
data root), read once, at the first path translated.
Every other drive letter X:\ is the subdirectory X/ of the save root (z:\ holds the persistent cache and saves,
u:\ user data, t:\ title data): paths.saves, else
$XDG_DATA_HOME/halo-linux or ~/.local/share/halo-linux, %APPDATA%/halo on
Windows (Arena Evolved's: not ChupathingyCE's own folder, save_folder.c).
Path components are matched case-insensitively, like the Xbox's FATX
volumes.

The game's own folders are beside them (port_folders.h): data/ in the data
root, cache/ and private/ in the save root (platform_folder). The game's
log, d:\debug.txt (and debug.old.txt), and crashes/ are in the logs
folder, which in Arena Evolved is the data root itself unless paths.logs
says otherwise.
*/

#include "platform.h"
#include "posix.h"
#include "port_config.h"
#include "ae_mcc.h" /* AE hook */
#include "steam_workshop.h"
#include "mcc_local_package.h"
#include "ae_extras.h" /* AE hook */
#include "../game/ae_map_list_gate.h" /* AE hook */
#include "port_folders.h"
#include "ae_mac_folder.h" /* AE hook */
#include "server_mode.h"
#include "steam_workshop.h"
#include "mcc_local_package.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

/* ---------- paths */

/* whether the file system tells names apart by case (else a name not there
as it is spelt is not there in any spelling) */
#if defined(HALO_SWITCH) || defined(_WIN32)
#define FILE_SYSTEM_HAS_CASE 0
#else
#define FILE_SYSTEM_HAS_CASE 1
#endif

static BOOL directory_exists(const char *path)
{
	struct posix_file_information information;

	return posix_stat(path, &information) == 0;
}

/* whether directory has a maps folder, in any case */
static BOOL has_maps(const char *directory)
{
	char on_disk[256];

	return directory_exists(directory) &&
		posix_find_entry_case_insensitive(directory, "maps", on_disk, sizeof(on_disk));
}

#ifdef HALO_64BIT
char platform_log_path[MAX_PATH];
#endif

/* whether directory's maps folder holds the Xbox maps' ui.map, in any case */
static BOOL has_xbox_maps(const char *directory)
{
	char on_disk[256], maps[MAX_PATH];

	if (!has_maps(directory) || !posix_find_entry_case_insensitive(directory, "maps", on_disk, sizeof(on_disk)))
		return FALSE;
	snprintf(maps, sizeof(maps), "%s/%s", directory, on_disk);
	return posix_find_entry_case_insensitive(maps, "ui.map", on_disk, sizeof(on_disk));
}

static void trim_separators(char *path)
{
	while (strlen(path) > 1 && path[strlen(path) - 1] == '/')
		path[strlen(path) - 1] = '\0';
}

const char *platform_data_root(void)
{
	static char root[MAX_PATH];

	if (!root[0])
	{
		const char *environment = config_string("paths.data");

		if (*environment)
		{
			snprintf(root, sizeof(root), "%s", environment);
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
			/* a folder chosen for the game (paths.data; the macOS app's game
			folder, port/macos/host/host_game_folder_macos.c) that has no
			Xbox maps yet, or only an empty maps folder: the first start's
			offer to copy them out of a disc image, into it */
			if (directory_exists(root) && !has_xbox_maps(root) && !halo_server_mode())
				platform_offer_game_data(root);
#endif
		}
		else if (has_maps("."))
		{
			snprintf(root, sizeof(root), ".");
		}
		else
		{
			char executable[MAX_PATH];
			char executable_directory[MAX_PATH] = "";
#ifdef __APPLE__
			uint32_t ex_size = sizeof(executable);
			ssize_t length = _NSGetExecutablePath(executable, &ex_size) == 0 ? (ssize_t)strlen(executable) : -1;
#else
			ssize_t length = readlink("/proc/self/exe", executable, sizeof(executable) - 1);
#endif

			if (length > 0)
			{
				char *slash;

				executable[length] = '\0';
				snprintf(executable_directory, sizeof(executable_directory), "%s", executable);
				slash = strrchr(executable_directory, '/');
				if (slash)
					*slash = '\0';
			}
			snprintf(root, sizeof(root), ".");
			if (executable_directory[0] && has_maps(executable_directory))
			{
				/* next to the executable, where the desktop ports' first start
				extracts it (platform_offer_game_data) */
				snprintf(root, sizeof(root), "%s", executable_directory);
			}
			else if (has_maps("assets"))
			{
				snprintf(root, sizeof(root), "assets");
			}
			else if (length > 0)
			{
				/* <repository>/build/linux/halo -> <repository>/assets */
				char *slash;
				int level;

				executable[length] = '\0';
#ifdef __APPLE__
				/* ... and <repository>/build/macos/ArenaEvolved.app/Contents/MacOS/halo:
				the nearest assets folder up to five levels up */
				for (level = 0; level < 6 && (slash = strrchr(executable, '/')); level++)
				{
					char test_assets[MAX_PATH];

					*slash = '\0';
					snprintf(test_assets, sizeof(test_assets), "%s/assets", executable);
					if (has_maps(test_assets))
					{
						snprintf(root, sizeof(root), "%s", test_assets);
						break;
					}
				}
#else
				for (level = 0; level < 3 && (slash = strrchr(executable, '/')); level++)
					*slash = '\0';
				if (level == 3 && strlen(executable) + sizeof("/assets") <= sizeof(executable))
				{
					strcat(executable, "/assets");
					if (has_maps(executable))
						snprintf(root, sizeof(root), "%s", executable);
				}
#endif
			}
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
			{
				/* (the macOS application's data goes in its folder in
				Application Support, not in the application, and an
				AppImage's in the save root's place: port_config.c) */
				char app_folder[MAX_PATH];
				const char *destination = platform_app_folder(app_folder, sizeof(app_folder))
					? app_folder : executable_directory;

				if (!has_maps(root) && destination[0] && has_maps(destination))
					snprintf(root, sizeof(root), "%s", destination);
				/* (ChupathingyCE's folder on a Mac has the stock maps: read from there, no second extraction) */
				else if (!has_maps(root) && destination == app_folder && ae_mac_chupa_maps_folder()) snprintf(root, sizeof(root), "%s", destination); /* AE hook */
				/* (a dedicated server asks nobody: it says what is missing and
				stops, server_mode.c) */
				else if (!has_maps(root) && destination[0] && !halo_server_mode() &&
					(ae_mcc_first_start_maps(destination) || platform_offer_game_data(destination)) && has_maps(destination)) /* AE hook */
				{
					snprintf(root, sizeof(root), "%s", destination);
				}
				/* (with no maps anywhere, the log still goes where it can
				be written) */
				else if (!has_maps(root) && destination == app_folder)
					snprintf(root, sizeof(root), "%s", destination);
			}
#endif
			if (!has_maps(root))
				platform_log("no maps/ folder found; set paths.data in config.toml to the folder that holds maps/");
		}
		trim_separators(root);
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
		posix_mcc_share_set_maps(mcc_local_maps_override());
#endif
		/* (the logs folder first, the log's place: "logs folder: ...", the
		game's log, debug.txt, in it) */
		platform_folder(_port_folder_logs);
		platform_log("data root: %s", root);
		ae_extras_copy(root); /* AE hook */
	}
	return root;
}

/* creates every missing directory along path */
static void make_directories(const char *path)
{
	char partial[MAX_PATH];
	unsigned long index;

	snprintf(partial, sizeof(partial), "%s", path);
	for (index = 1; partial[index]; index++)
	{
		/* (Windows' separators too, but not a drive's: C:\) */
		if ((partial[index] == '/' || partial[index] == '\\') && partial[index - 1] != ':')
		{
			char separator = partial[index];

			partial[index] = '\0';
			if (!directory_exists(partial))
				posix_make_directory(partial);
			partial[index] = separator;
		}
	}
	if (!directory_exists(partial))
		posix_make_directory(partial);
}

/* ---------- the game's own folders */

const char *platform_folder(enum port_folder folder)
{
	static char paths[k_port_folder_count][MAX_PATH];
	char path[MAX_PATH];
	const char *override = "";

	if ((int)folder < 0 || (int)folder >= k_port_folder_count)
		return ".";
	if (paths[folder][0])
		return paths[folder];
	if (folder == _port_folder_logs)
		override = config_string("paths.logs");
	/* (Arena Evolved: the log, debug.txt, and crashes/ stay in the data root
	itself, where its tests and tools read them; paths.logs moves them) */
	if (folder == _port_folder_logs && !*override) override = platform_data_root(); /* AE hook */
	else if (folder == _port_folder_cache)
		override = config_string("paths.cache");
	if (!port_folder_path(folder, override, platform_data_root(),
			port_folder_in_save_root(folder) ? platform_save_root() : "", path, sizeof(path)))
	{
		snprintf(path, sizeof(path), "%s", port_folder_name(folder));
	}
	make_directories(path);
#ifdef HALO_64BIT
	/* the platform layer's log goes to the game's (xbox_kernel.c) */
	if (folder == _port_folder_logs)
		snprintf(platform_log_path, sizeof(platform_log_path), "%s/debug.txt", path);
#endif
	/* (the first caller's: they are the same) */
	if (!paths[folder][0])
	{
		snprintf(paths[folder], sizeof(paths[folder]), "%s", path);
		platform_log("%s folder: %s", port_folder_name(folder), path);
	}
	return paths[folder];
}

/* the executable's folder, without its separator; 0 when it is not known */
static int executable_folder(char *path, unsigned long size)
{
	char executable[MAX_PATH];
	char *slash;
#ifdef __APPLE__
	uint32_t executable_size = sizeof(executable);
	ssize_t length = _NSGetExecutablePath(executable, &executable_size) == 0 ? (ssize_t)strlen(executable) : -1;
#else
	ssize_t length = readlink("/proc/self/exe", executable, sizeof(executable) - 1);
#endif

	if (length <= 0)
		return 0;
	executable[length] = '\0';
	slash = strrchr(executable, '/');
#ifdef _WIN32
	if (!slash || (strrchr(executable, '\\') && strrchr(executable, '\\') > slash))
		slash = strrchr(executable, '\\');
#endif
	if (!slash)
		return 0;
	*slash = '\0';
	snprintf(path, (size_t)size, "%s", executable);
	return 1;
}

int platform_logs_folder_early(char *path, unsigned long size)
{
	const char *logs = config_string("paths.logs");
	const char *data = config_string("paths.data");
	char folder[MAX_PATH];

	if (*logs)
		snprintf(path, (size_t)size, "%s", logs);
	/* (where platform_data_root looks, without asking the player anything) */
	else if (*data)
		snprintf(path, (size_t)size, "%s/logs", data);
	else if (has_maps("."))
		snprintf(path, (size_t)size, "logs");
	else if (executable_folder(folder, sizeof(folder)) && has_maps(folder))
		snprintf(path, (size_t)size, "%s/logs", folder);
	else if (has_maps("assets"))
		snprintf(path, (size_t)size, "assets/logs");
#ifndef HALO_ANDROID
	else if (platform_app_folder(folder, sizeof(folder)))
		snprintf(path, (size_t)size, "%s/logs", folder);
#endif
	/* (where the first start puts the maps: platform_offer_game_data) */
	else if (executable_folder(folder, sizeof(folder)))
		snprintf(path, (size_t)size, "%s/logs", folder);
	else
		return 0;
	trim_separators(path);
	make_directories(path);
	return 1;
}

#ifdef __APPLE__
/* whether this Mac has saves in the folder the game used before the
application had its own (~/.local/share/halo-linux) */
static BOOL saves_exist(const char *home)
{
	char path[MAX_PATH];

	snprintf(path, sizeof(path), "%s/.local/share/halo-linux", home);
	return directory_exists(path);
}
#endif


const char *platform_save_root(void)
{
	static char root[MAX_PATH];

	if (!root[0])
	{
		const char *environment = config_string("paths.saves");
		const char *data_home = getenv("XDG_DATA_HOME");
		const char *home = getenv("HOME");

		if (*environment)
			snprintf(root, sizeof(root), "%s", environment);
#ifdef __APPLE__
		/* the macOS application keeps everything in its folder in
		Application Support (platform_app_folder), unless this Mac has saves
		from before (and its player key: browser.c), in the folder below */
		else if (platform_app_folder(root, sizeof(root)) &&
			!(home && *home && saves_exist(home)))
		{
			strncat(root, "/saves", sizeof(root) - strlen(root) - 1);
		}
#endif
#ifdef _WIN32
		/* the Windows build (port/windows) keeps saves in the roaming
		application data folder */
		else if (getenv("APPDATA") && *getenv("APPDATA"))
			snprintf(root, sizeof(root), "%s/halo", getenv("APPDATA"));
#endif
		else if (data_home && *data_home)
			snprintf(root, sizeof(root), "%s/halo-linux", data_home);
		else if (home && *home)
			snprintf(root, sizeof(root), "%s/.local/share/halo-linux", home);
		else
			snprintf(root, sizeof(root), "%s", platform_data_root());
		trim_separators(root);
		make_directories(root);
		platform_log("save root: %s", root);
	}
	return root;
}

/* whether an Xbox path is the game's log, d:\debug.txt or d:\debug.old.txt
(errors.c), which is in logs/: its name, or NULL */
static const char *log_file_name(const char *xbox_path)
{
	static const char *const names[] = { "debug.txt", "debug.old.txt" };
	const char *name = xbox_path;
	unsigned long index;

	if ((name[0] != 'd' && name[0] != 'D') || name[1] != ':')
		return NULL;
	name += 2;
	while (*name == '\\' || *name == '/')
		name++;
	for (index = 0; index < sizeof(names) / sizeof(*names); index++)
	{
		const char *a = name, *b = names[index];

		while (*a && tolower((unsigned char)*a) == *b)
		{
			a++;
			b++;
		}
		if (!*a && !*b)
			return names[index];
	}
	return NULL;
}

/* append a component with its on-disk spelling (Wine preserves case) */
static int custom_edition_child(char *path, const char *name, int directory)
{
	struct posix_file_information information;
	char entry[256];
	size_t length = strlen(path);

	if (!posix_find_entry_case_insensitive(path, name, entry, sizeof(entry)) ||
		length + 1 + strlen(entry) >= MAX_PATH)
		return 0;
	path[length] = '/';
	strcpy(path + length + 1, entry);
	if (posix_stat(path, &information))
		return 0;
	return ((information.flags & _posix_file_is_directory) != 0) == directory;
}

static int custom_edition_install(const char *root, int automatic)
{
	char path[MAX_PATH];

	if (!root[0] || strlen(root) >= sizeof(path))
		return 0;
	/* An explicit path can name a maps-only installation. */
	if (automatic)
	{
		strcpy(path, root);
		if (!custom_edition_child(path, "haloce.exe", 0))
			return 0;
	}
	strcpy(path, root);
	return custom_edition_child(path, "maps", 1);
}

#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
static int custom_edition_in_program_files(char *root)
{
	return custom_edition_child(root, "Microsoft Games", 1) &&
		custom_edition_child(root, "Halo Custom Edition", 1) && custom_edition_install(root, 1);
}

#ifdef _WIN32
static int custom_edition_absolute_path(const char *path)
{
	return path && isalpha((unsigned char)path[0]) && path[1] == ':' && (path[2] == '\\' || path[2] == '/');
}
#endif

static int custom_edition_discover(char *root)
{
#ifdef _WIN32
	const char *programs[] = { getenv("ProgramFiles(x86)"), getenv("ProgramFiles"), getenv("ProgramW6432") };
	int view;
	size_t index;

	for (view = 32; view <= 64; view += 32)
	{
		if (win32_custom_edition_root(view, root, MAX_PATH) && custom_edition_absolute_path(root) &&
			custom_edition_install(root, 1))
			return 1;
	}
	for (index = 0; index < sizeof(programs) / sizeof(programs[0]); index++)
	{
		if (!custom_edition_absolute_path(programs[index]) || strlen(programs[index]) >= MAX_PATH)
			continue;
		strcpy(root, programs[index]);
		if (custom_edition_in_program_files(root))
			return 1;
	}
#else
	const char *prefixes[] = { getenv("WINEPREFIX"), getenv("HOME") };
	const char *programs[] = { "Program Files (x86)", "Program Files" };
	size_t prefix, index;

	for (prefix = 0; prefix < sizeof(prefixes) / sizeof(prefixes[0]); prefix++)
	{
		if (!prefixes[prefix] || prefixes[prefix][0] != '/' || strlen(prefixes[prefix]) >= MAX_PATH)
			continue;
		for (index = 0; index < sizeof(programs) / sizeof(programs[0]); index++)
		{
			strcpy(root, prefixes[prefix]);
			trim_separators(root);
			if ((!prefix || custom_edition_child(root, ".wine", 1)) &&
				custom_edition_child(root, "drive_c", 1) && custom_edition_child(root, programs[index], 1) &&
				custom_edition_in_program_files(root))
				return 1;
		}
	}
#endif
	return 0;
}
#endif

const char *platform_custom_edition_root(void)
{
	static char root[MAX_PATH];
	static int found;

	if (!found)
	{
		const char *setting = config_string("paths.custom_edition");

		if (setting[0])
		{
			if (custom_edition_install(setting, 0))
				strcpy(root, setting);
			else
				platform_log("Halo Custom Edition: cannot find a maps folder in paths.custom_edition (%s)", setting);
		}
#if !defined(HALO_ANDROID) && !defined(HALO_WEB)
		else if (config_boolean("game.custom_edition") && config_boolean("game.custom_edition_discovery"))
		{
			char candidate[MAX_PATH];

			if (custom_edition_discover(candidate))
				strcpy(root, candidate);
		}
#endif
		trim_separators(root);
		found = 1;
		if (root[0])
			platform_log("Halo Custom Edition: using the install at %s", root);
	}
	return root;
}

/* the folder a setting names (game.maps.path, game.custom_maps.path) into
folder, a relative one under the data root; empty if it names none */
static void configured_folder(const char *setting, char *folder, unsigned long size)
{
	const char *path = config_string(setting);

	folder[0] = 0;
	if (!path || !*path)
		return;
	/* (absolute: /..., a drive's C:\... or C:/..., the Switch's sdmc:/...) */
	if (path[0] == '/' || path[0] == '\\' || strstr(path, ":/") || strstr(path, ":\\"))
		snprintf(folder, size, "%s", path);
	else
		snprintf(folder, size, "%s/%s", platform_data_root(), path);
	trim_separators(folder);
	platform_log("%s: %s", setting, folder);
}

/* whether two names are the same, whatever their case */
static BOOL same_name(const char *first, const char *second)
{
	while (*first && tolower((unsigned char)*first) == tolower((unsigned char)*second))
	{
		first++;
		second++;
	}
	return !*first && !*second;
}

/* the folder holding mcc_maps: game.mcc.path's, else the data root.
mcc_staging stays in the data root (a package published from it to another
storage is copied: posix_mcc_share_publish). Read once. */
const char *platform_mcc_root(void)
{
	static char root[MAX_PATH];
	static int read;

	if (!read)
	{
		read = 1;
		configured_folder("game.mcc.path", root, sizeof(root));
		if (!root[0])
			snprintf(root, sizeof(root), "%s", platform_data_root());
	}
	return root;
}

/* d:\'s maps, custom_maps and mcc_maps folders, if game.maps.path,
game.custom_maps.path or game.mcc.path moves them (the path's first name,
which is matched whatever its case): the folder, else NULL. Read again once a
setting is written (Android's Settings > Gameplay > CUSTOM MAPS FOLDER
changes game.custom_maps.path while the game runs) */
#if defined(HALO_ANDROID) && !defined(HALO_SWITCH)
/* port/android/guest/runtime/guest_host.h */
void host_android_custom_maps_access(const char *folder);
#endif

static const char *moved_folder(const char *name)
{
	static char maps[MAX_PATH], custom_maps[MAX_PATH], mcc_maps[MAX_PATH];
	static int read;
	static unsigned long read_changes;

	if (!read || read_changes != config_changes())
	{
		char mcc[MAX_PATH];

		read = 1;
		read_changes = config_changes();
		configured_folder("game.maps.path", maps, sizeof(maps));
		configured_folder("game.custom_maps.path", custom_maps, sizeof(custom_maps));
		if (!maps[0] && ae_mac_chupa_maps_folder()) snprintf(maps, sizeof(maps), "%s", ae_mac_chupa_maps_folder()); /* AE hook */
#if defined(HALO_ANDROID) && !defined(HALO_SWITCH)
		/* (a folder outside the app's needs all files access: asked for
		again when the app has lost it, as after its move to a new package,
		else the maps already there are not seen, and Custom Edition's
		resource maps with them) */
		if (custom_maps[0])
			host_android_custom_maps_access(custom_maps);
#endif
		configured_folder("game.mcc.path", mcc, sizeof(mcc));
		mcc_maps[0] = 0;
		if (mcc[0])
			snprintf(mcc_maps, sizeof(mcc_maps), "%s/mcc_maps", mcc);
	}
	if (maps[0] && same_name(name, "maps"))
		return maps;
	if (custom_maps[0] && same_name(name, "custom_maps"))
		return custom_maps;
	if (mcc_maps[0] && same_name(name, "mcc_maps"))
		return mcc_maps;
	return NULL;
}

/* whether the first length characters of a and b match, ignoring case
(the Windows build has no strings.h); a shorter string matches only up to
its end, which must come at the same place in both */
static BOOL names_match(const char *a, const char *b, unsigned long length)
{
	unsigned long index;

	for (index = 0; index < length; index++)
	{
		if (tolower((unsigned char)a[index]) != tolower((unsigned char)b[index]))
			return FALSE;
		if (!a[index])
			return TRUE;
	}
	return TRUE;
}

/* Local packages take precedence over Steam, including when the maps
folder is somewhere else. Both Xbox paths and drive-less fopen use this. */
static int translate_workshop(const char *cursor, char *resolved, unsigned long size, const char **rest)
{
	char id[STEAM_WORKSHOP_ID_SIZE], package[1024], data_folder[1100], local_name[256];
	const char *maps;
	unsigned long length = 0;
	int staging, redirected;

	while (*cursor == '\\' || *cursor == '/')
		cursor++;
	staging = names_match(cursor, "mcc_staging", 11) && (!cursor[11] || cursor[11] == '\\' || cursor[11] == '/');
	if (!staging && (!names_match(cursor, "mcc_maps", 8) || (cursor[8] && cursor[8] != '\\' && cursor[8] != '/')))
		return 0;
	maps = mcc_local_maps_override();
	redirected = maps[0] != 0;
	cursor += staging ? 11 : 8;
	if (redirected)
	{
		/* Publication renames the complete directory without replacement.
		Keep staging on the same volume even when the data root is elsewhere. */
		if (strlen(maps) + strlen(cursor) + (staging ? sizeof("/.mcc_staging") : 1) > size)
		{
			resolved[0] = 0;
			*rest = cursor + strlen(cursor);
			return 1;
		}
		strcpy(resolved, maps);
		trim_separators(resolved);
		*rest = cursor;
		if (staging)
			strcat(resolved, "/.mcc_staging");
		if (staging || !*cursor)
			return 1;
	}
	else
	{
		if (staging || !*cursor)
			return 0;
		if (!posix_find_entry_case_insensitive(platform_mcc_root(), "mcc_maps", local_name, sizeof(local_name)))
			strcpy(local_name, "mcc_maps");
		snprintf(data_folder, sizeof(data_folder), "%s/%s", platform_mcc_root(), local_name);
		maps = data_folder;
	}
	cursor++;
	if (mcc_local_package_path(cursor, maps, resolved, size) ||
		steam_workshop_resource_path(cursor, maps, resolved, size))
	{
		*rest = cursor + strlen(cursor);
		return 1;
	}
	while (cursor[length] >= '0' && cursor[length] <= '9' && length + 1 < sizeof(id))
	{
		id[length] = cursor[length];
		length++;
	}
	id[length] = 0;
	if (!length || (cursor[length] && cursor[length] != '\\' && cursor[length] != '/'))
		return redirected;
	if (posix_find_entry_case_insensitive(maps, id, local_name, sizeof(local_name)) ||
		!steam_workshop_package_folder(id, package, sizeof(package)) || strlen(package) >= size)
		return redirected;
	snprintf(resolved, size, "%s", package);
	trim_separators(resolved);
	*rest = cursor + length;
	return 1;
}

/* the data root's files and folders kept elsewhere when the settings say
(paths.logs, paths.custom_maps): a read-only data root, a dedicated
server's maps mounted so. The rest of the path after them in rest */
static int translate_elsewhere(const char *cursor, char *resolved, unsigned long size, const char **rest)
{
	static const char *const logs[] = { "debug.txt", "bans.txt", "cheaters.txt", "ops.txt" };
	const char *logs_folder = config_string("paths.logs");
	const char *custom_maps = config_string("paths.custom_maps");
	unsigned long index;

	while (*cursor == '\\' || *cursor == '/')
		cursor++;
	if (translate_workshop(cursor, resolved, size, rest))
		return 1;
	if (ae_mac_chupa_read_folder(cursor, resolved, size, rest)) return 1; /* AE hook */
	for (index = 0; logs_folder[0] && index < sizeof(logs) / sizeof(logs[0]); index++)
	{
		if (names_match(cursor, logs[index], strlen(logs[index]) + 1))
		{
			make_directories(logs_folder);
			snprintf(resolved, size, "%s", logs_folder);
			trim_separators(resolved);
			*rest = cursor;
			return 1;
		}
	}
	if (custom_maps[0] && names_match(cursor, "custom_maps", 11) && (!cursor[11] || cursor[11] == '\\' ||
		cursor[11] == '/'))
	{
		snprintf(resolved, size, "%s", custom_maps);
		trim_separators(resolved);
		*rest = cursor + 11;
		return 1;
	}
	return 0;
}

/* whether path is a host path inside root (an absolute one, as the POSIX
builds' roots are), root itself or below it */
static BOOL host_path_under(const char *path, const char *root)
{
	size_t length = root ? strlen(root) : 0;

	return length && root[0] == '/' && !strncmp(path, root, length) &&
		(path[length] == '\0' || path[length] == '/' || root[length - 1] == '/');
}

void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size)
{
	char resolved[1024];
	const char *cursor = xbox_path;
	const char *log_name = log_file_name(xbox_path);
	unsigned long length;
	BOOL on_data_root = TRUE;

	/* (a path this has already translated, under one of its roots: as it
	is, so that translating it again changes nothing. Content Extended's
	Forge translates its Xbox paths and then opens them, and the game's
	fopen translates again: msvc_crt.c) */
	if (host_path_under(xbox_path, platform_data_root()) || host_path_under(xbox_path, platform_save_root()) ||
		host_path_under(xbox_path, platform_custom_edition_root()))
	{
		snprintf(host_path, host_path_size, "%s", xbox_path);
		return;
	}

	if (ae_mcc_translate_path(xbox_path, host_path, host_path_size)) /* AE hook */
		return;
	if (log_name)
	{
		snprintf(host_path, host_path_size, "%s/%s", platform_folder(_port_folder_logs), log_name);
		return;
	}
	snprintf(resolved, sizeof(resolved), "%s", platform_data_root());
	if (((cursor[0] >= 'a' && cursor[0] <= 'z') || (cursor[0] >= 'A' && cursor[0] <= 'Z')) && cursor[1] == ':')
	{
		char drive = (char)(cursor[0] | 0x20);

		on_data_root = drive == 'd';

		if (drive == 'h' && platform_custom_edition_root()[0])
		{
			snprintf(resolved, sizeof(resolved), "%s", platform_custom_edition_root());
		}
		else if (drive == 'd' && translate_elsewhere(cursor + 2, resolved, sizeof(resolved), &cursor))
		{
			/* (its folder already where the setting keeps it: game.maps.path
			and game.custom_maps.path do not move it again) */
			on_data_root = FALSE;
			cursor -= 2;
			/* (no longer the data root: game.maps.path's folders are not
			looked for under it) */
			on_data_root = FALSE;
		}
		else if (drive != 'd')
		{
			/* (port: looked for once a run, not at every path: each file
			of the saved games' took a stat of its drive's folder, 199 of
			z's in five seconds of the Switch's start) */
			static unsigned char drive_ready[26];
			struct posix_file_information information;

			snprintf(resolved, sizeof(resolved), "%s/%c", platform_save_root(), drive);
			/* every Xbox drive always exists; create its directory on first use */
			if (drive >= 'a' && drive <= 'z' && !drive_ready[drive - 'a'])
			{
				if (posix_stat(resolved, &information) != 0)
					posix_make_directory(resolved);
				drive_ready[drive - 'a'] = 1;
			}
		}
		cursor += 2;
	}
	else
	{
		/* (a path without a drive, as the package resources are named) */
		translate_workshop(cursor, resolved, sizeof(resolved), &cursor);
	}

	while (*cursor)
	{
		char component[256];
		char on_disk[256];
		unsigned long component_length = 0;

		while (*cursor == '\\' || *cursor == '/')
			cursor++;
		while (*cursor && *cursor != '\\' && *cursor != '/' && component_length + 1 < sizeof(component))
			component[component_length++] = *cursor++;
		component[component_length] = '\0';
		/* . and .. (and Windows' spellings of them, with trailing dots and
		spaces) are skipped: FATX names are never only dots, and .. would
		leave the root */
		if (!component_length || strspn(component, ". ") == component_length)
			continue;
		/* (d:\'s first name, if it is a folder a setting moved) */
		if (on_data_root)
		{
			const char *moved = moved_folder(component);

			on_data_root = FALSE;
			if (moved)
			{
				snprintf(resolved, sizeof(resolved), "%s", moved);
				continue;
			}
		}

		/* (as it is spelt first, which also wins when several spellings
		are there; the folder read for another only where case counts) */
		{
			char exact[1100];
			struct posix_file_information information;

			snprintf(on_disk, sizeof(on_disk), "%s", component);
			snprintf(exact, sizeof(exact), "%s/%s", resolved, component);
			/* (port: where case does not count, the stat answered nothing
			and cost one for each folder of every path: 1,355 of them in
			five seconds of the Switch's start) */
			if (FILE_SYSTEM_HAS_CASE && posix_stat(exact, &information) != 0)
				posix_find_entry_case_insensitive(resolved, component, on_disk, sizeof(on_disk));
		}
		length = strlen(resolved);
		snprintf(resolved + length, sizeof(resolved) - length, "/%s", on_disk);
	}
	snprintf(host_path, host_path_size, "%s", resolved);
}

/* ---------- the maps folder's maps */

enum
{
	/* a cache file's header: 'head' and its version */
	MAP_HEADER_SIGNATURE = 0x68656164,
	XBOX_MAP_VERSION = 5,
	/* (Halo PC's: retail's, HaloMD's maps' too, and Custom Edition's) */
	HALO_PC_MAP_VERSION = 7,
	CUSTOM_EDITION_MAP_VERSION = 609,
};

/* a map file's cache version, by its header; 0 if it is not a cache file */
static long map_file_version(const char *path)
{
	unsigned char header[8];
	FILE *file = fopen(path, "rb");
	long version = 0;

	if (!file)
		return 0;
	if (fread(header, 1, sizeof(header), file) == sizeof(header) &&
		(header[0] | header[1] << 8 | header[2] << 16 | (unsigned long)header[3] << 24) == MAP_HEADER_SIGNATURE)
	{
		version = (long)(header[4] | header[5] << 8 | header[6] << 16 | (unsigned long)header[7] << 24);
	}
	fclose(file);
	return version;
}

static BOOL map_version_is_pc(long version)
{
	return version == HALO_PC_MAP_VERSION || version == CUSTOM_EDITION_MAP_VERSION;
}

static BOOL name_ends_with(const char *name, const char *ending)
{
	size_t length = strlen(name);
	size_t ending_length = strlen(ending);
	size_t index;

	if (length < ending_length)
		return FALSE;
	for (index = 0; index < ending_length; index++)
	{
		if (tolower((unsigned char)name[length - ending_length + index]) != tolower((unsigned char)ending[index]))
			return FALSE;
	}
	return TRUE;
}

/* the Halo PC maps in a folder (an Xbox path): how many, and the first
few's names after names' (the maps named <name>@ce.map, <name>@md.map or
<name>@pc.map, which are played from maps/ as Halo PC's, left out if asked) */
static long pc_maps_in(const char *xbox_folder, BOOL skip_suffixed, char *names, unsigned long names_size)
{
	char folder[1024];
	char name[256];
	long count = 0;
	void *directory;

	platform_translate_path(xbox_folder, folder, sizeof(folder));
	directory = posix_directory_open(folder);
	if (!directory)
		return 0;
	while (posix_directory_next(directory, name, sizeof(name)))
	{
		char path[1300];

		if (!name_ends_with(name, ".map") ||
			(skip_suffixed && (name_ends_with(name, "@ce.map") || name_ends_with(name, "@md.map") ||
				name_ends_with(name, "@pc.map"))))
		{
			continue;
		}
		snprintf(path, sizeof(path), "%s/%s", folder, name);
		if (!map_version_is_pc(map_file_version(path)))
			continue;
		if (names && count < PLATFORM_MAPS_FOLDER_NAMED)
		{
			size_t length = strlen(names);

			snprintf(names + length, names_size - length, "%s%s", length ? ", " : "", name);
		}
		count++;
	}
	posix_directory_close(directory);
	return count;
}

void platform_maps_folder_check(struct platform_maps_folder *maps)
{
	const char *root = platform_data_root();
	char path[1024];

	memset(maps, 0, sizeof(*maps));
	/* the data root as the player finds it (whole: Windows' is the
	executable's folder's, or paths.data's) */
#ifndef _WIN32
	if (root[0] != '/' && getcwd(maps->root, sizeof(maps->root)))
	{
		size_t length = strlen(maps->root);

		if (strcmp(root, "."))
			snprintf(maps->root + length, sizeof(maps->root) - length, "/%s", root);
	}
	else
#endif
	{
		snprintf(maps->root, sizeof(maps->root), "%s", root);
	}
	platform_translate_path("d:\\maps\\ui.map", path, sizeof(path));
	maps->ui_version = map_file_version(path);
	maps->stray_pc_maps = pc_maps_in("d:\\maps", TRUE, maps->stray_names, sizeof(maps->stray_names));
	maps->pc_maps_beside = pc_maps_in("d:\\maps_ce", FALSE, NULL, 0) + pc_maps_in("d:\\maps_md", FALSE, NULL, 0) +
		pc_maps_in("d:\\maps_pc", FALSE, NULL, 0) + pc_maps_in("d:\\maps\\ce", FALSE, NULL, 0) +
		pc_maps_in("d:\\md_maps", FALSE, NULL, 0) + pc_maps_in("d:\\custom_maps", FALSE, NULL, 0);
	if (maps->ui_version == XBOX_MAP_VERSION)
		maps->state = _maps_folder_xbox;
	else if (map_version_is_pc(maps->ui_version))
		maps->state = _maps_folder_halo_pc;
	else
		maps->state = _maps_folder_no_ui;
}

/* ---------- the older map folders */

static const struct
{
	const char *from;
	const char *to;
	/* the folder from is in, which must be no link either (or NULL: the
	data root) */
	const char *parent;
} old_map_folders[] =
{
	{ "d:\\maps\\ce", "d:\\maps_ce", "d:\\maps" },
	{ "d:\\md_maps", "d:\\maps_md", NULL },
};

/* the two folders' paths, and whether the old one can be moved to the new */
static BOOL old_map_folder_movable(int index, char *from, char *to, unsigned long size)
{
	struct posix_file_information information;
	char parent[1024];

	platform_translate_path(old_map_folders[index].from, from, size);
	platform_translate_path(old_map_folders[index].to, to, size);
	if (posix_stat(from, &information) != 0 || !(information.flags & _posix_file_is_directory))
		return FALSE;
	if (posix_stat(to, &information) == 0 || posix_is_link(to))
		return FALSE;
	if (posix_is_link(from))
		return FALSE;
	if (old_map_folders[index].parent)
	{
		platform_translate_path(old_map_folders[index].parent, parent, sizeof(parent));
		if (posix_is_link(parent))
			return FALSE;
	}
	return TRUE;
}

int platform_old_map_folders(char *description, unsigned long size)
{
	int count = 0;
	int index;

	if (size)
		description[0] = 0;
	for (index = 0; index < (int)(sizeof(old_map_folders) / sizeof(old_map_folders[0])); index++)
	{
		char from[1024], to[1024];

		if (!old_map_folder_movable(index, from, to, sizeof(from)))
			continue;
		if (size)
		{
			size_t length = strlen(description);

			/* (as the player sees them: maps/ce, maps_ce) */
			snprintf(description + length, size - length, "%s%s to %s", length ? "\n" : "",
				index == 0 ? "maps/ce" : "md_maps", index == 0 ? "maps_ce" : "maps_md");
		}
		count++;
	}
	return count;
}

int platform_old_map_folders_move(void)
{
	int moved = 0;
	int index;

	for (index = 0; index < (int)(sizeof(old_map_folders) / sizeof(old_map_folders[0])); index++)
	{
		char from[1024], to[1024];

		if (!old_map_folder_movable(index, from, to, sizeof(from)))
			continue;
		if (posix_rename_directory(from, to) == 0)
		{
			platform_log("map folders: moved %s to %s", from, to);
			moved++;
		}
		else
		{
			platform_log("map folders: could not move %s to %s; its maps stay there and still play", from, to);
		}
	}
	return moved;
}

/* ---------- file handles */

struct read_ahead;

struct platform_file
{
	int descriptor;
	char path[1024];
	/* platform_file_read_ahead's, or NULL */
	struct read_ahead *read_ahead;
};

static void read_ahead_stop(struct platform_file *file);
static BOOL read_ahead_read(struct platform_file *file, void *buffer, DWORD count, DWORD *done,
	unsigned long long offset);

static void file_destroy(struct platform_handle *handle)
{
	struct platform_file *file = handle->data;

	read_ahead_stop(file);
	close(file->descriptor);
	free(file);
}

static struct platform_file *file_from_handle(HANDLE handle)
{
	struct platform_handle *record = platform_handle_get(handle, _platform_handle_file);

	return record ? record->data : NULL;
}

/* The game is about to write a new map over one of its map cache files
(source/cache/cache_files_windows.c). The hosts keep those files in memory
(port/android/host/host_memory_files.c, on the Switch, Android and the PS5):
the file is emptied and given its size back, so the old map's memory goes
before the new map's is taken. */
void platform_file_discard(HANDLE handle)
{
	struct platform_file *file = file_from_handle(handle);
	struct posix_file_information information;

	if (file && posix_fstat(file->descriptor, &information) == 0)
	{
		posix_truncate(file->descriptor, 0, 0);
		posix_truncate(file->descriptor, information.size_low, information.size_high);
	}
}

HANDLE WINAPI CreateFileA(LPCSTR file_name, DWORD desired_access, DWORD share_mode,
	LPSECURITY_ATTRIBUTES security_attributes, DWORD creation_disposition,
	DWORD flags_and_attributes, HANDLE template_file)
{
	struct platform_file *file;
	struct platform_handle *handle;
	struct posix_file_information information;
	char path[1024];
	int flags = 0;
	int existed;
	int descriptor;

	(void)share_mode;
	(void)security_attributes;
	(void)flags_and_attributes;
	(void)template_file;

	platform_translate_path(file_name, path, sizeof(path));
	existed = posix_stat(path, &information) == 0;

	if ((desired_access & GENERIC_READ) && (desired_access & GENERIC_WRITE))
		flags = O_RDWR;
	else if (desired_access & GENERIC_WRITE)
		flags = O_WRONLY;
	else
		flags = O_RDONLY;

	switch (creation_disposition)
	{
	case CREATE_NEW:
		flags |= O_CREAT | O_EXCL;
		break;
	case CREATE_ALWAYS:
		flags |= O_CREAT | O_TRUNC;
		break;
	case OPEN_EXISTING:
		break;
	case OPEN_ALWAYS:
		flags |= O_CREAT;
		break;
	case TRUNCATE_EXISTING:
		flags |= O_TRUNC;
		break;
	default:
		SetLastError(ERROR_INVALID_PARAMETER);
		return INVALID_HANDLE_VALUE;
	}
	if ((flags & O_TRUNC) && (flags & O_ACCMODE) == O_RDONLY)
		flags = (flags & ~O_ACCMODE) | O_RDWR;

	if (existed && (information.flags & _posix_file_is_directory))
	{
		SetLastError(ERROR_ACCESS_DENIED);
		return INVALID_HANDLE_VALUE;
	}

	descriptor = open(path, flags | O_CLOEXEC, 0644);
	if (descriptor < 0)
	{
		platform_set_last_error_from_errno(errno);
		if (errno == ENOENT && !existed && (flags & O_CREAT))
			SetLastError(ERROR_PATH_NOT_FOUND);
		return INVALID_HANDLE_VALUE;
	}

	file = calloc(1, sizeof(*file));
	handle = file ? platform_handle_new(_platform_handle_file, file, file_destroy) : NULL;
	if (!handle)
	{
		close(descriptor);
		free(file);
		SetLastError(ERROR_NOT_ENOUGH_MEMORY);
		return INVALID_HANDLE_VALUE;
	}
	file->descriptor = descriptor;
	snprintf(file->path, sizeof(file->path), "%s", path);

	/* Win32 reports whether an OPEN_ALWAYS/CREATE_ALWAYS target existed */
	SetLastError((existed && (creation_disposition == OPEN_ALWAYS || creation_disposition == CREATE_ALWAYS)) ?
		ERROR_ALREADY_EXISTS : ERROR_SUCCESS);
	return handle;
}

#define READ_BOUNCE_SIZE 0x40000UL

static ssize_t read_some(struct platform_file *file, void *buffer, size_t count, BOOL positioned,
	unsigned long long offset)
{
	return positioned ?
		pread(file->descriptor, buffer, count, (off_t)offset) :
		read(file->descriptor, buffer, count);
}

static BOOL read_at(struct platform_file *file, LPVOID buffer, DWORD count, LPDWORD bytes_read,
	BOOL positioned, unsigned long long offset)
{
	DWORD total = 0;
	/* The renderer write-protects guest memory it caches (memory_watch.c),
	and the kernel fails a read() into a protected page instead of
	faulting. Guest memory is therefore filled through a bounce buffer: the
	copy faults like any other write, at the moment the data really lands,
	so a texture uploaded while the read is in flight is refreshed. */
#ifdef HALO_SWITCH
	/* The console will not write-protect guest memory (host_mman.c), so
	there is no watch for a bounce to keep honest, and the staging buffer
	was a 128 KB malloc and free per read - each one a map and an unmap in
	the host - that made loading a map crawl. */
	BOOL bounce = FALSE;
#else
	BOOL bounce = platform_is_contiguous(buffer) ||
		platform_is_contiguous((char *)buffer + (count ? count - 1 : 0));
#endif
	char *staging = bounce ? malloc(count < READ_BOUNCE_SIZE ? count : READ_BOUNCE_SIZE) : NULL;

	if (bounce && !staging)
	{
		SetLastError(ERROR_NOT_ENOUGH_MEMORY);
		return FALSE;
	}
	while (total < count)
	{
		size_t wanted = count - total;
		ssize_t result;

		if (bounce && wanted > READ_BOUNCE_SIZE)
			wanted = READ_BOUNCE_SIZE;
		result = read_some(file, bounce ? staging : (char *)buffer + total, wanted, positioned, offset + total);
		if (result < 0)
		{
			if (errno == EINTR)
				continue;
			platform_set_last_error_from_errno(errno);
			if (bytes_read)
				*bytes_read = total;
			free(staging);
			return FALSE;
		}
		if (result == 0)
			break;
		if (bounce)
		{
			/* (where pages are watched by their hashes, port/web, so that a
			page long unchanged is checked again in the next frame) */
			memory_watch_prepare_write((char *)buffer + total, (unsigned long)result);
#ifdef HALO_64BIT
			/* (read-only guest pages, which a host page holds with others) */
			platform_contiguous_write((char *)buffer + total, staging, (size_t)result);
#else
			memcpy((char *)buffer + total, staging, (size_t)result);
#endif
		}
		total += (DWORD)result;
	}
	free(staging);
#ifdef HALO_SWITCH
	/* read straight into guest memory, past the write watch (above): if it
	was texture memory, its textures are drawn again from it */
	if (total && platform_is_contiguous(buffer))
		memory_watch_prepare_write(buffer, total);
#endif
	if (bytes_read)
		*bytes_read = total;
	return TRUE;
}

static BOOL write_at(struct platform_file *file, LPCVOID buffer, DWORD count, LPDWORD bytes_written,
	BOOL positioned, unsigned long long offset)
{
	DWORD total = 0;

	while (total < count)
	{
		ssize_t result = positioned ?
			pwrite(file->descriptor, (const char *)buffer + total, count - total, (off_t)(offset + total)) :
			write(file->descriptor, (const char *)buffer + total, count - total);

		if (result < 0)
		{
			if (errno == EINTR)
				continue;
			platform_set_last_error_from_errno(errno);
			if (bytes_written)
				*bytes_written = total;
			return FALSE;
		}
		/* (a write that takes nothing ends the loop, which would otherwise ask
		for it again forever) */
		if (result == 0)
		{
			SetLastError(ERROR_DISK_FULL);
			if (bytes_written)
				*bytes_written = total;
			return FALSE;
		}
		total += (DWORD)result;
	}
	if (bytes_written)
		*bytes_written = total;
	return TRUE;
}

static unsigned long long overlapped_offset(LPOVERLAPPED overlapped)
{
	return ((unsigned long long)overlapped->OffsetHigh << 32) | overlapped->Offset;
}

BOOL WINAPI ReadFile(HANDLE handle, LPVOID buffer, DWORD count, LPDWORD bytes_read, LPOVERLAPPED overlapped)
{
	struct platform_file *file = file_from_handle(handle);
	BOOL result;
	DWORD done = 0;

	if (!file)
		return FALSE;
	if (file->read_ahead && !overlapped)
	{
		/* (from the ring, at the file's position, which the read then moves on) */
		off_t position = lseek(file->descriptor, 0, SEEK_CUR);

		if (position >= 0 && read_ahead_read(file, buffer, count, &done, (unsigned long long)position))
		{
			if (lseek(file->descriptor, position + (off_t)done, SEEK_SET) < 0)
			{
				platform_set_last_error_from_errno(errno);
				return FALSE;
			}
			if (bytes_read)
				*bytes_read = done;
			return TRUE;
		}
		done = 0;
	}
	result = read_at(file, buffer, count, &done, overlapped != NULL, overlapped ? overlapped_offset(overlapped) : 0);
	if (bytes_read)
		*bytes_read = done;
	if (overlapped)
	{
		overlapped->Internal = result ? 0 : GetLastError();
		overlapped->InternalHigh = done;
		if (overlapped->hEvent)
			SetEvent(overlapped->hEvent);
	}
	return result;
}

BOOL WINAPI WriteFile(HANDLE handle, LPCVOID buffer, DWORD count, LPDWORD bytes_written, LPOVERLAPPED overlapped)
{
	struct platform_file *file = file_from_handle(handle);
	BOOL result;
	DWORD done = 0;

	if (!file)
		return FALSE;
	result = write_at(file, buffer, count, &done, overlapped != NULL, overlapped ? overlapped_offset(overlapped) : 0);
	if (bytes_written)
		*bytes_written = done;
	if (overlapped)
	{
		overlapped->Internal = result ? 0 : GetLastError();
		overlapped->InternalHigh = done;
		if (overlapped->hEvent)
			SetEvent(overlapped->hEvent);
	}
	return result;
}

/* ---------- read ahead (platform_file_read_ahead)

A map unpacked into the cache was read 128 KB at a time, each read waited
for before zlib took it, so the card and zlib took turns: a campaign
level's copy was its reads' time and zlib's added (2.9 s and 2.3 s of a30's
5.3 s on the Switch). A thread of the file's own reads it from its start,
a megabyte at a time, into a ring READ_AHEAD_SIZE ahead of the game's
reads, which are copied out of it as it fills; a read behind the ring or
past it (none, as the game reads the map) goes to the file as before.

The thread reads through a descriptor of its own, the file opened again:
the game's reads go by the file's position, and pread is not sure to leave
a position alone (Windows's, a ReadFile at an offset, moves it). */

enum
{
	READ_AHEAD_SIZE = 8 * 1024 * 1024,
	READ_AHEAD_CHUNK = 1024 * 1024,
};

struct read_ahead
{
	pthread_t thread;
	pthread_mutex_t lock;
	pthread_cond_t changed;
	/* the thread's own, of the same file */
	int descriptor;
	char *ring;
	unsigned long long file_size;
	/* the ring holds the file's bytes from consumed to filled, each at its offset modulo the ring's size */
	unsigned long long consumed, filled;
	int stop, error;
	/* the reader's time reading, and waiting for room (the game behind it), and the game's waiting for it */
	unsigned long long read_us, room_us, waited_us;
};

static unsigned long long read_ahead_now_us(void)
{
	struct timespec now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	return (unsigned long long)now.tv_sec * 1000000ULL + (unsigned long long)now.tv_nsec / 1000ULL;
}

static void *read_ahead_thread(void *context)
{
	struct platform_file *file = context;
	struct read_ahead *ahead = file->read_ahead;

	pthread_mutex_lock(&ahead->lock);
	while (!ahead->stop && !ahead->error && ahead->filled < ahead->file_size)
	{
		unsigned long long at = ahead->filled, room = ahead->consumed + READ_AHEAD_SIZE - ahead->filled;
		size_t wanted = READ_AHEAD_CHUNK, position = (size_t)(at % READ_AHEAD_SIZE);
		ssize_t result;
		unsigned long long started;

		if (room < READ_AHEAD_CHUNK && room < ahead->file_size - at)
		{
			started = read_ahead_now_us();
			pthread_cond_wait(&ahead->changed, &ahead->lock);
			ahead->room_us += read_ahead_now_us() - started;
			continue;
		}
		if (wanted > room)
			wanted = (size_t)room;
		if (wanted > ahead->file_size - at)
			wanted = (size_t)(ahead->file_size - at);
		if (wanted > READ_AHEAD_SIZE - position)
			wanted = READ_AHEAD_SIZE - position;
		pthread_mutex_unlock(&ahead->lock);
		started = read_ahead_now_us();
		result = pread(ahead->descriptor, ahead->ring + position, wanted, (off_t)at);
		pthread_mutex_lock(&ahead->lock);
		ahead->read_us += read_ahead_now_us() - started;
		if (result < 0 && errno == EINTR)
			continue;
		if (result <= 0)
			ahead->error = 1;
		else
			ahead->filled += (unsigned long long)result;
		pthread_cond_broadcast(&ahead->changed);
	}
	pthread_mutex_unlock(&ahead->lock);
	return NULL;
}

void platform_file_read_ahead(HANDLE handle)
{
	struct platform_file *file = file_from_handle(handle);
	struct read_ahead *ahead;
	off_t size;

	off_t position;

	if (!file || file->read_ahead)
		return;
	/* (the size, the file's position left where it was: ReadFile reads from it) */
	position = lseek(file->descriptor, 0, SEEK_CUR);
	size = lseek(file->descriptor, 0, SEEK_END);
	if (position < 0 || lseek(file->descriptor, position, SEEK_SET) != position)
		size = -1;
	ahead = calloc(1, sizeof(*ahead));
	if (size <= 0 || !ahead)
	{
		free(ahead);
		return;
	}
	ahead->ring = malloc(READ_AHEAD_SIZE);
	if (!ahead->ring)
	{
		free(ahead);
		return;
	}
	ahead->descriptor = open(file->path, O_RDONLY | O_CLOEXEC);
	if (ahead->descriptor < 0)
	{
		free(ahead->ring);
		free(ahead);
		return;
	}
	ahead->file_size = (unsigned long long)size;
	pthread_mutex_init(&ahead->lock, NULL);
	pthread_cond_init(&ahead->changed, NULL);
	file->read_ahead = ahead;
	if (pthread_create(&ahead->thread, NULL, read_ahead_thread, file) != 0)
	{
		file->read_ahead = NULL;
		pthread_cond_destroy(&ahead->changed);
		pthread_mutex_destroy(&ahead->lock);
		close(ahead->descriptor);
		free(ahead->ring);
		free(ahead);
	}
}

/* a read from the ring: TRUE with *done its bytes, or FALSE for one it does not hold, read from the file instead */
static BOOL read_ahead_read(struct platform_file *file, void *buffer, DWORD count, DWORD *done,
	unsigned long long offset)
{
	struct read_ahead *ahead = file->read_ahead;
	unsigned long long end, started;
	DWORD copied = 0;

	pthread_mutex_lock(&ahead->lock);
	if (offset < ahead->consumed || offset > ahead->file_size ||
		(unsigned long long)count > READ_AHEAD_SIZE || offset + count > ahead->consumed + READ_AHEAD_SIZE)
	{
		pthread_mutex_unlock(&ahead->lock);
		return FALSE;
	}
	end = offset + count < ahead->file_size ? offset + count : ahead->file_size;
	started = read_ahead_now_us();
	while (ahead->filled < end && !ahead->error)
		pthread_cond_wait(&ahead->changed, &ahead->lock);
	ahead->waited_us += read_ahead_now_us() - started;
	if (ahead->filled < end)
	{
		pthread_mutex_unlock(&ahead->lock);
		return FALSE;
	}
	while (offset + copied < end)
	{
		size_t position = (size_t)((offset + copied) % READ_AHEAD_SIZE);
		size_t piece = (size_t)(end - offset - copied);

		if (piece > READ_AHEAD_SIZE - position)
			piece = READ_AHEAD_SIZE - position;
		memcpy((char *)buffer + copied, ahead->ring + position, piece);
		copied += (DWORD)piece;
	}
	/* (what is before the read is not wanted again: room for the reader) */
	ahead->consumed = end;
	pthread_cond_broadcast(&ahead->changed);
	pthread_mutex_unlock(&ahead->lock);
	*done = copied;
	return TRUE;
}

static void read_ahead_stop(struct platform_file *file)
{
	struct read_ahead *ahead = file->read_ahead;

	if (!ahead)
		return;
	pthread_mutex_lock(&ahead->lock);
	ahead->stop = 1;
	pthread_cond_broadcast(&ahead->changed);
	pthread_mutex_unlock(&ahead->lock);
	pthread_join(ahead->thread, NULL);
	platform_log("read ahead: %s: %.1f MB read in %.2f s (%.1f MB/s), %.2f s waiting for room, the reads waited "
		"%.2f s for it%s", file->path, ahead->filled / 1e6, ahead->read_us / 1e6,
		ahead->read_us ? ahead->filled / (double)ahead->read_us : 0.0, ahead->room_us / 1e6, ahead->waited_us / 1e6,
		ahead->error ? " (a read failed: the rest from the file)" : "");
	pthread_cond_destroy(&ahead->changed);
	pthread_mutex_destroy(&ahead->lock);
	close(ahead->descriptor);
	free(ahead->ring);
	free(ahead);
	file->read_ahead = NULL;
}

/* ReadFileEx/WriteFileEx complete immediately; as on Win32, the completion
routine runs during the issuing thread's next alertable wait. */

static void file_completion_apc(void *routine, void *overlapped, void *unused)
{
	LPOVERLAPPED request = overlapped;

	(void)unused;
	((LPOVERLAPPED_COMPLETION_ROUTINE)routine)((DWORD)request->Internal, (DWORD)request->InternalHigh, request);
}

BOOL WINAPI ReadFileEx(HANDLE handle, LPVOID buffer, DWORD count, LPOVERLAPPED overlapped,
	LPOVERLAPPED_COMPLETION_ROUTINE completion_routine)
{
	struct platform_file *file = file_from_handle(handle);
	DWORD done = 0;
	BOOL result;

	if (!file || !overlapped)
	{
		if (file)
			SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	if (file->read_ahead && read_ahead_read(file, buffer, count, &done, overlapped_offset(overlapped)))
		result = TRUE;
	else
		result = read_at(file, buffer, count, &done, TRUE, overlapped_offset(overlapped));
	overlapped->Internal = result ? ERROR_SUCCESS : GetLastError();
	if (result && done == 0 && count > 0)
		overlapped->Internal = ERROR_HANDLE_EOF;
	overlapped->InternalHigh = done;
	platform_queue_apc(file_completion_apc, (void *)completion_routine, overlapped, NULL);
	SetLastError(ERROR_SUCCESS);
	return TRUE;
}

BOOL WINAPI WriteFileEx(HANDLE handle, LPCVOID buffer, DWORD count, LPOVERLAPPED overlapped,
	LPOVERLAPPED_COMPLETION_ROUTINE completion_routine)
{
	struct platform_file *file = file_from_handle(handle);
	DWORD done = 0;
	BOOL result;

	if (!file || !overlapped)
	{
		if (file)
			SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	result = write_at(file, buffer, count, &done, TRUE, overlapped_offset(overlapped));
	overlapped->Internal = result ? ERROR_SUCCESS : GetLastError();
	overlapped->InternalHigh = done;
	platform_queue_apc(file_completion_apc, (void *)completion_routine, overlapped, NULL);
	SetLastError(ERROR_SUCCESS);
	return TRUE;
}

DWORD WINAPI SetFilePointer(HANDLE handle, LONG distance, PLONG distance_high, DWORD method)
{
	struct platform_file *file = file_from_handle(handle);
	unsigned long low, high;
	int whence;

	if (!file)
		return INVALID_SET_FILE_POINTER;
	switch (method)
	{
	case FILE_BEGIN: whence = SEEK_SET; break;
	case FILE_CURRENT: whence = SEEK_CUR; break;
	case FILE_END: whence = SEEK_END; break;
	default:
		SetLastError(ERROR_INVALID_PARAMETER);
		return INVALID_SET_FILE_POINTER;
	}
	if (posix_seek(file->descriptor, distance,
		distance_high ? *distance_high : (distance < 0 ? -1 : 0), whence, &low, &high) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return INVALID_SET_FILE_POINTER;
	}
	if (distance_high)
		*distance_high = (LONG)high;
	SetLastError(ERROR_SUCCESS);
	return (DWORD)low;
}

DWORD WINAPI GetFileSize(HANDLE handle, LPDWORD size_high)
{
	struct platform_file *file = file_from_handle(handle);
	struct posix_file_information information;

	if (!file)
		return INVALID_FILE_SIZE;
	if (posix_fstat(file->descriptor, &information) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return INVALID_FILE_SIZE;
	}
	if (size_high)
		*size_high = information.size_high;
	SetLastError(ERROR_SUCCESS);
	return information.size_low;
}

BOOL WINAPI SetEndOfFile(HANDLE handle)
{
	struct platform_file *file = file_from_handle(handle);
	unsigned long low, high;

	if (!file)
		return FALSE;
	if (posix_seek(file->descriptor, 0, 0, SEEK_CUR, &low, &high) != 0 ||
		posix_truncate(file->descriptor, low, high) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	return TRUE;
}

BOOL WINAPI GetFileTime(HANDLE handle, LPFILETIME creation_time, LPFILETIME last_access_time, LPFILETIME last_write_time)
{
	struct platform_file *file = file_from_handle(handle);
	struct posix_file_information information;

	if (!file)
		return FALSE;
	if (posix_fstat(file->descriptor, &information) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	if (creation_time)
		platform_unix_time_to_filetime(information.creation_seconds, information.creation_nanoseconds, creation_time);
	if (last_access_time)
		platform_unix_time_to_filetime(information.access_seconds, information.access_nanoseconds, last_access_time);
	if (last_write_time)
		platform_unix_time_to_filetime(information.modification_seconds, information.modification_nanoseconds, last_write_time);
	return TRUE;
}

BOOL WINAPI SetFileTime(HANDLE handle, CONST FILETIME *creation_time, CONST FILETIME *last_access_time,
	CONST FILETIME *last_write_time)
{
	struct platform_file *file = file_from_handle(handle);
	unsigned long access_seconds = 0, access_nanoseconds = 0;
	unsigned long write_seconds = 0, write_nanoseconds = 0;

	(void)creation_time;
	if (!file)
		return FALSE;
	if (last_access_time)
		platform_filetime_to_unix_time(last_access_time, &access_seconds, &access_nanoseconds);
	if (last_write_time)
		platform_filetime_to_unix_time(last_write_time, &write_seconds, &write_nanoseconds);
	if (posix_set_file_times(file->path, access_seconds, access_nanoseconds, write_seconds, write_nanoseconds) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	return TRUE;
}

/* ---------- operations on paths */

static void fill_attribute_data(const struct posix_file_information *information, WIN32_FILE_ATTRIBUTE_DATA *data)
{
	data->dwFileAttributes = 0;
	if (information->flags & _posix_file_is_directory)
		data->dwFileAttributes |= FILE_ATTRIBUTE_DIRECTORY;
	if (information->flags & _posix_file_is_read_only)
		data->dwFileAttributes |= FILE_ATTRIBUTE_READONLY;
	if (!data->dwFileAttributes)
		data->dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
	platform_unix_time_to_filetime(information->creation_seconds, information->creation_nanoseconds, &data->ftCreationTime);
	platform_unix_time_to_filetime(information->access_seconds, information->access_nanoseconds, &data->ftLastAccessTime);
	platform_unix_time_to_filetime(information->modification_seconds, information->modification_nanoseconds, &data->ftLastWriteTime);
	data->nFileSizeHigh = information->size_high;
	data->nFileSizeLow = information->size_low;
}

DWORD WINAPI GetFileAttributesA(LPCSTR file_name)
{
	struct posix_file_information information;
	WIN32_FILE_ATTRIBUTE_DATA data;
	char path[1024];

	platform_translate_path(file_name, path, sizeof(path));
	if (posix_stat(path, &information) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return (DWORD)-1;
	}
	fill_attribute_data(&information, &data);
	return data.dwFileAttributes;
}

BOOL WINAPI GetFileAttributesExA(LPCSTR file_name, GET_FILEEX_INFO_LEVELS level, LPVOID file_information)
{
	struct posix_file_information information;
	char path[1024];

	if (level != GetFileExInfoStandard)
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	platform_translate_path(file_name, path, sizeof(path));
	if (posix_stat(path, &information) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	fill_attribute_data(&information, file_information);
	return TRUE;
}

BOOL WINAPI SetFileAttributesA(LPCSTR file_name, DWORD attributes)
{
	char path[1024];
	struct posix_file_information information;

	platform_translate_path(file_name, path, sizeof(path));
	if (posix_stat(path, &information) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	/* only the read-only bit has a POSIX equivalent */
	if (posix_set_read_only(path, (attributes & FILE_ATTRIBUTE_READONLY) != 0) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	return TRUE;
}

BOOL WINAPI DeleteFileA(LPCSTR file_name)
{
	char path[1024];

	platform_translate_path(file_name, path, sizeof(path));
	if (unlink(path) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	return TRUE;
}

BOOL WINAPI MoveFileA(LPCSTR existing_file_name, LPCSTR new_file_name)
{
	char from[1024], to[1024];
	struct posix_file_information information;

	platform_translate_path(existing_file_name, from, sizeof(from));
	platform_translate_path(new_file_name, to, sizeof(to));
	if (posix_stat(to, &information) == 0)
	{
		SetLastError(ERROR_ALREADY_EXISTS);
		return FALSE;
	}
	if (rename(from, to) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	return TRUE;
}

/* port: an Xbox path's file put in another's place in one step, the
other replaced (the seeded gametypes' record: source/saved games/
arena_gametypes.c) */
int platform_replace_file(char const *path, char const *new_path)
{
	char from[1024], to[1024];

	platform_translate_path(path, from, sizeof(from));
	platform_translate_path(new_path, to, sizeof(to));
	if (posix_replace_file(from, to) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return 0;
	}
	return 1;
}

BOOL WINAPI CopyFileA(LPCSTR existing_file_name, LPCSTR new_file_name, BOOL fail_if_exists)
{
	/* (the copy's buffer is on the heap: 64 KB on the stack overflowed the
	small stacks of handheld threads, the PSP's profile save among them) */
	enum { COPY_BUFFER_SIZE = 65536 };
	char from[1024], to[1024];
	char *buffer;
	int source, destination;
	BOOL success = TRUE;

	platform_translate_path(existing_file_name, from, sizeof(from));
	platform_translate_path(new_file_name, to, sizeof(to));
	buffer = (char *)malloc(COPY_BUFFER_SIZE);
	if (!buffer)
	{
		platform_set_last_error_from_errno(ENOMEM);
		return FALSE;
	}
	source = open(from, O_RDONLY | O_CLOEXEC);
	if (source < 0)
	{
		platform_set_last_error_from_errno(errno);
		free(buffer);
		return FALSE;
	}
	destination = open(to, O_WRONLY | O_CREAT | O_CLOEXEC | (fail_if_exists ? O_EXCL : O_TRUNC), 0644);
	if (destination < 0)
	{
		platform_set_last_error_from_errno(errno);
		close(source);
		free(buffer);
		return FALSE;
	}
	for (;;)
	{
		ssize_t count = read(source, buffer, COPY_BUFFER_SIZE);

		if (count < 0 && errno == EINTR)
			continue;
		if (count <= 0)
		{
			if (count < 0)
			{
				platform_set_last_error_from_errno(errno);
				success = FALSE;
			}
			break;
		}
		if (write(destination, buffer, (size_t)count) != count)
		{
			platform_set_last_error_from_errno(errno);
			success = FALSE;
			break;
		}
	}
	close(source);
	close(destination);
	free(buffer);
	return success;
}

BOOL WINAPI CreateDirectoryA(LPCSTR path_name, LPSECURITY_ATTRIBUTES security_attributes)
{
	char path[1024];

	(void)security_attributes;
	platform_translate_path(path_name, path, sizeof(path));
	if (posix_make_directory(path) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	return TRUE;
}

BOOL WINAPI RemoveDirectoryA(LPCSTR path_name)
{
	char path[1024];

	platform_translate_path(path_name, path, sizeof(path));
	if (rmdir(path) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	return TRUE;
}

BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR directory_name, PULARGE_INTEGER free_bytes_available,
	PULARGE_INTEGER total_bytes, PULARGE_INTEGER total_free_bytes)
{
	char path[1024];
	unsigned long free_low, free_high, total_low, total_high;

	platform_translate_path(directory_name ? directory_name : "d:\\", path, sizeof(path));
	if (posix_disk_space(path, &free_low, &free_high, &total_low, &total_high) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
	if (free_bytes_available)
	{
		free_bytes_available->LowPart = free_low;
		free_bytes_available->HighPart = free_high;
	}
	if (total_free_bytes)
	{
		total_free_bytes->LowPart = free_low;
		total_free_bytes->HighPart = free_high;
	}
	if (total_bytes)
	{
		total_bytes->LowPart = total_low;
		total_bytes->HighPart = total_high;
	}
	return TRUE;
}

/* ---------- directory enumeration */

struct platform_find
{
	void *directory;
	char directory_path[1024];
	char pattern[MAX_PATH];
};

static void find_destroy(struct platform_handle *handle)
{
	struct platform_find *find = handle->data;

	posix_directory_close(find->directory);
	free(find);
}

/* Win32 wildcard match: '*' any run, '?' one character, case-insensitive;
"*.*" also matches names without a dot */
static BOOL wildcard_match(const char *pattern, const char *name)
{
	if (!strcmp(pattern, "*.*") || !strcmp(pattern, "*"))
		return TRUE;
	while (*pattern)
	{
		if (*pattern == '*')
		{
			while (*pattern == '*')
				pattern++;
			if (!*pattern)
				return TRUE;
			for (; *name; name++)
			{
				if (wildcard_match(pattern, name))
					return TRUE;
			}
			return FALSE;
		}
		if (!*name)
			return FALSE;
		if (*pattern != '?' && tolower((unsigned char)*pattern) != tolower((unsigned char)*name))
			return FALSE;
		pattern++;
		name++;
	}
	return *name == '\0';
}

static BOOL find_next_entry(struct platform_find *find, LPWIN32_FIND_DATAA data)
{
	char name[MAX_PATH];

	while (posix_directory_next(find->directory, name, sizeof(name)))
	{
		char full_path[1400];
		struct posix_file_information information;
		WIN32_FILE_ATTRIBUTE_DATA attributes;

		if (!wildcard_match(find->pattern, name))
			continue;
		snprintf(full_path, sizeof(full_path), "%s/%s", find->directory_path, name);
		if (posix_stat(full_path, &information) != 0)
			continue;
		fill_attribute_data(&information, &attributes);
		memset(data, 0, sizeof(*data));
		data->dwFileAttributes = attributes.dwFileAttributes;
		data->ftCreationTime = attributes.ftCreationTime;
		data->ftLastAccessTime = attributes.ftLastAccessTime;
		data->ftLastWriteTime = attributes.ftLastWriteTime;
		data->nFileSizeHigh = attributes.nFileSizeHigh;
		data->nFileSizeLow = attributes.nFileSizeLow;
		snprintf(data->cFileName, sizeof(data->cFileName), "%s", name);
		return TRUE;
	}
	SetLastError(ERROR_NO_MORE_FILES);
	return FALSE;
}

HANDLE WINAPI FindFirstFileA(LPCSTR file_name, LPWIN32_FIND_DATAA data)
{
	struct platform_find *find = calloc(1, sizeof(*find));
	struct platform_handle *handle;
	char xbox_directory[MAX_PATH];
	const char *separator = strrchr(file_name, '\\');

	if (!find)
	{
		SetLastError(ERROR_NOT_ENOUGH_MEMORY);
		return INVALID_HANDLE_VALUE;
	}
	if (!separator)
		separator = strrchr(file_name, '/');
	if (separator)
	{
		snprintf(xbox_directory, sizeof(xbox_directory), "%.*s", (int)(separator - file_name), file_name);
		snprintf(find->pattern, sizeof(find->pattern), "%s", separator + 1);
	}
	else
	{
		xbox_directory[0] = '\0';
		snprintf(find->pattern, sizeof(find->pattern), "%s", file_name);
	}
	platform_translate_path(xbox_directory, find->directory_path, sizeof(find->directory_path));
	find->directory = posix_directory_open(find->directory_path);
	ae_map_list_gate_note_directory(find->directory_path, find->directory != NULL); /* AE hook */
	if (!find->directory)
	{
		platform_set_last_error_from_errno(errno);
		free(find);
		return INVALID_HANDLE_VALUE;
	}
	handle = platform_handle_new(_platform_handle_find, find, find_destroy);
	if (!handle)
	{
		posix_directory_close(find->directory);
		free(find);
		SetLastError(ERROR_NOT_ENOUGH_MEMORY);
		return INVALID_HANDLE_VALUE;
	}
	if (!find_next_entry(find, data))
	{
		CloseHandle(handle);
		SetLastError(ERROR_FILE_NOT_FOUND);
		return INVALID_HANDLE_VALUE;
	}
	return handle;
}

BOOL WINAPI FindNextFileA(HANDLE find_file, LPWIN32_FIND_DATAA data)
{
	struct platform_handle *handle = platform_handle_get(find_file, _platform_handle_find);

	if (!handle)
		return FALSE;
	return find_next_entry(handle->data, data);
}

/* FindClose is an XDK macro for CloseHandle */
