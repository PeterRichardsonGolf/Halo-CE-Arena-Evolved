/*
PACKED_MAPS_TEST.C

Tests of the host's map packer (port/android/host/host_packed_maps.c) on the
build machine: with game.pack_maps "all", a maps folder's Xbox map
(zlib-packed) is packed unpacked, custom_maps' Custom Edition maps (one in a
folder of it) and its resource map packed as they are, its Xbox map packed
unpacked with its zlib file's version beside it, an MCC map of mcc_maps
packed and its fingerprints moved, a file that is no map and a map copied in
just now left alone, and no .packed file left behind; each packed file
unpacks to the map the game read before. Then "loaded" packs only the map
said to be loaded. Built with packed_map.c, host_zstd.c and the port's zlib,
and run by tools/test_packed_maps.py; exits nonzero on a failure.
*/

#include "../host/host_packed_maps.c"

#include <stdarg.h>

static int failures;

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			failures++; \
		} \
	} while (0)

void host_logf(int priority, const char *format, ...)
{
	va_list arguments;

	(void)priority;
	va_start(arguments, format);
	vprintf(format, arguments);
	va_end(arguments);
	printf("\n");
}

static char root[512];

/* host_mcc_hash.c's, as the packer calls them: the files whose fingerprints
were moved */
static char fingerprints_moved[1024];

int host_mcc_hash_key_part(char const *path, char *part, size_t size)
{
	snprintf(part, size, "%s,key", path);
	return 1;
}

void host_mcc_hash_file_replaced(char const *data_root, char const *before, char const *path)
{
	char expected[800];

	snprintf(expected, sizeof(expected), "%s,key", path);
	if (data_root[0] && !strcmp(before, expected))
		snprintf(fingerprints_moved, sizeof(fingerprints_moved), "%s", path);
}

/* a map's hash as map sharing works it out (map_share_files.c's
map_share_file_hash_of_pieces, written again here as it is there, not the
packer's), of its bytes */
static void share_hash(const unsigned char *bytes, size_t size, unsigned char hash[MAP_HASH_BYTES])
{
	size_t pieces = (size + 0x40000 - 1) / 0x40000, index;
	unsigned char *data = malloc(12 + 4 + pieces * 32);

	memcpy(data, "OpenCE map 1", 12);
	for (index = 0; index < 4; index++)
		data[12 + index] = (unsigned char)(size >> (index * 8));
	for (index = 0; index < pieces; index++)
	{
		size_t piece = size - index * 0x40000 < 0x40000 ? size - index * 0x40000 : 0x40000;

		crypto_blake2b(data + 16 + index * 32, 32, bytes + index * 0x40000, piece);
	}
	crypto_blake2b(hash, 32, data, 16 + pieces * 32);
	free(data);
}

static unsigned char *bytes_of(size_t size, unsigned seed)
{
	unsigned char *bytes = malloc(size);
	size_t index;

	for (index = 0; index < size; index++)
	{
		seed = seed * 1103515245u + 12345u;
		bytes[index] = (unsigned char)((seed >> 16) % 5 + (index / 3000) % 9);
	}
	return bytes;
}

/* a file written, its time ten minutes ago (a map copied in a while ago,
which "all" takes) */
static void write_file(const char *path, const void *bytes, size_t size)
{
	FILE *file = fopen(path, "wb");
	struct timeval times[2];

	if (file)
	{
		fwrite(bytes, 1, size, file);
		fclose(file);
	}
	gettimeofday(&times[0], NULL);
	times[0].tv_sec -= 600;
	times[1] = times[0];
	utimes(path, times);
}

static unsigned char *read_file(const char *path, size_t *size)
{
	FILE *file = fopen(path, "rb");
	unsigned char *bytes;
	long length;

	if (!file)
		return NULL;
	fseek(file, 0, SEEK_END);
	length = ftell(file);
	fseek(file, 0, SEEK_SET);
	bytes = malloc((size_t)length);
	*size = fread(bytes, 1, (size_t)length, file);
	fclose(file);
	return bytes;
}

/* a map's header: "daeh", its version, its size */
static void header(unsigned char *map, uint32_t version, uint32_t size)
{
	memset(map, 0, XBOX_MAP_HEADER_SIZE);
	memcpy(map, "daeh", 4);
	memcpy(map + 4, &version, 4);
	memcpy(map + 8, &size, 4);
}

