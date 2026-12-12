/*
HOST_PACKED_MAPS.C

The maps packed with zstd on the storage, made on a thread of the host's
(packed_map.h, where they are read: host_memory_files.c), in every host: the
game's Gameplay setting game.pack_maps says when (the guest tells the host:
host_packed_maps_configure):

- "off": none is packed (those packed stay packed, and read as before);
- "loaded": a map is packed once the game has loaded it
  (host_packed_maps_loaded), if it is not;
- "all": every map of the maps folder, of custom_maps (and of its
  folders, one level) and of mcc_maps (two levels: a package's folder and
  its own) is packed, looked for when the setting is set and at each start,
  then every RESCAN_SECONDS, so maps that arrive (downloads, IMPORT, the
  disc's, copied by hand) are packed too; and as "loaded".

A map is packed into <name>.map.packed beside it (a name no map list
takes), each frame checked by unpacking it again, and then takes the map's
place, with the map's own times, before the next map is packed: one the
game has open, which the Switch cannot remove, is tried again until the game
lets it go. While a map is between the two (removed, its packed file not
yet renamed: the Switch's way), an open or stat of it waits for the move
(host_packed_maps_wait, host_memory_files.c). Each map packed is said to the
game ("<name> correctly compressed": host_packed_maps_message).
Custom Edition, HaloMD, MCC and the resource maps (bitmaps.map, sounds.map,
loc.map) are packed as they are; the Xbox maps (zlib-packed) unpacked, since
a packed map's bytes are what the game reads. An MCC map's fingerprints
(host_mcc_hash.c, by each file's path, size and times) are moved to the
packed file, which reads as the same bytes (host_map_open). An Xbox map of
custom_maps keeps the version its zlib file had in network games: written
beside it (<name>.map.version, map_share_files.c).

One thread does it, at the system's lowest priority, so it takes only the
time the game's threads leave: on the Switch on the helper core
(host_thread.c), on the PS5 at the title's lowest FIFO priority, on Android
at nice 19 and SCHED_IDLE.
*/

#include "host.h"
#include "host_mcc_hash.h"
#include "packed_map.h"
#include "zlib_prefixed.h"
#include "../../third_party/monocypher/monocypher.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#if defined(__SWITCH__)
#include <switch.h>
#elif !defined(HALO_PS5)
#include <sys/resource.h>
#include <sys/syscall.h>
#endif

/* (macOS's host, port/macos: Darwin names stat's times otherwise) */
#ifdef __APPLE__
#define st_atim st_atimespec
#define st_mtim st_mtimespec
#endif

/* ---------- constants */

enum
{
	_mode_off,
	_mode_loaded,
	_mode_all,
};

enum
{
	PATH_SIZE = 768,
	/* maps asked for and found, waiting */
	QUEUE_SIZE = 4096,
	/* files known not to need packing, by path, size and time */
	KNOWN_SIZE = 8192,
	RESCAN_SECONDS = 300,
	/* how often a packed map waiting for the game to let its map go is tried */
	SWAP_RETRY_SECONDS = 5,
	/* how long the worker sleeps with nothing to do */
	IDLE_SECONDS = 20,
	/* the game's messages waiting for it (host_packed_maps_message) */
	MESSAGES_KEPT = 8,
	MESSAGE_SIZE = 128,
	/* a map changed more recently is left for the next look (one being
	copied in, over FTP say, is not packed half-written) */
	SETTLE_SECONDS = 120,
	XBOX_MAP_HEADER_SIZE = 0x800,
	READ_CHUNK = 256 * 1024,
};

#define PACKED_SUFFIX ".packed"
/* a custom_maps Xbox map's version, beside it (map_share_files.c reads it) */
#define VERSION_SUFFIX ".version"
#define VERSION_HEADER "map version 1\n"

/* ---------- the card (the Switch's lock: host_main.c) */

#ifdef __SWITCH__
void host_sd_lock(void);
void host_sd_unlock(void);
void host_sd_defer_to_game(void);
/* (port/switch/host/host_thread.c: this file's host.h is Android's) */
void host_thread_place_on_helper_core(void);
#else
static void host_sd_lock(void) {}
static void host_sd_unlock(void) {}
static void host_sd_defer_to_game(void) {}
#endif

/* ---------- globals */

