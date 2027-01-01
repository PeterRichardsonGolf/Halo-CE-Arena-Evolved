/* Share v2: a network game's share told with its manifest (tag_share2.h). */

#include "cseries.h"
#include "cseries/cseries_windows.h"
#include <xtl.h>
#include "cseries/errors.h"
#include "bungie_net/common/message_header.h"
#include "bungie_net/common/thread.h"
#include "game/game.h"
#include "networking/network_game_globals.h"

#include "ae_net_extensions.h"
#include "map_share.h"
#include "network_distributed.h"
#include "tag_multiplayer.h"
#include "tag_publish.h"
#include "tag_share2.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* port/linux/src/port_tag_profiles.c's (port_tag_profiles.h) */
long port_tag_profiles_scan(void);
long port_tag_profiles_tag_find_from(long profile, unsigned long group, char const *name, char const *map);
int port_tag_profiles_tag_fingerprint(long profile, long tag, char *digits, unsigned long size);
int port_tag_profiles_tag_fingerprint_seed(long profile, long tag, const char *digits);
int port_tag_profiles_meta_save(long profile);
char const *port_tag_profiles_id(long profile);
char const *port_tag_profiles_owner(long profile);
long port_tag_profiles_revision(long profile);
int port_tag_profiles_unreliable(long profile);
int port_tag_profiles_author_count(long profile);
char const *port_tag_profiles_author(long profile, int author);
char const *port_tag_profiles_name(long profile);
int port_tag_profiles_shared_present(char const *id);
int port_tag_profiles_shared_unpack(char const *archive, char const *id);
int port_tag_profiles_shared_delete(char const *id);
int port_tag_profiles_shared_remove(char const *name);
void port_tag_profiles_shared_path(char const *name, char *path, unsigned long size);
long port_tag_profiles_share_manifest(char const *share_folder, char const *id, char const *owner, long revision,
	int unreliable, char const *const *authors, int author_count, char *text, unsigned long text_size);
long port_tag_profiles_share_delta_build(char const *share_folder, long const *tags, long count, char const *archive);
unsigned long long port_tag_profiles_share_delta_estimate(char const *share_folder, long const *tags, long count);
long port_tag_profiles_downloaded_find(char const *id);
/* port_tag_store.c's */
void port_tag_store_lock_init(void);
int port_tag_profiles_downloaded_apply(long profile, char const *delta_id);
int port_tag_profiles_downloaded_identity(long profile, char const *id, char const *owner, char const *const *authors,
	int author_count, long revision, int unreliable, char const *share);
/* network_distributed.c's */
boolean network_distributed_server_send_to_machine_reliably(long machine_index, void *message, word size);
boolean network_distributed_client_send_reliably(void *message, word size);
/* tag_multiplayer.c's: an archive hashed as map sharing hashes it, and its
pieces' hashes let go (the C library's allocation, not the game's: this file's
free is cseries.h's debug_free, which would not find its header) */
boolean tag_multiplayer_archive_hash(char const *host_path, byte *hash, unsigned long *size, byte **piece_hashes,
	long *piece_count);
void tag_multiplayer_archive_hash_free(byte *piece_hashes);
unsigned long system_milliseconds(void);
int config_boolean(char const *name);
/* network_game_globals.c's (port) */
unsigned long network_game_server_machine_address(long machine_index);

/* ---------- constants */

enum
{
	/* the manifest's most bytes, and a message's part of it */
	MANIFEST_MAXIMUM_BYTES = 160 * 1024,
	MANIFEST_PART_BYTES = 3800,
	MANIFEST_MAXIMUM_TAGS = 256,
	MANIFEST_MAXIMUM_AUTHORS = 16,
	MANIFEST_ID_DIGITS = 32,
	MANIFEST_FINGERPRINT_DIGITS = 32,
	MANIFEST_MACHINES = HALO_PORT_MAXIMUM_NETWORK_MACHINES,
	/* how long a client waits for the host's answer before it asks again */
	DELTA_ASK_AGAIN_MILLISECONDS = 15000,
	/* a delta's most bytes: map sharing's sizes (and a Windows ftell) end
	short of 2 GB */
	DELTA_MAXIMUM_BYTES = 0x7FF00000,
};

/* (map sharing's name of the shares' folder, as tag_multiplayer.c has it) */
#define SHARE2_DIRECTORY "d:\\tag_injector\\.shared\\"

/* ---------- structures */

struct manifest_message
{
	struct distributed_message_header header;
	byte share_hash[TAG_MULTIPLAYER_HASH_BYTES];
	unsigned long total;
	unsigned long offset;
	unsigned long count;
	char bytes[MANIFEST_PART_BYTES];
};

