/*
COMPRESSION_BENCHMARK.C

The overlay's compression benchmark (System > Compression Benchmark): which
packing of a map would load it fastest from this machine's card, measured on
the machine. On a thread of its own, so the game goes on (best run from the
main menu: the game's own threads share the processor with it):

1. bloodgulch.map (an Xbox map: the 2 KB header, then a zlib stream) is read
   whole from the maps folder, the card's speed for it timed (a map read
   lately may come from the system's cache instead, and read faster);
2. it is inflated, as the game's map copy inflates it
   (cache_files_decompress_windows.c), timed, and hashed;
3. each packing of the list is made of it, timed, then unpacked
   UNPACK_RUNS times over the map's own buffer (the fastest counted), and
   hashed again: one that does not give the map back stops the rest.

Each packing's load speed is the speed the map would come off the card at:
the card's speed times the packing's ratio, or its unpacking's speed if that
is lower. The results go to compression_benchmark.txt in the data folder and
the log, and the overlay shows how it goes and the summary
(compression_benchmark_status). The zstd here is built without SIMD (the
guests have no SIMD headers), as one in the game would be.
*/

#include "compression_benchmark.h"
#include "zlib_prefixed.h"
#include "../../third_party/lz4/lz4.h"
#include "../../third_party/lz4/lz4hc.h"
#include "../../third_party/zstd/lib/zstd.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------- constants */

enum
{
	/* the Xbox cache file's header, before its zlib stream: "daeh", the
	version (5) and the map's size unpacked */
	XBOX_MAP_HEADER_SIZE = 0x800,
	XBOX_MAP_VERSION = 5,
	/* larger than any Xbox multiplayer map unpacked (bloodgulch's is 43 MB) */
	MAXIMUM_MAP_SIZE = 256 << 20,
	READ_CHUNK_SIZE = 1 << 20,
	UNPACK_RUNS = 3,
	/* how long the results stay in the overlay */
	RESULTS_SHOWN_SECONDS = 60,
	/* (zstd's highest levels and LZ4HC's need more than musl's 128 KB) */
	THREAD_STACK_SIZE = 1 << 20,
};

#define BENCHMARK_MAP "bloodgulch.map"
#define RESULTS_FILE "compression_benchmark.txt"

enum packing_kind
{
	_packing_lz4,
	_packing_lz4hc,
	_packing_zstd,
};

static struct packing
{
	char const *name;
	short kind;
	int level;
} const packings[] =
{
	{ "lz4", _packing_lz4, 1 },
	{ "lz4hc 9", _packing_lz4hc, 9 },
	{ "lz4hc 12", _packing_lz4hc, 12 },
	{ "zstd 1", _packing_zstd, 1 },
	{ "zstd 3", _packing_zstd, 3 },
	{ "zstd 9", _packing_zstd, 9 },
	{ "zstd 19", _packing_zstd, 19 },
};
#define PACKING_COUNT ((int)(sizeof(packings) / sizeof(packings[0])))

/* ---------- definitions */

struct result
{
	char const *name;
	/* what it did, or why not ("" if it did) */
	char problem[96];
	double packed_size;
	double pack_seconds;
	double unpack_seconds;
};

/* ---------- prototypes */

void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);
FILE *platform_fopen_host(char const *path, char const *mode);
const char *platform_data_root(void);
void platform_log(char const *format, ...);
/* source/cache/cache_files.c's: d:\maps\, or the language's */
char const *cache_files_map_directory(void);
/* compression_benchmark_zstd.c's */
unsigned long long compression_benchmark_hash(void const *data, size_t size);

/* ---------- globals */

static struct
{
	pthread_mutex_t lock;
	int running;
	/* when it ended (seconds, now_seconds), 0 before */
	double ended;
	char status[192];
} benchmark = { PTHREAD_MUTEX_INITIALIZER };

/* ---------- private */

static double now_seconds(void)
{
	struct timespec now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}

static void set_status(char const *format, ...)
	__attribute__((format(printf, 1, 2)));

static void set_status(char const *format, ...)
{
	char text[sizeof(benchmark.status)];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(text, sizeof(text), format, arguments);
	va_end(arguments);
	pthread_mutex_lock(&benchmark.lock);
	memcpy(benchmark.status, text, sizeof(text));
	pthread_mutex_unlock(&benchmark.lock);
}