static struct
{
	pthread_mutex_t lock;
	pthread_cond_t wake;
	int started;
	int mode;
	/* the maps folder, custom_maps, mcc_maps */
	char folders[3][PATH_SIZE];
	/* the data root, where host_mcc_hash.c keeps its fingerprints */
	char data_root[PATH_SIZE];
	/* a scan of the folders asked for ("all") */
	int scan_wanted;
	time_t last_scan;
	char (*queue)[PATH_SIZE];
	unsigned queue_head, queue_count;
	struct
	{
		uint32_t path_hash;
		long long size;
		long long modified;
	} *known;
	unsigned known_next;
	/* a map between its removal and its packed file's rename, which its
	opens wait for (swapped signals the end) */
	char swapping[PATH_SIZE];
	pthread_cond_t swapped;
	char messages[MESSAGES_KEPT][MESSAGE_SIZE];
	unsigned message_head, message_count;
	unsigned long packed_count;
} packer = { .lock = PTHREAD_MUTEX_INITIALIZER, .wake = PTHREAD_COND_INITIALIZER,
	.swapped = PTHREAD_COND_INITIALIZER };

/* ---------- private */

static uint32_t path_hash(const char *path)
{
	uint32_t hash = 2166136261u;

	while (*path)
		hash = (hash ^ (unsigned char)*path++) * 16777619u;
	return hash;
}

static long long modified_of(const struct stat *information)
{
	return (long long)information->st_mtim.tv_sec * 1000000000LL + information->st_mtim.tv_nsec;
}

/* (with the lock held) whether a file was found not to need packing, as it
is now */
static int known(const char *path, const struct stat *information)
{
	uint32_t hash = path_hash(path);
	unsigned index;

	for (index = 0; index < KNOWN_SIZE; index++)
	{
		if (packer.known[index].path_hash == hash && packer.known[index].size == (long long)information->st_size &&
			packer.known[index].modified == modified_of(information))
		{
			return 1;
		}
	}
	return 0;
}

static void know(const char *path, const struct stat *information)
{
	unsigned index;

	pthread_mutex_lock(&packer.lock);
	index = packer.known_next++ % KNOWN_SIZE;
	packer.known[index].path_hash = path_hash(path);
	packer.known[index].size = (long long)information->st_size;
	packer.known[index].modified = modified_of(information);
	pthread_mutex_unlock(&packer.lock);
}

/* (with the lock held) a map to pack, unless it waits already */
static void enqueue(const char *path)
{
	unsigned index;

	if (strlen(path) >= PATH_SIZE || packer.queue_count == QUEUE_SIZE)
		return;
	for (index = 0; index < packer.queue_count; index++)
	{
		if (!strcmp(packer.queue[(packer.queue_head + index) % QUEUE_SIZE], path))
			return;
	}
	strcpy(packer.queue[(packer.queue_head + packer.queue_count) % QUEUE_SIZE], path);
	packer.queue_count++;
	pthread_cond_signal(&packer.wake);
}

static int ends_with(const char *text, const char *end)
{
	size_t length = strlen(text), end_length = strlen(end);

	return length > end_length && !strcasecmp(text + length - end_length, end);
}

enum
{
	_folder_maps,
	_folder_custom_maps,
	_folder_mcc_maps,
	NUMBER_OF_FOLDERS
};

/* which maps folder a path is in, or -1 */
static int folder_of(const char *path)
{
	int index;

	for (index = 0; index < NUMBER_OF_FOLDERS; index++)
	{
		size_t length = strlen(packer.folders[index]);

		/* (the folder itself, not another whose name starts so: maps_md) */
		if (length && !strncmp(path, packer.folders[index], length) && (path[length] == '/' || path[length] == '\\'))
			return index;
	}
	return -1;
}

/* a file's first bytes and its kind (packed_map_kind), and its stat */
static enum packed_map_kind kind_of(const char *path, struct stat *information)
{
	unsigned char head[16];
	ssize_t length = 0;
	int fd;

	host_sd_lock();
	fd = open(path, O_RDONLY);
	if (fd >= 0)
	{
		if (fstat(fd, information) == 0 && S_ISREG(information->st_mode))
			length = read(fd, head, sizeof(head));
		close(fd);
	}
	host_sd_unlock();
	if (fd < 0 || length <= 0)
		return _packed_map_other;
	/* (a resource map: no header of a map's, its type first, 1 to 3) */
	if (length >= 16 && head[0] >= 1 && head[0] <= 3 && !head[1] && !head[2] && !head[3] &&
		(ends_with(path, "/bitmaps.map") || ends_with(path, "/sounds.map") || ends_with(path, "/loc.map")))
	{
		return _packed_map_plain;
	}
	return packed_map_kind(head, (size_t)length, (uint64_t)information->st_size);
}

/* whether a map is one this packs: as it is, or the maps folder's Xbox maps
unpacked (*unpack) */
static int wants_packing(const char *path, enum packed_map_kind kind, int *unpack)
{
	int folder = folder_of(path);

	*unpack = 0;
	if (folder < 0 || kind == _packed_map_other || kind == _packed_map_packed)
		return 0;
	if (kind == _packed_map_xbox_zlib)
	{
		/* (mcc_maps has no Xbox maps of its own) */
		if (folder == _folder_mcc_maps)
			return 0;
		*unpack = 1;
	}
	return 1;
}