struct delta_request_message
{
	struct distributed_message_header header;
	byte share_hash[TAG_MULTIPLAYER_HASH_BYTES];
	unsigned short count;
	unsigned short pad;
	unsigned short tags[MANIFEST_MAXIMUM_TAGS];
};

struct delta_offer_message
{
	struct distributed_message_header header;
	byte share_hash[TAG_MULTIPLAYER_HASH_BYTES];
	byte delta_hash[TAG_MULTIPLAYER_HASH_BYTES];
	unsigned long size;
	/* (0: none made: the client downloads the share whole) */
	unsigned long made;
};

#define MANIFEST_HEAD_BYTES offsetof(struct manifest_message, bytes)
#define DELTA_REQUEST_HEAD_BYTES offsetof(struct delta_request_message, tags)

struct manifest_tag
{
	unsigned long group;
	char fingerprint[MANIFEST_FINGERPRINT_DIGITS + 1];
	char map[64];
	char name[256];
};

struct manifest
{
	char id[MANIFEST_ID_DIGITS + 1];
	char owner[24];
	long revision;
	int unreliable;
	char authors[MANIFEST_MAXIMUM_AUTHORS][24];
	int author_count;
	struct manifest_tag tags[MANIFEST_MAXIMUM_TAGS];
	short tag_count;
};

/* ---------- globals */

static struct
{
	/* (the host) its share's hash and manifest (its length; 0: none) */
	byte hosted_hash[TAG_MULTIPLAYER_HASH_BYTES];
	/* (... and its archive's bytes: a delta as big is not built) */
	unsigned long hosted_size;
	char text[MANIFEST_MAXIMUM_BYTES];
	unsigned long length;
	/* ... each client's delta (made: its hash and size) */
	struct
	{
		boolean made;
		byte hash[TAG_MULTIPLAYER_HASH_BYTES];
		unsigned long size;
		/* (the machine it was made for: another joining at that index later
		asked for the share whole and was offered this, "The host's offer
		was not of this tag profile") */
		unsigned long address;
		/* (when it was built: the same ask again soon after gets it as it is) */
		unsigned long offered_at; /* AE hook */
	} deltas[MANIFEST_MACHINES];
	/* ... each client's ask not built yet (a delta is built on a thread of
	its own, one at a time: its bundles are hundreds of MB, which the game's
	thread stalled on for a minute, its clients timed out) */
	struct
	{
		boolean waiting;
		byte share_hash[TAG_MULTIPLAYER_HASH_BYTES];
		unsigned short count;
		unsigned short tags[MANIFEST_MAXIMUM_TAGS];
	} asks[MANIFEST_MACHINES];
} host;

/* the delta being built: what the thread is given, and what it gives back
(read once it has exited) */
static struct
{
	struct thread_reference *thread;
	long machine_index;
	byte share_hash[TAG_MULTIPLAYER_HASH_BYTES];
	unsigned short count;
	unsigned short tags[MANIFEST_MAXIMUM_TAGS];
	char host_path[1024];
	long built;
	boolean hashed;
	byte hash[TAG_MULTIPLAYER_HASH_BYTES];
	unsigned long size;
	byte *piece_hashes;
	long piece_count;
	unsigned long started_at;
	unsigned long address;
} delta_job;

static struct
{
	/* (a client) the manifest coming, of which share, and as read */
	byte share_hash[TAG_MULTIPLAYER_HASH_BYTES];
	char text[MANIFEST_MAXIMUM_BYTES];
	unsigned long total;
	unsigned long received;
	boolean complete;
	struct manifest manifest;
	boolean parsed;
	/* ... the delta asked for (when), and the host's answer */
	boolean asked;
	unsigned long asked_at;
	boolean answered;
	boolean answer_made;
	byte delta_hash[TAG_MULTIPLAYER_HASH_BYTES];
	unsigned long delta_size;
} client;

/* ---------- private code */

static void delta_jobs_update(boolean wait);

static void share2_header(
	struct distributed_message_header *header,
	byte type,
	word size)
{
	header->header = 0;
	build_message_header(&header->header, size, 2, 0);
	header->type = type;
	header->count = 1;
	header->game_time = game_in_progress() ? game_time_get() : 0;
	header->checkpoint_epoch = 0;
}

static boolean share2_hosting(
	void)
{
	return game_connection() == _game_connection_network_server;
}

static void delta_name(
	long machine_index,
	char *name,
	size_t size)
{
	snprintf(name, size, "delta%ld.tagshare", machine_index);
}

