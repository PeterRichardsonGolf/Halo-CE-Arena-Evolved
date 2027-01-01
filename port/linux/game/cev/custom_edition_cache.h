/*
CUSTOM_EDITION_CACHE.H

What the native builds' cache file loader (source/cache/cache_files.c and
cache_files_windows.c) does with Halo Custom Edition caches (OpenSauce ones
are refused). By default it finds them, says what they are, and refuses
them. With the game.custom_edition setting on it loads and runs them
instead, which is experimental: their tags are laid out for Halo PC, and
custom_edition_cache.c and custom_edition_geometry.c convert what they know
to differ (docs/custom_edition_caches.md). The format itself is read by
cache_file_formats.c.
*/

#ifndef __CUSTOM_EDITION_CACHE_H
#define __CUSTOM_EDITION_CACHE_H

/* ---------- macros */

/* DamnationCE's 64-bit builds keep Xbox addresses apart from pointers; in
this build's they are the same */
#ifndef XBOX_POINTER
#if defined(HALO_ANDROID) || defined(HALO_MOVABLE_WINDOW)
/* (where the tags' addresses move: the tag cache, or the window, is not
where the map was written for, halo_port_window.h) */
#include "halo_port_window.h"
#define xbox_pointer(address) PORT_WINDOW_REBASE(address)
#define XBOX_POINTER(type, address) ((type *)PORT_WINDOW_REBASE(address))
#else
#define xbox_pointer(address) ((void *)(address))
#define XBOX_POINTER(type, address) ((type *)(address))
#endif
#define XBOX_ADDRESS(pointer) ((void *)(pointer))
#endif

/* ---------- constants */

/* Custom Edition maps and their resource maps (bitmaps.map, sounds.map,
loc.map) are kept apart from the game's own maps: in the data root's
custom_maps folder, then a Halo Custom Edition install's maps folder (the
platform's h:\ drive, when an installation is configured or found). */
/* (this build keeps Custom Edition maps in maps\ce of the data folder) */
#define CUSTOM_EDITION_MAP_DIRECTORY "d:\\maps\\ce\\"
#define CUSTOM_EDITION_INSTALL_MAP_DIRECTORY "h:\\maps\\"

/* A Custom Edition map's level name is this and its file's name
(custom_maps\a30 for custom_maps\a30.map), which the game's own levels'
never are: a map named as one of them (a30, bloodgulch) stays apart from it,
in the menus, the loader and network games. The game engine keeps 63
characters of a level name (game_engine.c, struct game_engine_stage). */
#define CUSTOM_EDITION_LEVEL_NAME_PREFIX "custom_maps\\"
#define CUSTOM_EDITION_MAXIMUM_LEVEL_NAME_LENGTH 63

/* ---------- structures */

struct bitmap_data;
struct cache_file_tag_header;
struct custom_edition_load_report;
struct scenario_object_datum;
struct structure_bsp;

/* ---------- prototypes/CUSTOM_EDITION_ERRORS.C */

boolean custom_edition_load_failed(char const *name, boolean network);

/* ---------- prototypes/CUSTOM_EDITION_CACHE.C */

/* Whether a tag of the Custom Edition map loaded is one of Halo PC's own, as
it shipped: read from bitmaps.map, sounds.map or loc.map. FALSE when no
Custom Edition map is loaded. */
boolean custom_edition_cache_stock_tag(
	long tag_index);

/* Borrowed until map unload; reads remain bounds checked by the source. */
struct resource_map const *custom_edition_cache_bitmap_resources(void);

/* When `header` (CACHE_FILE_HEADER_BYTES bytes, with `build` its build
string field) is a Custom Edition cache header that reached the Xbox loader,
logs why the file at `path` cannot run and returns TRUE: the map is refused,
not the game stopped. */
boolean custom_edition_cache_refuse(
	void const *header,
	char const *build,
	char const *path);