/* ---------- a map's hash as map sharing works it out (map_share_files.c):
BLAKE2b-256 of "OpenCE map 1", the size (4 bytes, least significant first)
and each MAP_HASH_PIECE's BLAKE2b-256 */

#define MAP_HASH_LABEL "OpenCE map 1"
enum
{
	MAP_HASH_PIECE = 0x40000,
	MAP_HASH_BYTES = 32,
};

struct map_hasher
{
	crypto_blake2b_ctx piece;
	size_t piece_used;
	unsigned char *pieces;
	size_t piece_count, piece_room;
	uint64_t size;
	int failed;
};

static void map_hasher_begin(struct map_hasher *hasher)
{
	memset(hasher, 0, sizeof(*hasher));
	crypto_blake2b_init(&hasher->piece, MAP_HASH_BYTES);
}

static void map_hasher_piece_end(struct map_hasher *hasher)
{
	if (hasher->piece_count == hasher->piece_room)
	{
		size_t room = hasher->piece_room ? hasher->piece_room * 2 : 256;
		unsigned char *grown = realloc(hasher->pieces, room * MAP_HASH_BYTES);

		if (!grown)
		{
			hasher->failed = 1;
			return;
		}
		hasher->pieces = grown;
		hasher->piece_room = room;
	}
	crypto_blake2b_final(&hasher->piece, hasher->pieces + hasher->piece_count++ * MAP_HASH_BYTES);
	crypto_blake2b_init(&hasher->piece, MAP_HASH_BYTES);
	hasher->piece_used = 0;
}

static void map_hasher_add(struct map_hasher *hasher, const void *data, size_t size)
{
	const unsigned char *bytes = data;

	hasher->size += size;
	while (size && !hasher->failed)
	{
		size_t take = MAP_HASH_PIECE - hasher->piece_used < size ? MAP_HASH_PIECE - hasher->piece_used : size;

		crypto_blake2b_update(&hasher->piece, bytes, take);
		hasher->piece_used += take;
		bytes += take;
		size -= take;
		if (hasher->piece_used == MAP_HASH_PIECE)
			map_hasher_piece_end(hasher);
	}
}

/* the hash: 1, or 0 (no memory, or past map sharing's 4 GB) */
static int map_hasher_end(struct map_hasher *hasher, unsigned char hash[MAP_HASH_BYTES])
{
	crypto_blake2b_ctx whole;
	unsigned char size[4];
	int index, ok;

	if (hasher->piece_used)
		map_hasher_piece_end(hasher);
	ok = !hasher->failed && hasher->size <= 0xFFFFFFFFu;
	if (ok)
	{
		for (index = 0; index < 4; index++)
			size[index] = (unsigned char)(hasher->size >> (index * 8));
		crypto_blake2b_init(&whole, MAP_HASH_BYTES);
		crypto_blake2b_update(&whole, (const uint8_t *)MAP_HASH_LABEL, sizeof(MAP_HASH_LABEL) - 1);
		crypto_blake2b_update(&whole, size, sizeof(size));
		if (hasher->piece_count)
			crypto_blake2b_update(&whole, hasher->pieces, hasher->piece_count * MAP_HASH_BYTES);
		crypto_blake2b_final(&whole, hash);
	}
	free(hasher->pieces);
	hasher->pieces = NULL;
	return ok;
}

/* a version, as map sharing makes one of a hash: its first 32 bits, never 0 */
static unsigned long hash_version(const unsigned char hash[MAP_HASH_BYTES])
{
	unsigned long version = (unsigned long)hash[0] << 24 | (unsigned long)hash[1] << 16 |
		(unsigned long)hash[2] << 8 | (unsigned long)hash[3];

	return version ? version : 1;
}

/* <map>.version: the unpacked map's hash, which it is for, and the version
its zlib file had */
static int version_write(const char *path, const unsigned char content[MAP_HASH_BYTES], unsigned long version)
{
	char beside[PATH_SIZE + 16];
	FILE *file;
	int index, ok;

	snprintf(beside, sizeof(beside), "%s" VERSION_SUFFIX, path);
	host_sd_lock();
	file = fopen(beside, "w");
	ok = file != NULL;
	if (file)
	{
		fputs(VERSION_HEADER, file);
		for (index = 0; index < MAP_HASH_BYTES; index++)
			fprintf(file, "%02x", content[index]);
		fprintf(file, " %08lx\n", version);
		ok = fclose(file) == 0;
	}
	host_sd_unlock();
	return ok;
}

/* ---------- packing a map */

struct packing
{
	int source;
	uint64_t offset;
	int unpack;
	z_stream stream;
	int stream_ended;
	unsigned char *chunk;
	int sink;
	int failed;
	/* (a custom_maps Xbox map's: its zlib file's hash and the unpacked
	map's, as map sharing works them out) */
	int hashing;
	struct map_hasher original, content;
};