/* the manifest read into client.manifest: FALSE when it is not one */
static boolean manifest_parse(
	void)
{
	struct manifest *manifest = &client.manifest;
	char *line = client.text;
	boolean ended = FALSE;

	csmemset(manifest, 0, sizeof(*manifest));
	client.text[MIN(client.total, MANIFEST_MAXIMUM_BYTES - 1)] = 0;
	if (strncmp(line, "OCEM 1\n", 7))
		return FALSE;
	while (line && *line && !ended)
	{
		char *next = strchr(line, '\n');

		if (next)
			*next++ = 0;
		if (!strncmp(line, "id ", 3))
			snprintf(manifest->id, sizeof(manifest->id), "%s", line + 3);
		else if (!strncmp(line, "owner ", 6))
			snprintf(manifest->owner, sizeof(manifest->owner), "%s", line + 6);
		else if (!strncmp(line, "revision ", 9))
			manifest->revision = atol(line + 9);
		else if (!strncmp(line, "unreliable ", 11))
			manifest->unreliable = atoi(line + 11) != 0;
		else if (!strncmp(line, "author ", 7) && manifest->author_count < MANIFEST_MAXIMUM_AUTHORS)
			snprintf(manifest->authors[manifest->author_count++], sizeof(manifest->authors[0]), "%s", line + 7);
		else if (!strncmp(line, "tag\t", 4) && manifest->tag_count < MANIFEST_MAXIMUM_TAGS)
		{
			/* tag, group, fingerprint, size, map, path: tab separated */
			char *fields[6];
			short field = 0;
			char *cursor = line;
			struct manifest_tag *tag = &manifest->tags[manifest->tag_count];
			short index;

			while (field < 6)
			{
				fields[field++] = cursor;
				cursor = field < 6 ? strchr(cursor, '\t') : NULL;
				if (field < 6)
				{
					if (!cursor)
						return FALSE;
					*cursor++ = 0;
				}
			}
			if (strlen(fields[1]) != 4)
				return FALSE;
			tag->group = 0;
			for (index = 0; index < 4; index++)
				tag->group = tag->group << 8 | (unsigned char)fields[1][index];
			snprintf(tag->fingerprint, sizeof(tag->fingerprint), "%s", fields[2]);
			snprintf(tag->map, sizeof(tag->map), "%s", fields[4]);
			snprintf(tag->name, sizeof(tag->name), "%s", fields[5]);
			manifest->tag_count++;
		}
		else if (!strcmp(line, "end"))
			ended = TRUE;
		line = next;
	}
	return ended && strlen(manifest->id) == MANIFEST_ID_DIGITS;
}

static void client_forget(
	void)
{
	csmemset(&client, 0, sizeof(client));
}

/* (a client) the downloaded profile made the host's share: its tags given
the fingerprints the manifest told, not hashed again the next time a host
of it is joined (hundreds of MB, read while the game waits) */
static void manifest_fingerprints_seed(
	long profile)
{
	struct manifest const *manifest = &client.manifest;
	long seeded = 0;
	short index;

	if (profile == NONE || !client.parsed)
		return;
	for (index = 0; index < manifest->tag_count; index++)
	{
		struct manifest_tag const *tag = &manifest->tags[index];
		long kept;

		if (!strcmp(tag->fingerprint, "-"))
			continue;
		kept = port_tag_profiles_tag_find_from(profile, tag->group, tag->name, tag->map);
		if (kept != NONE && port_tag_profiles_tag_fingerprint_seed(profile, kept, tag->fingerprint))
			seeded++;
	}
	if (seeded)
		port_tag_profiles_meta_save(profile);
	error(_error_silent, "tag share: %ld of the manifest's %d fingerprints kept with the downloaded profile", seeded,
		manifest->tag_count);
}

/* ---------- public code */

boolean tag_share2_on(
	void)
{
	return config_boolean("network.tag_share") != 0;
}

void tag_share2_reset(
	void)
{
	delta_jobs_update(TRUE);
	csmemset(host.deltas, 0, sizeof(host.deltas));
	csmemset(host.asks, 0, sizeof(host.asks));
}