/* Whether a level name is a Custom Edition map's
(CUSTOM_EDITION_LEVEL_NAME_PREFIX): the cache file loader then reads it from
the Custom Edition maps folders alone, never from the game's own. */
boolean custom_edition_level_name(
	char const *level_name);

/* Each tag of the Custom Edition map `map_name` (a level name or a file
name), read from its file without loading it: its group and name to `visit`,
which returns 0 to stop. FALSE for no such map, or none read. */
/* the map's multiplayer player's body, shield, shield stun time and shield
recharge time (cache_file_formats.h's custom_edition_cache_player_shields) */
boolean custom_edition_map_player_shields(char const *map_name, float out[4]);
boolean custom_edition_map_tag_names_walk(
	char const *map_name,
	int (*visit)(void *context, unsigned long group_tag, char const *name),
	void *context);
/* Whether a level name is custom_maps\<name> of a map Forge saved (an Xbox
cache with Forge's FLG1 trailer), which custom_edition_level_name leaves out
(it loads as the game's own maps do); and whether a level name is either:
a map of custom_maps a network game shares (map_share.c), its version its
hash's, asked of the host when a joiner lacks it */
boolean custom_forge_map_level(
	char const *level_name);
boolean custom_edition_shared_level_name(
	char const *level_name);

/* Whether a level name is custom_maps\<name> of an Xbox multiplayer map (an
Xbox cache, version 5): the game's own format, unpacked into the map cache
as the game's maps are (cache_files_windows.c) rather than read by the Custom
Edition loader, under its level name, never taken for the game's map of the
name its header gives; a network game on one needs the
custom_xbox_multiplayer_maps capability of each machine
(network_extensions.h). */
boolean custom_xbox_map_level(
	char const *level_name);

/* Whether a level name is custom_maps\<name> of a Halo PC map (a version 7
cache: retail Halo PC's, and HaloMD's), which a build loads only once it
reads that version (cache_file_formats.c's "Halo PC maps"); a network game
on one needs the halo_pc_maps capability of each machine
(network_extensions.h). A Custom Edition map whose data only this build
corrects is not one: a machine that cannot load it is on its own. */
boolean custom_halo_pc_map_level(
	char const *level_name);

/* A host: the level name `name` (a buffer of `size`, the game record's or
the advertisement's) made the game protocol's name of its map
(map_wire_names.h): a Halo PC map's is ChupathingyCE's for it. */
void custom_edition_level_wire_name(
	char *name,
	long size);
/* A client: a map name from the host's game record or advertisement (a
buffer of `size`) made the level name this machine plays it by, and, for
the record (`remember`), kept for what this machine says back
(map_wire_name_for_host). */
void custom_edition_level_from_wire_name(
	char *name,
	long size,
	boolean remember);

/* TRUE when Custom Edition maps may run (game.custom_edition) and the level
`level_name` is a Custom Edition map's whose file is a Custom Edition cache:
it is then read in place, never copied to the cache partition. */
boolean custom_edition_cache_playable(
	char const *level_name);
/* Whether the map `map_name` (a level name or a file name) has a file in the
Custom Edition maps folders, whatever it holds. */
boolean custom_edition_map_file_present(
	char const *map_name);
/* The version of the level's map, a network game record's
(map_share_hash_version): of the map a host's game was given
(map_share_level_name_choose), else of the level's file; 0 if it has none. */
unsigned long custom_edition_map_version(
	char const *level_name);
/* The file of the map `map_name` (a level name or a file name) in the
Custom Edition maps folders, into `path` (256 characters): in a network game
on that level, the file of the game's version
(custom_edition_map_find_version), else custom_edition_map_file_named's.
FALSE if none. */
boolean custom_edition_map_file_path(
	char const *map_name,
	char *path);
/* ... a network game's map's file looked for again at once: the maps
changed (custom_edition_maps_look_again) */
void custom_edition_map_paths_forget(
	void);
