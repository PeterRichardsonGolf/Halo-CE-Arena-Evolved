/*
AE_CE152_GLUE.C

What Content Evolved's build-152 code (the merged files) calls that this build does not carry, each answered as a build
without that part would: his Steam Workshop screen model (the Steam download stack is the Android host's alone here), his
bots API (AE's own bots are bots.c's), his Switch renderer and Linux input extras, the Custom Edition maps' folders and
files (the copy in cev/ is not part of this build), map sharing's lock and upload share, the replay keyboard hints, and
the server bots' roster calls.
*/

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "cseries/cseries.h"
#include "../include/halo_keyboard.h"
#include "../include/halo_linux_source_fixups.h"
#include "../include/halo_port_limits.h"
#include "../include/halo_ui_pointer.h"
#include "../src/port_config.h"
#include "../include/halo_firefight.h"
#include "../include/plasma_occlusion.h"
#include "map_share.h"
#include "controller_glyphs.h"
#include "bots.h"
#include "bots_common.h"
#include "cev/custom_edition_maps.h"
#include "cev/cache_file_formats.h"
#include "networking/network_server_manager.h"
#include "saved games/playlist_profile.h"

/* (platform.h and sdl_platform.h are not for game files: their calls declared here) */
void platform_log(char const *format, ...);
void platform_binding_capture_begin(void);
void platform_binding_capture_begin_keys(void);
void halo_binding_shown_name(const char *setting, char *shown, size_t size);
void halo_input_shown_name(const char *binding, char *shown, size_t size);
int platform_import_file_pick(const char *inbox, char *picked, int size);
int platform_import_file_pick_available(void);

/* ---------- Steam: the screen's model and the sign-in are ae_ce152_steam.c's (the one Steam client STEAM ACCOUNT uses) */

int community_net_enabled(void);

/* whether his map archive (map_archive.c: the GitHub raw files, the community server's catalog and a plain-HTTP
mirror) may be contacted: only with the community services consent (community.enabled and the services on), which
community_net_enabled answers. Without it his MAPS > BROWSE MAPS row is not listed (map_manager.c) and a rebuild
reports the map as having no archive (_tag_rebuild_map_no_archive). */
int steam_net_available(void) { return community_net_enabled(); }

/* ---------- his bots API (AE's bots are bots.c's) */

short bots_kind(void) { return 0; }
short bots_bot_joined_kind(long bot_index) { (void)bot_index; return 0; }
short bots_bot_own_skill(long bot_index) { (void)bot_index; return NONE; }
boolean bots_game_type_played(long game_engine_index) { (void)game_engine_index; return FALSE; }
void bots_clear_roster(void) { }
/* (a skill with no name of its own: the word his rows show for "the setting's") */
char const *bots_skill_name(short skill) { (void)skill; return "default"; }
char const *bots_setting_key(char const *name) { return name; }

/* (Firefight's difficulty words and the score multiplier each takes off: his menus' rows) */
short bots_difficulty_from_string(char const *skill)
{
	if (!skill || !skill[0])
		return 1;
	if (!strcmp(skill, "easy") || !strcmp(skill, "recruit"))
		return 0;
	if (!strcmp(skill, "normal") || !strcmp(skill, "distributed"))
		return 1;
	if (!strcmp(skill, "heroic") || !strcmp(skill, "veteran"))
		return 2;
	if (!strcmp(skill, "legendary"))
		return 3;
	return 1;
}

float bots_difficulty_multiplier_penalty(short difficulty)
{
	switch (difficulty)
	{
	case 0:
		return 0.5f;
	case 2:
		return 1.5f;
	case 3:
		return 2.0f;
	default:
		return 1.0f;
	}
}

int bots_describe_unit(long unit_index, char *text, int size)
{
	(void)unit_index;
	(void)text;
	(void)size;
	return 0;
}

/* ---------- the server's bots (his network_server_manager.c's calls) */

boolean network_game_server_port_bot_add(long team_index, char *said, long said_size)
{
	(void)team_index;
	if (said && said_size > 0)
		said[0] = 0;
	return FALSE;
}

boolean network_game_server_port_bot_drop(long team_index, char *said, long said_size)
{
	return network_game_server_port_bot_add(team_index, said, said_size);
}