void tag_share2_hosted(
	long profile,
	byte const *share_hash,
	unsigned long share_size)
{
	char const *authors[MANIFEST_MAXIMUM_AUTHORS];
	int author_count = 0;
	long length;

	/* (a delta being built reads the share's folder: it is finished first) */
	delta_jobs_update(TRUE);
	host.length = 0;
	host.hosted_size = share_size;
	csmemset(host.deltas, 0, sizeof(host.deltas));
	csmemset(host.asks, 0, sizeof(host.asks));
	if (!tag_share2_on() || profile == NONE || !share_hash || !port_tag_profiles_id(profile)[0])
		return;
	while (author_count < MANIFEST_MAXIMUM_AUTHORS && author_count < port_tag_profiles_author_count(profile))
	{
		authors[author_count] = port_tag_profiles_author(profile, author_count);
		author_count++;
	}
	length = port_tag_profiles_share_manifest("host", port_tag_profiles_id(profile), port_tag_profiles_owner(profile),
		port_tag_profiles_revision(profile), port_tag_profiles_unreliable(profile), authors, author_count, host.text,
		sizeof(host.text));
	if (length <= 0)
	{
		error(_error_silent, "tag share: no manifest of %s: its clients download it whole",
			port_tag_profiles_name(profile));
		return;
	}
	host.length = (unsigned long)length;
	csmemcpy(host.hosted_hash, share_hash, sizeof(host.hosted_hash));
	error(_error_silent, "tag share: the manifest of %s (%s, revision %ld): %ld bytes", port_tag_profiles_name(profile),
		port_tag_profiles_id(profile), port_tag_profiles_revision(profile), length);
}

void tag_share2_manifest_send(
	long machine_index)
{
	struct manifest_message message;
	unsigned long offset;

	if (!tag_share2_on() || !share2_hosting() || !host.length || machine_index < 0 || machine_index >= MANIFEST_MACHINES)
		return;
	/* (message 170 goes to an Arena Evolved of generation 2 or later alone: any other client downloads the share whole) */
	if (!ae_net_extensions_wire_additions_to(machine_index))
		return;
	for (offset = 0; offset < host.length; offset += MANIFEST_PART_BYTES)
	{
		unsigned long count = MIN((unsigned long)MANIFEST_PART_BYTES, host.length - offset);
		word size = (word)(MANIFEST_HEAD_BYTES + count);

		csmemset(&message, 0, sizeof(message));
		share2_header(&message.header, _distributed_message_tag_manifest, size);
		csmemcpy(message.share_hash, host.hosted_hash, sizeof(message.share_hash));
		message.total = host.length;
		message.offset = offset;
		message.count = count;
		csmemcpy(message.bytes, host.text + offset, count);
		if (!network_distributed_server_send_to_machine_reliably(machine_index, &message, size))
			return;
	}
}

boolean tag_share2_share_file_for(
	long machine_index,
	char *path,
	long path_size,
	unsigned long *size,
	byte *hash)
{
	char name[32];

	if (!share2_hosting() || machine_index < 0 || machine_index >= MANIFEST_MACHINES || !host.deltas[machine_index].made)
		return FALSE;
	if (host.deltas[machine_index].address != network_game_server_machine_address(machine_index))
	{
		host.deltas[machine_index].made = FALSE;
		return FALSE;
	}
	delta_name(machine_index, name, sizeof(name));
	if (path)
		snprintf(path, (size_t)path_size, "%s%s", SHARE2_DIRECTORY, name);
	if (size)
		*size = host.deltas[machine_index].size;
	if (hash)
		csmemcpy(hash, host.deltas[machine_index].hash, TAG_MULTIPLAYER_HASH_BYTES);
	return TRUE;
}

boolean tag_share2_handles_message(
	unsigned short const *message,
	unsigned short size)
{
	struct distributed_message_header header;

	if (size < sizeof(header))
		return FALSE;
	csmemcpy(&header, message, sizeof(header));
	return header.type == _distributed_message_tag_manifest || header.type == _distributed_message_tag_delta_request ||
		header.type == _distributed_message_tag_delta_offer;
}

/* the delta thread: the client's tags archived, and the archive hashed */
static unsigned long __stdcall delta_job_run(
	void *input)
{
	long tags[MANIFEST_MAXIMUM_TAGS];
	short index;

	(void)input;
	for (index = 0; index < (short)delta_job.count; index++)
		tags[index] = delta_job.tags[index];
	delta_job.built = port_tag_profiles_share_delta_build("host", tags, delta_job.count, delta_job.host_path);
	delta_job.hashed = delta_job.built >= 0 && tag_multiplayer_archive_hash(delta_job.host_path, delta_job.hash,
		&delta_job.size, &delta_job.piece_hashes, &delta_job.piece_count);
	return 0;
}

/* (the host) no delta for a client's ask: it downloads the share whole */
static void delta_none_send(
	long machine_index,
	byte const *share_hash)
{
	struct delta_offer_message offer;

	csmemset(&offer, 0, sizeof(offer));
	csmemcpy(offer.share_hash, share_hash, sizeof(offer.share_hash));
	error(_error_silent, "tag share: no delta for machine %ld: it downloads the share whole", machine_index);
	share2_header(&offer.header, _distributed_message_tag_delta_offer, (word)sizeof(offer));
	network_distributed_server_send_to_machine_reliably(machine_index, &offer, (word)sizeof(offer));
}