/* ... the file the name names, whatever version a network game is on:
<name>.map; for a name without a hash, the custom_maps folder's map of that
name and a hash (<name>_<hash>.map, another version's) if it is the one;
for a name with one (a build of before's level name), the map of the name
without it, if the hash is its. */
boolean custom_edition_map_file_named(
	char const *map_name,
	char *path);
/* ... the file of the level's name and `version` (map_share_hash_version's):
<name>.map in a maps folder, or the custom_maps folder's <name>_<hash>.map. */
boolean custom_edition_map_find_version(
	char const *level_name,
	unsigned long version,
	char *path);
/* The resource map of `type` (enum resource_map_type: bitmaps.map,
sounds.map, loc.map) in the first maps folder that has it, into `path` (256
characters); FALSE if none has it. */
boolean custom_edition_resource_map_file_path(
	short type,
	char *path);
/* whether this machine has that resource map at all: as above, or in an
installed MCC (steam_workshop.c), which it plays from but does not share */
boolean custom_edition_resource_map_present(
	short type);
/* The resource maps the level's map needs (a bit, 1 << type, for each
resource map its tags are held in: cache_file_resource_maps_needed); 0 if
it has no file, or none. */
unsigned long custom_edition_map_resource_maps_needed(
	char const *level_name);
/* the file of the Custom Edition map loaded, or NULL */
char const *custom_edition_cache_loaded_path(
	void);
/* Whether the map `map_name` names (a map's script's map_name: a file name,
without its .map) is in the folder of the Custom Edition map loaded: then its
level name (custom_maps\<name>, `level_name_size` characters) is in
`level_name`, and that level loads that file. FALSE with no Custom Edition
map loaded, or none of the name beside it. */
boolean custom_edition_map_beside_loaded(
	char const *map_name,
	char *level_name,
	short level_name_size);
/* Whether this machine can play the level `level_name` (custom_maps\<name>),
as a network game's client must: a file of it of the host's version
(`version`, custom_edition_map_version's on the host; 0 for any), a Custom
Edition cache, Custom Edition maps able to run, and the resource maps it
needs present. When not, `message` (`message_size` characters) says why, for
the player, and what to do. */
boolean custom_edition_cache_present(
	char const *level_name,
	unsigned long version,
	char *message,
	long message_size);

/* port: whether a Custom Edition cache that is not yet a file (`source`, a
map Forge built in memory: port/forge/src/forge_cache_builder.c) loads as the
level would: its tag data and the tags it keeps in the resource maps fit below
its structure BSPs, and the rest of custom_edition_cache_load's checks. When
not, `message` (`message_size` characters) says why. TRUE when it cannot be
told (no memory for the check). */
struct cache_file_source;
boolean custom_edition_cache_source_loads(
	struct cache_file_source *source,
	char *message,
	long message_size);

/* The scenario type of the Custom Edition cache at `path`: a campaign map's
(_scenario_type_solo, played alone or as network co-op) or a multiplayer
map's, or another; NONE if it is no Custom Edition cache (nor an Xbox
multiplayer map: custom_xbox_map_level); *xbox_map (NULL: not asked) whether it
is an Xbox map, *checksum its header's. `path` is the file a folder's listing found
(custom_edition_maps.c), opened once. */
/* port: the display name a map Forge saved has in its header (Forge's
map settings, port/forge/src/forge_map_settings.c), into `name` (`size`
bytes); FALSE for a map with none */
boolean custom_edition_cache_file_forge_name(
	char const *path,
	char *name,
	long size);
short custom_edition_cache_file_scenario_type(
	char const *path,
	boolean *xbox_map,
	unsigned long *checksum);

/* ---------- Community Maps' downloads (map_download.c) */

/* custom_maps' folders and the maps in them, valid until
custom_edition_map_paths_forget */
struct custom_edition_folders const *custom_edition_map_folders(void);
/* whether no map (or description) has the name of the file <name>.map */
boolean custom_edition_download_available(
	char const *filename);