/* (packed_map_source_proc) the map's bytes in order: the file's, or an Xbox
map's header and then its zlib stream inflated */
static long long packing_take(void *context, void *buffer, size_t count)
{
	struct packing *packing = context;
	ssize_t got;

	host_sd_defer_to_game();
	if (!packing->unpack || packing->offset < XBOX_MAP_HEADER_SIZE)
	{
		size_t want = count;

		if (packing->unpack && want > XBOX_MAP_HEADER_SIZE - packing->offset)
			want = (size_t)(XBOX_MAP_HEADER_SIZE - packing->offset);
		got = pread(packing->source, buffer, want, (off_t)packing->offset);
		if (got < 0)
			return -1;
		packing->offset += (uint64_t)got;
		if (packing->hashing)
		{
			map_hasher_add(&packing->original, buffer, (size_t)got);
			map_hasher_add(&packing->content, buffer, (size_t)got);
		}
		return got;
	}
	if (packing->stream_ended)
		return 0;
	packing->stream.next_out = buffer;
	packing->stream.avail_out = (uInt)count;
	while (packing->stream.avail_out)
	{
		int result;

		if (!packing->stream.avail_in)
		{
			got = pread(packing->source, packing->chunk, READ_CHUNK, (off_t)packing->offset);
			if (got <= 0)
				return -1;
			packing->offset += (uint64_t)got;
			packing->stream.next_in = packing->chunk;
			packing->stream.avail_in = (uInt)got;
			if (packing->hashing)
				map_hasher_add(&packing->original, packing->chunk, (size_t)got);
		}
		result = inflate(&packing->stream, Z_NO_FLUSH);
		if (result == Z_STREAM_END)
		{
			packing->stream_ended = 1;
			break;
		}
		if (result != Z_OK)
			return -1;
	}
	if (packing->hashing)
		map_hasher_add(&packing->content, buffer, count - packing->stream.avail_out);
	return (long long)(count - packing->stream.avail_out);
}

/* (packed_map_sink_proc) */
static int packing_put(void *context, const void *buffer, size_t count)
{
	struct packing *packing = context;
	size_t done = 0;

	host_sd_defer_to_game();
	host_sd_lock();
	while (done < count)
	{
		ssize_t written = write(packing->sink, (const char *)buffer + done, count - done);

		if (written <= 0)
			break;
		done += (size_t)written;
	}
	host_sd_unlock();
	return done == count;
}

/* (packed_map_stop_proc) the setting turned off */
static int packing_stop(void *context)
{
	int mode;

	(void)context;
	pthread_mutex_lock(&packer.lock);
	mode = packer.mode;
	pthread_mutex_unlock(&packer.lock);
	return mode == _mode_off;
}

static int packed_read(void *context, uint64_t offset, void *buffer, size_t count)
{
	int fd = *(int *)context;
	size_t done = 0;

	while (done < count)
	{
		ssize_t got = pread(fd, (char *)buffer + done, count - done, (off_t)(offset + done));

		if (got <= 0)
			return 0;
		done += (size_t)got;
	}
	return 1;
}

/* whether a packed file's seek table reads and adds up to it */
static int packed_whole(const char *path)
{
	struct packed_map map;
	struct stat information;
	int fd, whole = 0;

	host_sd_lock();
	fd = open(path, O_RDONLY);
	if (fd >= 0 && fstat(fd, &information) != 0)
	{
		close(fd);
		fd = -1;
	}
	host_sd_unlock();
	if (fd < 0)
		return 0;
	if (packed_map_open(&map, packed_read, &fd, (uint64_t)information.st_size))
	{
		whole = 1;
		packed_map_close(&map);
	}
	host_sd_lock();
	close(fd);
	host_sd_unlock();
	return whole;
}

/* the packed file read back, every frame unpacked and its checksum checked,
and as long as the map */
static int packed_check(const char *path, uint64_t map_size)
{
	struct packed_map map;
	struct stat information;
	unsigned char *scratch = NULL, *out = NULL;
	size_t largest_packed, largest_unpacked;
	unsigned long frame;
	int fd, ok = 0;

	host_sd_lock();
	fd = open(path, O_RDONLY);
	if (fd >= 0 && fstat(fd, &information) != 0)
	{
		close(fd);
		fd = -1;
	}
	host_sd_unlock();
	if (fd < 0)
		return 0;
	if (packed_map_open(&map, packed_read, &fd, (uint64_t)information.st_size))
	{
		packed_map_largest(&map, &largest_packed, &largest_unpacked);
		scratch = malloc(largest_packed);
		out = malloc(largest_unpacked);
		ok = scratch && out && map.map_size == map_size;
		for (frame = 0; ok && frame < map.frame_count; frame++)
		{
			host_sd_defer_to_game();
			ok = packed_map_frame_read(&map, frame, packed_read, &fd, scratch, out, NULL) != 0;
		}
		packed_map_close(&map);
	}
	free(scratch);
	free(out);
	host_sd_lock();
	close(fd);
	host_sd_unlock();
	return ok;
}