/* (the host) a delta built: offered to its client (or none, and it
downloads the share whole) */
static void delta_job_offer(
	void)
{
	long machine_index = delta_job.machine_index;
	struct delta_offer_message offer;
	char name[32];
	char xbox_path[MAP_SHARE_PATH_SIZE];

	csmemset(&offer, 0, sizeof(offer));
	csmemcpy(offer.share_hash, delta_job.share_hash, sizeof(offer.share_hash));
	/* (a share hosted since, a game no longer hosted, or the machine gone
	(another at its index): it is asked again) */
	if (!share2_hosting() || !host.length ||
		csmemcmp(delta_job.share_hash, host.hosted_hash, sizeof(host.hosted_hash)) ||
		delta_job.address != network_game_server_machine_address(machine_index))
	{
		return;
	}
	if (delta_job.hashed && delta_job.size > DELTA_MAXIMUM_BYTES)
	{
		error(_error_silent, "tag share: machine %ld asked for %d tags: %lu bytes, more than can be sent", machine_index,
			delta_job.count, delta_job.size);
	}
	else if (delta_job.hashed)
	{
		delta_name(machine_index, name, sizeof(name));
		snprintf(xbox_path, sizeof(xbox_path), "%s%s", SHARE2_DIRECTORY, name);
		host.deltas[machine_index].size = delta_job.size;
		csmemcpy(host.deltas[machine_index].hash, delta_job.hash, sizeof(host.deltas[machine_index].hash));
		map_share_file_hashed(xbox_path, _map_share_file_tags, delta_job.size, delta_job.piece_hashes,
			delta_job.piece_count, delta_job.hash);
		host.deltas[machine_index].made = TRUE;
		host.deltas[machine_index].address = delta_job.address;
		host.deltas[machine_index].offered_at = system_milliseconds(); /* AE hook */
		csmemcpy(offer.delta_hash, delta_job.hash, sizeof(offer.delta_hash));
		offer.size = delta_job.size;
		offer.made = 1;
		error(_error_silent, "tag share: machine %ld asked for %d tags: %ld bundles, %lu bytes, in %lu ms",
			machine_index, delta_job.count, delta_job.built, offer.size, system_milliseconds() - delta_job.started_at);
	}
	if (!offer.made)
		error(_error_silent, "tag share: no delta for machine %ld: it downloads the share whole", machine_index);
	share2_header(&offer.header, _distributed_message_tag_delta_offer, (word)sizeof(offer));
	network_distributed_server_send_to_machine_reliably(machine_index, &offer, (word)sizeof(offer));
}

/* (the host) the delta thread's work taken when it has exited (waited for
when `wait`), and the next ask begun */
static void delta_jobs_update(
	boolean wait)
{
	long machine_index;

	if (delta_job.thread)
	{
		while (wait && !thread_has_exited(delta_job.thread))
			Sleep(1);
		if (!thread_has_exited(delta_job.thread))
			return;
		dispose_thread(delta_job.thread);
		delta_job.thread = NULL;
		delta_job_offer();
		/* (tag_multiplayer.c's allocator's, so freed there) */
		tag_multiplayer_archive_hash_free(delta_job.piece_hashes);
		delta_job.piece_hashes = NULL;
	}
	if (wait)
		return;
	for (machine_index = 0; machine_index < MANIFEST_MACHINES; machine_index++)
	{
		char name[32];
		long tags[MANIFEST_MAXIMUM_TAGS];
		unsigned long long estimate;
		short index;

		if (!host.asks[machine_index].waiting)
			continue;
		host.asks[machine_index].waiting = FALSE;
		if (!share2_hosting() || !host.length || csmemcmp(host.asks[machine_index].share_hash, host.hosted_hash,
			sizeof(host.hosted_hash)))
		{
			continue;
		}
		/* (a delta's bundles are whole, their file data expanded and each its
		own copy of what they share, where the share's pack holds it once and
		compressed: one at least as big as the share, already made, is not
		built. A host built 1.2 GB for 31 tags of a 650 MB share, a minute
		of its disk and the game slowed, and the client had timed out) */
		for (index = 0; index < (short)host.asks[machine_index].count; index++)
			tags[index] = host.asks[machine_index].tags[index];
		estimate = port_tag_profiles_share_delta_estimate("host", tags, host.asks[machine_index].count);
		if (host.hosted_size && estimate >= host.hosted_size)
		{
			error(_error_silent, "tag share: machine %ld asked for %d tags: %lu MB as a delta, the share %lu MB",
				machine_index, host.asks[machine_index].count, (unsigned long)(estimate >> 20), host.hosted_size >> 20);
			delta_none_send(machine_index, host.asks[machine_index].share_hash);
			continue;
		}
		csmemset(&delta_job, 0, sizeof(delta_job));
		delta_job.machine_index = machine_index;
		/* (its file is written over from here: an earlier offer is no more) */
		host.deltas[machine_index].made = FALSE; /* AE hook */
		csmemcpy(delta_job.share_hash, host.asks[machine_index].share_hash, sizeof(delta_job.share_hash));
		delta_job.count = host.asks[machine_index].count;
		csmemcpy(delta_job.tags, host.asks[machine_index].tags, sizeof(delta_job.tags));
		delta_name(machine_index, name, sizeof(name));
		port_tag_profiles_shared_path(name, delta_job.host_path, sizeof(delta_job.host_path));
		delta_job.started_at = system_milliseconds();
		delta_job.address = network_game_server_machine_address(machine_index);
		error(_error_silent, "tag share: machine %ld asked for %d tags: building them", machine_index, delta_job.count);
		port_tag_store_lock_init();
		if (create_thread(1, delta_job_run, NULL, &delta_job.thread))
			return;
		/* (no thread: built here, the game waiting) */
		delta_job.thread = NULL;
		delta_job_run(NULL);
		delta_job_offer();
		tag_multiplayer_archive_hash_free(delta_job.piece_hashes);
		delta_job.piece_hashes = NULL;
	}
}