/* Check a staged file before giving it a level name. */
boolean custom_edition_download_valid(
	char const *path,
	unsigned long bytes,
	unsigned long checksum,
	boolean *campaign);

/* Loads the Custom Edition map `map_name` names into its tag cache and
converts its tags for this build, copying its cache header to `header`
(CACHE_FILE_HEADER_BYTES bytes); returns its tag index header, or NULL after
logging why the map cannot be loaded. */
struct cache_file_tag_header *custom_edition_cache_tags_load(
	char const *map_name,
	void *header);

/* whether a Halo Custom Edition install's maps folder is to be looked in */
boolean custom_edition_install_present(
	void);

/* The locale resource map (loc.map) of the maps folders, which holds the
text of the Custom Edition the maps come from, in its language: opened (FALSE
if there is none, or it is not one) until custom_edition_locale_close. */
boolean custom_edition_locale_open(
	void);
void custom_edition_locale_close(
	void);
/* The strings of its unicode string list tag `name` (as
"ui\\shell\\main_menu\\..."): each string's UTF-16 characters, its
terminator included, lengths[index] of them from strings[index]. One
block, released with free(); NULL if it holds no such list, or one that
does not fit in its tag. */
struct custom_edition_string_list
{
	long count;
	unsigned short const **strings;
	long *lengths;
};
struct custom_edition_string_list *custom_edition_locale_strings(
	char const *name);
boolean custom_edition_cache_tags_loaded(
	void);
/* Whether the structure bsp reference (of the loaded map's scenario) names
bytes of the map that load to the top of its tag cache, above its tags:
logged when not. */
struct scenario_structure_bsp_reference;
boolean custom_edition_structure_bsp_reference_valid(
	struct scenario_structure_bsp_reference const *reference);
/* Whether the Custom Edition map loaded relies on a Halo PC behaviour (enum
custom_edition_behaviour, cache_file_formats.h); FALSE when none is loaded. */
boolean custom_edition_cache_relies_on(
	short behaviour);
void custom_edition_cache_tags_unload(
	void);

/* Loads the Custom Edition map at `path` into the tag cache for its tags to
be taken out as tag bundles (tag_bundle.h, tag_injector.c), while no Custom
Edition map is played (at the main menu): its tags are converted and checked
as for play, but for its models, which a bundle keeps as Halo PC's; of its
sounds, those `sound_tags` names (as custom_edition_sounds_decode_tags;
none for NULL, the conversion silencing those this build cannot play) are
decoded. Its tag header, or NULL after logging why. Loading it again, or
another, lets the one before go. */
struct tag_bundle_source;
void *custom_edition_cache_bundle_open(
	char const *path,
	byte const *sound_tags,
	long sound_tag_count);
/* The map custom_edition_cache_bundle_open loaded, as tag_bundle_write
reads one (all of it zero when none is). */
void custom_edition_cache_bundle_source(
	struct tag_bundle_source *source);
void custom_edition_cache_bundle_close(
	void);

/* Reads `size` bytes of the loaded map at `offset`, which counts in the
combined space of the map, its bitmaps.map and its sounds.map
(custom_edition_cache_combine_resource_offsets), for the tag `tag_index` as
cache_file_read names it (NONE, or a tag handle, or for sounds whatever the
permutation holds); bitmap pixels are converted as they arrive. */
void custom_edition_cache_read(
	long tag_index,
	long offset,
	long size,
	void *buffer);

/* ---------- prototypes/CUSTOM_EDITION_BITMAPS.C */

/* Whether this build can draw every bitmap of a tag cache
custom_edition_cache_load filled (`loaded_bytes` of it in use) from
Custom Edition pixels; logs the first it cannot. */
boolean custom_edition_bitmaps_verify(
	byte *tag_cache,
	unsigned long loaded_bytes);

