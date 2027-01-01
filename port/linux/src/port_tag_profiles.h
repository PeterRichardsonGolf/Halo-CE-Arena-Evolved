/*
PORT_TAG_PROFILES.H

The tag injector's profiles in the data root's tag_injector folder
(port_tag_profiles.c): each a name and the tags taken out of Custom Edition
maps into it, as tag bundles, which the randomizer's Go Crazy adds to a
level (port/linux/game/tag_injector.c, which declares these for itself:
keep the two the same).
*/

#ifndef PORT_TAG_PROFILES_H
#define PORT_TAG_PROFILES_H

struct port_tag_store_region;

/* finds the profiles again: how many there are. Every profile and tag index
from before is gone */
long port_tag_profiles_scan(void);
/* how many profiles the last scan found, and how many times they have been
found (a profile made, deleted or changed is a scan) */
long port_tag_profiles_count(void);
unsigned long port_tag_profiles_scans(void);
/* a profile's name, as it was typed, and its folder's (the setting
game.tag_injection_profile names it by); "" past them */
const char *port_tag_profiles_name(long profile);
const char *port_tag_profiles_folder(long profile);
/* the profile of the folder `folder` (any case), or -1 */
long port_tag_profiles_find(const char *folder);
/* makes a profile named `name` (its folder's name made of its letters,
digits, spaces, - and _): its index, or -1 */
long port_tag_profiles_create(const char *name);
/* makes a profile named `name` (as port_tag_profiles_create) that is a copy
of another: its tags, their settings and its pack. Its index, or -1 (a copy
that could not be made whole is deleted) */
long port_tag_profiles_duplicate(long profile, const char *name);
/* deletes a profile, its folder and its bundles; 0 if it cannot */
int port_tag_profiles_delete(long profile);