/* (the host) a client's ask for the tags it has not got: archived for it,
on the delta thread */
static void host_delta_requested(
	long machine_index,
	struct delta_request_message const *request)
{
	/* (the same ask within the time a client waits: the offer kept, no new archive to build and hash) */
	if (host.deltas[machine_index].made && !host.asks[machine_index].waiting && host.length && /* AE hook */
		system_milliseconds() - host.deltas[machine_index].offered_at < DELTA_ASK_AGAIN_MILLISECONDS && /* AE hook */
		host.deltas[machine_index].address == network_game_server_machine_address(machine_index) && /* AE hook */
		request->count == host.asks[machine_index].count && /* AE hook */
		!csmemcmp(request->tags, host.asks[machine_index].tags, request->count * sizeof(request->tags[0])) && /* AE hook */
		!csmemcmp(request->share_hash, host.asks[machine_index].share_hash, sizeof(host.asks[machine_index].share_hash)) && /* AE hook */
		!csmemcmp(request->share_hash, host.hosted_hash, sizeof(host.hosted_hash))) /* AE hook */
	{ /* AE hook */
		struct delta_offer_message offer; /* AE hook */
		csmemset(&offer, 0, sizeof(offer)); /* AE hook */
		csmemcpy(offer.share_hash, request->share_hash, sizeof(offer.share_hash)); /* AE hook */
		csmemcpy(offer.delta_hash, host.deltas[machine_index].hash, sizeof(offer.delta_hash)); /* AE hook */
		offer.size = host.deltas[machine_index].size; /* AE hook */
		offer.made = 1; /* AE hook */
		share2_header(&offer.header, _distributed_message_tag_delta_offer, (word)sizeof(offer)); /* AE hook */
		network_distributed_server_send_to_machine_reliably(machine_index, &offer, (word)sizeof(offer)); /* AE hook */
		return; /* AE hook */
	} /* AE hook */
	host.deltas[machine_index].made = FALSE;
	/* (asked again while it is built: answered when it is) */
	if (delta_job.thread && delta_job.machine_index == machine_index && delta_job.count == request->count &&
		!csmemcmp(delta_job.share_hash, request->share_hash, sizeof(delta_job.share_hash)) &&
		!csmemcmp(delta_job.tags, request->tags, request->count * sizeof(request->tags[0])))
	{
		return;
	}
	if (!host.length || csmemcmp(request->share_hash, host.hosted_hash, sizeof(host.hosted_hash)))
	{
		delta_none_send(machine_index, request->share_hash);
		return;
	}
	host.asks[machine_index].waiting = TRUE;
	csmemcpy(host.asks[machine_index].share_hash, request->share_hash, sizeof(host.asks[machine_index].share_hash));
	host.asks[machine_index].count = request->count;
	csmemcpy(host.asks[machine_index].tags, request->tags, sizeof(host.asks[machine_index].tags));
	delta_jobs_update(FALSE);
}

void tag_share2_update(
	void)
{
	delta_jobs_update(FALSE);
}