/* an Xbox map as the disc has it: its header, then the rest zlib-packed */
static unsigned char *xbox_packed(const unsigned char *map, size_t size, size_t *packed_size)
{
	unsigned char *packed = malloc(size + 1024);
	z_stream stream;

	memcpy(packed, map, XBOX_MAP_HEADER_SIZE);
	memset(&stream, 0, sizeof(stream));
	deflateInit(&stream, 6);
	stream.next_in = (Bytef *)(map + XBOX_MAP_HEADER_SIZE);
	stream.avail_in = (uInt)(size - XBOX_MAP_HEADER_SIZE);
	stream.next_out = packed + XBOX_MAP_HEADER_SIZE;
	stream.avail_out = (uInt)(size + 1024 - XBOX_MAP_HEADER_SIZE);
	deflate(&stream, Z_FINISH);
	*packed_size = XBOX_MAP_HEADER_SIZE + stream.total_out;
	deflateEnd(&stream);
	return packed;
}

/* the map a packed file holds, unpacked whole, or NULL if it is not one */
static unsigned char *unpacked(const char *path, size_t *size)
{
	struct packed_map map;
	struct stat information;
	unsigned char *scratch, *out, *whole;
	size_t largest_packed, largest_unpacked;
	unsigned long frame;
	int fd = open(path, O_RDONLY);

	if (fd < 0 || fstat(fd, &information) != 0 ||
		!packed_map_open(&map, packed_read, &fd, (uint64_t)information.st_size))
	{
		if (fd >= 0)
			close(fd);
		return NULL;
	}
	packed_map_largest(&map, &largest_packed, &largest_unpacked);
	scratch = malloc(largest_packed);
	out = malloc(largest_unpacked);
	whole = malloc((size_t)map.map_size);
	for (frame = 0; frame < map.frame_count; frame++)
	{
		size_t got = packed_map_frame_read(&map, frame, packed_read, &fd, scratch, out, NULL);

		if (!got)
		{
			free(whole);
			whole = NULL;
			break;
		}
		memcpy(whole + map.map_offsets[frame], out, got);
	}
	*size = (size_t)map.map_size;
	packed_map_close(&map);
	free(scratch);
	free(out);
	close(fd);
	return whole;
}

static int is_packed(const char *path)
{
	struct stat information;

	return kind_of(path, &information) == _packed_map_packed;
}

/* until the packer has packed `count` maps in all, or a minute */
static void wait_for(unsigned long count)
{
	int tries;

	for (tries = 0; tries < 600; tries++)
	{
		unsigned long packed, waiting;

		pthread_mutex_lock(&packer.lock);
		packed = packer.packed_count;
		waiting = packer.queue_count;
		pthread_mutex_unlock(&packer.lock);
		if (packed >= count && !waiting)
			return;
		usleep(100000);
	}
}

/* (a thread asking for a map while the packer puts it in its place) */
static volatile int wait_returned;

static void *wait_for_map(void *path)
{
	host_packed_maps_wait(path);
	wait_returned = 1;
	return NULL;
}

/* an open of a map between its removal and its packed file's rename waits for
the rename (in any case, as the game's paths may be), and only that map's */
static void test_open_waits_for_the_move(void)
{
	pthread_t thread;

	pthread_mutex_lock(&packer.lock);
	snprintf(packer.swapping, sizeof(packer.swapping), "/data/custom_maps/Hugeass.map");
	pthread_mutex_unlock(&packer.lock);
	host_packed_maps_wait("/data/custom_maps/another.map");
	wait_returned = 0;
	pthread_create(&thread, NULL, wait_for_map, "/data/custom_maps/hugeass.map");
	usleep(200000);
	CHECK(!wait_returned);
	pthread_mutex_lock(&packer.lock);
	packer.swapping[0] = 0;
	pthread_cond_broadcast(&packer.swapped);
	pthread_mutex_unlock(&packer.lock);
	pthread_join(thread, NULL);
	CHECK(wait_returned);
}

