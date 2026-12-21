/*
PORT_TAG_META.H

A Tag Injector profile's identity (port_tag_meta.c): who made it, which
copy of which profile it is, its revision, and of each of its tags where it
came from and a fingerprint of what it holds. It is kept beside the
profile's profile.toml in a file of its own, profile.meta.toml, which no
build before it reads or writes: profile.toml stays exactly as it was, so a
profile is played, edited and shared by every build as before, and one of
those builds' (with no meta file, or with one an earlier build copied with
its folder) is given its meta the first time this one scans it.

	# the Tag Injector's profile's identity: profile.toml is the profile
	meta = 1
	id = "9f2c...": 32 hex digits, random, the profile's for good
	folder = "Brutes": the folder it was written for (another folder's copy
	  is a copy, or the folder was renamed)
	owner = "ABCD-EFGH": the account that made it (its social code); "" until
	  the server says this install's
	authors = ["ABCD-EFGH", ...]: everyone whose profile it was copied from,
	  then its owner
	origin = "local" | "copy" | "imported" | "downloaded": made here, a copy
	  of another profile, a network game's share of the old format (no owner
	  or sources: a build before the downloaded profiles sent it), or a
	  downloaded profile (its owner's id, kept as the owner has it)
	unreliable = true: its tags' maps and data are not known to be the
	  owner's (an old format share, or a copy of one, however far): played and
	  hosted as any, never published
	published = "public" | "unlisted" | "private", published_revision = 3:
	  published on the community server, and the revision it has
	boosted = true: a downloaded one, on its player's creator profile
	update_revision = 4: a downloaded one's newer revision the server has
	copied_from = "...", copied_revision = 3: a copy's original
	share = "...": an imported one's share
	revision = 1: one more each time a scan finds its tags changed
	created = 1764280000, modified = ...: seconds since the Unix epoch

	[[tags]]: each of the profile's, by group, path and map
	group = "weap", tag = "cmt\\weapons\\...", map = "tsce_multiplayerv1"
	data = "...": 32 hex digits, a BLAKE2b of its bundle's bytes ("" for a
	  stock tag, or until it is wanted), for the file's size and time
	file_size, file_time: its file's, as the fingerprint was taken
	settings = 123: port_tag_profiles_tag_signature's, its settings and edits
	source = "unknown" | "custom" | "stock" | "mcc": the kind of map it came from
	map_file, map_version, map_hash, workshop: that map's file, its version
	  (map_share_hash_version's 8 hex digits), its share hash, its Steam
	  Workshop item; "" when not known
	match = "extracted" | "name" | "none" | "ambiguous" | "": how the source
	  was found (taken out of it; a map of the name that has the tag's path;
	  looked for, and none or more than one found; not looked for)
*/

#ifndef PORT_TAG_META_H
#define PORT_TAG_META_H

#define PORT_TAG_META_FILE "profile.meta.toml"
#define PORT_TAG_META_FORMAT 1
#define PORT_TAG_META_ID_DIGITS 32
#define PORT_TAG_META_CODE_LENGTH 24
#define PORT_TAG_META_MAXIMUM_AUTHORS 16
#define PORT_TAG_META_FINGERPRINT_DIGITS 32

struct port_tag_meta_tag
{
	unsigned long group;
	char name[256];
	char map[64];
	char data[PORT_TAG_META_FINGERPRINT_DIGITS + 1];
	unsigned long file_size;
	unsigned long file_time;
	unsigned long settings;
	char source[16];
	char map_file[128];
	char map_version[12];
	char map_hash[72];
	char workshop[24];
	/* how its source was found: "extracted" (taken out of that map),
	"name" (a map of its map's name found here that has its path), "none"
	or "ambiguous" (looked for: no such map, or more than one); "" not yet */
	char match[16];
};

struct port_tag_meta
{
	char id[PORT_TAG_META_ID_DIGITS + 1];
	char folder[64];
	char owner[PORT_TAG_META_CODE_LENGTH];
	char authors[PORT_TAG_META_MAXIMUM_AUTHORS][PORT_TAG_META_CODE_LENGTH];
	int author_count;
	char origin[16];
	char copied_from[PORT_TAG_META_ID_DIGITS + 1];
	long copied_revision;
	char share[40];
	long revision;
	int unreliable;
	/* (tag_publish.c's) published on the community server: its visibility
	("public", "unlisted", "private"; "" not published) and the revision
	the server has; boosted (a downloaded one, on its player's creator
	profile); and a downloaded one's newest revision the server has (0:
	none heard, or none newer) */
	char published[12];
	long published_revision;
	int boosted;
	long update_revision;
	unsigned long created;
	unsigned long modified;
	struct port_tag_meta_tag *tags;
	long tag_count;
	/* (the scan's: its file was another folder's, as read) */
	int moved;
};

/* a tag as the scan found it */
struct port_tag_meta_seen
{
	unsigned long group;
	const char *name;
	const char *map;
	int stock;
	unsigned long settings;
	unsigned long file_size;
	unsigned long file_time;
};

/* The meta of the profile in `folder_path` (its folder's name `folder`), its
tags as the scan found them: read, or made (`imported_share` the share a
build before copied it in from, NULL for none), its tags brought up to
those (a revision more when they changed), and written when anything did.
`owner` is this install's account ("" when not yet known), which a profile
made here and of no owner yet is given. Returns 0 only when there is no
memory: a file that cannot be written is logged and tried again next scan. */
int port_tag_meta_sync(struct port_tag_meta *meta, const char *folder_path, const char *folder,
	const struct port_tag_meta_seen *seen, long seen_count, const char *owner, const char *imported_share);
/* a profile made here with no owner yet given `owner` (this install's
account, once the server says it), and written; 0 when it needed none */
int port_tag_meta_owner_fill(struct port_tag_meta *meta, const char *folder_path, const char *owner);
/* an owner's id written before as another (this install's friend code, as
a build before the public ids wrote it): its owner and authors made `to`;
written, 0 when it named neither */
int port_tag_meta_owner_replace(struct port_tag_meta *meta, const char *folder_path, const char *from, const char *to);
/* a downloaded profile's identity, its owner's as a network game's host
told it (share v2, tag_share2.c): its owner's id, owner, authors, revision
and whether it is unreliable, and the share it is the copy of; written */
int port_tag_meta_identity_set(struct port_tag_meta *meta, const char *folder_path, const char *id,
	const char *owner, const char *const *authors, int author_count, long revision, int unreliable, const char *share);
/* the meta made a network game's share's copy's (`share` its id): of no
owner known, and written */
int port_tag_meta_imported(struct port_tag_meta *meta, const char *folder_path, const char *share);
/* the meta made a copy's of `original` (its id and revision), with a new id,
`owner` its owner and among its authors after the original's; written */
int port_tag_meta_copied(struct port_tag_meta *meta, const char *folder_path,
	const struct port_tag_meta *original, const char *owner);
/* a new id for the profile, kept the rest as it is (a copy an earlier build
made with its folder: its original's id was its), marked a copy of it */
int port_tag_meta_split(struct port_tag_meta *meta, const char *folder_path);
/* the tag of a group, path and map, or NULL */
struct port_tag_meta_tag *port_tag_meta_tag_find(struct port_tag_meta *meta, unsigned long group, const char *name,
	const char *map);
/* writes the meta into the folder; 0 if it cannot be */
int port_tag_meta_write(const struct port_tag_meta *meta, const char *folder_path);
void port_tag_meta_dispose(struct port_tag_meta *meta);
/* digits of `count` random bytes, into `digits` (2 * count + 1) */
void port_tag_meta_random_digits(char *digits, int count);

#endif