/* Finds the bitmaps of a tag cache custom_edition_cache_load filled whose
channels Halo PC keeps elsewhere (multipurpose maps and HUD meters), which
the renderer is to sample in this build's order as their pixels arrive;
FALSE after logging why it cannot. custom_edition_bitmaps_dispose forgets
them either way. */
boolean custom_edition_reordered_bitmaps_find(
	byte *tag_cache,
	unsigned long loaded_bytes,
	unsigned long behaviours);
/* As custom_edition_reordered_bitmaps_find, in the loaded map's tags, which
the validator has checked: for the bitmaps of mods (mod_bitmaps.c), Halo
PC's on any map. FALSE after logging why it cannot. */
boolean custom_edition_loaded_reordered_bitmaps_find(
	void);
/* (port) After it: the bitmaps a sequence of the bitmap tag `handle` names
(all of the tag's for NONE) drawn in `channel_order` (enum
custom_edition_channel_order) whatever was found: an MCC map's bundle's
model shaders and HUD meters whose flags say their channels are in Xbox
order already (tag_injector.c) */
void custom_edition_reordered_bitmaps_override(
	long handle,
	short sequence_index,
	short channel_order);
/* The order (enum custom_edition_channel_order) Halo PC keeps the channels
of bitmap `bitmap_index` of the tag `handle` names in, of those found. */
short custom_edition_bitmap_channel_order(
	long handle,
	long bitmap_index);
/* Whether the texture cache can draw `bitmap` from pixels laid out as a
Halo PC tag lays them out (rasterizer_xbox_bitmap_rebuild_hardware_format
makes them the hardware's): the game's bitmap_verify, a format with a
hardware texture, sizes it can swizzle, and every pixel its levels need. */
boolean custom_edition_bitmap_drawable(
	struct bitmap_data *bitmap);
/* Decodes every sound permutation of a tag cache custom_edition_cache_load
filled (its resource offsets combined) that this build would not play: Ogg
Vorbis, uncompressed, or mono at 44 kHz. Each is encoded again in memory as
Xbox ADPCM in a format this build plays, its samples at decoded_offset and
on in the combined offset space, where custom_edition_sounds_read serves
them, up to decoded_limit bytes of them. A sound that cannot be converted,
or would go past the limit, is silenced. custom_edition_sounds_dispose lets
the samples go. */
boolean custom_edition_sounds_decode(
	byte *tag_cache,
	unsigned long loaded_bytes,
	long tag_count,
	long decoded_offset,
	unsigned long decoded_limit,
	void (*progress)(long done, long total));
/* ... of the sound tags `tags` names alone (a flag for each of the first
`tag_count` tags, by absolute index; NULL: every one): the sounds of the
tags taken out as bundles (custom_edition_cache_bundle_open), not the
whole map's. `progress` (or NULL) is told of each tag gone through. */
boolean custom_edition_sounds_decode_tags(
	byte *tag_cache,
	unsigned long loaded_bytes,
	long decoded_offset,
	unsigned long decoded_limit,
	byte const *tags,
	long tag_count,
	void (*progress)(long done, long total));
/* The samples `data` (`data_bytes` of them) of a sound permutation of
`compression` (16-bit PCM, little-endian or `big_endian`; Xbox ADPCM; Ogg
Vorbis), `channels` channels at `rate`, encoded as Xbox ADPCM at
`encoded_rate`: a buffer of the game's allocator of *encoded_bytes; NULL
when they cannot be (mod_sounds.c) */
byte *custom_edition_sounds_encode(
	byte const *data,
	long data_bytes,
	short compression,
	boolean big_endian,
	long channels,
	long rate,
	long encoded_rate,
	unsigned long *encoded_bytes);
/* the bytes of the samples custom_edition_sounds_decode made */
unsigned long custom_edition_sounds_decoded_bytes(
	void);
boolean custom_edition_sounds_read(
	long offset,
	long size,
	void *buffer);
void custom_edition_sounds_dispose(
	void);