boolean network_game_server_port_host_bot_add(short kind, short skill, long team_index, char *said, long said_size)
{
	(void)kind;
	(void)skill;
	return network_game_server_port_bot_add(team_index, said, said_size);
}

boolean network_game_server_kick_machine_of_player(long machine_index, boolean ban);

/* AE's bots are players of machines BOTS_FIRST_MACHINE up that never joined: kicking that machine takes the bot out
(his sv_kick and sv_bot_drop ask for it by the bot's number) */
boolean network_game_server_port_host_bot_drop(long bot_index, char *said, long said_size)
{
	boolean dropped = bot_index >= 0 && bot_index < BOTS_MAXIMUM &&
		network_game_server_kick_machine_of_player(BOTS_MACHINE(bot_index), FALSE);

	if (said && said_size > 0)
		snprintf(said, (size_t)said_size, dropped ? "bot %ld dropped" : "no such bot", bot_index + 1);
	return dropped;
}

long network_game_server_port_bot_roster(long *bot_indices, long *team_indices, char (*names)[16], long maximum)
{
	(void)bot_indices;
	(void)team_indices;
	(void)names;
	(void)maximum;
	return 0;
}

unsigned char network_game_server_port_machine_joined(long machine_index) { (void)machine_index; return TRUE; }
boolean network_game_server_port_machine_local(long machine_index) { (void)machine_index; return FALSE; }

/* ---------- map sharing: the lock, the upload share, a tag profile's download */

void map_share_lock(void) { }
void map_share_unlock(void) { }
long map_share_upload_percent(void) { return 100; }

boolean map_share_tags_download_begin(char const *level_name, byte const *hash, unsigned long size)
{
	(void)level_name;
	(void)hash;
	(void)size;
	return FALSE;
}

/* ---------- the menus: which set is up (pc_menus_set is menu_tags.c's) */

boolean pc_menus_chupathingy(void) { return FALSE; }
boolean custom_xbox_multiplayer_maps_required(void) { return FALSE; }
/* (his map sharing carries Halo PC maps as a capability: this build's map sharing asks none) */
boolean halo_pc_maps_required(void) { return FALSE; }

/* ---------- Custom Edition maps (the copy in cev/ is not in this build: no folders, no files) */

boolean custom_edition_cache_tags_loaded(void) { return FALSE; }
boolean custom_edition_cache_stock_tag(long tag_index) { (void)tag_index; return FALSE; }
boolean custom_edition_bitmap_hardware_format(struct bitmap_data *bitmap, struct D3DBaseTexture *texture)
{
	(void)bitmap;
	(void)texture;
	return FALSE;
}
void custom_edition_maps_scan_start(void) { }
boolean custom_edition_maps_scan_poll(void) { return TRUE; }
boolean custom_edition_maps_level_campaign(char const *level_name) { (void)level_name; return FALSE; }
short custom_edition_maps_folder_count(void) { return 0; }
char const *custom_edition_maps_folder_name(short index) { (void)index; return NULL; }
boolean custom_edition_maps_delete(short display_index, boolean whole_folder) { (void)display_index; (void)whole_folder; return FALSE; }

boolean custom_edition_maps_file_get(short display_index, struct custom_edition_map_file *file)
{
	(void)display_index;
	(void)file;
	return FALSE;
}

boolean custom_edition_maps_file_path(short display_index, char const *extension, char *path, long size)
{
	(void)display_index;
	(void)extension;
	if (path && size > 0)
		path[0] = 0;
	return FALSE;
}

void custom_edition_widget_renumber_set(custom_edition_widget_renumber_proc event_function,
	custom_edition_widget_renumber_proc game_data_input)
{
	(void)event_function;
	(void)game_data_input;
}

/* ---------- profiles of the settings (a profile's folder holds none here) */

void config_profile_use(int player, const char *folder) { (void)player; (void)folder; }

int config_profile_text(const char *folder, const char *name, char *text, size_t size)
{
	(void)folder;
	return config_text(name, text, size);
}

int config_profile_write(const char *folder, const char *name, const char *value)
{
	(void)folder;
	return config_set(name, value);
}

int config_set_text(const char *name, const char *value, char *error, size_t error_size)
{
	if (error && error_size)
		error[0] = 0;
	return config_set(name, value);
}

unsigned long playlist_profile_changes(void) { return 0; }

