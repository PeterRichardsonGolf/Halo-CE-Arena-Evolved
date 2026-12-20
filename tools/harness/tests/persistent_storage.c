/* Reading a profile from the Load Game list and saving over it. */
#include "harness.h"

#define GAME_STATE_SIZE 65536
#define GAME_STATE_FILE_SIZE GAME_STATE_SIZE
#define HANDLE int
#define INVALID_HANDLE_VALUE (-1)
#define INVALID_SET_FILE_POINTER (-1L)
#define GENERIC_READ 1
#define GENERIC_WRITE 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_BEGIN 0
#define MIN(a,b) ((a)<(b)?(a):(b))
#define match_vassert(file,line,condition,text) ((void)0)
#define game_state_get_persistent_storage_path(path) (strcpy(path,"profile/") != NULL)
#define game_state_header_terminate(header,size) ((void)0)
#define sound_idle() ((void)0)
#define error(...) ((void)0)
#define crc_new(sum) (*(sum)=1)
#define crc_checksum_buffer(sum,buffer,size) ((void)0)
#define game_state_image_accept(image,size) (++accepted)
#define delete_persistent_storage() (++changes)
#define CloseHandle(file) (--handles)
#define SetFilePointer(file,offset,high,origin) (position=(offset))
#define SetEndOfFile(file) (++changes,length=position,1)
#define WriteFile(file,buffer,count,written,overlap) (++changes,*(written)=(count),1)
/* (the header read has a checksum stored in it, 1, which crc_new's sum matches; 0 is a storage never written) */
#define ReadFile(file,buffer,count,read,overlap) (memset(buffer,0,count),(count)==sizeof(unsigned long)?(void)(*(unsigned long *)(buffer)=stored):(void)0,*(read)=(count),!fail_read)

typedef unsigned long DWORD;
typedef int BOOL;
typedef struct { DWORD low, high; } FILETIME;
typedef struct { DWORD nFileSizeLow, nFileSizeHigh; FILETIME ftLastWriteTime; } WIN32_FILE_ATTRIBUTE_DATA;
enum { GetFileExInfoStandard };
/* (Arena Evolved: the saved game's file of the level: the stock campaign's, always readable) */
static char const *ae_saved_game_file(void) { return "savegame.bin"; }
static int ae_saved_game_file_readable(void) { return 1; }
/* (the check made ahead, on its thread, is not started here) */
static void persistent_header_ahead_adopt(boolean wait) { (void)wait; }
static unsigned long length, high_word, position;
static int changes, handles, accepted, fail_read;
static unsigned long stored = 1;

static BOOL GetFileAttributesExA(const char *path, int level, WIN32_FILE_ATTRIBUTE_DATA *data)
{
	if (!length)
		return FALSE;
	memset(data, 0, sizeof(*data));
	data->nFileSizeLow = length;
	data->nFileSizeHigh = high_word;
	return TRUE;
}

static HANDLE CreateFileA(const char *path, int access, int share, void *security, int mode, int flags, void *template)
{
	CHECK(!strcmp(path, "profile/savegame.bin"), "wrong save path");
	if (mode != OPEN_EXISTING || access != GENERIC_READ)
		changes++;
	if (mode == OPEN_EXISTING && !length)
		return INVALID_HANDLE_VALUE;
	return ++handles;
}

static unsigned long GetFileSize(HANDLE file, unsigned long *high)
{
	if (high)
		*high = high_word;
	return length;
}

#include "storage.inc"

static void check_read(unsigned long size, unsigned long high, int expected)
{
	unsigned long checksum;
	boolean corrupted;

	/* (each case is another file: the header kept for one that looks the same is not for it) */
	persistent_header_cache_forget();
	length = size;
	high_word = high;
	accepted = 0;
	CHECK(game_state_read_header_from_persistent_storage(&checksum, &checksum, sizeof(checksum),
		GAME_STATE_SIZE, &corrupted) == expected, "unexpected header result for %lu:%lu", high, size);
	game_state_read_from_persistent_storage(NULL, GAME_STATE_SIZE);
	CHECK(!changes && length == size && !handles, "reading changed a save or left it open");
	CHECK(accepted == expected, "unexpected image accepted");
}

int main(void)
{
	static byte image[GAME_STATE_SIZE];
	unsigned long checksum;

	check_read(GAME_STATE_SIZE-1, 0, FALSE);
	check_read(GAME_STATE_SIZE+1, 0, FALSE);
	check_read(GAME_STATE_SIZE, 1, FALSE);
	check_read(0, 0, FALSE);
	check_read(GAME_STATE_SIZE, 0, TRUE);
	/* (a storage made with the profile and never written: nothing to check, and nothing changed) */
	stored = 0;
	persistent_header_cache_forget();
	length = GAME_STATE_SIZE;
	high_word = 0;
	{
		boolean corrupted = TRUE;

		CHECK(!game_state_read_header_from_persistent_storage(&checksum, &checksum, sizeof(checksum), GAME_STATE_SIZE,
			&corrupted) && !corrupted && !changes && !handles, "a storage never written passed or was corrupt");
	}
	stored = 1;
	fail_read = TRUE;
	check_read(GAME_STATE_SIZE, 0, FALSE);
	length = GAME_STATE_SIZE-1;
	game_state_write_to_persistent_storage(image, &checksum, sizeof(checksum), sizeof(image));
	CHECK(changes && length == GAME_STATE_SIZE && !handles, "save did not replace the old file");
	length = 0;
	game_state_create_persistent_storage("profile/");
	CHECK(length == GAME_STATE_SIZE && !handles, "profile did not create a save");
	return 0;
}