/* the packed file in the map's place, with the map's times: 1 if it took
it (the Switch cannot remove a file the game has open: tried again) */
static int swap_in(const char *path)
{
	char packed[PATH_SIZE + 16];
	struct stat information;
	struct timeval times[2];
	int have_times, ok;
	char fingerprint_key[1100] = "";
	char data_root[PATH_SIZE];

	snprintf(packed, sizeof(packed), "%s" PACKED_SUFFIX, path);
	/* (an MCC file's fingerprints are kept by its path, size and times:
	moved to the packed file, which reads as the same bytes) */
	pthread_mutex_lock(&packer.lock);
	snprintf(data_root, sizeof(data_root), "%s", packer.data_root);
	pthread_mutex_unlock(&packer.lock);
	if (folder_of(path) == _folder_mcc_maps && data_root[0])
		host_mcc_hash_key_part(path, fingerprint_key, sizeof(fingerprint_key));
	/* (its opens wait from here to the rename: host_packed_maps_wait) */
	pthread_mutex_lock(&packer.lock);
	snprintf(packer.swapping, sizeof(packer.swapping), "%s", path);
	pthread_mutex_unlock(&packer.lock);
	host_sd_lock();
	have_times = stat(path, &information) == 0;
#ifdef __SWITCH__
	/* (its file system renames onto no file, and keeps no times it is
	given: the map lists see the map changed, once) */
	(void)times;
	ok = (!have_times || remove(path) == 0) && rename(packed, path) == 0;
#else
	ok = rename(packed, path) == 0;
	if (ok && have_times)
	{
		times[0].tv_sec = information.st_atim.tv_sec;
		times[0].tv_usec = information.st_atim.tv_nsec / 1000;
		times[1].tv_sec = information.st_mtim.tv_sec;
		times[1].tv_usec = information.st_mtim.tv_nsec / 1000;
		utimes(path, times);
	}
#endif
	host_sd_unlock();
	pthread_mutex_lock(&packer.lock);
	packer.swapping[0] = 0;
	pthread_cond_broadcast(&packer.swapped);
	pthread_mutex_unlock(&packer.lock);
	if (ok && fingerprint_key[0])
		host_mcc_hash_file_replaced(data_root, fingerprint_key, path);
	return ok;
}

/* a message for the game (host_packed_maps_message): the oldest goes when
they are many */
static void message_add(const char *format, const char *name)
{
	pthread_mutex_lock(&packer.lock);
	if (packer.message_count == MESSAGES_KEPT)
	{
		packer.message_head = (packer.message_head + 1) % MESSAGES_KEPT;
		packer.message_count--;
	}
	snprintf(packer.messages[(packer.message_head + packer.message_count) % MESSAGES_KEPT], MESSAGE_SIZE, format,
		name);
	packer.message_count++;
	pthread_mutex_unlock(&packer.lock);
}

/* a map's name, as the game's lists name it: its file's, without the folder
and .map */
static void map_name_of(const char *path, char *name, size_t size)
{
	const char *slash = strrchr(path, '/');
	const char *file = slash ? slash + 1 : path;
	size_t length = strlen(file);

	if (length > 4 && !strcasecmp(file + length - 4, ".map"))
		length -= 4;
	snprintf(name, size, "%.*s", (int)length, file);
}