/* a profile's tags, each the map it was taken out of (its file's name), its
group and its path */
long port_tag_profiles_tag_count(long profile);
const char *port_tag_profiles_tag_map(long profile, long tag);
unsigned long port_tag_profiles_tag_group(long profile, long tag);
const char *port_tag_profiles_tag_name(long profile, long tag);
/* a tag's bundle's bytes, as the last scan found it (0: missing), and the
bytes a profile's folder holds, all its tags' and its pack's (which keeps
what they share once); whether a tag is kept as a tag file and the pack's
regions (port_tag_store.c), not a bundle as it was taken out */
unsigned long port_tag_profiles_tag_size(long profile, long tag);
unsigned long port_tag_profiles_size(long profile);
int port_tag_profiles_tag_stored(long profile, long tag);
/* whether a tag is played (on), or kept in the profile and left out (off);
set_ writes the profile: 0 if it cannot. Turning a tag on clears its
"failed" setting */
int port_tag_profiles_tag_enabled(long profile, long tag);
int port_tag_profiles_tag_set_enabled(long profile, long tag, int enabled);
/* a tag's setting, by its key: "faction", "type" (an actor variant's) and
"class" (a weapon's), the randomizer's names for them, "custom_type", the
name of its own type it is chosen by, "hud", the HUD a weapon is drawn
with (tag_injector.h's stock HUDs), and
"name", the name the menus show it by (its path stays its map's),
"pickup", "text" when a weapon's pickup prompt names it in words rather
than with its HUD's icon, "pickup_text", the words it names it by then,
"third_person", the label of the stock weapon a player is animated holding it as,
and "failed", why it could not be played in the level last loaded, which turned
it off (tag_injector.c's tag_injector_failure_describe); "" when it is not
set (the randomizer finds it by the tag's name, its custom type is
the name it is shown by, a weapon keeps its own HUD, it is shown by its path's last part, and its pickup prompt is as
its map has it). set_ keeps the value's letters, digits, spaces, - and _
(lower case but for custom_type's, name's and pickup_text's), and writes the profile: 0 if it cannot */
const char *port_tag_profiles_tag_option(long profile, long tag, const char *key);
int port_tag_profiles_tag_set_option(long profile, long tag, const char *key, const char *value);
/* a profile's own settings, by their keys in profile.toml: "player_biped" (the path of the biped a level plays you as), "player_hands"
("path#map") and "player_movement" ("own"); "" when not set. set_ writes the profile: 0 if it cannot */
const char *port_tag_profiles_option(long profile, const char *key);
int port_tag_profiles_set_option(long profile, const char *key, const char *value);
/* A tag's edits (the Tag Editor's: port/linux/game/tag_editor.c): values
of its tags changed from its map's, each a number by its key
("trigger1.rate_of_fire"), which a level gives its tags as it adds them
([tags.edits] in profile.toml). How many, and of each its key and value;
_find says whether it has one of a key, and its value; set_ adds one or
changes it, clear_edits takes out those whose keys begin with prefix (all
of them: "") and clear_edit the one of a key, each writing the profile: 0 if
it cannot (a key of other than lower case letters, digits, . and _, or past
the most a tag has). */
long port_tag_profiles_tag_edit_count(long profile, long tag);
const char *port_tag_profiles_tag_edit_key(long profile, long tag, long edit);
double port_tag_profiles_tag_edit_value(long profile, long tag, long edit);
int port_tag_profiles_tag_edit_find(long profile, long tag, const char *key, double *value);
int port_tag_profiles_tag_set_edit(long profile, long tag, const char *key, double value);
int port_tag_profiles_tag_clear_edits(long profile, long tag, const char *prefix);
int port_tag_profiles_tag_clear_edit(long profile, long tag, const char *key);
/* a hash of a tag's settings and edits (what a share of it carries
besides its bundle), which changes when they do */
unsigned long port_tag_profiles_tag_signature(long profile, long tag);
/* the tag of a group and path (any case) of a profile, or -1: the first of
that path, or by a level's name of a tag it added beside its own of the
path, "path#map", that map's (a map's hands' name is "path#map" itself).
_from finds the one of that map alone (NULL: any) */
long port_tag_profiles_tag_find(long profile, unsigned long group, const char *name);
long port_tag_profiles_tag_find_from(long profile, unsigned long group, const char *name, const char *map);
/* whether a tag is a stock one (the campaign's, which the profile names
but does not hold: its settings and edits alone), and adds one of a group
and path, its map "stock" or the first "stock <n>" the profile has not of
that path: its index, or -1 */
int port_tag_profiles_tag_is_stock(long profile, long tag);
long port_tag_profiles_tag_add_stock(long profile, unsigned long group, const char *name);
/* adds a tag to a profile, with its bundle (`size` bytes), or replaces the
one of its group, path and map: with its file data's regions (`region_count` of
them, after its first `tags_size` bytes: tag_bundle_load_tags_regions), it
is kept as a tag file and the profile's pack has its regions, else as it
is; 0 if it cannot be written */
int port_tag_profiles_tag_add(long profile, const char *map, unsigned long group, const char *name,
	const void *bundle, unsigned long size, unsigned long tags_size, const struct port_tag_store_region *regions,
	long region_count);
/* takes a tag out of a profile, and deletes its bundle; 0 if it cannot */
int port_tag_profiles_tag_remove(long profile, long tag);
/* opens a tag's bundle for a level to read from, whatever profiles are
found meanwhile: a handle, and its size; -1 if it cannot be */
long port_tag_profiles_bundle_open(long profile, long tag, unsigned long *size);
/* reads `size` bytes at `offset` of an open bundle into buffer (the Xbox's
memory too); 0 unless all of them were read */
int port_tag_profiles_bundle_read_at(long handle, unsigned long offset, void *buffer, unsigned long size);
void port_tag_profiles_bundle_close(long handle);

/* writes a file whole, beside it first (a write cut short leaves it as it
was), and puts a file in another's place; 0 if it cannot */
int port_tag_profiles_file_write(const char *path, const void *bytes, unsigned long size);
int port_tag_profiles_file_replace(const char *from, const char *to);