void custom_edition_bitmaps_dispose(
	void);

/* Called when `pixels` were read from `offset` for the tag `tag_index`
names: when those are the pixels of one of its bitmaps, lays them out as
the texture cache expects of an Xbox bitmap. */
void custom_edition_bitmap_pixels_arrived(
	byte *tag_cache,
	unsigned long loaded_bytes,
	long tag_index,
	long offset,
	void *pixels);

struct D3DBaseTexture;
boolean custom_edition_bitmap_hardware_format(struct bitmap_data *bitmap, struct D3DBaseTexture *texture);

/* ---------- prototypes/CUSTOM_EDITION_SCRIPTS.C */

/* Gives every function call and engine global reference of the scripts of
a tag cache custom_edition_cache_load filled this build's index for the
name the script keeps; FALSE after logging why when a script uses one this
build does not have or does not keep its name. */
boolean custom_edition_scripts_convert(
	byte *tag_cache,
	unsigned long loaded_bytes);

/* ---------- prototypes/CUSTOM_EDITION_OBJECTS.C */

/* Whether a Custom Edition map is running a multiplayer game whose vehicles
are chosen by their placements' spawn flags (also declared for the game in
halo_linux_source_fixups.h). */
boolean custom_edition_vehicles_by_placement(
	void);
/* Whether the vehicle placement `placement` is placed at the start of the
running game. */
boolean custom_edition_vehicle_placement_allowed(
	struct scenario_object_datum const *placement);

/* ---------- prototypes/CUSTOM_EDITION_GEOMETRY.C */

/* The nodes a model part's vertices name, by its vertex buffer, when its
model has more nodes than the renderer skins at once
(rasterizer_model_part_skinning): their number, or 0 for any other part. */
struct vertex_buffer;
short custom_edition_part_palette(
	struct vertex_buffer const *vertex_buffer,
	byte const **nodes);

/* Gives every model of a tag cache custom_edition_cache_load filled
(`loaded_bytes` of it in use) this build's layout and compressed geometry in
buffers of its own, made from `model_data`, the model data the report
describes. Returns FALSE after logging why when a model cannot be converted:
the tags are then partly converted and must not be used.
custom_edition_models_dispose releases the buffers either way. */
boolean custom_edition_models_convert(
	byte *tag_cache,
	unsigned long loaded_bytes,
	struct custom_edition_load_report const *report,
	byte *model_data);
void custom_edition_models_dispose(
	void);

/* Gives the gbxmodel `model` of a tag bundle (the tag `name`, added to the
loaded map: tag_injector.c) this build's layout and compressed geometry in
buffers of its own, made from the bundle's file data (`model_data_size`
bytes), where each part's vertices and strip are at its offsets, which
`read` reads (`size` bytes at `offset`, FALSE unless all were read). FALSE
after logging why: the model is then partly converted and must not be
drawn. custom_edition_injected_models_dispose releases the buffers of every
one either way. */
struct model;
typedef boolean (*custom_edition_model_data_read_proc)(
	void *context,
	unsigned long offset,
	unsigned long size,
	void *buffer);
boolean custom_edition_injected_model_convert(
	struct model *model,
	char const *name,
	unsigned long model_data_size,
	custom_edition_model_data_read_proc read,
	void *context);
void custom_edition_injected_models_dispose(
	void);

/* Keeps a little of the Xbox's contiguous memory from a level's added tags,
which take what they find, for the menus and markers that load after them. */
void level_contiguous_reserve_hold(
	void);
void level_contiguous_reserve_release(
	void);

/* Called by scenario_structure_bsp_load and scenario_structure_bsp_unload
for the structure BSPs of a Custom Edition map: gives its materials
compressed vertices and buffers, or releases them. The load returns FALSE
after logging why when that fails. */
boolean custom_edition_structure_bsp_load(
	struct structure_bsp *structure_bsp);
void custom_edition_structure_bsp_unload(
	void);

#endif