static double megabytes(double bytes)
{
	return bytes / 1e6;
}

static double rate(double bytes, double seconds)
{
	return seconds > 0.0 ? megabytes(bytes) / seconds : 0.0;
}

/* the speed the map would come off the card at, packed with this ratio and
unpacked at this speed (MB/s of the map) */
static double load_rate(double card_rate, double ratio, double unpack_rate)
{
	double card = card_rate * ratio;

	return unpack_rate > 0.0 && unpack_rate < card ? unpack_rate : card;
}

/* the whole file into a buffer of its own (*size its bytes), the reading
timed; NULL with why in problem */
static unsigned char *read_map(char const *path, size_t *size, double *seconds, char *problem, size_t problem_size)
{
	FILE *file = platform_fopen_host(path, "rb");
	unsigned char *data;
	long length;
	size_t done = 0;
	double start;

	if (!file)
	{
		snprintf(problem, problem_size, "cannot open %s", path);
		return NULL;
	}
	if (fseek(file, 0, SEEK_END) || (length = ftell(file)) <= XBOX_MAP_HEADER_SIZE || length > MAXIMUM_MAP_SIZE ||
		fseek(file, 0, SEEK_SET))
	{
		fclose(file);
		snprintf(problem, problem_size, "%s is not a map's size", path);
		return NULL;
	}
	data = malloc((size_t)length);
	if (!data)
	{
		fclose(file);
		snprintf(problem, problem_size, "not enough memory for %ld bytes", length);
		return NULL;
	}
	start = now_seconds();
	while (done < (size_t)length)
	{
		size_t chunk = (size_t)length - done < READ_CHUNK_SIZE ? (size_t)length - done : READ_CHUNK_SIZE;
		size_t read = fread(data + done, 1, chunk, file);

		if (!read)
			break;
		done += read;
	}
	*seconds = now_seconds() - start;
	fclose(file);
	if (done != (size_t)length)
	{
		free(data);
		snprintf(problem, problem_size, "read %lu of %ld bytes", (unsigned long)done, length);
		return NULL;
	}
	*size = done;
	return data;
}

static unsigned long little_long(unsigned char const *bytes)
{
	return (unsigned long)bytes[0] | (unsigned long)bytes[1] << 8 | (unsigned long)bytes[2] << 16 |
		(unsigned long)bytes[3] << 24;
}

/* the Xbox map unpacked into map (its header, then its zlib stream
inflated), timed; 0 with why in problem */
static int inflate_map(unsigned char const *file, size_t file_size, unsigned char *map, size_t map_size,
	double *seconds, char *problem, size_t problem_size)
{
	z_stream stream;
	int status;
	double start;

	memset(&stream, 0, sizeof(stream));
	if (inflateInit(&stream) != Z_OK)
	{
		snprintf(problem, problem_size, "zlib would not start");
		return 0;
	}
	memcpy(map, file, XBOX_MAP_HEADER_SIZE);
	stream.next_in = (Bytef *)(file + XBOX_MAP_HEADER_SIZE);
	stream.avail_in = (uInt)(file_size - XBOX_MAP_HEADER_SIZE);
	stream.next_out = map + XBOX_MAP_HEADER_SIZE;
	stream.avail_out = (uInt)(map_size - XBOX_MAP_HEADER_SIZE);
	start = now_seconds();
	status = inflate(&stream, Z_FINISH);
	*seconds = now_seconds() - start;
	inflateEnd(&stream);
	if (status != Z_STREAM_END || stream.total_out != map_size - XBOX_MAP_HEADER_SIZE)
	{
		snprintf(problem, problem_size, "its zlib stream did not inflate to its size (zlib %d)", status);
		return 0;
	}
	return 1;
}