static void pack(const char *path)
{
	char packed[PATH_SIZE + 16];
	struct stat information;
	struct packing packing;
	enum packed_map_kind kind = kind_of(path, &information);
	uint64_t map_size = 0, expected;
	struct timespec started, ended;
	int unpack, ok;

	if (!wants_packing(path, kind, &unpack))
	{
		if (kind != _packed_map_other || information.st_size)
			know(path, &information);
		return;
	}
	snprintf(packed, sizeof(packed), "%s" PACKED_SUFFIX, path);
	memset(&packing, 0, sizeof(packing));
	packing.unpack = unpack;
	packing.hashing = unpack && folder_of(path) == _folder_custom_maps;
	if (packing.hashing)
	{
		map_hasher_begin(&packing.original);
		map_hasher_begin(&packing.content);
	}
	packing.chunk = malloc(READ_CHUNK);
	if (!packing.chunk || (unpack && inflateInit(&packing.stream) != Z_OK))
	{
		free(packing.chunk);
		return;
	}
	host_sd_lock();
	packing.source = open(path, O_RDONLY);
	packing.sink = open(packed, O_CREAT | O_WRONLY | O_TRUNC, 0644);
	host_sd_unlock();
	clock_gettime(CLOCK_MONOTONIC, &started);
	ok = packing.source >= 0 && packing.sink >= 0 &&
		packed_map_write(packing_take, packing_put, packing_stop, &packing, PACKED_MAP_LEVEL, &map_size);
	/* (the zlib file's hash is of all of it: what follows its stream too) */
	while (ok && packing.hashing)
	{
		ssize_t got = pread(packing.source, packing.chunk, READ_CHUNK, (off_t)packing.offset);

		if (got < 0)
			ok = 0;
		if (got <= 0)
			break;
		map_hasher_add(&packing.original, packing.chunk, (size_t)got);
		packing.offset += (uint64_t)got;
	}
	if (packing.hashing)
	{
		unsigned char original[MAP_HASH_BYTES], content[MAP_HASH_BYTES];
		int hashed = map_hasher_end(&packing.original, original);

		hashed = map_hasher_end(&packing.content, content) && hashed;
		ok = ok && hashed && packing.original.size == (uint64_t)information.st_size && version_write(path, content,
			hash_version(original));
	}
	if (unpack)
		inflateEnd(&packing.stream);
	free(packing.chunk);
	host_sd_lock();
	if (packing.source >= 0)
		close(packing.source);
	if (packing.sink >= 0)
		close(packing.sink);
	host_sd_unlock();
	/* (the Xbox map's size its header's; any other map's the file's) */
	expected = (uint64_t)information.st_size;
	if (unpack)
	{
		unsigned char head[12];
		int fd;

		host_sd_lock();
		fd = open(path, O_RDONLY);
		host_sd_unlock();
		expected = 0;
		if (fd >= 0 && packed_read(&fd, 0, head, sizeof(head)))
			expected = (uint64_t)head[8] | (uint64_t)head[9] << 8 | (uint64_t)head[10] << 16 | (uint64_t)head[11] << 24;
		if (fd >= 0)
		{
			host_sd_lock();
			close(fd);
			host_sd_unlock();
		}
	}
	/* (the map as it was when it was read: one that changed meanwhile is
	packed again, as it is now, at the next look) */
	{
		struct stat now;
		int same;

		host_sd_lock();
		same = stat(path, &now) == 0 && now.st_size == information.st_size &&
			modified_of(&now) == modified_of(&information);
		host_sd_unlock();
		if (!same)
		{
			host_sd_lock();
			remove(packed);
			host_sd_unlock();
			return;
		}
	}
	ok = ok && map_size == expected && packed_check(packed, map_size);
	if (!ok)
	{
		host_sd_lock();
		remove(packed);
		host_sd_unlock();
		if (!packing_stop(NULL))
		{
			host_logf(HOST_LOG_WARN, "packed maps: %s did not pack (%llu of %llu bytes); left as it is", path,
				(unsigned long long)map_size, (unsigned long long)expected);
			know(path, &information);
		}
		return;
	}
	clock_gettime(CLOCK_MONOTONIC, &ended);
	{
		struct stat packed_information;
		long long packed_size = 0;

		host_sd_lock();
		if (stat(packed, &packed_information) == 0)
			packed_size = (long long)packed_information.st_size;
		host_sd_unlock();
		host_logf(HOST_LOG_INFO, "packed maps: %s, %.1f MB to %.1f MB in %.0f s%s", path,
			(double)map_size / 1e6, (double)packed_size / 1e6,
			(double)(ended.tv_sec - started.tv_sec) + (double)(ended.tv_nsec - started.tv_nsec) / 1e9,
			unpack ? " (an Xbox map, unpacked)" : "");
	}
	/* (in the map's place before the next map: one the game has open waits
	until the game lets it go, unless the setting is turned off, which
	leaves the packed file to the next look) */
	if (!swap_in(path))
	{
		host_logf(HOST_LOG_INFO, "packed maps: %s is in use: it takes its place once the game lets it go", path);
		do
		{
			struct timespec until;

			pthread_mutex_lock(&packer.lock);
			clock_gettime(CLOCK_REALTIME, &until);
			until.tv_sec += SWAP_RETRY_SECONDS;
			pthread_cond_timedwait(&packer.wake, &packer.lock, &until);
			pthread_mutex_unlock(&packer.lock);
			if (packing_stop(NULL))
				return;
		} while (!swap_in(path));
	}
	{
		char name[PATH_SIZE];

		map_name_of(path, name, sizeof(name));
		message_add("%s correctly compressed", name);
	}
	pthread_mutex_lock(&packer.lock);
	packer.packed_count++;
	pthread_mutex_unlock(&packer.lock);
}

/* ---------- looking for maps ("all") */