/* A network game's shared profile (port/linux/game/tag_multiplayer.c): a
folder of tag_injector/.shared named for its id (lowercase letters and
digits: the host's own "host", a download's its hash's first digits),
opened alone into a slot of its own that no scan lists or forgets: the
index the functions above take it by, or -1. _close lets go of the slot;
_present says whether a folder of that id has a profile.toml; _delete
deletes the folder; _remove deletes a file of the shared folder (an
archive); _folder_make makes the shared folder (a download is written into
it). The path of a file of the shared folder (<id>.tagshare) into `path`. */
long port_tag_profiles_shared_open(const char *id);
void port_tag_profiles_shared_close(void);
int port_tag_profiles_shared(long profile);
int port_tag_profiles_shared_present(const char *id);
int port_tag_profiles_shared_delete(const char *id);
int port_tag_profiles_shared_remove(const char *name);
int port_tag_profiles_shared_folder_make(void);
void port_tag_profiles_shared_path(const char *name, char *path, unsigned long size);
/* A profile's tags on (of a group, or all: 0) in one file, `archive`: their
files, the profile's pack and its index as they are, a profile.toml of
them alone (each on, none failed), and the file `multiplayer` (a
multiplayer profile's: NULL for none) as multiplayer.toml, or `campaign` (a
campaign profile's, a co-op game's: NULL for none) as campaign.toml; how
many tags, 0 if none or it cannot be written. An archive made a shared profile's folder
(whole, or not at all: a folder of that id before is replaced); 0 if it
cannot be. */
/* the tags of other groups than the next share's group it holds too (a
multiplayer profile's players' bipeds and hands), by their names ("path#map":
a tag of that path and map) */
void port_tag_profiles_shared_extras_set(const char *const *names, long count);
long port_tag_profiles_shared_build(long profile, unsigned long group, const char *multiplayer, const char *campaign,
	const char *archive);
int port_tag_profiles_shared_unpack(const char *archive, const char *id);
/* (the community server's copy of a profile: tag_files_upload.c and
tag_rebuild.c) _upload_files lists a profile's files as _shared_build
shares them (its tags' files on, MCC's own content left out: counted in
left_out, the pack and its index as they are, and a profile.toml of them,
written to toml_path): names, paths and sizes, at most `maximum`; how many,
-1 if they cannot be listed. _file_read_at reads a file's bytes;
_file_hash_* hashes a file (the first 16 bytes of its BLAKE2b, as 32 hex
digits) a step of bytes at a time: _step 1 done, 0 more, -1 failed.
_shared_files_begin makes the shared folder `id` anew (empty, not copied
into the profiles yet); _shared_file_write writes a file of it, from an
offset (0 makes it anew) */
long port_tag_profiles_upload_files(long profile, const char *toml_path, char (*names)[128], char (*paths)[1024],
	unsigned long *sizes, long maximum, long *left_out);
int port_tag_profiles_file_read_at(const char *path, unsigned long offset, void *buffer, unsigned long size);
void *port_tag_profiles_file_hash_begin(const char *path);
int port_tag_profiles_file_hash_step(void *state, unsigned long step, char *digits, unsigned long size);
void port_tag_profiles_file_hash_end(void *state);
int port_tag_profiles_shared_files_begin(const char *id);
int port_tag_profiles_shared_file_write(const char *id, const char *name, unsigned long offset, const void *bytes,
	unsigned long size);
/* A client's copy of a share it downloaded, its own to play and change: a
profile named as the host's with " (online)" (its tags, settings and pack),
and the host's multiplayer or campaign profile playing it, if the share has one; made
once a share (a marker, <id>.imported, beside it: deleted, it is not made
again). The copy's index, else -1 (made before, or it cannot be). _all
copies every download not copied yet: how many. */
/* A saved Forge map's tags (forge_runtime_tags.c): a folder of
tag_injector/.baked named by the map's bake's id, in a slot of its own, so a
level plays them beside a chosen or shared profile. _build copies each of
the tags given (their profile and tag, `count` of them) and archives them as
_shared_build does, returning how many; _unpack makes the folder of an
archive, which _scratch_path names a place for. */
long port_tag_profiles_baked_build(const long *profiles, const long *tags, long count, const char *archive);
/* ... as _build, MCC's own content kept: a folder of this machine's alone,
never sent anywhere (a saved map's tags its bake left out, from this
machine's profiles: forge_runtime_tags.c). _tag_mcc_own, whether a tag is
MCC's own content (it never leaves this machine: no share, no bake) */
long port_tag_profiles_baked_build_local(const long *profiles, const long *tags, long count, const char *archive);
int port_tag_profiles_tag_mcc_own(long profile, long tag);
int port_tag_profiles_baked_unpack(const char *archive, const char *id);
int port_tag_profiles_baked_present(const char *id);
long port_tag_profiles_baked_open(const char *id);
void port_tag_profiles_baked_close(void);
void port_tag_profiles_baked_scratch_path(char *path, unsigned long size);