/* the map packed into packed (bound bytes): its size, or 0 with why */
static size_t pack(struct packing const *packing, unsigned char const *map, size_t map_size, unsigned char *packed,
	size_t bound, char *problem, size_t problem_size)
{
	size_t size = 0;

	switch (packing->kind)
	{
	case _packing_lz4:
		size = (size_t)LZ4_compress_default((char const *)map, (char *)packed, (int)map_size, (int)bound);
		break;
	case _packing_lz4hc:
		size = (size_t)LZ4_compress_HC((char const *)map, (char *)packed, (int)map_size, (int)bound, packing->level);
		break;
	case _packing_zstd:
	{
		ZSTD_CCtx *context = ZSTD_createCCtx();

		if (!context)
			break;
		if (ZSTD_isError(ZSTD_CCtx_setParameter(context, ZSTD_c_compressionLevel, packing->level)))
		{
			ZSTD_freeCCtx(context);
			break;
		}
		size = ZSTD_compress2(context, packed, bound, map, map_size);
		ZSTD_freeCCtx(context);
		if (ZSTD_isError(size))
		{
			snprintf(problem, problem_size, "did not pack (zstd error %d%s)", (int)ZSTD_getErrorCode(size),
				ZSTD_getErrorCode(size) == ZSTD_error_memory_allocation ? ": not enough memory" : "");
			return 0;
		}
		break;
	}
	}
	if (!size)
		snprintf(problem, problem_size, "did not pack (not enough memory?)");
	return size;
}

/* the packing unpacked over the map's buffer: 1 if it filled it */
static int unpack(struct packing const *packing, unsigned char const *packed, size_t packed_size,
	unsigned char *map, size_t map_size, ZSTD_DCtx *context)
{
	if (packing->kind == _packing_zstd)
	{
		size_t size = ZSTD_decompressDCtx(context, map, map_size, packed, packed_size);

		return !ZSTD_isError(size) && size == map_size;
	}
	return LZ4_decompress_safe((char const *)packed, (char *)map, (int)packed_size, (int)map_size) == (int)map_size;
}

static void write_results(char const *path, double file_size, double map_size, double read_seconds,
	double inflate_seconds, struct result const *results, int count, char const *stopped)
{
	char file_path[600], stamp[32];
	time_t now = time(NULL);
	double card = rate(file_size, read_seconds);
	FILE *file;
	int index;

	snprintf(file_path, sizeof(file_path), "%s/%s", platform_data_root(), RESULTS_FILE);
	file = platform_fopen_host(file_path, "w");
	strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", localtime(&now));
	if (file)
	{
		fprintf(file, "Compression benchmark, %s, on %s\n", stamp,
#if defined(HALO_SWITCH)
			"the Switch"
#elif defined(HALO_ANDROID)
			"Android"
#elif defined(HALO_PS5)
			"the PS5"
#else
			"this machine"
#endif
		);
		fprintf(file, "map: %s, %.1f MB packed (zlib), %.1f MB unpacked\n", path, megabytes(file_size),
			megabytes(map_size));
		fprintf(file, "card: %.1f MB in %.2f s, %.1f MB/s\n\n", megabytes(file_size), read_seconds, card);
		fprintf(file, "%-10s %8s %6s %10s %12s %10s\n", "packing", "size MB", "ratio", "pack MB/s", "unpack MB/s",
			"load MB/s");
		fprintf(file, "%-10s %8.1f %6.2f %10s %12s %10.1f\n", "none", megabytes(map_size), 1.0, "-", "-", card);
		if (file_size == map_size)
			fprintf(file, "(the map was unpacked already: packed with zstd on the card, the 'card' speed is "
				"its loading's)\n");
		else
			fprintf(file, "%-10s %8.1f %6.2f %10s %12.1f %10.1f\n", "zlib (map)", megabytes(file_size),
				map_size / file_size, "-", rate(map_size, inflate_seconds),
				load_rate(card, map_size / file_size, rate(map_size, inflate_seconds)));
	}
	platform_log("compression benchmark: %s, %.1f MB packed, %.1f MB unpacked; the card %.1f MB/s, zlib inflates "
		"%.1f MB/s (loads %.1f MB/s)", path, megabytes(file_size), megabytes(map_size), card,
		rate(map_size, inflate_seconds), load_rate(card, map_size / file_size, rate(map_size, inflate_seconds)));
	for (index = 0; index < count; index++)
	{
		struct result const *result = &results[index];

		if (result->problem[0])
		{
			if (file)
				fprintf(file, "%-10s %s\n", result->name, result->problem);
			platform_log("compression benchmark: %s %s", result->name, result->problem);
			continue;
		}
		if (file)
		{
			fprintf(file, "%-10s %8.1f %6.2f %10.1f %12.1f %10.1f\n", result->name, megabytes(result->packed_size),
				map_size / result->packed_size, rate(map_size, result->pack_seconds),
				rate(map_size, result->unpack_seconds),
				load_rate(card, map_size / result->packed_size, rate(map_size, result->unpack_seconds)));
		}
		platform_log("compression benchmark: %s: %.1f MB (ratio %.2f), packs %.1f MB/s, unpacks %.1f MB/s, "
			"loads %.1f MB/s", result->name, megabytes(result->packed_size), map_size / result->packed_size,
			rate(map_size, result->pack_seconds), rate(map_size, result->unpack_seconds),
			load_rate(card, map_size / result->packed_size, rate(map_size, result->unpack_seconds)));
	}
	if (file)
	{
		if (stopped)
			fprintf(file, "\nstopped: %s\n", stopped);
		fprintf(file, "\nload MB/s: how fast the map would come off the card, the card's speed times the "
			"ratio, or the unpacking's speed if lower (the fastest of %d unpackings, on one core)\n", UNPACK_RUNS);
		fclose(file);
	}
	else
		platform_log("compression benchmark: cannot write %s", file_path);
}