/* ---------- input: his keyboard, controller and import extras */

unsigned long halo_keyboard_actions_anywhere(void) { return 0; }
int halo_keyboard_typed_last(void) { return TRUE; }
int halo_replay_keyboard_last(void) { return TRUE; }

/* the key or mouse button a slot (0: the first, 1: the second) of an action's setting binds, as the keyboard labels it: the in-game prompts'
keycaps (keyboard_glyphs.c). 0 and "" when the slot is empty or no prompt names the action */
int halo_keyboard_binding_label(int action, int slot, char *shown, unsigned int size)
{
	static char const *const settings[HALO_KEYBOARD_PAUSE + 1] =
	{
		[HALO_KEYBOARD_MOVE_FORWARD] = "controls.move_forward", [HALO_KEYBOARD_MOVE_BACKWARD] = "controls.move_backward",
		[HALO_KEYBOARD_STRAFE_LEFT] = "controls.strafe_left", [HALO_KEYBOARD_STRAFE_RIGHT] = "controls.strafe_right",
		[HALO_KEYBOARD_JUMP] = "controls.jump", [HALO_KEYBOARD_CROUCH] = "controls.crouch",
		[HALO_KEYBOARD_FIRE] = "controls.fire", [HALO_KEYBOARD_THROW_GRENADE] = "controls.throw_grenade",
		[HALO_KEYBOARD_MELEE] = "controls.melee", [HALO_KEYBOARD_RELOAD] = "controls.reload",
		[HALO_KEYBOARD_ZOOM] = "controls.zoom", [HALO_KEYBOARD_SWITCH_WEAPON] = "controls.switch_weapon",
		[HALO_KEYBOARD_SWITCH_GRENADE] = "controls.switch_grenade", [HALO_KEYBOARD_ACTION] = "controls.action",
		[HALO_KEYBOARD_FLASHLIGHT] = "controls.flashlight", [HALO_KEYBOARD_SCOREBOARD] = "controls.scoreboard",
		[HALO_KEYBOARD_PAUSE] = "controls.pause",
	};
	char const *text;
	char name[64];
	size_t length;

	if (!shown || !size)
		return 0;
	shown[0] = 0;
	if (action < 0 || action > HALO_KEYBOARD_PAUSE || slot < 0 || !settings[action] || !(text = config_string(settings[action])))
		return 0;
	for (; slot > 0; slot--)
	{
		if (!(text = strchr(text, ',')))
			return 0;
		text++;
	}
	text += strspn(text, " ");
	length = strcspn(text, ",");
	while (length && text[length - 1] == ' ')
		length--;
	if (!length || length >= sizeof(name))
		return 0;
	memcpy(name, text, length);
	name[length] = 0;
	halo_input_shown_name(name, shown, size);
	return shown[0] != 0;
}

int halo_system_keyboard(void) { return 0; }
void halo_system_keyboard_again(void) { }
void halo_scoreboard_controller_set(int controller_index) { (void)controller_index; }
/* (his scoreboard's pad pick of a player to vote against: this platform layer has no pad reader for it, so nothing is picked) */
int halo_scoreboard_controller_read(int controller_index, short *stick_x, short *stick_y, int *a_down)
{
	(void)controller_index;
	if (stick_x)
		*stick_x = 0;
	if (stick_y)
		*stick_y = 0;
	if (a_down)
		*a_down = 0;
	return 0;
}
void platform_binding_capture_begin_keys(void) { platform_binding_capture_begin(); }

/* the first key or button an action's setting (controls.pause) binds, as the keyboard labels it; "-" for none */
void halo_binding_shown_name(const char *setting, char *shown, size_t size)
{
	const char *text = config_string(setting);
	char name[64];
	size_t length;

	if (!shown || !size)
		return;
	while (text && (*text == ' ' || *text == ','))
		text++;
	length = text ? strcspn(text, ",") : 0;
	snprintf(name, sizeof(name), "%.*s", (int)length, text ? text : "");
	while (*name && name[strlen(name) - 1] == ' ')
		name[strlen(name) - 1] = 0;
	if (!*name)
	{
		snprintf(shown, size, "-");
		return;
	}
	halo_input_shown_name(name, shown, size);
}