void tag_share2_handle_message(
	long machine_index,
	unsigned short const *data,
	unsigned short size,
	boolean from_stream)
{
	struct distributed_message_header header;

	if (!tag_share2_on() || !from_stream || size < sizeof(header))
		return;
	csmemcpy(&header, data, sizeof(header));
	if (GET_MESSAGE_TYPE(header.header) != 2 || header.count != 1)
		return;
	switch (header.type)
	{
	case _distributed_message_tag_manifest:
	{
		struct manifest_message message;

		if (machine_index != NONE || share2_hosting() || size < MANIFEST_HEAD_BYTES || size > sizeof(message))
			return;
		csmemset(&message, 0, sizeof(message));
		csmemcpy(&message, data, size);
		if (message.count > MANIFEST_PART_BYTES || size != MANIFEST_HEAD_BYTES + message.count ||
			message.total == 0 || message.total >= MANIFEST_MAXIMUM_BYTES || message.offset + message.count > message.total)
			return;
		/* (a new manifest's first part: whatever came before let go) */
		if (message.offset == 0)
		{
			client_forget();
			csmemcpy(client.share_hash, message.share_hash, sizeof(client.share_hash));
			client.total = message.total;
		}
		if (client.complete || message.offset != client.received || message.total != client.total ||
			csmemcmp(message.share_hash, client.share_hash, sizeof(client.share_hash)))
			return;
		csmemcpy(client.text + message.offset, message.bytes, message.count);
		client.received += message.count;
		if (client.received == client.total)
		{
			client.complete = TRUE;
			client.parsed = manifest_parse();
			error(_error_silent, "tag share: the host's manifest %s: %s, revision %ld, %d tags",
				client.parsed ? "came" : "is not one", client.manifest.id, client.manifest.revision,
				client.manifest.tag_count);
		}
		return;
	}
	case _distributed_message_tag_delta_request:
	{
		struct delta_request_message request;

		if (machine_index < 0 || machine_index >= MANIFEST_MACHINES || !share2_hosting() ||
			!ae_net_extensions_wire_additions_to(machine_index) || size < DELTA_REQUEST_HEAD_BYTES || size > sizeof(request))
			return;
		csmemset(&request, 0, sizeof(request));
		csmemcpy(&request, data, size);
		if (request.count > MANIFEST_MAXIMUM_TAGS || size != DELTA_REQUEST_HEAD_BYTES + request.count * sizeof(word))
			return;
		host_delta_requested(machine_index, &request);
		return;
	}
	case _distributed_message_tag_delta_offer:
	{
		struct delta_offer_message offer;

		if (machine_index != NONE || share2_hosting() || size != sizeof(offer))
			return;
		csmemcpy(&offer, data, sizeof(offer));
		if (!client.asked || csmemcmp(offer.share_hash, client.share_hash, sizeof(client.share_hash)))
			return;
		client.answered = TRUE;
		client.answer_made = offer.made != 0 && offer.size > 0;
		csmemcpy(client.delta_hash, offer.delta_hash, sizeof(client.delta_hash));
		client.delta_size = offer.size;
		error(_error_silent, "tag share: the host %s", client.answer_made ? "made the tags asked for" :
			"made none: the share is downloaded whole");
		return;
	}
	}
}

short tag_share2_client_plan(
	byte const *share_hash,
	char const *share_id,
	byte *download_hash,
	unsigned long *download_size)
{
	struct manifest const *manifest = &client.manifest;
	long downloaded;
	short index;

	if (!tag_share2_on())
		return _tag_share2_wait;
	if (port_tag_profiles_shared_present(share_id))
		return _tag_share2_have;
	/* (no manifest of this share: a host of a build before them) */
	if (!client.total || csmemcmp(client.share_hash, share_hash, sizeof(client.share_hash)))
		return _tag_share2_full;
	if (!client.complete)
		return _tag_share2_wait;
	if (!client.parsed)
		return _tag_share2_full;
	port_tag_profiles_scan();
	downloaded = port_tag_profiles_downloaded_find(manifest->id);
	if (downloaded == NONE)
		return _tag_share2_full;
	if (client.answered)
	{
		if (!client.answer_made)
			return _tag_share2_full;
		csmemcpy(download_hash, client.delta_hash, TAG_MULTIPLAYER_HASH_BYTES);
		*download_size = client.delta_size;
		return _tag_share2_delta;
	}
	if (client.asked && system_milliseconds() - client.asked_at < DELTA_ASK_AGAIN_MILLISECONDS)
		return _tag_share2_wait;
	/* (the tags whose bundles it has not got, by their fingerprints) */
	{
		struct delta_request_message request;
		word size;

		csmemset(&request, 0, sizeof(request));
		csmemcpy(request.share_hash, share_hash, sizeof(request.share_hash));
		for (index = 0; index < manifest->tag_count; index++)
		{
			struct manifest_tag const *tag = &manifest->tags[index];
			char digits[MANIFEST_FINGERPRINT_DIGITS + 1];
			long kept;

			if (!strcmp(tag->fingerprint, "-"))
				continue;
			kept = port_tag_profiles_tag_find_from(downloaded, tag->group, tag->name, tag->map);
			if (kept != NONE && port_tag_profiles_tag_fingerprint(downloaded, kept, digits, sizeof(digits)) &&
				!strcmp(digits, tag->fingerprint))
				continue;
			request.tags[request.count++] = (unsigned short)index;
		}
		size = (word)(DELTA_REQUEST_HEAD_BYTES + request.count * sizeof(word));
		share2_header(&request.header, _distributed_message_tag_delta_request, size);
		if (network_distributed_client_send_reliably(&request, size))
		{
			client.asked = TRUE;
			client.asked_at = system_milliseconds();
			error(_error_silent, "tag share: has %s (revision %ld here, %ld the host's): asked for %d of its %d tags",
				port_tag_profiles_name(downloaded), port_tag_profiles_revision(downloaded), manifest->revision,
				request.count, manifest->tag_count);
		}
	}
	return _tag_share2_wait;
}