/* a folder's maps that want packing queued (and those of its folders, to
`depth`); <name>.map.packed files of a run that stopped: put in their maps'
place if their maps are gone, else removed (packed again) */
static void scan_folder(const char *folder, int depth)
{
	char path[PATH_SIZE];
	DIR *directory;
	struct dirent *entry;

	host_sd_lock();
	directory = opendir(folder);
	host_sd_unlock();
	if (!directory)
		return;
	for (;;)
	{
		struct stat information;
		enum packed_map_kind kind;
		int unpack, is_known;
		int map_there;

		if (packing_stop(NULL))
			break;
		host_sd_lock();
		entry = readdir(directory);
		host_sd_unlock();
		if (!entry)
			break;
		if (entry->d_name[0] == '.' ||
			(size_t)snprintf(path, sizeof(path), "%s/%s", folder, entry->d_name) >= sizeof(path))
		{
			continue;
		}
		host_sd_lock();
		if (stat(path, &information) != 0)
		{
			host_sd_unlock();
			continue;
		}
		host_sd_unlock();
		if (S_ISDIR(information.st_mode))
		{
			if (depth > 0)
				scan_folder(path, depth - 1);
			continue;
		}
		if (ends_with(path, ".map" PACKED_SUFFIX))
		{
			char map[PATH_SIZE];
			struct stat map_information;

			snprintf(map, sizeof(map), "%.*s", (int)(strlen(path) - strlen(PACKED_SUFFIX)), path);
			host_sd_lock();
			map_there = stat(map, &map_information) == 0;
			host_sd_unlock();
			/* (its map gone, between the two steps of the Switch's swap_in:
			it, if it reads whole; else a pack that stopped, made again) */
			if (!map_there && packed_whole(path))
			{
				host_sd_lock();
				rename(path, map);
				host_sd_unlock();
			}
			else
			{
				host_sd_lock();
				remove(path);
				host_sd_unlock();
			}
			continue;
		}
		if (!ends_with(path, ".map") || time(NULL) - information.st_mtim.tv_sec < SETTLE_SECONDS)
		{
			continue;
		}
		pthread_mutex_lock(&packer.lock);
		is_known = known(path, &information);
		pthread_mutex_unlock(&packer.lock);
		if (is_known)
			continue;
		kind = kind_of(path, &information);
		if (!wants_packing(path, kind, &unpack))
		{
			know(path, &information);
			continue;
		}
		pthread_mutex_lock(&packer.lock);
		enqueue(path);
		pthread_mutex_unlock(&packer.lock);
	}
	host_sd_lock();
	closedir(directory);
	host_sd_unlock();
}

/* ---------- the thread */

static void lowest_priority(void)
{
#if defined(__SWITCH__)
	/* (off the game thread's core, below everything on its own) */
	host_thread_place_on_helper_core();
	svcSetThreadPriority(CUR_THREAD_HANDLE, 0x3F);
#elif defined(HALO_PS5)
	/* (the title's policy is FIFO, its lowest priority the largest number:
	host_vk_shaders.c) */
	struct sched_param parameters;
	int policy = 0;

	if (pthread_getschedparam(pthread_self(), &policy, &parameters) == 0)
	{
		parameters.sched_priority = sched_get_priority_max(policy);
		pthread_setschedparam(pthread_self(), policy, &parameters);
	}
#else
	struct sched_param parameters;

	setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 19);
	memset(&parameters, 0, sizeof(parameters));
#ifdef SCHED_IDLE
	sched_setscheduler(0, SCHED_IDLE, &parameters);
#endif
#endif
}

static void *packer_main(void *unused)
{
	(void)unused;
	lowest_priority();
	pthread_mutex_lock(&packer.lock);
	for (;;)
	{
		char path[PATH_SIZE];
		time_t now = time(NULL);

		if (packer.mode == _mode_all && (packer.scan_wanted || now - packer.last_scan >= RESCAN_SECONDS))
		{
			char folders[NUMBER_OF_FOLDERS][PATH_SIZE];
			unsigned long before = packer.queue_count;

			packer.scan_wanted = 0;
			packer.last_scan = now;
			memcpy(folders, packer.folders, sizeof(folders));
			pthread_mutex_unlock(&packer.lock);
			/* (custom_maps' folders, one level; mcc_maps' packages and
			their folders) */
			if (folders[_folder_maps][0])
				scan_folder(folders[_folder_maps], 0);
			if (folders[_folder_custom_maps][0])
				scan_folder(folders[_folder_custom_maps], 1);
			if (folders[_folder_mcc_maps][0])
				scan_folder(folders[_folder_mcc_maps], 2);
			pthread_mutex_lock(&packer.lock);
			if (packer.queue_count > before)
				host_logf(HOST_LOG_INFO, "packed maps: %lu maps to pack", (unsigned long)packer.queue_count);
			continue;
		}
		if (packer.queue_count && packer.mode != _mode_off)
		{
			strcpy(path, packer.queue[packer.queue_head]);
			packer.queue_head = (packer.queue_head + 1) % QUEUE_SIZE;
			packer.queue_count--;
			pthread_mutex_unlock(&packer.lock);
			pack(path);
			pthread_mutex_lock(&packer.lock);
			continue;
		}
		{
			struct timespec until;

			clock_gettime(CLOCK_REALTIME, &until);
			until.tv_sec += IDLE_SECONDS;
			pthread_cond_timedwait(&packer.wake, &packer.lock, &until);
		}
	}
	return NULL;
}

