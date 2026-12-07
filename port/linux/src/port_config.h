/*
PORT_CONFIG.H

The native ports' settings, read from config.toml (port_config.c): next to
the executable on the desktop, in the data folder (the one holding maps/)
on Android, beside default.xbe (D:\) on the original Xbox. A missing file
is written with the defaults, commented out, so that a setting the player
has not chosen follows the version's default (a file from before that is
updated once). Each setting can also be set for one run with its HALO_*
environment variable, which wins over the file (the tools and the Android
app pass settings that way; the console has none).

Settings are named "section.key", as in the file: "display.vsync".
*/

#ifndef PORT_CONFIG_H
#define PORT_CONFIG_H

#include <stddef.h>

int config_boolean(const char *name);
long config_integer(const char *name);
long ae_config_integer_held(const char *name); /* AE hook */
double config_real(const char *name);
/* never NULL; "" when unset */
const char *config_string(const char *name);
/* sets a setting from its value as text ("true", "60", "1.5", "all"), and
writes it into config.toml (only its line changes); 1 on success */
int config_write(const char *name, const char *value);
/* (AE 0.9.4) this run found no config.toml: a first start (not a server, a probe or --help) */
int config_is_first_start(void); /* AE hook */
int config_write_boolean(const char *name, int value);
/* sets a setting for this run only, as its environment variable does
(config.toml is not changed); 1 on success */
int config_set(const char *name, const char *value);
/* a setting set from its value as config.toml writes it ("true", "4096", "\"900\""); 0, with why in error, for
no such setting or a value not of its type */
int config_set_text(const char *name, const char *value, char *error, size_t error_size);
/* a setting's value as text ("true", "60", "1.5", "all"); 0 if there is no
such setting */
int config_text(const char *name, char *text, size_t size);
/* the folder config.toml is in, with its separator */
void config_folder(char *path, size_t size);
/* a whole file (a UTF-8 path), NUL terminated, or NULL; free() it (the Android
guest has no SDL_LoadFile) */
char *config_file_read(const char *path, size_t *size);
/* sets a setting from its value as text for this run only, over the file's and the environment's (a daily challenge's:
community.c), without writing it; config_write still writes the file's. 1 on success. Cleared all at once */
int config_override(const char *name, const char *value);
void config_overrides_clear(void);
/* a setting's default, as text; 0 if there is no such setting */
int config_default(const char *name, char *text, size_t size);
/* The settings an existing config.toml has that a new version's defaults
would change (display.anti_aliasing, display.shadow_resolution,
display.menus, audio.buffer_frames on Android), until the player is asked:
the count, and in text one line a change, in words. They keep their old
values meanwhile, and the file is left as it is. A new file has the new
defaults and none pending; so has the dedicated server. */
int config_new_defaults_pending(char *text, size_t size);
/* the player's answer, once: 1 to follow the new defaults (a value an older
version wrote beside the commented one is taken out), 0 to keep the old
values, written into config.toml so that they stay. Either way
game.defaults_answered is written, so the question does not come again */
void config_new_defaults_answer(int use_new);
/* how many times config_write has changed a setting: what keeps one reads
it again when this moves */
unsigned long config_changes(void);
/* sets a setting from its value as text for this run only, over the file's
and the environment's (a daily challenge's: community.c), without writing
it; config_write still writes the file's. 1 on success. Cleared all at once */
int config_override(const char *name, const char *value);
void config_overrides_clear(void);

/* A player profile's own settings: settings.toml in its folder, beside its
blam.sav, holds those each profile keeps (Controls Setup's keys, Mouse
Settings' and Gyro Aim's); config.toml's are those it has not set, and a
game's with no profile. config_boolean and the rest give player 1's
profile's, and config_write writes a setting into it while there is one */
#define CONFIG_PROFILE_PLAYERS 4
/* whether a profile keeps the setting for itself */
int config_setting_per_profile(const char *name);
/* the profile local player 0 to 3 plays with: its folder (on this machine,
with or without its separator), NULL for none; its file read again */
void config_profile_use(int player, const char *folder);
/* a setting as that player has it */
int config_player_boolean(int player, const char *name);
double config_player_real(int player, const char *name);
const char *config_player_string(int player, const char *name);
/* a setting as the profile in the folder has it, as config_text gives it
(config.toml's, where it has not set it, or the setting is not a profile's) */
int config_profile_text(const char *folder, const char *name, char *text, size_t size);
/* writes a setting into the profile's file, and sets it for the players
playing with it (config_write's, for a setting that is not a profile's or
no folder) */
int config_profile_write(const char *folder, const char *name, const char *value);

/* whether this is a dedicated server (server.enabled, --server,
HALO_SERVER: port/linux/src/server_mode.c), whose settings the file holds */
int config_server_mode_enabled(void);

/* a setting, for a list of them (a dedicated server's Settings page): the
one at index; 0 past the last */
struct config_setting_info
{
	const char *name;
	/* "boolean", "integer", "real" or "string" */
	const char *type;
	/* NULL: none */
	const char *environment;
	const char *comment;
	/* as text, a string's without its quotes */
	char default_text[300];
	/* its environment variable sets it for this run */
	int pinned;
	/* this build writes it into config.toml */
	int written;
};
int config_setting_info(int index, struct config_setting_info *info);

/* the settings whose names begin with prefix ("server.") read from
config.toml again, but for those their environment variables set; 1 on
success (a file that cannot be read leaves them as they were) */
int config_reload(const char *prefix);

#endif