int platform_import_file_pick(const char *inbox, char *picked, int size)
{
	(void)inbox;
	if (picked && size > 0)
		picked[0] = 0;
	return FALSE;
}

int platform_import_file_pick_available(void) { return FALSE; }

/* ---------- his renderer's extras (Switch's: the draws they would change are drawn as before) */
/* (not in the Android Vulkan image, whose d3d8_vk.c has them: tools/android_build.py) */
#ifndef AE_GUEST_VK_TEXTURES

void halo_render_marker(char const *name) { (void)name; }
int halo_render_defer_sun_glow(void) { return 0; }
int halo_render_defer_water(void) { return 0; }
void halo_texture_clip(unsigned char clip, float low, float high) { (void)clip; (void)low; (void)high; }

void halo_texture_clip_stage(short stage, unsigned char three_dimensional, float low, float high)
{
	(void)stage;
	(void)three_dimensional;
	(void)low;
	(void)high;
}

void halo_draw_scissor(unsigned char on, float x0, float y0, float x1, float y1)
{
	(void)on;
	(void)x0;
	(void)y0;
	(void)x1;
	(void)y1;
}

unsigned char halo_screen_fast_warp(void) { return 0; }
void halo_screen_warp_blend(unsigned char on) { (void)on; }
unsigned char halo_screen_fast_blur(void) { return 0; }
#endif

/* ---------- the field textures plasma_occlusion.c writes (xbox_textures.c has them with HALO_GL_DYNAMIC_LIGHTING only) */

#if !defined(HALO_GL_DYNAMIC_LIGHTING) && !defined(AE_GUEST_VK_TEXTURES) /* (the Android Vulkan image's, tools/android_build.py) */
int halo_field_texture_write(const void *texture, const unsigned long *pixels, float reach)
{
	(void)texture;
	(void)pixels;
	(void)reach;
	return 0;
}

void halo_field_texture_forget(const void *texture) { (void)texture; }
#endif

/* ---------- Video Setup's driver archives (his spinner extras, Android) */

#if defined(HALO_ANDROID) && !defined(HALO_SWITCH)
/* source/interface/ui_widget.c asks spinner_string_list_extra_kind (his kind-by-kind form of the spinners' extra items, which
Arena Evolved's table form, spinner_extras, replaced) for the VULKAN DRIVER spinner of Video Setup: declared there, defined
nowhere. This answers "no extra items" (0, _spinner_extra_none), so the driver archives are not listed as items of that spinner.
(ui_widget.c's call, line 4326-4330, is the real fix.) */
short spinner_string_list_extra_kind(long string_list_index)
{
	(void)string_list_index;
	return 0;
}
#endif

/* ---------- his map archive's file connection (map_share.c's, not carried: mcc_share.c asks them where it has the host's file share) */

#if defined(HALO_ANDROID) || defined(HALO_PS5)
void map_share_file_share_token(unsigned long session, byte const *token, unsigned long direct_address,
	unsigned short direct_port)
{
	(void)session;
	(void)token;
	(void)direct_address;
	(void)direct_port;
}

boolean map_share_file_connection_wanted(void)
{
	return FALSE;
}
#endif

/* ---------- the 32-bit build and the 64-bit dedicated server: no Forge (port/forge is built into the 64-bit game only), no Steam stack: the calls his
files make unguarded answer as a game without them */

#if !defined(HALO_64BIT) || defined(HALO_SERVER)
struct player_starting_location;
union real_point3d;

int steam_https_get(char const *url, unsigned long maximum, unsigned char **body, unsigned long *size, int *status,
	char *error, int error_size)
{
	(void)url;
	(void)maximum;
	(void)body;
	(void)size;
	(void)status;
	if (error && error_size > 0)
		error[0] = 0;
	return 0;
}

int steam_tcp_connect(char const *host, int port, unsigned long milliseconds) { (void)host; (void)port; (void)milliseconds; return -1; }
int steam_socket_wait(int socket, unsigned long milliseconds, int writing) { (void)socket; (void)milliseconds; (void)writing; return -1; }

struct steam_http;
void steam_http_init(struct steam_http *http) { (void)http; }
void steam_http_close(struct steam_http *http) { (void)http; }