/* (with the lock held) the thread, made the first time it is wanted */
static void start(void)
{
	pthread_attr_t attributes;
	pthread_t thread;

	if (packer.started)
		return;
	packer.queue = calloc(QUEUE_SIZE, sizeof(*packer.queue));
	packer.known = calloc(KNOWN_SIZE, sizeof(*packer.known));
	if (!packer.queue || !packer.known)
	{
		free(packer.queue);
		free(packer.known);
		packer.queue = NULL;
		packer.known = NULL;
		return;
	}
	pthread_attr_init(&attributes);
	/* (Zstandard's highest levels want more than a small default stack) */
	pthread_attr_setstacksize(&attributes, 1024 * 1024);
	pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
	packer.started = pthread_create(&thread, &attributes, packer_main, NULL) == 0;
	pthread_attr_destroy(&attributes);
	if (!packer.started)
		host_logf(HOST_LOG_WARN, "packed maps: no thread to pack them");
}

static void copy_folder(char *to, const char *from)
{
	size_t length;

	snprintf(to, PATH_SIZE, "%s", from ? from : "");
	/* (without the separator it may end in: scan_folder adds one) */
	length = strlen(to);
	while (length > 1 && (to[length - 1] == '/' || to[length - 1] == '\\'))
		to[--length] = 0;
}

/* ---------- public: the guest's (port/android/host_imports.list) */

int host_packed_maps_configure(unsigned int mode, unsigned int maps_folder, unsigned int custom_maps_folder,
	unsigned int mcc_maps_folder, unsigned int data_root)
{
	const unsigned int folders[NUMBER_OF_FOLDERS] = { maps_folder, custom_maps_folder, mcc_maps_folder };
	int index;

	if (mode > _mode_all)
		return 0;
	pthread_mutex_lock(&packer.lock);
	if ((int)mode != packer.mode)
		host_logf(HOST_LOG_INFO, "packed maps: %s", mode == _mode_all ? "every map is packed" :
			mode == _mode_loaded ? "maps are packed once loaded" : "no map is packed");
	if (mode == _mode_all && packer.mode != _mode_all)
		packer.scan_wanted = 1;
	packer.mode = (int)mode;
	for (index = 0; index < NUMBER_OF_FOLDERS; index++)
		copy_folder(packer.folders[index], folders[index] ? (const char *)(uintptr_t)folders[index] : "");
	copy_folder(packer.data_root, data_root ? (const char *)(uintptr_t)data_root : "");
	if (mode != _mode_off)
		start();
	pthread_cond_signal(&packer.wake);
	pthread_mutex_unlock(&packer.lock);
	return 1;
}

int host_packed_maps_loaded(unsigned int path_address)
{
	const char *path = path_address ? (const char *)(uintptr_t)path_address : "";
	char file[PATH_SIZE];

	if (!path[0] || !ends_with(path, ".map"))
		return 0;
	snprintf(file, sizeof(file), "%s", path);
	pthread_mutex_lock(&packer.lock);
	if (packer.mode != _mode_off && packer.started && folder_of(file) >= 0)
		enqueue(file);
	pthread_mutex_unlock(&packer.lock);
	return 1;
}

int host_packed_maps_message(unsigned int text_address, unsigned int size)
{
	char *text = text_address ? (char *)(uintptr_t)text_address : NULL;
	int got = 0;

	if (!text || !size)
		return 0;
	pthread_mutex_lock(&packer.lock);
	if (packer.message_count)
	{
		snprintf(text, size, "%s", packer.messages[packer.message_head]);
		packer.message_head = (packer.message_head + 1) % MESSAGES_KEPT;
		packer.message_count--;
		got = 1;
	}
	pthread_mutex_unlock(&packer.lock);
	return got;
}

/* ---------- public: the host's (host_memory_files.c) */

void host_packed_maps_wait(const char *path)
{
	pthread_mutex_lock(&packer.lock);
	/* (the game's names may differ in case: its paths are matched so) */
	while (packer.swapping[0] && path && !strcasecmp(packer.swapping, path))
		pthread_cond_wait(&packer.swapped, &packer.lock);
	pthread_mutex_unlock(&packer.lock);
}