static void *benchmark_main(void *parameter)
{
	char xbox_path[256], path[600], problem[160];
	struct result results[PACKING_COUNT];
	unsigned char *file = NULL, *map = NULL, *packed = NULL;
	size_t file_size = 0, map_size, bound;
	double read_seconds = 0.0, inflate_seconds = 0.0, card;
	unsigned long long hash;
	ZSTD_DCtx *context = NULL;
	char const *stopped = NULL;
	int count = 0, index, best = -1, fast_lz4 = -1;

	(void)parameter;
	memset(results, 0, sizeof(results));
	snprintf(xbox_path, sizeof(xbox_path), "%s%s", cache_files_map_directory(), BENCHMARK_MAP);
	platform_translate_path(xbox_path, path, sizeof(path));
	set_status("Reading " BENCHMARK_MAP "...");
	file = read_map(path, &file_size, &read_seconds, problem, sizeof(problem));
	if (!file)
		goto failed;
	map_size = little_long(file + 8);
	if (memcmp(file, "daeh", 4) || little_long(file + 4) != XBOX_MAP_VERSION || map_size <= XBOX_MAP_HEADER_SIZE ||
		map_size > MAXIMUM_MAP_SIZE)
	{
		snprintf(problem, sizeof(problem), "%s is not an Xbox map", path);
		goto failed;
	}
	/* (a map already unpacked: packed with zstd on the card, which reads it
	unpacked, game.pack_maps; its "card" speed is then reading it so) */
	if (file_size == map_size)
	{
		map = file;
		file = NULL;
	}
	else
	{
		map = malloc(map_size);
		if (!map)
		{
			snprintf(problem, sizeof(problem), "not enough memory for the map unpacked (%.1f MB)",
				megabytes(map_size));
			goto failed;
		}
		set_status("Inflating " BENCHMARK_MAP "...");
		if (!inflate_map(file, file_size, map, map_size, &inflate_seconds, problem, sizeof(problem)))
			goto failed;
		free(file);
		file = NULL;
	}
	hash = compression_benchmark_hash(map, map_size);
	bound = ZSTD_compressBound(map_size);
	if ((size_t)LZ4_compressBound((int)map_size) > bound)
		bound = (size_t)LZ4_compressBound((int)map_size);
	packed = malloc(bound);
	context = ZSTD_createDCtx();
	if (!packed || !context)
	{
		snprintf(problem, sizeof(problem), "not enough memory to pack the map");
		goto failed;
	}
	card = rate(file_size, read_seconds);
	for (index = 0; index < PACKING_COUNT; index++)
	{
		struct packing const *packing = &packings[index];
		struct result *result = &results[count++];
		double start;
		size_t size;
		int run;

		result->name = packing->name;
		set_status("%s: packing (%d of %d)...", packing->name, index + 1, PACKING_COUNT);
		start = now_seconds();
		size = pack(packing, map, map_size, packed, bound, result->problem, sizeof(result->problem));
		result->pack_seconds = now_seconds() - start;
		if (!size)
			continue;
		result->packed_size = (double)size;
		set_status("%s: unpacking (%d of %d)...", packing->name, index + 1, PACKING_COUNT);
		for (run = 0; run < UNPACK_RUNS; run++)
		{
			double seconds;

			start = now_seconds();
			if (!unpack(packing, packed, size, map, map_size, context))
				break;
			seconds = now_seconds() - start;
			if (!run || seconds < result->unpack_seconds)
				result->unpack_seconds = seconds;
		}
		/* (the map's buffer is what was unpacked: one that is not the map
		leaves none to pack the rest from) */
		if (run < UNPACK_RUNS || compression_benchmark_hash(map, map_size) != hash)
		{
			snprintf(result->problem, sizeof(result->problem), "did not unpack to the map");
			stopped = "a packing did not unpack to the map: the rest not tried";
			break;
		}
		if (best < 0 || load_rate(card, map_size / result->packed_size, rate(map_size, result->unpack_seconds)) >
			load_rate(card, map_size / results[best].packed_size, rate(map_size, results[best].unpack_seconds)))
		{
			best = count - 1;
		}
		if (packing->kind == _packing_lz4 && fast_lz4 < 0)
			fast_lz4 = count - 1;
	}
	write_results(path, (double)file_size, (double)map_size, read_seconds, inflate_seconds, results, count, stopped);
	{
		char lz4_text[48] = "", zlib_text[32] = "";

		if (fast_lz4 >= 0 && fast_lz4 != best)
		{
			snprintf(lz4_text, sizeof(lz4_text), ", lz4 %.0f",
				load_rate(card, map_size / results[fast_lz4].packed_size,
					rate(map_size, results[fast_lz4].unpack_seconds)));
		}
		/* (none for a map unpacked already) */
		if (file_size != map_size)
		{
			snprintf(zlib_text, sizeof(zlib_text), ", zlib %.0f",
				load_rate(card, map_size / (double)file_size, rate(map_size, inflate_seconds)));
		}
		if (best >= 0)
		{
			set_status("Loads in MB/s: %s %.0f%s%s, card %.0f. " RESULTS_FILE "%s", results[best].name,
				load_rate(card, map_size / results[best].packed_size, rate(map_size, results[best].unpack_seconds)),
				lz4_text, zlib_text, card, stopped ? " (stopped early)" : "");
		}
		else
			set_status("No packing worked: " RESULTS_FILE);
	}
	goto done;

failed:
	platform_log("compression benchmark: %s", problem);
	set_status("Stopped: %s", problem);
done:
	free(file);
	free(map);
	free(packed);
	ZSTD_freeDCtx(context);
	pthread_mutex_lock(&benchmark.lock);
	benchmark.running = 0;
	benchmark.ended = now_seconds();
	pthread_mutex_unlock(&benchmark.lock);
	return NULL;
}