/* The game's own props (tools/prop_assets.py: Firefight's ordnance capsule,
Forge's weapon rack), from tag_props.bin beside config.toml, unpacked into
tag_injector/.props once per build and opened, in a slot of their own, for
the rest of the run: so a level plays them beside a chosen, shared or baked
profile. Its index, else -1 (the file is not there, or not one). */
long port_tag_profiles_props_open(void);

long port_tag_profiles_shared_import(const char *id);
long port_tag_profiles_shared_import_all(void);

/* A profile's identity (port_tag_meta.h), kept beside its profile.toml in
profile.meta.toml, which a scan reads, or makes for a profile of a build
before it (its profile.toml never changed for it): its id, its owner (an
account's social code, "" until known), its revision (one more each time a
scan finds its tags changed), its origin ("local", "copy" or "imported"), the
profile it is a copy of and at which revision, and its authors (everyone
whose it was, then its owner). "" and 0 for a profile of no identity (a
shared, baked or props one). */
const char *port_tag_profiles_id(long profile);
const char *port_tag_profiles_owner(long profile);
long port_tag_profiles_revision(long profile);
const char *port_tag_profiles_origin(long profile);
const char *port_tag_profiles_copied_from(long profile, long *revision);
int port_tag_profiles_author_count(long profile);
const char *port_tag_profiles_author(long profile, int author);
/* this install's account's public id (never its friend code, which only it
is shown), once the server says it: the owner of the profiles made here, and
of those made before it was known; a profile's owner or author written as
`private_code` (an earlier build's) is made it */
void port_tag_profiles_owner_set(const char *public_id, const char *private_code);
/* a tag's fingerprint: 32 hex digits of a BLAKE2b of its bundle's bytes,
taken when first wanted and kept in the meta until its file changes. 0 for a
stock tag, or one whose bundle cannot be read (digits "") */
int port_tag_profiles_tag_fingerprint(long profile, long tag, char *digits, unsigned long size);
/* a downloaded profile's tag given the fingerprint the host's manifest told
of it (32 hex digits), its bundle being the host's: not hashed again when
first wanted. Kept in memory until port_tag_profiles_meta_save writes the
profile's meta. 0 if it is not such a tag, or the digits are not one */
int port_tag_profiles_tag_fingerprint_seed(long profile, long tag, const char *digits);
int port_tag_profiles_meta_save(long profile);
/* where a tag came from: `source` "custom" (a Custom Edition map), "stock"
(the campaign's), "mcc" (an MCC map) or "unknown"; the map's file name, its
version (8 hex digits, map_share_hash_version's), its share hash (64 hex
digits) and its Steam Workshop item, each "" when not known; and how it was
found (port_tag_meta.h's match: "extracted", "name", "none", "ambiguous", or
"" before it was looked for). _set writes the meta; 0 if it cannot */
int port_tag_profiles_tag_source_set(long profile, long tag, const char *source, const char *map_file,
	const char *map_version, const char *map_hash, const char *workshop, const char *match);