int main(int argc, char **argv)
{
	enum { XBOX_SIZE = 3 * 1024 * 1024 + 4321, CE_SIZE = 1500000 };
	char maps[600], custom[600], set[600], mcc[600], package[700], path[700], packed_left[720];
	unsigned char *xbox = bytes_of(XBOX_SIZE, 1), *ce = bytes_of(CE_SIZE, 2), *other_ce = bytes_of(CE_SIZE, 3);
	unsigned char *zlib_file, *got;
	size_t zlib_size, size;
	char command[700];

	test_open_waits_for_the_move();
	snprintf(root, sizeof(root), "%s/packed_maps_test.XXXXXX", argc > 1 ? argv[1] : "/tmp");
	if (!mkdtemp(root))
		return 1;
	snprintf(maps, sizeof(maps), "%s/maps", root);
	snprintf(custom, sizeof(custom), "%s/custom_maps", root);
	snprintf(set, sizeof(set), "%s/custom_maps/-Halo MD-", root);
	snprintf(mcc, sizeof(mcc), "%s/mcc_maps", root);
	snprintf(package, sizeof(package), "%s/3021510694", mcc);
	mkdir(maps, 0755);
	mkdir(custom, 0755);
	mkdir(set, 0755);
	mkdir(mcc, 0755);
	mkdir(package, 0755);
	header(xbox, 5, XBOX_SIZE);
	header(ce, 609, CE_SIZE);
	header(other_ce, 7, CE_SIZE);
	zlib_file = xbox_packed(xbox, XBOX_SIZE, &zlib_size);
	snprintf(path, sizeof(path), "%s/bloodgulch.map", maps);
	write_file(path, zlib_file, zlib_size);
	snprintf(path, sizeof(path), "%s/hugeass.map", custom);
	write_file(path, ce, CE_SIZE);
	snprintf(path, sizeof(path), "%s/geomar_ultra_3.map", set);
	write_file(path, other_ce, CE_SIZE);
	/* (an Xbox map in custom_maps: its zlib file's hash its version) */
	snprintf(path, sizeof(path), "%s/xboxmap.map", custom);
	write_file(path, zlib_file, zlib_size);
	/* (custom_maps' resource map: its type first, no map header) */
	{
		unsigned char *resource = bytes_of(CE_SIZE, 4);

		memcpy(resource, "\1\0\0\0", 4);
		snprintf(path, sizeof(path), "%s/bitmaps.map", custom);
		write_file(path, resource, CE_SIZE);
		free(resource);
	}
	/* (an MCC map, cache version 13, in its package's folder) */
	header(other_ce, 13, CE_SIZE);
	snprintf(path, sizeof(path), "%s/mercury_falling.map", package);
	write_file(path, other_ce, CE_SIZE);
	header(other_ce, 7, CE_SIZE);
	snprintf(path, sizeof(path), "%s/notes.map", custom);
	write_file(path, "not a map at all", 16);
	/* (one written just now, as one being copied in: left for a later look) */
	snprintf(path, sizeof(path), "%s/fresh.map", custom);
	{
		FILE *file = fopen(path, "wb");

		if (file)
		{
			fwrite(ce, 1, CE_SIZE, file);
			fclose(file);
		}
	}

	/* (as host_packed_maps_configure sets "all": its arguments are the
	guest's 32-bit pointers, which the build machine's are not) */
	pthread_mutex_lock(&packer.lock);
	packer.mode = _mode_all;
	packer.scan_wanted = 1;
	copy_folder(packer.folders[_folder_maps], maps);
	copy_folder(packer.folders[_folder_custom_maps], custom);
	copy_folder(packer.folders[_folder_mcc_maps], mcc);
	copy_folder(packer.data_root, root);
	start();
	pthread_cond_signal(&packer.wake);
	pthread_mutex_unlock(&packer.lock);
	wait_for(6);

	/* each map packed said to the game, in order: the disc's map first */
	{
		unsigned index;
		int bloodgulch = 0, hugeass = 0;

		pthread_mutex_lock(&packer.lock);
		CHECK(packer.message_count >= 6 || packer.message_count == MESSAGES_KEPT);
		for (index = 0; index < packer.message_count; index++)
		{
			const char *message = packer.messages[(packer.message_head + index) % MESSAGES_KEPT];

			bloodgulch |= !strcmp(message, "bloodgulch correctly compressed");
			hugeass |= !strcmp(message, "hugeass correctly compressed");
		}
		pthread_mutex_unlock(&packer.lock);
		CHECK(bloodgulch && hugeass);
	}
	/* the disc's Xbox map: packed, unpacked */
	snprintf(path, sizeof(path), "%s/bloodgulch.map", maps);
	CHECK(is_packed(path));
	got = unpacked(path, &size);
	CHECK(got && size == XBOX_SIZE && !memcmp(got, xbox, XBOX_SIZE));
	free(got);
	snprintf(packed_left, sizeof(packed_left), "%s" PACKED_SUFFIX, path);
	CHECK(access(packed_left, F_OK) != 0);
	/* Custom Edition's and HaloMD's: packed as they were */
	snprintf(path, sizeof(path), "%s/hugeass.map", custom);
	got = unpacked(path, &size);
	CHECK(got && size == CE_SIZE && !memcmp(got, ce, CE_SIZE));
	free(got);
	snprintf(path, sizeof(path), "%s/geomar_ultra_3.map", set);
	got = unpacked(path, &size);
	CHECK(got && size == CE_SIZE && !memcmp(got, other_ce, CE_SIZE));
	free(got);
	/* custom_maps' Xbox map: packed unpacked, its zlib file's version beside
	it, for the unpacked map's hash */
	snprintf(path, sizeof(path), "%s/xboxmap.map", custom);
	got = unpacked(path, &size);
	CHECK(got && size == XBOX_SIZE && !memcmp(got, xbox, XBOX_SIZE));
	free(got);
	{
		unsigned char content[MAP_HASH_BYTES], original[MAP_HASH_BYTES];
		char expected[200], beside[720];
		int index;

		share_hash(xbox, XBOX_SIZE, content);
		share_hash(zlib_file, zlib_size, original);
		snprintf(expected, sizeof(expected), VERSION_HEADER);
		for (index = 0; index < MAP_HASH_BYTES; index++)
			snprintf(expected + strlen(expected), sizeof(expected) - strlen(expected), "%02x", content[index]);
		snprintf(expected + strlen(expected), sizeof(expected) - strlen(expected), " %08lx\n",
			hash_version(original));
		snprintf(beside, sizeof(beside), "%s" VERSION_SUFFIX, path);
		got = read_file(beside, &size);
		CHECK(got && size == strlen(expected) && !memcmp(got, expected, size));
		free(got);
	}
	/* the resource map, and the MCC map with its fingerprints moved */
	snprintf(path, sizeof(path), "%s/bitmaps.map", custom);
	CHECK(is_packed(path));
	snprintf(path, sizeof(path), "%s/mercury_falling.map", package);
	CHECK(is_packed(path));
	CHECK(!strcmp(fingerprints_moved, path));
	snprintf(path, sizeof(path), "%s/notes.map", custom);
	CHECK(!is_packed(path));
	snprintf(path, sizeof(path), "%s/fresh.map", custom);
	CHECK(!is_packed(path));

	/* "loaded": only a map said to be loaded */
	pthread_mutex_lock(&packer.lock);
	packer.mode = _mode_loaded;
	pthread_mutex_unlock(&packer.lock);
	snprintf(path, sizeof(path), "%s/beavercreek.map", custom);
	write_file(path, ce, CE_SIZE);
	snprintf(path, sizeof(path), "%s/carousel.map", custom);
	write_file(path, other_ce, CE_SIZE);
	pthread_mutex_lock(&packer.lock);
	packer.last_scan = 0;
	enqueue(path);
	pthread_mutex_unlock(&packer.lock);
	wait_for(7);
	CHECK(is_packed(path));
	snprintf(path, sizeof(path), "%s/beavercreek.map", custom);
	CHECK(!is_packed(path));

	snprintf(command, sizeof(command), "rm -rf '%s'", root);
	if (system(command) != 0)
		printf("could not remove %s\n", root);
	free(xbox);
	free(ce);
	free(other_ce);
	free(zlib_file);
	if (failures)
	{
		printf("%d failures\n", failures);
		return 1;
	}
	printf("all passed\n");
	return 0;
}