int steam_http_get(struct steam_http *http, char const *host, char const *path, unsigned long maximum,
	unsigned char **body, unsigned long *size, int *status, char *error, int error_size)
{
	(void)http;
	(void)host;
	(void)path;
	(void)maximum;
	(void)body;
	(void)size;
	(void)status;
	if (error && error_size > 0)
		error[0] = 0;
	return 0;
}

#endif

/* (and any 64-bit build without Forge too: port/forge is built into linux64 only, tools/forge_build.py FORGE_HOSTS) */
#if !defined(HALO_64BIT) || defined(HALO_SERVER) || !defined(OPENCE_ENABLE_FORGE) || !OPENCE_ENABLE_FORGE
struct player_starting_location;
union real_point3d;

int forge_custom_map_is_forge_made(short index) { (void)index; return 0; }
/* (the game's own network version, as forge_runtime_tags.c answers outside a Forge session: his classic browser lists the
games of that version) */
long forge_get_network_version(void)
{
	static int said;

	if (!said)
	{
		said = 1;
		platform_log("classic game list: it asks for network version %d, Forge games only: no", HALO_PORT_NETWORK_VERSION);
	}
	return HALO_PORT_NETWORK_VERSION;
}
int forge_level_loading_multiplayer(void) { return 0; }
void forge_trigger_save_map_action(void) { }

void forge_events_handle_message(long machine_index, unsigned short const *message, unsigned short size)
{
	(void)machine_index;
	(void)message;
	(void)size;
}

int forge_events_handles_message(unsigned short const *message, unsigned short size) { (void)message; (void)size; return 0; }
wchar_t const *forge_events_holopad_prompt_text(long device_index) { (void)device_index; return NULL; }
int forge_events_holopad_touched(long device_index, long unit_index) { (void)device_index; (void)unit_index; return 0; }
void forge_events_king_hill(long hill_id, int held, long team_index) { (void)hill_id; (void)held; (void)team_index; }
void forge_events_note(int note, long team_index) { (void)note; (void)team_index; }
int forge_events_object_bound(long object_index) { (void)object_index; return 0; }
int forge_respawn_managed_at(float x, float y, float z, int vehicle) { (void)x; (void)y; (void)z; (void)vehicle; return 0; }
/* (the level's first structure bsp, as a map with no Forge section is played) */
short forge_sections_first_structure_bsp(void) { return 0; }
int forge_sections_point_outside(union real_point3d const *point) { (void)point; return 0; }

int forge_sections_seal_move(float const from[3], float to[3], float velocity[3], float radius, float out_normal[3],
	float *out_d)
{
	(void)from;
	(void)to;
	(void)velocity;
	(void)radius;
	(void)out_normal;
	(void)out_d;
	return 0;
}

struct player_starting_location const *forge_sections_spawn_location(struct player_starting_location const *chosen,
	struct player_starting_location *scratch)
{
	(void)scratch;
	return chosen;
}

int forge_volumes_gravity_at(float x, float y, float z, float out_pull[3]) { (void)x; (void)y; (void)z; (void)out_pull; return 0; }

int forge_volumes_one_way_floor(float const from[3], float to[3], float velocity[3], float radius, float out_normal[3],
	float *out_d)
{
	return forge_sections_seal_move(from, to, velocity, radius, out_normal, out_d);
}

int forge_snap_editor_activate(short row) { (void)row; return 0; }
int forge_snap_editor_count(void) { return 0; }
void forge_snap_editor_measured(float const bounds_min[3], float const bounds_max[3]) { (void)bounds_min; (void)bounds_max; }
void forge_snap_editor_open(unsigned long group_tag, char const *tag_path) { (void)group_tag; (void)tag_path; }

short forge_snap_editor_points(float (*points)[3], short maximum, short *chosen)
{
	(void)points;
	(void)maximum;
	if (chosen)
		*chosen = NONE;
	return 0;
}

void forge_snap_editor_row(short row, char *name, size_t name_size, char *state, size_t state_size)
{
	(void)row;
	if (name && name_size)
		name[0] = 0;
	if (state && state_size)
		state[0] = 0;
}

short forge_snap_editor_row_count(void) { return 0; }
int forge_snap_editor_step(short row, short dir) { (void)row; (void)dir; return 0; }
int forge_snap_editor_tag_count(unsigned long group_tag, char const *tag_path) { (void)group_tag; (void)tag_path; return 0; }
#endif