const char *port_tag_profiles_tag_source(long profile, long tag, const char **map_file, const char **map_version);
const char *port_tag_profiles_tag_match(long profile, long tag);
/* whether a profile is a downloaded one (a network game's: origin
"downloaded", or "imported" of the old format), which stays as its owner
made it: the functions that change a profile refuse it, but while
_downloaded_writes allows (its updates, and its bundles stored again); and
whether it is unreliable (an old format share or a copy of one: its maps
and data not known to be the owner's, never published) */
int port_tag_profiles_downloaded(long profile);
int port_tag_profiles_unreliable(long profile);
void port_tag_profiles_downloaded_writes(int allowed);
/* whether a tag's bundle was taken out of an MCC map (its header's flag): 1,
0 for a Custom Edition map's, -1 when it cannot be read (or a stock tag) */
int port_tag_profiles_tag_from_mcc(long profile, long tag);

/* Share v2 (port/linux/game/tag_share2.c): a share told with its manifest,
by which a client with a downloaded profile of its owner's id downloads the
tags it has not got alone, and makes that profile the share in place.
_share_manifest writes the manifest of the share in .shared/<share_folder>
(its tags' groups, paths, maps, sizes and fingerprints) with the identity
given into text (the caller's), its length, or -1. _share_delta_build
archives the share's tags given (by their places in its profile.toml) as
whole bundles, with its profile.toml and multiplayer or campaign profile:
how many bundles, or -1. _downloaded_find is the downloaded profile of an
owner's id, _shared_downloaded the one that is a share (-1);
_downloaded_apply makes a downloaded profile the share unpacked as
.shared/<delta_id> (its tags not there taken out, its bundles added, its
settings, edits, name and multiplayer or campaign profile the share's);
_downloaded_identity gives it its owner's identity, as the share's (0 for
a profile of this machine's own of that id). _shared_folder_path is the
folder a share is played from: its own, or the downloaded profile that is
it. _shared_prune lets go of the shares' folders a downloaded profile is. */
long port_tag_profiles_share_manifest(const char *share_folder, const char *id, const char *owner, long revision,
	int unreliable, const char *const *authors, int author_count, char *text, unsigned long text_size);
long port_tag_profiles_share_delta_build(const char *share_folder, const long *tags, long count, const char *archive);
/* the bytes _share_delta_build's bundles come to, before it builds them
(each whole, its file data expanded: 0 when it cannot tell) */
unsigned long long port_tag_profiles_share_delta_estimate(const char *share_folder, const long *tags, long count);
long port_tag_profiles_downloaded_find(const char *id);
long port_tag_profiles_shared_downloaded(const char *id);
int port_tag_profiles_downloaded_apply(long profile, const char *delta_id);
int port_tag_profiles_downloaded_identity(long profile, const char *id, const char *owner, const char *const *authors,
	int author_count, long revision, int unreliable, const char *share);
void port_tag_profiles_shared_folder_path(const char *id, char *path, unsigned long size);
long port_tag_profiles_shared_prune(void);

/* (tag_publish.c's) a profile's publishing, in its meta: its visibility on
the community server ("" not published) and the revision the server has;
whether a downloaded one is boosted; a downloaded one's newer revision the
server has (0: none). _tag_source_more: a tag's source's map share hash and
Steam Workshop item ("" when not known), and how it was found */
const char *port_tag_profiles_published(long profile, long *revision);
int port_tag_profiles_published_set(long profile, const char *visibility, long revision);
int port_tag_profiles_boosted(long profile);
int port_tag_profiles_boosted_set(long profile, int boosted);
long port_tag_profiles_update_revision(long profile);
int port_tag_profiles_update_revision_set(long profile, long revision);
/* (tag_publish.c) the player's own's revision raised to revision (the
server has a newer one of it, sent from another install: this one's is
sent over it); 0 when it was that or more already */
int port_tag_profiles_revision_raise(long profile, long revision);
const char *port_tag_profiles_tag_source_more(long profile, long tag, const char **map_hash, const char **workshop);

/* (tag_rebuild.c) this install's account's public id ("" until known); and
a profile of the player's own made again from its published instructions
given back their id and revision, as published (0 when another profile
here has that id) */
const char *port_tag_profiles_owner_id(void);
int port_tag_profiles_identity_adopt(long profile, const char *id, long revision, const char *published);

#endif