boolean tag_share2_client_asking(
	unsigned long *asked_at)
{
	if (!client.asked || client.answered)
		return FALSE;
	if (asked_at)
		*asked_at = client.asked_at;
	return TRUE;
}

boolean tag_share2_downloaded(
	byte const *hash,
	char const *share_id)
{
	struct manifest const *manifest = &client.manifest;
	char const *authors[MANIFEST_MAXIMUM_AUTHORS];
	char delta_id[TAG_MULTIPLAYER_ID_DIGITS + 1];
	char archive[1024];
	char name[TAG_MULTIPLAYER_ID_DIGITS + 16];
	long downloaded;
	boolean applied;
	int author;

	if (!client.answered || !client.answer_made || csmemcmp(hash, client.delta_hash, sizeof(client.delta_hash)))
		return FALSE;
	tag_multiplayer_share_name(hash, delta_id);
	tag_multiplayer_share_local_path(hash, archive, sizeof(archive));
	port_tag_profiles_scan();
	downloaded = port_tag_profiles_downloaded_find(manifest->id);
	applied = downloaded != NONE && port_tag_profiles_shared_unpack(archive, delta_id) &&
		port_tag_profiles_downloaded_apply(downloaded, delta_id);
	if (applied)
	{
		for (author = 0; author < manifest->author_count; author++)
			authors[author] = manifest->authors[author];
		port_tag_profiles_scan();
		downloaded = port_tag_profiles_downloaded_find(manifest->id);
		port_tag_profiles_downloaded_identity(downloaded, manifest->id, manifest->owner, authors,
			manifest->author_count, manifest->revision, manifest->unreliable, share_id);
		port_tag_profiles_scan();
		manifest_fingerprints_seed(port_tag_profiles_downloaded_find(manifest->id));
		/* (counted on the owner's creator profile) */
		tag_publish_downloaded(manifest->id, "join");
	}
	/* (the delta's archive and folder let go: the downloaded profile is the share) */
	port_tag_profiles_shared_delete(delta_id);
	snprintf(name, sizeof(name), "%s.tagshare", delta_id);
	port_tag_profiles_shared_remove(name);
	error(_error_silent, "tag share: the delta %s %s", delta_id, applied ? "made the downloaded profile the host's share" :
		"could not be played: the share is downloaded whole");
	/* (a delta that failed: the share whole, next) */
	if (!applied)
		client_forget();
	return TRUE;
}

void tag_share2_full_imported(
	long profile,
	byte const *share_hash,
	char const *share_id)
{
	struct manifest const *manifest = &client.manifest;
	char const *authors[MANIFEST_MAXIMUM_AUTHORS];
	int author;

	if (profile == NONE || !client.parsed || csmemcmp(client.share_hash, share_hash, sizeof(client.share_hash)))
		return;
	for (author = 0; author < manifest->author_count; author++)
		authors[author] = manifest->authors[author];
	if (port_tag_profiles_downloaded_identity(profile, manifest->id, manifest->owner, authors, manifest->author_count,
		manifest->revision, manifest->unreliable, share_id))
	{
		error(_error_silent, "tag share: the downloaded profile is %s's %s, revision %ld", manifest->owner,
			manifest->id, manifest->revision);
		tag_publish_downloaded(manifest->id, "join");
	}
	port_tag_profiles_scan();
	manifest_fingerprints_seed(port_tag_profiles_downloaded_find(manifest->id));
}