/* ---------- public */

int compression_benchmark_start(char *error, size_t error_size)
{
	pthread_attr_t attributes;
	pthread_t thread;
	int started;

	pthread_mutex_lock(&benchmark.lock);
	if (benchmark.running)
	{
		pthread_mutex_unlock(&benchmark.lock);
		snprintf(error, error_size, "already running");
		return 0;
	}
	benchmark.running = 1;
	snprintf(benchmark.status, sizeof(benchmark.status), "Starting...");
	pthread_mutex_unlock(&benchmark.lock);
	pthread_attr_init(&attributes);
	pthread_attr_setstacksize(&attributes, THREAD_STACK_SIZE);
	pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
	started = !pthread_create(&thread, &attributes, benchmark_main, NULL);
	pthread_attr_destroy(&attributes);
	if (!started)
	{
		pthread_mutex_lock(&benchmark.lock);
		benchmark.running = 0;
		pthread_mutex_unlock(&benchmark.lock);
		snprintf(error, error_size, "no thread for it");
		return 0;
	}
	platform_log("compression benchmark: started");
	return 1;
}

int compression_benchmark_status(char *text, size_t size)
{
	int shown;

	pthread_mutex_lock(&benchmark.lock);
	shown = benchmark.running || (benchmark.ended > 0.0 && now_seconds() - benchmark.ended < RESULTS_SHOWN_SECONDS);
	if (shown)
		snprintf(text, size, "%s", benchmark.status);
	pthread_mutex_unlock(&benchmark.lock);
	return shown;
}
